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

#include "firebolt/core/FireboltClient.h"
#include "firebolt/common/IOperationState.h"
#include "firebolt/common/ISubscriptionState.h"
#include "firebolt/common/OperationState.h"
#include "firebolt/common/StateFactory.h"
#include "firebolt/common/EventRegistry.h"
#include "firebolt/common/Logging.h"
#include "firebolt/common/detail/SubscriptionEventSink.h"
#include <nlohmann/json.hpp>
#include <thread>
#include <chrono>
#include <deque>
#include <unordered_map>
#include <typeindex>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <vector>

#if defined(FIREBOLT_CLIENT_BUFFER_TRANSPORT)
#include "rpc.pb.h"
#include "core.pb.h"
#endif

namespace firebolt {
namespace core {

using common::IOperationState;
using common::EventRegistry;
using common::StateFactory;

#if defined(FIREBOLT_CLIENT_BUFFER_TRANSPORT)
namespace {

constexpr uint32_t kJsonRpcSchemaVersion = 1;
constexpr int kRpcErrorCode = -32000;

// CoreResponse carries JSON fragments as strings; fall back to a plain string if a fragment is not valid JSON.
nlohmann::json ParseJsonFragment(const std::string& fragment) {
    auto parsed = nlohmann::json::parse(fragment, nullptr, false);
    return parsed.is_discarded() ? nlohmann::json(fragment) : parsed;
}

std::vector<uint8_t> ToBytes(const std::string& serialized) {
    return std::vector<uint8_t>(serialized.begin(), serialized.end());
}

/**
 * @brief Wraps a JSON-RPC request in an RpcRequest envelope
 *
 * Envelope fields:
 * - RpcRequest: request_id (uint64), service (RPC_SERVICE_CORE),
 *   schema_version, and payload (serialized CoreRequest with id, method, params)
 */
std::vector<uint8_t> WrapRpcRequest(uint64_t requestId, const std::string& method, const std::string& paramsJson) {
    // CoreRequest.id is int32 on the wire; request IDs are sequential and stay well below INT32_MAX.
    CoreRequest coreRequest;
    coreRequest.set_id(static_cast<int32_t>(requestId));
    coreRequest.set_method(method);
    coreRequest.set_params(paramsJson);

    RpcRequest rpcRequest;
    rpcRequest.set_request_id(requestId);
    rpcRequest.set_service(RPC_SERVICE_CORE);
    rpcRequest.set_schema_version(kJsonRpcSchemaVersion);
    rpcRequest.set_payload(coreRequest.SerializeAsString());

    return ToBytes(rpcRequest.SerializeAsString());
}

/**
 * @brief Unwraps an RpcResponse envelope into a JSON-RPC message
 *
 * A non-OK RPC status is converted into a JSON-RPC error so the waiting
 * caller is completed instead of hanging.
 *
 * @return true if the envelope was parsed, false otherwise
 */
bool UnwrapRpcResponse(const std::vector<uint8_t>& data, std::string& jsonRpc) {
    RpcResponse rpcResponse;
    if (!rpcResponse.ParseFromArray(data.data(), static_cast<int>(data.size()))) {
        return false;
    }

    const uint64_t requestId = rpcResponse.request_id();

    if (rpcResponse.status() != RPC_STATUS_OK) {
        nlohmann::json error;
        error["id"] = requestId;
        error["error"]["code"] = kRpcErrorCode;
        error["error"]["message"] = "RPC status " + std::to_string(static_cast<int>(rpcResponse.status()));
        jsonRpc = error.dump();
        return true;
    }

    CoreResponse coreResponse;
    if (!coreResponse.ParseFromString(rpcResponse.payload())) {
        return false;
    }

    nlohmann::json message;
    message["id"] = coreResponse.id();
    if (!coreResponse.method().empty()) {
        message["method"] = coreResponse.method();
    }
    if (!coreResponse.result().empty()) {
        message["result"] = ParseJsonFragment(coreResponse.result());
    }
    if (!coreResponse.error().empty()) {
        message["error"] = ParseJsonFragment(coreResponse.error());
    }
    if (!coreResponse.params().empty()) {
        message["params"] = ParseJsonFragment(coreResponse.params());
    }

    jsonRpc = message.dump();
    return true;
}

} // namespace
#endif // FIREBOLT_CLIENT_BUFFER_TRANSPORT

namespace {

/**
 * @brief Pending-request map shared between the client Impl and operation
 * states. OperationState cancel hooks hold a weak_ptr so a Cancel() after
 * client destruction safely no-ops (the map died with the client anyway).
 */
struct PendingRequests {
    std::mutex mutex;
    std::unordered_map<uint64_t, std::shared_ptr<firebolt::common::IOperationState>> map;
};

/**
 * @brief Serialized send queue drained by a single sender thread. The queue
 * is shared (not owned by Impl) so the detached sender can outlive the client
 * safely: jobs capture transports by shared_ptr and states by weak_ptr.
 */
struct SendJob {
    std::function<bool()> send;
    std::weak_ptr<firebolt::common::IOperationState> state;
    std::weak_ptr<PendingRequests> pending;
    uint64_t requestId = 0;
    // Connection generation the job was enqueued under; bumped on disconnect
    // so stale jobs are never transmitted to a reconnected transport.
    uint64_t generation = 0;
    // Optional callback for jobs that have no operation state (e.g. gateway
    // subscribe requests): invoked when the send fails so the caller can
    // roll back request-scoped bookkeeping.
    std::function<void()> onSendFailure;
};

struct SendQueue {
    std::mutex mutex;
    std::condition_variable cv;
    bool closed = false;
    std::deque<SendJob> jobs;
    // Incremented whenever the connection is lost or the client shuts down.
    // Jobs stamped with an older generation belong to the dead connection:
    // their operations were already failed, so they must not be sent.
    std::atomic<uint64_t> generation{0};
};

std::string ErrorJson(uint64_t id, const std::string& message) {
    nlohmann::json error;
    error["jsonrpc"] = "2.0";
    error["id"] = id;
    error["error"]["code"] = -32000;
    error["error"]["message"] = message;
    return error.dump();
}

void SenderLoop(std::shared_ptr<SendQueue> queue) {
    for (;;) {
        SendJob job;
        {
            std::unique_lock<std::mutex> lock(queue->mutex);
            queue->cv.wait(lock, [&queue] { return queue->closed || !queue->jobs.empty(); });
            if (queue->closed) {
                // Queued jobs belong to operations already failed by the
                // pending-request drain; transmitting them is pointless.
                queue->jobs.clear();
                return;
            }
            job = std::move(queue->jobs.front());
            queue->jobs.pop_front();
        }

        // Skip jobs from a previous connection generation: their operations
        // were already failed when the connection was lost, and sending them
        // now could duplicate actions the caller was told failed.
        if (job.generation != queue->generation.load()) {
            continue;
        }

        bool sent = false;
        try {
            sent = job.send();
        } catch (...) {
            sent = false;
        }
        if (sent) {
            continue;
        }

        // Send failed: complete the operation with an error and drop its
        // pending entry — no response will ever arrive for it. Lock the
        // state BEFORE erasing: for fire-and-forget calls the pending map
        // can be the state's last owner, and erasing first would destroy
        // it before Complete() can deliver the error to OnError handlers.
        auto state = job.state.lock();
        if (auto pending = job.pending.lock()) {
            {
                std::lock_guard<std::mutex> lock(pending->mutex);
                pending->map.erase(job.requestId);
            }
        }
        if (state) {
            state->Complete(ErrorJson(job.requestId, "Failed to send request"));
        }
        if (job.onSendFailure) {
            job.onSendFailure();
        }
    }
}

/**
 * @brief Completes every pending request with an error and clears the map.
 * Called on disconnect and shutdown so in-flight operations never hang.
 */
void FailAllPending(std::shared_ptr<PendingRequests> pending, const std::string& message) {
    std::unordered_map<uint64_t, std::shared_ptr<firebolt::common::IOperationState>> drained;
    {
        std::lock_guard<std::mutex> lock(pending->mutex);
        drained.swap(pending->map);
    }
    for (auto& [id, state] : drained) {
        state->Complete(ErrorJson(id, message));
    }
}

} // namespace

// Internal implementation details - not exposed in public header

/**
 * @brief Lifetime state for callback wrappers
 *
 * Shared between client and callback wrappers to safely detect client destruction.
 * When the client is destroyed, this state is invalidated, preventing callbacks
 * from accessing destroyed client state.
 */
struct ClientLifetimeState {
    std::atomic<bool> alive{true};
    std::atomic<int> inflightCallbacks{0};
    std::mutex mutex;
    std::condition_variable cv;
};

/**
 * @brief Lifetime-safe wrapper for transport message callbacks
 *
 * Holds a shared lifetime state to safely handle client destruction.
 * The wrapper is held by shared_ptr in the callback, so it outlives the client.
 */
class MessageCallbackWrapper {
public:
    explicit MessageCallbackWrapper(FireboltClient* client, std::shared_ptr<ClientLifetimeState> lifetime)
        : m_client(client)
        , m_lifetime(std::move(lifetime)) {
    }

