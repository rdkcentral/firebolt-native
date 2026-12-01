/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// Use standalone Asio
#ifndef ASIO_STANDALONE
#define ASIO_STANDALONE
#endif
#ifndef WEBSOCKETPP_STANDALONE_ASIO
#define WEBSOCKETPP_STANDALONE_ASIO
#endif

#include <websocketpp/config/asio.hpp>
#include <websocketpp/server.hpp>
#include <nlohmann/json.hpp>
#include <iostream>
#include <csignal>
#include <thread>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>
#include <unistd.h>
#include <fcntl.h>
#include <map>

typedef websocketpp::server<websocketpp::config::asio> server;

using json = nlohmann::json;

static server* g_server = nullptr;
static std::thread* g_server_thread = nullptr;
static websocketpp::connection_hdl g_client_hdl;
static bool g_client_connected = false;

// Thread synchronization
static std::mutex g_state_mutex;  // Protects g_client_hdl, g_client_connected, and g_subscriptions

// Subscription management
// Changed to: connection_hdl -> (request_id -> method)
static std::map<websocketpp::connection_hdl, std::unordered_map<uint64_t, std::string>, std::owner_less<websocketpp::connection_hdl>> g_subscriptions;
static uint64_t g_subscription_counter = 1000;

// Control socket for IPC
static int g_control_socket = -1;
static const char* CONTROL_SOCKET_PATH = "/tmp/mock_websocket_server.sock";

// Control thread stop flag
static std::atomic<bool> g_control_thread_stop{false};

void signalHandler(int signal) {
    if (g_server) {
        g_server->stop();
    }
}

// Forward declaration
void emitEvent(const std::string& method, const json& params);

void cleanupControlSocket() {
    unlink(CONTROL_SOCKET_PATH);
}

