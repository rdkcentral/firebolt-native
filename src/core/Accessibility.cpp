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

#include "firebolt/core/Accessibility.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>

namespace firebolt {
namespace core {
namespace accessibility {

using common::FireboltObject;
using common::BoolSubscription;
using common::BoolOperation;

namespace {

template <typename T>
T ParseTypedPayload(const std::string& json) {
    auto node = common::detail::ExtractPayload(json);
    FireboltObject obj;
    obj.fromString(node.is_discarded() ? "{}" : node.dump());
    T value{};
    value.read(obj);
    return value;
}

bool ParseBoolPayload(const std::string& json) {
    auto node = common::detail::ExtractPayload(json);
    if (node.is_boolean()) {
        return node.get<bool>();
    }
    if (node.is_object() && node.contains("value")) {
        return node["value"].get<bool>();
    }
    return false;
}

} // namespace

void ClosedCaptionsSettings::write(FireboltObject& object) const {
    object.set("enabled", enabled);
    object.set("preferredLanguages", preferredLanguages);
}

void ClosedCaptionsSettings::read(const FireboltObject& object) {
    if (object.has("enabled")) {
        enabled = object.getBool("enabled");
    }
    if (object.has("preferredLanguages")) {
        preferredLanguages = object.getStringVector("preferredLanguages");
    }
}

void VoiceGuidanceSettings::write(FireboltObject& object) const {
    object.set("enabled", enabled);
    object.set("rate", rate);
    object.set("navigationHints", navigationHints);
}

void VoiceGuidanceSettings::read(const FireboltObject& object) {
    if (object.has("enabled")) {
        enabled = object.getBool("enabled");
    }
    if (object.has("rate")) {
        rate = object.getDouble("rate");
    }
    if (object.has("navigationHints")) {
        navigationHints = object.getBool("navigationHints");
    }
}

// ClosedCaptionsSettingsOperation implementation
struct ClosedCaptionsSettingsOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    ClosedCaptionsSettings parseSettings(const std::string& json) const {
        return ParseTypedPayload<ClosedCaptionsSettings>(json);
    }
};

ClosedCaptionsSettingsOperation::ClosedCaptionsSettingsOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {}

ClosedCaptionsSettingsOperation::~ClosedCaptionsSettingsOperation() = default;

ClosedCaptionsSettings ClosedCaptionsSettingsOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseSettings(json);
}

void ClosedCaptionsSettingsOperation::Then(std::function<void(const ClosedCaptionsSettings&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseSettings(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void ClosedCaptionsSettingsOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// VoiceGuidanceSettingsOperation implementation
struct VoiceGuidanceSettingsOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    VoiceGuidanceSettings parseSettings(const std::string& json) const {
        return ParseTypedPayload<VoiceGuidanceSettings>(json);
    }
};

VoiceGuidanceSettingsOperation::VoiceGuidanceSettingsOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {}

VoiceGuidanceSettingsOperation::~VoiceGuidanceSettingsOperation() = default;

VoiceGuidanceSettings VoiceGuidanceSettingsOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseSettings(json);
}

void VoiceGuidanceSettingsOperation::Then(std::function<void(const VoiceGuidanceSettings&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseSettings(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void VoiceGuidanceSettingsOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// ClosedCaptionsSettingsSubscription implementation
struct ClosedCaptionsSettingsSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}
};

ClosedCaptionsSettingsSubscription::ClosedCaptionsSettingsSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

ClosedCaptionsSettingsSubscription::~ClosedCaptionsSettingsSubscription() = default;

ClosedCaptionsSettingsSubscription::ClosedCaptionsSettingsSubscription(ClosedCaptionsSettingsSubscription&&) noexcept = default;
ClosedCaptionsSettingsSubscription& ClosedCaptionsSettingsSubscription::operator=(ClosedCaptionsSettingsSubscription&&) noexcept = default;

bool ClosedCaptionsSettingsSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool ClosedCaptionsSettingsSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool ClosedCaptionsSettingsSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void ClosedCaptionsSettingsSubscription::OnEvent(std::function<void(const ClosedCaptionsSettings&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(ClosedCaptionsSettings{}, true);
            return;
        }
        callback(ParseTypedPayload<ClosedCaptionsSettings>(message), false);
    });
}

// VoiceGuidanceSettingsSubscription implementation
struct VoiceGuidanceSettingsSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}
};