    void OnMessageReceived(const std::string& message);

private:
    FireboltClient* m_client;
    std::shared_ptr<ClientLifetimeState> m_lifetime;
};

/**
 * @brief Lifetime-safe wrapper for buffer transport message callbacks
 *
 * Holds a shared lifetime state to safely handle client destruction.
 * The wrapper is held by shared_ptr in the callback, so it outlives the client.
 */
class BufferMessageCallbackWrapper {
public:
    explicit BufferMessageCallbackWrapper(FireboltClient* client, std::shared_ptr<ClientLifetimeState> lifetime)
        : m_client(client)
        , m_lifetime(std::move(lifetime)) {
    }

    void OnMessageReceived(const std::vector<uint8_t>& data);

private:
    FireboltClient* m_client;
    std::shared_ptr<ClientLifetimeState> m_lifetime;
};

/**
 * @brief Lifetime-safe wrapper for transport connection status callbacks
 *
 * Holds a shared lifetime state to safely handle client destruction.
 * The wrapper is held by shared_ptr in the callback, so it outlives the client.
 */
class ConnectionCallbackWrapper {
public:
    explicit ConnectionCallbackWrapper(FireboltClient* client, std::shared_ptr<ClientLifetimeState> lifetime)
        : m_client(client)
        , m_lifetime(std::move(lifetime)) {
    }

