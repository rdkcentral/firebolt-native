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

#include "firebolt/transport/SecureTransport.h"

#include "EyilClient.h"

#include <atomic>
#include <cstring>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace transport {

class SecureTransport::Impl {
public:
    Impl()
        : m_client(nullptr)
        , m_connected(false)
    {
    }

    ~Impl() {
        disconnect();

        // Remove from registry if still present
        std::lock_guard<std::mutex> lock(s_registryMutex);
        if (m_client) {
            s_instanceRegistry.erase(m_client);
        }
    }

    bool open() {
        if (m_connected.load()) {
            return true;
        }

        bool success = false;
        std::string errorInfo;

        {
            std::lock_guard<std::mutex> ioLock(m_ioMutex);

            if (m_client) {
                client_unregister_notifications(m_client);
                client_disconnect(m_client);
                {
                    std::lock_guard<std::mutex> lock(s_registryMutex);
                    s_instanceRegistry.erase(m_client);
                }
                m_client = nullptr;
                m_connected = false;
            }

            ClientResult result = client_connect(&m_client, connectionEventHandler);
            if (result != CLIENT_OK) {
                m_client = nullptr;
                errorInfo = "Failed to connect: error code " + std::to_string(result);
            } else {
                {
                    std::lock_guard<std::mutex> lock(s_registryMutex);
                    s_instanceRegistry[m_client] = this;
                }

                bool registered = true;
                ClientResult regResult = CLIENT_OK;
                {
                    std::lock_guard<std::mutex> lock(m_callbackMutex);
                    if (m_messageCallback) {
                        regResult = client_register_notifications(m_client, notificationHandler);
                        registered = (regResult == CLIENT_OK);
                    }
                }
                if (!registered) {
                    client_unregister_notifications(m_client);
                    client_disconnect(m_client);
                    {
                        std::lock_guard<std::mutex> lock(s_registryMutex);
                        s_instanceRegistry.erase(m_client);
                    }
                    m_client = nullptr;
                    m_connected = false;
                    errorInfo = "Failed to register notifications: error code " +
                                std::to_string(regResult);
                } else {
                    m_connected = true;
                    success = true;
                }
            }
        }

        // Invoke the callback outside the io lock: it may call back into this
        // transport.
        std::function<void(bool, const std::string&)> callback;
        {
            std::lock_guard<std::mutex> lock(m_callbackMutex);
            callback = m_connectionCallback;
        }
        if (callback) {
            callback(success, success ? "" : errorInfo);
        }
        return success;
    }

    bool isConnected() {
        return m_connected.load();
    }

    void onConnectionStatusChanged(
        std::function<void(bool connected, const std::string& errorInfo)> callback) {
        std::lock_guard<std::mutex> lock(m_callbackMutex);
        m_connectionCallback = std::move(callback);
    }

    bool send(const std::vector<uint8_t>& data) {
        std::vector<uint8_t> response;

        {
            // client_send_request() may block for a full gateway round-trip;
            // hold m_ioMutex across it so disconnect()/open() cannot free or
            // replace m_client while the request is in flight.
            std::lock_guard<std::mutex> ioLock(m_ioMutex);
            if (!m_connected.load() || !m_client) {
                return false;
            }

            uint8_t* response_data = nullptr;
            size_t response_size = 0;

            ClientResult result = client_send_request(
                m_client,
                data.data(),
                data.size(),
                &response_data,
                &response_size
            );

            if (result != CLIENT_OK) {
                if (response_data) {
                    client_free_response(response_data);
                }
                return false;
            }

            if (response_data && response_size > 0) {
                response.assign(response_data, response_data + response_size);
            }
            if (response_data) {
                client_free_response(response_data);
            }
        }

        // Deliver the response outside the io lock: the callback may call back
        // into this transport.
        if (!response.empty()) {
            std::function<void(const std::vector<uint8_t>&)> callback;
            {
                std::lock_guard<std::mutex> lock(m_callbackMutex);
                callback = m_messageCallback;
            }
            if (callback) {
                callback(response);
            }
        }

        return true;
    }

    void onMessageReceived(
        std::function<void(const std::vector<uint8_t>& data)> callback) {
        {
            std::lock_guard<std::mutex> lock(m_callbackMutex);
            m_messageCallback = std::move(callback);
        }

        // Register the notification handler with the C API
        std::lock_guard<std::mutex> ioLock(m_ioMutex);
        if (m_client && m_connected.load()) {
            client_register_notifications(m_client, notificationHandler);
        }
    }

