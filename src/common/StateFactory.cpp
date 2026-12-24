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

#include "firebolt/common/StateFactory.h"
#include "firebolt/common/OperationState.h"
#include "firebolt/common/detail/SubscriptionEventSink.h"

#include <atomic>

namespace firebolt {
namespace common {

std::shared_ptr<IOperationState> StateFactory::CreateOperationState(uint64_t requestId) {
    return std::make_shared<OperationState>(requestId);
}

/**
 * @brief Implementation of ISubscriptionState using EventRegistry
 *
 * This class implements the ISubscriptionState interface by delegating
 * to EventRegistry for actual subscription management.
 */
class SubscriptionState : public ISubscriptionState {
public:
    SubscriptionState(std::shared_ptr<EventRegistry> registry,
                      const std::string& event,
                      uint64_t handleId,
                      std::function<void(const std::string&, uint64_t)> unsubscribeCallback,
                      std::shared_ptr<detail::SubscriptionEventSink> eventSink)
        : m_registry(registry)
        , m_event(event)
        , m_handleId(handleId)
        , m_unsubscribeCallback(std::move(unsubscribeCallback))
        , m_eventSink(std::move(eventSink)) {
    }

    // Unsubscribe when the last state owner is destroyed: move-assigning a
    // FireboltSubscription replaces the shared state without running the
    // wrapper destructor, so cleanup must happen here for RAII semantics.
    ~SubscriptionState() override { Unsubscribe(); }

    bool IsActive() const override {
        if (m_handleId.load() == 0) {
            return false;
        }
        auto registry = m_registry.lock();
        if (!registry) {
            return false;
        }
        return registry->IsHandleActive(m_event, m_handleId.load());
    }

    bool Unsubscribe() override {
        // Atomically claim the handle so concurrent Unsubscribe calls are
        // idempotent: only the first caller observes a nonzero id.
        const uint64_t claimedId = m_handleId.exchange(0);
        if (claimedId == 0) {
            return false;
        }
        auto registry = m_registry.lock();
        if (registry) {
            uint64_t gatewayRequestId;
            bool needsGatewayCall = registry->RemoveListener(m_event, claimedId, gatewayRequestId);

            // If this was the last listener, send the unsubscribe request to the gateway
            if (needsGatewayCall && m_unsubscribeCallback) {
                m_unsubscribeCallback(m_event, gatewayRequestId);
            }
            return true;
        }
        return false;
    }

    uint64_t GetHandleId() const override {
        return m_handleId.load();
    }

    const std::string& GetEvent() const override {
        return m_event;
    }

    void AddEventHandler(std::function<void(const std::string&)> handler) override {
        // Handlers added after unsubscription are inert: the registry listener
        // is already removed, so the sink will never be dispatched again.
        if (m_handleId.load() != 0 && m_eventSink) {
            m_eventSink->Add(std::move(handler));
        }
    }

private:
    std::weak_ptr<EventRegistry> m_registry;
    std::string m_event;
    std::atomic<uint64_t> m_handleId;
    std::function<void(const std::string&, uint64_t)> m_unsubscribeCallback;
    std::shared_ptr<detail::SubscriptionEventSink> m_eventSink;
};

std::shared_ptr<ISubscriptionState> StateFactory::CreateSubscriptionState(
    std::shared_ptr<EventRegistry> registry,
    const std::string& event,
    uint64_t handleId,
    std::function<void(const std::string&, uint64_t)> unsubscribeCallback,
    std::shared_ptr<detail::SubscriptionEventSink> eventSink) {
    return std::make_shared<SubscriptionState>(registry, event, handleId,
                                               std::move(unsubscribeCallback), std::move(eventSink));
}

} // namespace common
} // namespace firebolt