    void OnConnectionStatusChanged(bool connected, const std::string& errorInfo);

private:
    FireboltClient* m_client;
    std::shared_ptr<ClientLifetimeState> m_lifetime;
};

struct FireboltClient::Impl {
    std::shared_ptr<IFireboltTextTransport> textTransport;
    std::shared_ptr<IFireboltBufferTransport> bufferTransport;
    uint64_t nextRequestId;
    std::shared_ptr<PendingRequests> pending;
    std::shared_ptr<SendQueue> sendQueue;
    std::shared_ptr<EventRegistry> eventRegistry;
    std::unordered_map<uint64_t, std::string> subscriptionMethods;
    std::shared_ptr<ClientLifetimeState> lifetimeState;
    std::unordered_map<std::type_index, std::shared_ptr<void>> interfaces;
    std::mutex interfacesMutex;
    std::mutex mutex;
    bool isShutdown;

    Impl(std::shared_ptr<IFireboltTextTransport> t)
        : textTransport(std::move(t))
        , nextRequestId(1)
        , pending(std::make_shared<PendingRequests>())
        , sendQueue(std::make_shared<SendQueue>())
        , eventRegistry(std::make_shared<EventRegistry>())
        , lifetimeState(std::make_shared<ClientLifetimeState>())
        , isShutdown(false) {
        startSender();
    }

    Impl(std::shared_ptr<IFireboltBufferTransport> t)
        : bufferTransport(std::move(t))
        , nextRequestId(1)
        , pending(std::make_shared<PendingRequests>())
        , sendQueue(std::make_shared<SendQueue>())
        , eventRegistry(std::make_shared<EventRegistry>())
        , lifetimeState(std::make_shared<ClientLifetimeState>())
        , isShutdown(false) {
        startSender();
    }

    ~Impl() {
        CloseSendQueue();
    }

    void startSender() {
        // The sender thread holds only the shared queue: it cannot keep Impl
        // alive, and it exits once the queue is closed.
        auto queue = sendQueue;
        std::thread([queue] { SenderLoop(queue); }).detach();
    }

    void CloseSendQueue() {
        {
            std::lock_guard<std::mutex> lock(sendQueue->mutex);
            sendQueue->closed = true;
        }
        sendQueue->cv.notify_all();
    }

    bool IsConnected() const {
        if (textTransport) {
            return textTransport->isConnected();
        }
        return bufferTransport && bufferTransport->isConnected();
    }