bool createControlSocket() {
    // Remove existing socket file if present
    cleanupControlSocket();

    // Create Unix domain socket
    g_control_socket = socket(AF_UNIX, SOCK_STREAM, 0);
    if (g_control_socket < 0) {
        std::cerr << "Failed to create control socket" << std::endl;
        return false;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, CONTROL_SOCKET_PATH, sizeof(addr.sun_path) - 1);

    // Bind socket
    if (bind(g_control_socket, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "Failed to bind control socket" << std::endl;
        close(g_control_socket);
        g_control_socket = -1;
        return false;
    }

    // Listen for connections
    if (listen(g_control_socket, 5) < 0) {
        std::cerr << "Failed to listen on control socket" << std::endl;
        close(g_control_socket);
        g_control_socket = -1;
        return false;
    }

    std::cout << "Control socket listening on " << CONTROL_SOCKET_PATH << std::endl;
    return true;
}

void handleControlCommand(const std::string& command) {
    try {
        json cmd = json::parse(command);
        std::string action = cmd["action"].get<std::string>();

        if (action == "emit") {
            std::string method = cmd["method"].get<std::string>();
            json params = cmd["params"];
            emitEvent(method, params);
        } else {
            std::cerr << "Unknown control command: " << action << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error parsing control command: " << e.what() << std::endl;
    }
}

void controlSocketThread() {
    while (!g_control_thread_stop) {
        // Accept connection with timeout via select/poll
        struct sockaddr_un client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        // Use select to check if socket is readable with timeout
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(g_control_socket, &read_fds);
        
        struct timeval timeout;
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;
        
        int select_result = select(g_control_socket + 1, &read_fds, nullptr, nullptr, &timeout);
        
        if (select_result < 0) {
            if (g_control_socket < 0 || g_control_thread_stop) {
                // Socket closed or stop requested, exit thread
                break;
            }
            std::cerr << "select error on control socket" << std::endl;
            continue;
        }
        
        if (select_result == 0) {
            // Timeout, check stop flag again
            continue;
        }
        
        int client_fd = accept(g_control_socket, (struct sockaddr*)&client_addr, &client_len);

        if (client_fd < 0) {
            if (g_control_socket < 0 || g_control_thread_stop) {
                // Socket closed or stop requested, exit thread
                break;
            }
            std::cerr << "Failed to accept control connection" << std::endl;
            continue;
        }

        // Read command - accumulate bytes until EOF
        std::string command;
        char buffer[4096];
        while (!g_control_thread_stop) {
            fd_set client_read_fds;
            FD_ZERO(&client_read_fds);
            FD_SET(client_fd, &client_read_fds);
            struct timeval read_timeout;
            read_timeout.tv_sec = 1;
            read_timeout.tv_usec = 0;

            int ready = select(client_fd + 1, &client_read_fds, nullptr, nullptr, &read_timeout);
            if (g_control_thread_stop || ready < 0) {
                break;
            }
            if (ready == 0) {
                continue;
            }

            ssize_t bytes_read = read(client_fd, buffer, sizeof(buffer));
            if (bytes_read <= 0) {
                break;
            }
            command.append(buffer, bytes_read);
        }

        if (!g_control_thread_stop && !command.empty()) {
            handleControlCommand(command);
        }

        close(client_fd);
    }
}

void onWebSocketConnected(websocketpp::connection_hdl hdl) {
    std::cout << "WebSocket client connected" << std::endl;
    std::lock_guard<std::mutex> lock(g_state_mutex);
    g_client_hdl = hdl;
    g_client_connected = true;
}

void onWebSocketDisconnected(websocketpp::connection_hdl hdl) {
    std::cout << "WebSocket client disconnected" << std::endl;
    std::lock_guard<std::mutex> lock(g_state_mutex);
    
    // Remove all subscriptions for this connection
    g_subscriptions.erase(hdl);
    
    // Update client state if this was the active client
    if (g_client_hdl.lock() == hdl.lock()) {
        g_client_connected = false;
    }
}

void sendJsonRpcResponse(websocketpp::connection_hdl hdl, uint64_t id, const json& result) {
    json response = {
        {"jsonrpc", "2.0"},
        {"id", id},
        {"result", result}
    };
    g_server->send(hdl, response.dump(), websocketpp::frame::opcode::text);
}

void sendJsonRpcError(websocketpp::connection_hdl hdl, uint64_t id, int code, const std::string& message) {
    json response = {
        {"jsonrpc", "2.0"},
        {"id", id},
        {"error", {
            {"code", code},
            {"message", message}
        }}
    };
    g_server->send(hdl, response.dump(), websocketpp::frame::opcode::text);
}

void onMessage(websocketpp::connection_hdl hdl, server::message_ptr msg) {
    if (msg->get_opcode() == websocketpp::frame::opcode::text) {
        try {
            std::string payload = msg->get_payload();
            std::cout << "Received message: " << payload << std::endl;

            json request = json::parse(payload);
            uint64_t id = request["id"].get<uint64_t>();
            std::string method = request["method"].get<std::string>();

            // Handle different methods
            if (method == "device.name") {
                sendJsonRpcResponse(hdl, id, "TestDevice");
            }
            else if (method == "device.onNameChanged") {
                std::lock_guard<std::mutex> lock(g_state_mutex);
                g_subscriptions[hdl][id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "localization.timeZone") {
                sendJsonRpcResponse(hdl, id, "America/New_York");
            }
            else if (method == "localization.onTimeZoneChanged") {
                std::lock_guard<std::mutex> lock(g_state_mutex);
                g_subscriptions[hdl][id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "videooutput.resolution") {
                sendJsonRpcResponse(hdl, id, {{"width", 1920}, {"height", 1080}});
            }
            else if (method == "videooutput.hdcp") {
                sendJsonRpcResponse(hdl, id, "hdcp2.2");
            }
            else if (method == "videooutput.onResolutionChanged") {
                std::lock_guard<std::mutex> lock(g_state_mutex);
                g_subscriptions[hdl][id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "videooutput.onHdcpChanged") {
                std::lock_guard<std::mutex> lock(g_state_mutex);
                g_subscriptions[hdl][id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "lifecycle.state") {
                sendJsonRpcResponse(hdl, id, {{"state", "FOREGROUND"}});
            }
            else if (method == "lifecycle.onStateChanged") {
                std::lock_guard<std::mutex> lock(g_state_mutex);
                g_subscriptions[hdl][id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "lifecycle2.onStateChanged") {
                std::lock_guard<std::mutex> lock(g_state_mutex);
                g_subscriptions[hdl][id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "accessibility.audioDescription") {
                sendJsonRpcResponse(hdl, id, true);
            }
            else if (method == "accessibility.closedCaptionsSettings") {
                sendJsonRpcResponse(hdl, id, {{"enabled", true}, {"preferredLanguages", json::array({"en"})}});
            }
            else if (method == "accessibility.highContrastUI") {
                sendJsonRpcResponse(hdl, id, false);
            }
            else if (method == "accessibility.voiceGuidanceSettings") {
                sendJsonRpcResponse(hdl, id, {{"enabled", false}, {"rate", 1.0}, {"navigationHints", true}});
            }
            else if (method == "actions.intent") {
                sendJsonRpcResponse(hdl, id, {{"intentId", 123}, {"intent", {{"action", "play"}}}});
            }
            else if (method == "actions.start") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "advertising.advertisingId") {
                sendJsonRpcResponse(hdl, id, {{"ifa", "test-ifa"}, {"ifa_type", "dpid"}, {"lmt", "0"}});
            }
            else if (method == "discovery.watched") {
                sendJsonRpcResponse(hdl, id, "success");
            }
            else if (method == "metrics.page") {
                sendJsonRpcResponse(hdl, id, "success");
            }
            else if (method == "metrics.error") {
                sendJsonRpcResponse(hdl, id, "success");
            }
            else if (method == "metrics.ready") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.signIn") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.signOut") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.startContent") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.stopContent") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaLoadStart") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaPlay") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaPlaying") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaPause") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaWaiting") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaSeeking") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaSeeked") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaRateChanged") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaRenditionChanged") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaEnded") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.event") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.appInfo") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.event") {
                sendJsonRpcResponse(hdl, id, "success");
            }
            else if (method == "metrics.appinfo") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.signout") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.startcontent") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.stopcontent") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "network.type") {
                sendJsonRpcResponse(hdl, id, "WIFI");
            }
            else if (method == "network.status") {
                sendJsonRpcResponse(hdl, id, {{"type", "WIFI"}, {"state", "CONNECTED"}});
            }
            else if (method == "network.connected") {
                sendJsonRpcResponse(hdl, id, true);
            }
            else if (method == "network.onStatusChanged") {
                std::lock_guard<std::mutex> lock(g_state_mutex);
                g_subscriptions[hdl][id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "shared.configuration") {
                sendJsonRpcResponse(hdl, id, {{"key", "value"}});
            }
            else if (method == "shared.onConfigurationChanged") {
                std::lock_guard<std::mutex> lock(g_state_mutex);
                g_subscriptions[hdl][id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else {
                sendJsonRpcError(hdl, id, -32601, "Method not found: " + method);
            }
        } catch (const std::exception& e) {
            std::cerr << "Error processing message: " << e.what() << std::endl;
        }
    }
}

