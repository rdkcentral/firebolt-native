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
#include <firebolt/common/subscriptions/BoolSubscription.h>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace core {
namespace accessibility {

using common::FireboltObject;
using common::BoolSubscription;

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
        FireboltObject obj;
        obj.fromString(json);
        ClosedCaptionsSettings settings;
        settings.read(obj);
        return settings;
    }
};

ClosedCaptionsSettingsOperation::ClosedCaptionsSettingsOperation(FireboltOperation op)
    : m_impl(std::make_unique<Impl>(std::move(op))) {}

ClosedCaptionsSettingsOperation::~ClosedCaptionsSettingsOperation() = default;

ClosedCaptionsSettings ClosedCaptionsSettingsOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseSettings(json);
}

void ClosedCaptionsSettingsOperation::Then(std::function<void(const ClosedCaptionsSettings&)> callback) {
    m_impl->op.Then([callback, this](const std::string& json) {
        ClosedCaptionsSettings settings = m_impl->parseSettings(json);
        callback(settings);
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
        FireboltObject obj;
        obj.fromString(json);
        VoiceGuidanceSettings settings;
        settings.read(obj);
        return settings;
    }
};

VoiceGuidanceSettingsOperation::VoiceGuidanceSettingsOperation(FireboltOperation op)
    : m_impl(std::make_unique<Impl>(std::move(op))) {}

VoiceGuidanceSettingsOperation::~VoiceGuidanceSettingsOperation() = default;

VoiceGuidanceSettings VoiceGuidanceSettingsOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseSettings(json);
}

void VoiceGuidanceSettingsOperation::Then(std::function<void(const VoiceGuidanceSettings&)> callback) {
    m_impl->op.Then([callback, this](const std::string& json) {
        VoiceGuidanceSettings settings = m_impl->parseSettings(json);
        callback(settings);
    });
}

void VoiceGuidanceSettingsOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// ClosedCaptionsSettingsSubscription implementation
struct ClosedCaptionsSettingsSubscription::Impl {
    FireboltSubscription subscription;
    std::function<void(const ClosedCaptionsSettings&, bool)> eventCallback;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}

    ClosedCaptionsSettings parseSettings(const std::string& json) const {
        ClosedCaptionsSettings result;
        FireboltObject obj;
        obj.fromString(json);
        result.read(obj);
        return result;
    }
};

ClosedCaptionsSettingsSubscription::ClosedCaptionsSettingsSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

ClosedCaptionsSettingsSubscription::~ClosedCaptionsSettingsSubscription() = default;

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
    m_impl->eventCallback = callback;
}

// VoiceGuidanceSettingsSubscription implementation
struct VoiceGuidanceSettingsSubscription::Impl {
    FireboltSubscription subscription;
    std::function<void(const VoiceGuidanceSettings&, bool)> eventCallback;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}

    VoiceGuidanceSettings parseSettings(const std::string& json) const {
        VoiceGuidanceSettings result;
        FireboltObject obj;
        obj.fromString(json);
        result.read(obj);
        return result;
    }
};

VoiceGuidanceSettingsSubscription::VoiceGuidanceSettingsSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

VoiceGuidanceSettingsSubscription::~VoiceGuidanceSettingsSubscription() = default;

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
    m_impl->eventCallback = callback;
}

// Accessibility implementation
struct Accessibility::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

Accessibility::Accessibility(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client)) {
}

FireboltOperation Accessibility::GetAudiodescription() {
    return m_impl->client->Send("accessibility.audioDescription", "{}");
}

ClosedCaptionsSettingsOperation Accessibility::GetClosedcaptionssettings() {
    return ClosedCaptionsSettingsOperation(m_impl->client->Send("accessibility.closedCaptionsSettings", "{}"));
}

FireboltOperation Accessibility::GetHighcontrastui() {
    return m_impl->client->Send("accessibility.highContrastUI", "{}");
}

VoiceGuidanceSettingsOperation Accessibility::GetVoiceguidancesettings() {
    return VoiceGuidanceSettingsOperation(m_impl->client->Send("accessibility.voiceGuidanceSettings", "{}"));
}

BoolSubscription Accessibility::OnAudioDescriptionChanged(std::function<void(bool, bool)> listener) {
    return BoolSubscription(m_impl->client->Subscribe("accessibility.onAudioDescriptionChanged", [listener](const std::string& value) {
        listener(false, false);
    }));
}

ClosedCaptionsSettingsSubscription Accessibility::OnClosedCaptionsSettingsChanged(std::function<void(const ClosedCaptionsSettings&, bool)> listener) {
    return ClosedCaptionsSettingsSubscription(m_impl->client->Subscribe("accessibility.onClosedCaptionsSettingsChanged", [listener](const std::string& responseJson) {
        // Note: The callback would need to parse the JSON string to ClosedCaptionsSettings
        // For now, this is a placeholder - the actual parsing would happen through
        // the ClosedCaptionsSettingsSubscription wrapper
        ClosedCaptionsSettings result{};
        listener(result, false);
    }));
}

BoolSubscription Accessibility::OnHighContrastUIChanged(std::function<void(bool, bool)> listener) {
    return BoolSubscription(m_impl->client->Subscribe("accessibility.onHighContrastUIChanged", [listener](const std::string& value) {
        listener(false, false);
    }));
}

VoiceGuidanceSettingsSubscription Accessibility::OnVoiceGuidanceSettingsChanged(std::function<void(const VoiceGuidanceSettings&, bool)> listener) {
    return VoiceGuidanceSettingsSubscription(m_impl->client->Subscribe("accessibility.onVoiceGuidanceSettingsChanged", [listener](const std::string& responseJson) {
        // Note: The callback would need to parse the JSON string to VoiceGuidanceSettings
        // For now, this is a placeholder - the actual parsing would happen through
        // the VoiceGuidanceSettingsSubscription wrapper
        VoiceGuidanceSettings result{};
        listener(result, false);
    }));
}

IAccessibility& GetAccessibilityHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Accessibility>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Accessibility>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace accessibility
} // namespace core
} // namespace firebolt