    bool Open() {
        if (textTransport) {
            return textTransport->open();
        }
        return bufferTransport && bufferTransport->open();
    }

    void Disconnect() {
        if (textTransport) {
            textTransport->disconnect();
        } else if (bufferTransport) {
            bufferTransport->disconnect();
        }
    }

    void SendUnsubscribeRequest(const std::string& event, uint64_t gatewayRequestId);

    /**
     * @brief Queues a JSON-RPC request for the single sender thread
     *
     * Text transports send the string directly; buffer transports wrap it in
     * the protobuf RPC envelope first. Returns false when the queue is closed
     * (client shut down) or the request cannot be serialized.
     */
    bool EnqueueSend(const std::string& jsonRpc,
                     std::weak_ptr<common::IOperationState> state,
                     uint64_t requestId,
                     std::function<void()> onSendFailure = nullptr) {
        // Stamp the job with the current connection generation. The send
        // lambda re-checks it immediately before touching the transport so a
        // job dequeued just before a disconnect cannot slip a stale send
        // through to a reconnected transport.
        const uint64_t generation = sendQueue->generation.load();
        auto queue = sendQueue;
        std::function<bool()> send;
        if (textTransport) {
            auto transport = textTransport;
            auto message = jsonRpc;
            send = [transport, message, queue, generation]() {
                // Report "sent" for stale jobs: the sender must not run its
                // failure/rollback path for operations already failed by the
                // disconnect drain (e.g. a stale subscribe job cancelling a
                // subscription re-established after reconnect).
                if (queue->generation.load() != generation) {
                    return true;
                }
                return transport->send(message);
            };
        } else if (bufferTransport) {
#if defined(FIREBOLT_CLIENT_BUFFER_TRANSPORT)
            auto json = nlohmann::json::parse(jsonRpc, nullptr, false);
            if (json.is_discarded() || !json.contains("id") || !json.contains("method")) {
                return false;
            }
            const uint64_t id = json["id"].get<uint64_t>();
            const std::string method = json["method"].get<std::string>();
            const std::string paramsJson = json.contains("params") ? json["params"].dump() : "";
            const auto wire = WrapRpcRequest(id, method, paramsJson);
            auto transport = bufferTransport;
            send = [transport, wire, queue, generation]() {
                if (queue->generation.load() != generation) {
                    return true;
                }
                return transport->send(wire);
            };
#else
            return false;
#endif
        } else {
            return false;
        }

        SendJob job;
        job.send = std::move(send);
        job.state = std::move(state);
        job.pending = pending;
        job.requestId = requestId;
        job.generation = generation;
        job.onSendFailure = std::move(onSendFailure);
        {
            std::lock_guard<std::mutex> lock(sendQueue->mutex);
            if (sendQueue->closed) {
                return false;
            }
            sendQueue->jobs.push_back(std::move(job));
        }
        sendQueue->cv.notify_one();
        return true;
    }
};

void MessageCallbackWrapper::OnMessageReceived(const std::string& message) {
    // Check if client is still alive before invoking callback
    // Use the lifetime mutex to make the check+increment atomic
    if (m_lifetime) {
        std::unique_lock<std::mutex> lock(m_lifetime->mutex);
        if (m_lifetime->alive.load()) {
            m_lifetime->inflightCallbacks++;
            // Unlock before invoking the callback to avoid deadlock
            lock.unlock();

            try {
                if (m_client) {
                    m_client->OnTransportMessage(message);
                }
            } catch (...) {
                // Log error but don't crash
            }

            // Re-lock to decrement and notify
            lock.lock();
            m_lifetime->inflightCallbacks--;
            m_lifetime->cv.notify_all();
        }
    }
}

void BufferMessageCallbackWrapper::OnMessageReceived(const std::vector<uint8_t>& data) {
    // Check if client is still alive before invoking callback
    // Use the lifetime mutex to make the check+increment atomic
    if (m_lifetime) {
        std::unique_lock<std::mutex> lock(m_lifetime->mutex);
        if (m_lifetime->alive.load()) {
            m_lifetime->inflightCallbacks++;
            // Unlock before invoking the callback to avoid deadlock
            lock.unlock();

            try {
                if (m_client) {
                    m_client->OnBufferTransportMessage(data);
                }
            } catch (...) {
                // Log error but don't crash
            }

            // Re-lock to decrement and notify
            lock.lock();
            m_lifetime->inflightCallbacks--;
            m_lifetime->cv.notify_all();
        }
    }
}

void ConnectionCallbackWrapper::OnConnectionStatusChanged(bool connected, const std::string& errorInfo) {
    // Check if client is still alive before invoking callback
    // Use the lifetime mutex to make the check+increment atomic
    if (m_lifetime) {
        std::unique_lock<std::mutex> lock(m_lifetime->mutex);
        if (m_lifetime->alive.load()) {
            m_lifetime->inflightCallbacks++;
            // Unlock before invoking the callback to avoid deadlock
            lock.unlock();

            try {
                if (m_client) {
                    m_client->OnConnectionStatusChanged(connected, errorInfo);
                }
            } catch (...) {
                // Log error but don't crash
            }

            // Re-lock to decrement and notify
            lock.lock();
            m_lifetime->inflightCallbacks--;
            m_lifetime->cv.notify_all();
        }
    }
}

FireboltClient::FireboltClient(std::shared_ptr<IFireboltTextTransport> transport)
    : m_impl(std::make_shared<Impl>(std::move(transport))) {

    // Register transport callback with lifetime-safe wrapper
    auto callbackWrapper = std::make_shared<MessageCallbackWrapper>(this, m_impl->lifetimeState);
    m_impl->textTransport->onMessageReceived([callbackWrapper](const std::string& message) {
        callbackWrapper->OnMessageReceived(message);
    });

    // Register connection status callback with lifetime-safe wrapper
    auto connectionCallbackWrapper = std::make_shared<ConnectionCallbackWrapper>(this, m_impl->lifetimeState);
    m_impl->textTransport->onConnectionStatusChanged([connectionCallbackWrapper](bool connected, const std::string& errorInfo) {
        connectionCallbackWrapper->OnConnectionStatusChanged(connected, errorInfo);
    });
}

FireboltClient::FireboltClient(std::shared_ptr<IFireboltBufferTransport> transport)
    : m_impl(std::make_shared<Impl>(std::move(transport))) {

    // Register transport callback with lifetime-safe wrapper
    auto callbackWrapper = std::make_shared<BufferMessageCallbackWrapper>(this, m_impl->lifetimeState);
    m_impl->bufferTransport->onMessageReceived([callbackWrapper](const std::vector<uint8_t>& data) {
        callbackWrapper->OnMessageReceived(data);
    });

    // Register connection status callback with lifetime-safe wrapper
    auto connectionCallbackWrapper = std::make_shared<ConnectionCallbackWrapper>(this, m_impl->lifetimeState);
    m_impl->bufferTransport->onConnectionStatusChanged([connectionCallbackWrapper](bool connected, const std::string& errorInfo) {
        connectionCallbackWrapper->OnConnectionStatusChanged(connected, errorInfo);
    });
}

FireboltClient::~FireboltClient() {
    shutdown();
}

void FireboltClient::shutdown() {
    // Invalidate lifetime state to prevent new callbacks
    if (m_impl->lifetimeState) {
        m_impl->lifetimeState->alive = false;
    }

    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);
        m_impl->isShutdown = true;
    }