VoiceGuidanceSettingsSubscription::VoiceGuidanceSettingsSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

VoiceGuidanceSettingsSubscription::~VoiceGuidanceSettingsSubscription() = default;

VoiceGuidanceSettingsSubscription::VoiceGuidanceSettingsSubscription(VoiceGuidanceSettingsSubscription&&) noexcept = default;
VoiceGuidanceSettingsSubscription& VoiceGuidanceSettingsSubscription::operator=(VoiceGuidanceSettingsSubscription&&) noexcept = default;

bool VoiceGuidanceSettingsSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool VoiceGuidanceSettingsSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool VoiceGuidanceSettingsSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void VoiceGuidanceSettingsSubscription::OnEvent(std::function<void(const VoiceGuidanceSettings&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(VoiceGuidanceSettings{}, true);
            return;
        }
        callback(ParseTypedPayload<VoiceGuidanceSettings>(message), false);
    });
}

// Accessibility implementation
struct Accessibility::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

Accessibility::Accessibility(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client)) {
}

Accessibility::~Accessibility() = default;

BoolOperation Accessibility::GetAudiodescription() {
    return BoolOperation(m_impl->client->Send("accessibility.audioDescription", "{}"));
}

ClosedCaptionsSettingsOperation Accessibility::GetClosedcaptionssettings() {
    return ClosedCaptionsSettingsOperation(m_impl->client->Send("accessibility.closedCaptionsSettings", "{}"));
}

BoolOperation Accessibility::GetHighcontrastui() {
    return BoolOperation(m_impl->client->Send("accessibility.highContrastUI", "{}"));
}

VoiceGuidanceSettingsOperation Accessibility::GetVoiceguidancesettings() {
    return VoiceGuidanceSettingsOperation(m_impl->client->Send("accessibility.voiceGuidanceSettings", "{}"));
}

BoolSubscription Accessibility::OnAudioDescriptionChanged(std::function<void(bool, bool)> listener) {
    return BoolSubscription(m_impl->client->Subscribe("accessibility.onAudioDescriptionChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(false, true);
            return;
        }
        listener(ParseBoolPayload(message), false);
    }));
}

ClosedCaptionsSettingsSubscription Accessibility::OnClosedCaptionsSettingsChanged(std::function<void(const ClosedCaptionsSettings&, bool)> listener) {
    return ClosedCaptionsSettingsSubscription(m_impl->client->Subscribe("accessibility.onClosedCaptionsSettingsChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(ClosedCaptionsSettings{}, true);
            return;
        }
        listener(ParseTypedPayload<ClosedCaptionsSettings>(message), false);
    }));
}

BoolSubscription Accessibility::OnHighContrastUIChanged(std::function<void(bool, bool)> listener) {
    return BoolSubscription(m_impl->client->Subscribe("accessibility.onHighContrastUIChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(false, true);
            return;
        }
        listener(ParseBoolPayload(message), false);
    }));
}

VoiceGuidanceSettingsSubscription Accessibility::OnVoiceGuidanceSettingsChanged(std::function<void(const VoiceGuidanceSettings&, bool)> listener) {
    return VoiceGuidanceSettingsSubscription(m_impl->client->Subscribe("accessibility.onVoiceGuidanceSettingsChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(VoiceGuidanceSettings{}, true);
            return;
        }
        listener(ParseTypedPayload<VoiceGuidanceSettings>(message), false);
    }));
}

IAccessibility& GetAccessibilityHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(IAccessibility), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<Accessibility>(std::make_shared<Accessibility>(client));
    });
    return *static_cast<IAccessibility*>(instance.get());
}


} // namespace accessibility
} // namespace core
} // namespace firebolt
