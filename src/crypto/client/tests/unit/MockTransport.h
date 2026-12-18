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

// Mock IFireboltBufferTransport for crypto client tests. Captures sent
// buffers and lets the test inject response buffers through the registered
// onMessageReceived callback.

#include "firebolt/IFireboltBufferTransport.h"

#include "crypto.pb.h"
#include "rpc.pb.h"
#include "ProtocolVersion.h"

#include <functional>
#include <mutex>
#include <vector>

class MockBufferTransport : public firebolt::IFireboltBufferTransport {
public:
    bool open() override { return true; }
    bool isConnected() override { return m_connected; }
    void disconnect() override { m_connected = false; }

    void onConnectionStatusChanged(
        std::function<void(bool connected, const std::string& errorInfo)> callback) override {
        m_connectionCallback = std::move(callback);
    }

    bool send(const std::vector<uint8_t>& data) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_connected) return false;
        m_sent.push_back(data);
        return true;
    }

    void onMessageReceived(
        std::function<void(const std::vector<uint8_t>& data)> callback) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_messageCallback = std::move(callback);
    }

    void setConnected(bool connected) {
        m_connected = connected;
        if (m_connectionCallback) m_connectionCallback(connected, "");
    }

    /** Delivers a response buffer to the registered message callback. */
    void deliver(const std::vector<uint8_t>& data) {
        std::function<void(const std::vector<uint8_t>&)> callback;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            callback = m_messageCallback;
        }
        if (callback) callback(data);
    }

    /** Wraps a CryptoResponse in an RpcResponse envelope and delivers it. */
    void deliverResponse(const ::CryptoResponse& response,
                         RpcStatus status = RPC_STATUS_OK,
                         uint64_t requestId = 0) {
        RpcResponse envelope;
        envelope.set_request_id(requestId);
        envelope.set_service(RPC_SERVICE_CRYPTO);
        envelope.set_schema_version(EYIL_RPC_SCHEMA_VERSION);
        envelope.set_status(status);
        envelope.set_payload(response.SerializeAsString());
        const std::string wire = envelope.SerializeAsString();
        deliver(std::vector<uint8_t>(wire.begin(), wire.end()));
    }

    std::vector<std::vector<uint8_t>> sentRequests() {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_sent;
    }

private:
    bool m_connected = true;
    std::mutex m_mutex;
    std::vector<std::vector<uint8_t>> m_sent;
    std::function<void(bool, const std::string&)> m_connectionCallback;
    std::function<void(const std::vector<uint8_t>&)> m_messageCallback;
};