    // Close the send queue before draining pending requests: an enqueue that
    // observes a live queue is always drained+failed, and one that observes a
    // closed queue is never queued (mirrors the crypto lifetime-token rule).
    // Bumping the generation first invalidates jobs already dequeued by the
    // sender but not yet transmitted.
    m_impl->sendQueue->generation.fetch_add(1);
    m_impl->CloseSendQueue();
    FailAllPending(m_impl->pending, "Client shut down");

    // Disconnect the transport to stop receiving messages and unregister callbacks
    m_impl->Disconnect();

    // Wait for in-flight callbacks to complete
    if (m_impl->lifetimeState) {
        std::unique_lock<std::mutex> lock(m_impl->lifetimeState->mutex);
        m_impl->lifetimeState->cv.wait(lock, [this] {
            return m_impl->lifetimeState->inflightCallbacks == 0;
        });
    }
}

void FireboltClient::OnConnectionStatusChanged(bool connected, const std::string& /* errorInfo */) {
    if (!connected) {
        // Connection lost - cancel all subscriptions, fail pending requests,
        // and clear request ID mappings
        // Invalidate queued/dequeued send jobs before failing pending
        // operations: a reconnect must not transmit actions the caller was
        // already told failed. CancelAll runs on the transport-callback path
        // (counted in lifetimeState->inflightCallbacks), so it must not wait
        // for dispatcher delivery: a cancellation listener calling
        // shutdown() would deadlock against that barrier. The posted
        // cancellation tasks are self-owning and remain safe.
        m_impl->sendQueue->generation.fetch_add(1);
        m_impl->eventRegistry->CancelAll(false);
        {
            std::lock_guard<std::mutex> lock(m_impl->mutex);
            m_impl->subscriptionMethods.clear();
        }
        FailAllPending(m_impl->pending, "Connection lost");
    }
}

