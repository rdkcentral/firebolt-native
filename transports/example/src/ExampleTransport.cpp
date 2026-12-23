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

#include "firebolt/transport/ExampleTransport.h"

namespace firebolt {
namespace transport {

bool ExampleTransport::open() {
    std::function<void(bool, const std::string&)> callback;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_connected = true;
        callback = m_connectionCallback;
    }
    if (callback) {
        callback(true, "");
    }
    return true;
}

bool ExampleTransport::isConnected() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_connected;
}

void ExampleTransport::onConnectionStatusChanged(
    std::function<void(bool connected, const std::string& errorInfo)> callback) {
    m_connectionCallback = std::move(callback);
}

bool ExampleTransport::send(const std::string& message) {
    // The client's sender thread calls this concurrently with disconnect()
    // and with test threads reading GetLastSentMessage().
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_connected) {
        return false;
    }
    m_lastSentMessage = message;
    m_messageQueue.push(message);

    return true;
}

void ExampleTransport::onMessageReceived(
    std::function<void(const std::string& message)> callback) {
    m_messageCallback = std::move(callback);
}

void ExampleTransport::disconnect() {
    std::function<void(bool, const std::string&)> callback;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_connected = false;
        callback = m_connectionCallback;
        while (!m_messageQueue.empty()) {
            m_messageQueue.pop();
        }
    }
    if (callback) {
        callback(false, "");
    }
}

void ExampleTransport::InjectMessage(const std::string& message) {
    std::function<void(const std::string&)> callback;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        callback = m_messageCallback;
    }
    if (callback) {
        callback(message);
    }
}

std::string ExampleTransport::GetLastSentMessage() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_lastSentMessage;
}

void ExampleTransport::ClearLastSentMessage() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_lastSentMessage.clear();
}

} // namespace transport
} // namespace firebolt
