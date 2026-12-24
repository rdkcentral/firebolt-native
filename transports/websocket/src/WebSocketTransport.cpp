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

// Define ASIO_STANDALONE before including asio.hpp (required for standalone Asio)
#ifndef ASIO_STANDALONE
#define ASIO_STANDALONE
#endif

#include "firebolt/transport/WebSocketTransport.h"

#include <websocketpp/config/asio_client.hpp>
#include <websocketpp/client.hpp>
#include <asio.hpp>
#include <cstdlib>
#include <iostream>

namespace firebolt {
namespace transport {

typedef websocketpp::client<websocketpp::config::asio_client> client_t;

WebSocketTransport::WebSocketTransport()
    : m_io_service(std::make_shared<asio::io_context>())
    , m_client(std::make_unique<client_t>())
    , m_connected(false) {
    // Initialize WebSocket++ with Asio
    m_client->init_asio(m_io_service.get());

    // Read FIREBOLT_ENDPOINT from environment variable
    const char* endpoint = std::getenv("FIREBOLT_ENDPOINT");
    if (endpoint != nullptr) {
        m_endpoint = endpoint;
    } else {
        m_lastError = "FIREBOLT_ENDPOINT environment variable not set";
    }
}

WebSocketTransport::~WebSocketTransport() {
    disconnect();
}

bool WebSocketTransport::open() {
    if (m_endpoint.empty()) {
        std::string errorInfo = "FIREBOLT_ENDPOINT environment variable not set";
        m_lastError = errorInfo;
        
        // Notify callback of synchronous error
        {
            std::lock_guard<std::mutex> callbackLock(m_callbackMutex);
            if (m_connectionCallback) {
                m_connectionCallback(false, errorInfo);
            }
        }
        return false;
    }

    // Clean up any existing connection without clearing callbacks
    internalCleanup();

    // Reset connection state
    {
        std::lock_guard<std::mutex> lock(m_connectionMutex);
        m_connectionCompleted = false;
        m_connectionResult = false;
        m_connectionError.clear();
    }

    try {
        // Restart io_context only after the previous I/O worker has been joined
        if (!m_io_thread.joinable()) {
            m_io_service->restart();
        }

        // Set up handlers
        m_client->set_open_handler([this](websocketpp::connection_hdl hdl) {
            m_connected = true;
            std::string errorInfo;
            {
                std::lock_guard<std::mutex> lock(m_connectionMutex);
                m_connectionCompleted = true;
                m_connectionResult = true;
                m_connectionError.clear();
            }
            m_connectionCV.notify_one();
            
            std::lock_guard<std::mutex> callbackLock(m_callbackMutex);
            if (m_connectionCallback) {
                m_connectionCallback(true, "");
            }
        });

        m_client->set_close_handler([this](websocketpp::connection_hdl hdl) {
            std::string errorInfo = "Connection closed";
            {
                std::lock_guard<std::mutex> lock(m_connectionMutex);
                if (!m_connectionCompleted) {
                    m_connectionCompleted = true;
                    m_connectionResult = false;
                    m_connectionError = errorInfo;
                }
            }
            m_connectionCV.notify_one();

            std::lock_guard<std::mutex> callbackLock(m_callbackMutex);
            // Publish the transition under the callback lock: disconnect()
            // reads m_connected under the same lock when deciding whether to
            // deliver the synchronous notification, so exactly one of
            // {this handler, disconnect()} notifies the client.
            m_connected = false;
            if (m_connectionCallback) {
                m_connectionCallback(false, errorInfo);
            }
        });

        m_client->set_fail_handler([this](websocketpp::connection_hdl hdl) {
            std::string errorInfo;
            
            // Extract actual error from connection handle
            auto con = m_client->get_con_from_hdl(hdl);
            if (con) {
                errorInfo = con->get_ec().message();
            } else {
                errorInfo = "Connection failed";
            }
            
            {
                std::lock_guard<std::mutex> lock(m_connectionMutex);
                m_connectionCompleted = true;
                m_connectionResult = false;
                m_connectionError = errorInfo;
                m_lastError = errorInfo;
            }
            m_connectionCV.notify_one();

            std::lock_guard<std::mutex> callbackLock(m_callbackMutex);
            // Same ordering rule as the close handler: the m_connected
            // transition and the callback check are atomic with respect to
            // disconnect()'s detach-and-read under this lock.
            m_connected = false;
            if (m_connectionCallback) {
                m_connectionCallback(false, errorInfo);
            }
        });

        m_client->set_message_handler([this](websocketpp::connection_hdl hdl, client_t::message_ptr msg) {
            if (msg->get_opcode() == websocketpp::frame::opcode::text) {
                std::string payload = msg->get_payload();
                std::lock_guard<std::mutex> lock(m_callbackMutex);
                if (m_messageCallback) {
                    m_messageCallback(payload);
                }
            }
        });

        // Create connection
        websocketpp::lib::error_code ec;
        client_t::connection_ptr con = m_client->get_connection(m_endpoint, ec);

        if (ec) {
            std::string errorInfo = "Failed to create connection: " + ec.message();
            m_lastError = errorInfo;
            
            // Notify callback of synchronous error (before io_service thread is started)
            {
                std::lock_guard<std::mutex> callbackLock(m_callbackMutex);
                if (m_connectionCallback) {
                    m_connectionCallback(false, errorInfo);
                }
            }
            return false;
        }

        // Assign connection under lock to prevent race with send()
        {
            std::lock_guard<std::mutex> lock(m_connectionMutex);
            m_connection = con;
        }

        // Start io_context in background thread
        m_work = std::make_unique<asio::io_context::work>(*m_io_service);
        m_io_thread = std::thread([this]() {
            m_io_service->run();
        });

        // Connect (asynchronous)
        m_client->connect(con);

        // Wait for connection result with timeout (30 seconds)
        {
            std::unique_lock<std::mutex> lock(m_connectionMutex);
            if (m_connectionCV.wait_for(lock, std::chrono::seconds(30), 
                [this] { return m_connectionCompleted; })) {
                return m_connectionResult;
            } else {
                // Timeout - connection didn't complete
                m_lastError = "Connection timeout";
                lock.unlock();
                internalCleanup();  // Preserve callbacks for reconnection
                return false;
            }
        }
    } catch (const std::exception& e) {
        m_lastError = std::string("Exception during connect: ") + e.what();
        internalCleanup();  // Preserve callbacks for reconnection
        return false;
    }
}

bool WebSocketTransport::isConnected() {
    return m_connected.load();
}

void WebSocketTransport::onConnectionStatusChanged(
    std::function<void(bool connected, const std::string& errorInfo)> callback) {
    std::lock_guard<std::mutex> lock(m_callbackMutex);
    m_connectionCallback = std::move(callback);
}

bool WebSocketTransport::send(const std::string& message) {
    // Take a snapshot of the connection under lock to prevent race with cleanup
    client_t::connection_ptr connection;
    {
        std::lock_guard<std::mutex> lock(m_connectionMutex);
        if (!m_connected.load() || !m_connection) {
            return false;
        }
        connection = m_connection;
    }

    try {
        m_client->send(connection, message, websocketpp::frame::opcode::text);
        return true;
    } catch (const std::exception& e) {
        m_lastError = std::string("Send failed: ") + e.what();
        return false;
    }
}

void WebSocketTransport::onMessageReceived(
    std::function<void(const std::string& message)> callback) {
    std::lock_guard<std::mutex> lock(m_callbackMutex);
    m_messageCallback = std::move(callback);
}

void WebSocketTransport::internalCleanup() {
    // Close and reset connection under lock to prevent race with send()
    client_t::connection_ptr connectionToClose;
    {
        std::lock_guard<std::mutex> lock(m_connectionMutex);
        connectionToClose = m_connection;
        m_connection.reset();
    }

    // Close the connection outside the lock to avoid holding it during close
    if (connectionToClose) {
        try {
            m_client->close(connectionToClose, websocketpp::close::status::normal, "Closing");
        } catch (...) {
            // Ignore close errors during disconnect
        }
    }

    // Stop io_service by releasing work guard
    if (m_work) {
        m_work.reset();
    }
    
    // Join the io_thread if it's joinable
    if (m_io_thread.joinable()) {
        m_io_thread.join();
    }

    m_connected = false;
    
    // Reset connection state
    {
        std::lock_guard<std::mutex> lock(m_connectionMutex);
        m_connectionCompleted = false;
        m_connectionResult = false;
        m_connectionError.clear();
    }
}

void WebSocketTransport::disconnect() {
    // Detach callbacks before cleanup so the async close/fail handlers
    // cannot deliver a second notification while io_thread is joined.
    std::function<void(bool, const std::string&)> callback;
    bool wasConnected;
    {
        std::lock_guard<std::mutex> lock(m_callbackMutex);
        callback = m_connectionCallback;
        m_connectionCallback = nullptr;
        m_messageCallback = nullptr;
        // Read under the same lock the close/fail handlers use to publish
        // m_connected=false, so the detach and the transition check are
        // atomic: exactly one path delivers the disconnect notification.
        wasConnected = m_connected.load();
    }

    // Perform internal cleanup
    internalCleanup();

    // Notify the client synchronously: the async close handler is not
    // guaranteed to fire (e.g. an already-dead connection), and consumers
    // rely on the status callback to invalidate queued sends.
    if (wasConnected && callback) {
        callback(false, "Connection closed");
    }
}

} // namespace transport
} // namespace firebolt