void FireboltClient::OnTransportMessage(const std::string& message) {
    try {
        auto json = nlohmann::json::parse(message);

        // Check if it's a response (has id and result/error)
        if (json.contains("id") && (json.contains("result") || json.contains("error"))) {
            uint64_t id = json["id"];

            std::shared_ptr<IOperationState> operation;
            std::string eventToCancel;
            bool isSubscriptionAck = false;

            {
                std::lock_guard<std::mutex> lock(m_impl->mutex);

                // If we're shutting down, discard the message to avoid use-after-free
                if (m_impl->isShutdown) {
                    return;
                }

                // Check if this is a subscription response
                auto subMethodIt = m_impl->subscriptionMethods.find(id);
                if (subMethodIt != m_impl->subscriptionMethods.end()) {
                    eventToCancel = subMethodIt->second;
                    isSubscriptionAck = true;
                }
            }

            {
                std::lock_guard<std::mutex> lock(m_impl->pending->mutex);
                auto reqIt = m_impl->pending->map.find(id);
                if (reqIt != m_impl->pending->map.end()) {
                    operation = reqIt->second;
                    m_impl->pending->map.erase(reqIt);
                }
            }

            if (operation) {
                operation->Complete(message);
            }

            // Cancel subscription if this was a subscription ACK with an error
            // Do this after releasing the lock to avoid deadlock
            if (isSubscriptionAck && !eventToCancel.empty() && json.contains("error")) {
                // The expected request ID makes the ownership check and the
                // detach atomic inside the registry lock: a delayed error
                // response cannot cancel a subscription re-registered under a
                // new request ID. Transport-callback path: do not wait for
                // dispatcher delivery (see OnConnectionStatusChanged).
                m_impl->eventRegistry->CancelSubscription(eventToCancel, false, id);
                // Erase the mapping since we've processed this response
                {
                    std::lock_guard<std::mutex> lock(m_impl->mutex);
                    m_impl->subscriptionMethods.erase(id);
                }
            }
        }
        // Check if it's an ID-based event notification (has id, but no result/error)
        else if (json.contains("id") && !json.contains("result") && !json.contains("error")) {
            uint64_t id = json["id"];

            std::string event;
            {
                std::lock_guard<std::mutex> lock(m_impl->mutex);
                auto subMethodIt = m_impl->subscriptionMethods.find(id);
                if (subMethodIt != m_impl->subscriptionMethods.end()) {
                    event = subMethodIt->second;
                }
            }

            // If we found the subscription, validate the ID and deliver the event.
            // The expected request ID makes the freshness check atomic with
            // the listener snapshot inside the registry lock: delayed events
            // from old subscriptions cannot reach re-registered listeners.
            if (!event.empty()) {
                m_impl->eventRegistry->DeliverEvent(event, message, id);
                // If the ID doesn't match, this is a stale event from an old subscription
                // Do NOT fall through to method-based routing
            }
            // If no subscription found, check for method-based routing
            else if (json.contains("method") && json.contains("params")) {
                std::string method = json["method"];
                m_impl->eventRegistry->DeliverEvent(method, message);
            }
        }
        // Check if it's a method-based notification (has method and params, no id)
        else if (json.contains("method") && json.contains("params")) {
            std::string method = json["method"];

            // Deliver event through EventRegistry
            m_impl->eventRegistry->DeliverEvent(method, message);
        }
    } catch (const std::exception& e) {
        // Log error but don't crash
    }
}