void startServer(int port) {
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    // Create control socket for IPC
    if (!createControlSocket()) {
        std::cerr << "Failed to create control socket" << std::endl;
        return;
    }

    // Start control socket thread
    std::thread control_thread(controlSocketThread);

    g_server = new server();

    g_server->set_access_channels(websocketpp::log::alevel::all);
    g_server->clear_access_channels(websocketpp::log::alevel::all);

    g_server->set_open_handler(&onWebSocketConnected);
    g_server->set_close_handler(&onWebSocketDisconnected);
    g_server->set_message_handler(&onMessage);

    g_server->init_asio();
    g_server->set_reuse_addr(true);
    g_server->listen(port);
    g_server->start_accept();

    std::cout << "Mock WebSocket server started on port " << port << std::endl;
    std::cout << "WebSocket endpoint: ws://localhost:" << port << "/" << std::endl;

    g_server->run();

    // Signal control thread to stop
    g_control_thread_stop = true;
    
    // Wake up accept() by connecting to the socket
    int wake_sock = socket(AF_UNIX, SOCK_STREAM, 0);
    if (wake_sock >= 0) {
        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, CONTROL_SOCKET_PATH, sizeof(addr.sun_path) - 1);
        connect(wake_sock, (struct sockaddr*)&addr, sizeof(addr));
        close(wake_sock);
    }

    // Cleanup
    if (control_thread.joinable()) {
        control_thread.join();
    }
    
    close(g_control_socket);
    g_control_socket = -1;
    cleanupControlSocket();
}

