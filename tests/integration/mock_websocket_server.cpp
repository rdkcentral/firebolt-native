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

typedef websocketpp::server<websocketpp::config::asio> server;

using json = nlohmann::json;

static server* g_server = nullptr;
static std::thread* g_server_thread = nullptr;
static websocketpp::connection_hdl g_client_hdl;
static bool g_client_connected = false;

// Subscription management
static std::unordered_map<uint64_t, std::string> g_subscriptions;  // id -> method
static uint64_t g_subscription_counter = 1000;

void signalHandler(int signal) {
    if (g_server) {
        g_server->stop();
    }
}

void onWebSocketConnected(websocketpp::connection_hdl hdl) {
    std::cout << "WebSocket client connected" << std::endl;
    g_client_hdl = hdl;
    g_client_connected = true;
}

void onWebSocketDisconnected(websocketpp::connection_hdl hdl) {
    std::cout << "WebSocket client disconnected" << std::endl;
    g_client_connected = false;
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
                g_subscriptions[id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "localization.timeZone") {
                sendJsonRpcResponse(hdl, id, "America/New_York");
            }
            else if (method == "localization.onTimeZoneChanged") {
                g_subscriptions[id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "videooutput.resolution") {
                sendJsonRpcResponse(hdl, id, {{"width", 1920}, {"height", 1080}});
            }
            else if (method == "videooutput.hdcp") {
                sendJsonRpcResponse(hdl, id, "hdcp2.2");
            }
            else if (method == "videooutput.onResolutionChanged") {
                g_subscriptions[id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "videooutput.onHdcpChanged") {
                g_subscriptions[id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "lifecycle.state") {
                sendJsonRpcResponse(hdl, id, {{"state", "FOREGROUND"}});
            }
            else if (method == "lifecycle.onStateChanged") {
                g_subscriptions[id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "lifecycle2.onStateChanged") {
                g_subscriptions[id] = method;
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
                sendJsonRpcResponse(hdl, id, {{"intentId", 123}, {"intent", "test.intent"}});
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
            else if (method == "metrics.medialoadstart") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaplay") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaplaying") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediapause") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediawaiting") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaseeking") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaseeked") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaratechanged") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediarenditionchanged") {
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "metrics.mediaended") {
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
            else if (method == "network.onStatusChanged") {
                g_subscriptions[id] = method;
                sendJsonRpcResponse(hdl, id, json::object());
            }
            else if (method == "shared.configuration") {
                sendJsonRpcResponse(hdl, id, {{"key", "value"}});
            }
            else if (method == "shared.onConfigurationChanged") {
                g_subscriptions[id] = method;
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
}

void emitEvent(const std::string& method, const json& params) {
    if (!g_client_connected) {
        std::cerr << "No client connected, cannot emit event" << std::endl;
        return;
    }

    // Find the subscription ID for this method
    for (const auto& [id, sub_method] : g_subscriptions) {
        if (sub_method == method) {
            json event = {
                {"jsonrpc", "2.0"},
                {"id", id},
                {"result", params}
            };
            try {
                g_server->send(g_client_hdl, event.dump(), websocketpp::frame::opcode::text);
                std::cout << "Emitted event for " << method << ": " << event.dump() << std::endl;
            } catch (const std::exception& e) {
                std::cerr << "Error emitting event: " << e.what() << std::endl;
            }
            return;
        }
    }
    std::cerr << "No subscription found for method: " << method << std::endl;
}

void stopServer() {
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
        emitEvent(method, params);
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