void FireboltClient::OnBufferTransportMessage(const std::vector<uint8_t>& data) {
#if defined(FIREBOLT_CLIENT_BUFFER_TRANSPORT)
    std::string jsonRpc;
    if (!UnwrapRpcResponse(data, jsonRpc)) {
        return;
    }
    // Unwrapped messages flow through the same JSON-RPC routing as the text path
    OnTransportMessage(jsonRpc);
#else
    (void)data;
#endif
}

std::string FireboltClient::BuildJsonRpcRequest(uint64_t requestId, const std::string& method, bool listen) {
    nlohmann::json request;
    request["id"] = requestId;
    request["method"] = method;

    // Build params with listen parameter
    nlohmann::json params;
    params["listen"] = listen;
    request["params"] = params;

    return request.dump();
}

namespace {

// Completes a fresh operation state with an error without registering it in
// the pending-request map (used for requests rejected before dispatch).
FireboltOperation FailedOperation(const std::string& message) {
    auto state = StateFactory::CreateOperationState(0);
    state->Complete(ErrorJson(0, message));
    return FireboltOperation(state);
}

} // namespace

FireboltOperation FireboltClient::Send(const std::string& method, const std::string& params) {
    uint64_t requestId = 0;
    std::shared_ptr<IOperationState> state;

    // Allocate ID, create state, and register it under the lock to prevent ID
    // reuse. A shut-down client fails fast without touching pending state.
    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);
        if (!m_impl->isShutdown) {
            requestId = m_impl->nextRequestId++;
            state = StateFactory::CreateOperationState(requestId);

            // Cancel() must drop the pending-map entry so a late response
            // cannot complete the operation. The hook holds only a weak_ptr
            // to the shared pending registry: after client destruction it
            // safely no-ops.
            if (auto opState = std::dynamic_pointer_cast<common::OperationState>(state)) {
                auto pending = m_impl->pending;
                opState->SetCancelCallback([pending, requestId] {
                    std::lock_guard<std::mutex> lock(pending->mutex);
                    pending->map.erase(requestId);
                });
            }

            {
                std::lock_guard<std::mutex> pendingLock(m_impl->pending->mutex);
                m_impl->pending->map[requestId] = state;
            }
        }
    }

    if (!state) {
        return FailedOperation("Client is shut down");
    }

    // Open transport if disconnected
    if (!m_impl->IsConnected()) {
        if (!m_impl->Open()) {
            // Connection failed - complete operation with error and remove from map
            {
                std::lock_guard<std::mutex> lock(m_impl->pending->mutex);
                m_impl->pending->map.erase(requestId);
            }
            return FailedOperation("Failed to connect transport");
        }
    }

    // Build and queue the JSON-RPC request (the sender thread performs the
    // possibly blocking transport send off this thread)
    std::string requestJson = BuildJsonRpcRequest(requestId, method, false); // listen=false for normal requests
    // Override params with the actual params for Send requests
    nlohmann::json request = nlohmann::json::parse(requestJson);
    request["params"] = nlohmann::json::parse(params);
    requestJson = request.dump();

    if (!m_impl->EnqueueSend(requestJson, state, requestId)) {
        // Queue closed or request unserializable - fail the operation
        {
            std::lock_guard<std::mutex> lock(m_impl->pending->mutex);
            m_impl->pending->map.erase(requestId);
        }
        state->Complete(ErrorJson(requestId, "Failed to send request"));
    }

    // Return wrapper - state ownership shared between map and operation handle
    return FireboltOperation(state);
}

