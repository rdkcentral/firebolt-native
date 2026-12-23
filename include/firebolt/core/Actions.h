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

#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>
#include <firebolt/common/operations/BoolOperation.h>

namespace firebolt {
namespace core {
namespace actions {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::BoolOperation;

// Primitive type definition
using FireboltString = std::string;

struct IntentPayload {
    uint64_t intentId;
    FireboltObject intent;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

struct StartParams {
    FireboltObject intent;
    std::optional<std::string> handlerAppId;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

// Custom operation type for IntentPayload
class IntentPayloadOperation {
public:
    explicit IntentPayloadOperation(FireboltOperation op);
    ~IntentPayloadOperation();

    IntentPayload Get(std::chrono::milliseconds timeout);
    void Then(std::function<void(const IntentPayload&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};



// Typed subscription wrapper for intent events
class IntentPayloadSubscription {
public:
    explicit IntentPayloadSubscription(FireboltSubscription subscription);
    ~IntentPayloadSubscription();

    IntentPayloadSubscription(const IntentPayloadSubscription&) = delete;
    IntentPayloadSubscription& operator=(const IntentPayloadSubscription&) = delete;

    IntentPayloadSubscription(IntentPayloadSubscription&&) noexcept = default;
    IntentPayloadSubscription& operator=(IntentPayloadSubscription&&) noexcept = default;

    bool IsValid() const;
    bool IsActive() const;
    bool Unsubscribe();
    void OnEvent(std::function<void(const IntentPayload&, bool)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

class IActions {
public:
    virtual ~IActions() = default;

    virtual IntentPayloadOperation GetIntent() = 0;

    virtual FireboltOperation Start(const StartParams& params) = 0;

    virtual IntentPayloadSubscription OnIntent(std::function<void(const IntentPayload&, bool)> listener) = 0;

};


class Actions : public IActions {
public:
    explicit Actions(core::FireboltClient& client);

    ~Actions();

    IntentPayloadOperation GetIntent() override;

    FireboltOperation Start(const StartParams& params);

    IntentPayloadSubscription OnIntent(std::function<void(const IntentPayload&, bool)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


IActions& GetActionsHandle(core::FireboltClient& client);

} // namespace actions
} // namespace core
} // namespace firebolt