void emitEvent(const std::string& method, const json& params) {
    std::lock_guard<std::mutex> lock(g_state_mutex);

    bool found_subscription = false;
    
    // Iterate over all connections and their subscriptions
    for (const auto& [conn_hdl, subscriptions] : g_subscriptions) {
        for (const auto& [id, sub_method] : subscriptions) {
            if (sub_method == method) {
                json event = {
                    {"jsonrpc", "2.0"},
                    {"id", id},
                    {"result", params}
                };
                try {
                    g_server->send(conn_hdl, event.dump(), websocketpp::frame::opcode::text);
                    std::cout << "Emitted event for " << method << " to subscription " << id << ": " << event.dump() << std::endl;
                    found_subscription = true;
                } catch (const std::exception& e) {
                    std::cerr << "Error emitting event: " << e.what() << std::endl;
                }
            }
        }
    }
    
    if (!found_subscription) {
        std::cerr << "No subscription found for method: " << method << std::endl;
    }
}

void stopServer() {
    // Signal control thread to stop
    g_control_thread_stop = true;
    
    // Wake up accept() by connecting to the socket
    int wake_sock = socket(AF_UNIX, SOCK_STREAM, 0);
    if (wake_sock >= 0) {
        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, CONTROL_SOCKET_PATH, sizeof(addr.sun_path) - 1);
        connect(wake_sock, (struct sockaddr*)&addr, sizeof(addr));
        close(wake_sock);
    }
    
    if (g_server) {
        g_server->stop();
        delete g_server;
        g_server = nullptr;
    }

    if (g_server_thread) {
        g_server_thread->join();
        delete g_server_thread;
        g_server_thread = nullptr;
    }

    // Cleanup control socket
    if (g_control_socket >= 0) {
        close(g_control_socket);
        g_control_socket = -1;
        cleanupControlSocket();
    }

    std::cout << "Mock WebSocket server stopped" << std::endl;
}

int main(int argc, char** argv) {
    int port = 8765;  // Default port
    std::string command = "server";  // Default command

    if (argc > 1) {
        command = argv[1];
    }

    if (command == "server") {
        if (argc > 2) {
            port = std::atoi(argv[2]);
            if (port <= 0 || port > 65535) {
                std::cerr << "Invalid port number: " << argv[2] << std::endl;
                return 1;
            }
        }
        startServer(port);
        stopServer();
        return 0;
    }
    else if (command == "emit") {
        // Usage: mock_websocket_server emit <method> <json_params>
        if (argc < 4) {
            std::cerr << "Usage: " << argv[0] << " emit <method> <json_params>" << std::endl;
            return 1;
        }
        std::string method = argv[2];
        json params = json::parse(argv[3]);

        // Connect to control socket
        int sock = socket(AF_UNIX, SOCK_STREAM, 0);
        if (sock < 0) {
            std::cerr << "Failed to create socket" << std::endl;
            return 1;
        }

        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, CONTROL_SOCKET_PATH, sizeof(addr.sun_path) - 1);

        if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            std::cerr << "Failed to connect to control socket. Is the server running?" << std::endl;
            close(sock);
            return 1;
        }

        // Send emit command
        json cmd = {
            {"action", "emit"},
            {"method", method},
            {"params", params}
        };
        std::string cmd_str = cmd.dump();
        write(sock, cmd_str.c_str(), cmd_str.length());

        close(sock);
        return 0;
    }
    else {
        // Backward compatibility: treat as port number
        port = std::atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            std::cerr << "Invalid port number: " << argv[1] << std::endl;
            return 1;
        }
        startServer(port);
        stopServer();
        return 0;
    }
}