FireboltSubscription FireboltClient::Subscribe(const std::string& event, std::function<void(const std::string&)> listener) {
    uint64_t handleId;
    uint64_t gatewayRequestId;

    // Allocate request ID from the same sequence as Send(); reject after shutdown
    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);
        if (m_impl->isShutdown) {
            return FireboltSubscription(nullptr);
        }
        gatewayRequestId = m_impl->nextRequestId++;
    }

    // Route every delivery through a shared sink so typed wrappers can attach
    // additional OnEvent() handlers after the subscription exists. The sink is
    // owned by both the registry listener and the subscription state, so it
    // lives exactly as long as the registration.
    auto eventSink = std::make_shared<common::detail::SubscriptionEventSink>();
    if (listener) {
        eventSink->Add(listener);
    }

    // Add the callback to EventRegistry
    bool needsGatewayCall = m_impl->eventRegistry->AddListener(
        event, [eventSink](const std::string& message) { eventSink->Dispatch(message); },
        gatewayRequestId, handleId, gatewayRequestId);

    // Open transport if disconnected
    if (!m_impl->IsConnected()) {
        if (!m_impl->Open()) {
            // Connection failed - cancel the subscription
            m_impl->eventRegistry->CancelSubscription(event, true, gatewayRequestId);
            return FireboltSubscription(nullptr); // Return invalid subscription
        }
    }

    // Send subscription request if this is the first listener
    if (needsGatewayCall) {
        // Register the mapping BEFORE sending to handle synchronous responses
        {
            std::lock_guard<std::mutex> lock(m_impl->mutex);
            m_impl->subscriptionMethods[gatewayRequestId] = event;
        }

        std::string requestJson = BuildJsonRpcRequest(gatewayRequestId, event, true);
        // On asynchronous send failure the job has no operation state, so roll
        // back here: drop the request mapping and cancel the subscription so
        // the listener is notified and a later Subscribe retries the gateway
        // call. weak_ptr keeps the sender thread from keeping Impl alive.
        auto weakImplForFailure = std::weak_ptr<Impl>(m_impl);
        auto registry = m_impl->eventRegistry;
        auto eventName = event;
        auto onSendFailure = [weakImplForFailure, registry, eventName, gatewayRequestId]() {
            if (auto impl = weakImplForFailure.lock()) {
                std::lock_guard<std::mutex> lock(impl->mutex);
                impl->subscriptionMethods.erase(gatewayRequestId);
            }
            registry->CancelSubscription(eventName, true, gatewayRequestId);
        };
        if (!m_impl->EnqueueSend(requestJson, std::weak_ptr<common::IOperationState>(),
                                 gatewayRequestId, std::move(onSendFailure))) {
            // Send failed - cancel the subscription and remove mapping
            {
                std::lock_guard<std::mutex> lock(m_impl->mutex);
                m_impl->subscriptionMethods.erase(gatewayRequestId);
            }
            m_impl->eventRegistry->CancelSubscription(event, true, gatewayRequestId);
            return FireboltSubscription(nullptr);
        }
    }

    // Create unsubscribe callback that sends the gateway request when the last listener is removed.
    // The callback holds only a weak_ptr to Impl: a subscription outliving the
    // client safely no-ops instead of touching a destroyed FireboltClient.
    auto weakImpl = std::weak_ptr<Impl>(m_impl);
    auto unsubscribeCallback = [weakImpl](const std::string& evt, uint64_t reqId) {
        if (auto impl = weakImpl.lock()) {
            impl->SendUnsubscribeRequest(evt, reqId);
        }
    };

    // Return a subscription handle with the unsubscribe callback
    auto subscriptionState = StateFactory::CreateSubscriptionState(
        m_impl->eventRegistry, event, handleId, unsubscribeCallback, eventSink);
    return FireboltSubscription(subscriptionState);
}

std::shared_ptr<void> FireboltClient::GetInterface(const std::type_info& interfaceType, std::function<std::shared_ptr<void>()> factory) {
    std::lock_guard<std::mutex> lock(m_impl->interfacesMutex);
    auto& slot = m_impl->interfaces[std::type_index(interfaceType)];
    if (!slot) {
        slot = factory();
    }
    return slot;
}

void FireboltClient::Impl::SendUnsubscribeRequest(const std::string& event, uint64_t gatewayRequestId) {
    // Check if we're shutting down
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (isShutdown) {
            return; // Don't send if shutting down
        }
    }

    // Build and queue the unsubscribe request with listen=false
    std::string requestJson = FireboltClient::BuildJsonRpcRequest(gatewayRequestId, event, false);
    // A failed send leaves a stale gateway-side subscription: events keep
    // arriving and are dropped harmlessly, but the gateway leaks the
    // subscription until the connection drops. Log it; there is no retry.
    auto onFailure = [event, gatewayRequestId]() {
        common::Logging::error("Failed to send unsubscribe request for event '" + event +
                               "' (requestId " + std::to_string(gatewayRequestId) +
                               "); gateway-side subscription may remain until disconnect");
    };
    if (!EnqueueSend(requestJson, std::weak_ptr<common::IOperationState>(), gatewayRequestId, onFailure)) {
        onFailure();
    }
    // Note: We don't track the response for unsubscribe requests
    // The local listener has already been removed, so we're done
}

} // namespace core
} // namespace firebolt