    void disconnect() {
        std::function<void(bool, const std::string&)> callback;

        {
            // Serialize with send(): an in-flight client_send_request() must
            // return before client_disconnect() frees the Client handle.
            std::lock_guard<std::mutex> ioLock(m_ioMutex);
            if (!m_connected.load() || !m_client) {
                return;
            }

            // Unregister notifications
            client_unregister_notifications(m_client);

            // Disconnect
            client_disconnect(m_client);

            // Remove from registry
            {
                std::lock_guard<std::mutex> lock(s_registryMutex);
                s_instanceRegistry.erase(m_client);
            }

            m_client = nullptr;
            m_connected.store(false);

            {
                std::lock_guard<std::mutex> lock(m_callbackMutex);
                callback = m_connectionCallback;
            }
        }

        if (callback) {
            callback(false, "");
        }
    }

    // Static callback for connection events from C API
    static void connectionEventHandler(Client* client, ClientConnectionEvent event) {
        Impl* instance = nullptr;
        bool connected = false;
        std::string errorInfo;

        {
            std::lock_guard<std::mutex> lock(s_registryMutex);
            auto it = s_instanceRegistry.find(client);
            if (it == s_instanceRegistry.end()) {
                return;
            }
            instance = it->second;

            switch (event) {
                case CLIENT_CONNECTION_LOST:
                    connected = false;
                    errorInfo = "Connection lost";
                    instance->m_connected.store(false);
                    break;
                case CLIENT_CONNECTION_RESTORED:
                    connected = true;
                    errorInfo = "";
                    instance->m_connected.store(true);
                    break;
                case CLIENT_CONNECTION_TERMINATED:
                    connected = false;
                    errorInfo = "Connection terminated due to auth failures";
                    instance->m_connected.store(false);
                    break;
                default:
                    return;
            }
        }

        // Invoke callback outside registry lock using copy-and-invoke pattern
        std::function<void(bool, const std::string&)> callback;
        {
            std::lock_guard<std::mutex> lock(instance->m_callbackMutex);
            callback = instance->m_connectionCallback;
        }
        if (callback) {
            callback(connected, errorInfo);
        }
    }

    // Static callback for notifications from C API
    static void notificationHandler(Client* client, uint8_t* notification_data, size_t notification_size) {
        Impl* instance = nullptr;
        std::vector<uint8_t> notification;

        {
            std::lock_guard<std::mutex> lock(s_registryMutex);
            auto it = s_instanceRegistry.find(client);
            if (it == s_instanceRegistry.end() || !notification_data || notification_size == 0) {
                client_free_response(notification_data);
                return;
            }

            instance = it->second;
            notification.assign(notification_data, notification_data + notification_size);
        }

        // Invoke callback outside registry lock using copy-and-invoke pattern
        std::function<void(const std::vector<uint8_t>&)> callback;
        {
            std::lock_guard<std::mutex> lock(instance->m_callbackMutex);
            callback = instance->m_messageCallback;
        }
        if (callback) {
            callback(notification);
        }

        // Free the notification data (ownership was transferred to us)
        client_free_response(notification_data);
    }

    // Registry mapping Client* to Impl instances for C callbacks
    static std::unordered_map<Client*, Impl*> s_instanceRegistry;
    static std::mutex s_registryMutex;

    // C API client handle
    Client* m_client;

    // Connection state (atomic for thread safety)
    std::atomic<bool> m_connected;

    // Mutex protecting callback assignment and snapshotting
    mutable std::mutex m_callbackMutex;

    // Mutex serializing access to m_client. send() may block inside
    // client_send_request() for a full gateway round-trip; disconnect() and
    // open() must wait for it rather than race client_disconnect() against
    // an in-flight request.
    std::mutex m_ioMutex;

    // C++ callbacks
    std::function<void(bool, const std::string&)> m_connectionCallback;
    std::function<void(const std::vector<uint8_t>&)> m_messageCallback;
};

std::unordered_map<Client*, SecureTransport::Impl*> SecureTransport::Impl::s_instanceRegistry;
std::mutex SecureTransport::Impl::s_registryMutex;

SecureTransport::SecureTransport()
    : m_impl(std::make_unique<Impl>())
{
}

SecureTransport::~SecureTransport() = default;

bool SecureTransport::open() {
    return m_impl->open();
}

bool SecureTransport::isConnected() {
    return m_impl->isConnected();
}

void SecureTransport::onConnectionStatusChanged(
    std::function<void(bool connected, const std::string& errorInfo)> callback) {
    m_impl->onConnectionStatusChanged(std::move(callback));
}

bool SecureTransport::send(const std::vector<uint8_t>& data) {
    return m_impl->send(data);
}

void SecureTransport::onMessageReceived(
    std::function<void(const std::vector<uint8_t>& data)> callback) {
    m_impl->onMessageReceived(std::move(callback));
}

void SecureTransport::disconnect() {
    m_impl->disconnect();
}

} // namespace transport
} // namespace firebolt
