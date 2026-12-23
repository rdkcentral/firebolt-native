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

#pragma once

#include "firebolt/IFireboltTextTransport.h"

#include <functional>
#include <mutex>
#include <queue>
#include <string>

namespace firebolt {
namespace transport {

/**
 * @brief Simple in-memory transport implementation for testing and demonstration
 *
 * This transport uses an in-memory queue to simulate message passing.
 * It's intended as a simple example for partners to understand the transport pattern.
 */
class ExampleTransport : public IFireboltTextTransport {
public:
    ExampleTransport() = default;
    ~ExampleTransport() override = default;

    bool open() override;
    bool isConnected() override;
    void onConnectionStatusChanged(
        std::function<void(bool connected, const std::string& errorInfo)> callback) override;
    bool send(const std::string& message) override;
    void onMessageReceived(
        std::function<void(const std::string& message)> callback) override;
    void disconnect() override;

    /**
     * @brief Injects a test message to be delivered as if received from the transport
     * Used for testing event delivery with different message formats
     */
    void InjectMessage(const std::string& message);

    /**
     * @brief Gets the last message sent via send()
     * @return The last sent message, or empty string if none
     */
    std::string GetLastSentMessage() const;

    /**
     * @brief Clears the last sent message
     */
    void ClearLastSentMessage();

private:
    std::queue<std::string> m_messageQueue;
    bool m_connected = false;
    std::function<void(bool, const std::string&)> m_connectionCallback;
    std::function<void(const std::string&)> m_messageCallback;
    std::string m_lastSentMessage;
    mutable std::mutex m_mutex;
};

} // namespace transport
} // namespace firebolt
