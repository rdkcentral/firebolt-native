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

// Mock IFireboltTextTransport for core unit tests. Captures every message the
// client sends and can auto-respond with a programmable JSON-RPC response, or
// let the test inject responses/events explicitly.

#include "firebolt/IFireboltTextTransport.h"

#include <nlohmann/json.hpp>

#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace firebolt {
namespace test {

class MockTextTransport : public IFireboltTextTransport {
public:
    MockTextTransport() = default;
    ~MockTextTransport() override = default;

    bool open() override { return true; }
    bool isConnected() override { return m_connected; }
    void disconnect() override { m_connected = false; }

    void onConnectionStatusChanged(
        std::function<void(bool connected, const std::string& errorInfo)> callback) override {
        m_connectionCallback = std::move(callback);
    }

    bool send(const std::string& message) override {
        std::function<std::string(const std::string&)> responder;
        std::function<void()> hook;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_sent.push_back(message);
            if (!m_sendOk.load()) {
                // A failed send produces no response, like a real transport.
                return false;
            }
            responder = m_autoResponder;
            hook = m_sendHook;
        }
        // Invoked outside the lock so a blocking hook cannot deadlock readers.
        if (hook) {
            hook();
        }
        if (responder) {
            std::string response = responder(message);
            if (!response.empty()) {
                deliver(response);
            }
        }
        return true;
    }

    void onMessageReceived(
        std::function<void(const std::string& message)> callback) override {
        m_messageCallback = std::move(callback);
    }

    void setConnected(bool connected) {
        m_connected = connected;
        if (m_connectionCallback) {
            m_connectionCallback(connected, "");
        }
    }

    /**
     * @brief Install a responder invoked synchronously for every sent message.
     * Return a full JSON-RPC response string, or "" to leave the request pending.
     */
    void SetAutoResponder(std::function<std::string(const std::string& request)> responder) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_autoResponder = std::move(responder);
    }

    void ClearAutoResponder() {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_autoResponder = nullptr;
    }

    /** When false, send() records the message but reports failure. */
    void SetSendOk(bool ok) {
        m_sendOk.store(ok);
    }

    /**
     * @brief Install a hook invoked inside send() after the message is
     * recorded but before the responder runs. Useful for blocking the
     * sender thread to exercise queued-job races deterministically.
     */
    void SetSendHook(std::function<void()> hook) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_sendHook = std::move(hook);
    }

    std::vector<std::string> SentMessages() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_sent;
    }

    std::string LastSentMessage() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_sent.empty() ? std::string() : m_sent.back();
    }

    size_t SentCount() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_sent.size();
    }

    /** Extracts the JSON-RPC "id" of the most recently sent request. */
    uint64_t LastRequestId() const {
        auto last = LastSentMessage();
        auto node = nlohmann::json::parse(last, nullptr, false);
        return node.is_object() && node.contains("id") ? node["id"].get<uint64_t>() : 0;
    }

    /** Delivers an arbitrary JSON-RPC message to the client. */
    void Emit(const std::string& json) { deliver(json); }

    /** Emits a method+params event notification (no id). */
    void EmitEvent(const std::string& method, const std::string& paramsJson) {
        nlohmann::json message;
        message["jsonrpc"] = "2.0";
        message["method"] = method;
        message["params"] = nlohmann::json::parse(paramsJson);
        deliver(message.dump());
    }

    /** Builds a JSON-RPC success response for the given request id. */
    static std::string ResultResponse(uint64_t id, const std::string& resultJson) {
        return nlohmann::json{{"jsonrpc", "2.0"}, {"id", id}, {"result", nlohmann::json::parse(resultJson)}}.dump();
    }

    /** Builds a JSON-RPC error response for the given request id. */
    static std::string ErrorResponse(uint64_t id, const std::string& message) {
        return nlohmann::json{{"jsonrpc", "2.0"}, {"id", id}, {"error", {{"code", -1}, {"message", message}}}}.dump();
    }

private:
    void deliver(const std::string& message) {
        std::function<void(const std::string&)> callback;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            callback = m_messageCallback;
        }
        if (callback) {
            callback(message);
        }
    }

    mutable std::mutex m_mutex;
    std::vector<std::string> m_sent;
    std::function<std::string(const std::string&)> m_autoResponder;
    std::function<void()> m_sendHook;
    std::function<void(bool, const std::string&)> m_connectionCallback;
    std::function<void(const std::string&)> m_messageCallback;
    std::atomic<bool> m_sendOk{true};
    bool m_connected = true;
};

/** Convenience responder: always succeed with the given result payload. */
inline std::function<std::string(const std::string&)> AlwaysResult(const std::string& resultJson) {
    return [resultJson](const std::string& request) {
        auto node = nlohmann::json::parse(request, nullptr, false);
        uint64_t id = node.is_object() && node.contains("id") ? node["id"].get<uint64_t>() : 0;
        return MockTextTransport::ResultResponse(id, resultJson);
    };
}

/** Convenience responder: always fail with the given error message. */
inline std::function<std::string(const std::string&)> AlwaysError(const std::string& message) {
    return [message](const std::string& request) {
        auto node = nlohmann::json::parse(request, nullptr, false);
        uint64_t id = node.is_object() && node.contains("id") ? node["id"].get<uint64_t>() : 0;
        return MockTextTransport::ErrorResponse(id, message);
    };
}

} // namespace test
} // namespace firebolt
