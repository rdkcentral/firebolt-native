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
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include <memory>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>
#include <firebolt/common/operations/BoolOperation.h>

namespace firebolt {
namespace core {
namespace accessibility {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::BoolSubscription;
using common::BoolOperation;

// Primitive type definition
using FireboltString = std::string;

struct ClosedCaptionsSettings {
    bool enabled;
    std::vector<std::string> preferredLanguages;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

struct VoiceGuidanceSettings {
    bool enabled;
    double rate;  // Constraints: minimum=0.1, maximum=10
    bool navigationHints;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

// Custom operation types for complex return types
class ClosedCaptionsSettingsOperation {
public:
    explicit ClosedCaptionsSettingsOperation(FireboltOperation op);
    ~ClosedCaptionsSettingsOperation();

    ClosedCaptionsSettings Get(std::chrono::milliseconds timeout);
    void Then(std::function<void(const ClosedCaptionsSettings&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

class VoiceGuidanceSettingsOperation {
public:
    explicit VoiceGuidanceSettingsOperation(FireboltOperation op);
    ~VoiceGuidanceSettingsOperation();

    VoiceGuidanceSettings Get(std::chrono::milliseconds timeout);
    void Then(std::function<void(const VoiceGuidanceSettings&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

/**
 * @brief Wrapper for a FireboltSubscription that provides typed ClosedCaptionsSettings event callbacks
 *
 * Wraps FireboltSubscription to provide type-safe event callbacks for ClosedCaptionsSettings event data.
 * Internally parses JSON-RPC event payload and dispatches to typed callback.
 */
class ClosedCaptionsSettingsSubscription {
public:
    explicit ClosedCaptionsSettingsSubscription(FireboltSubscription subscription);
    ~ClosedCaptionsSettingsSubscription();

    // Disable copy
    ClosedCaptionsSettingsSubscription(const ClosedCaptionsSettingsSubscription&) = delete;
    ClosedCaptionsSettingsSubscription& operator=(const ClosedCaptionsSettingsSubscription&) = delete;

    // Enable move
    ClosedCaptionsSettingsSubscription(ClosedCaptionsSettingsSubscription&&) noexcept = default;
    ClosedCaptionsSettingsSubscription& operator=(ClosedCaptionsSettingsSubscription&&) noexcept = default;

    bool IsValid() const;
    bool IsActive() const;
    bool Unsubscribe();
    void OnEvent(std::function<void(const ClosedCaptionsSettings&, bool)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

/**
 * @brief Wrapper for a FireboltSubscription that provides typed VoiceGuidanceSettings event callbacks
 *
 * Wraps FireboltSubscription to provide type-safe event callbacks for VoiceGuidanceSettings event data.
 * Internally parses JSON-RPC event payload and dispatches to typed callback.
 */
class VoiceGuidanceSettingsSubscription {
public:
    explicit VoiceGuidanceSettingsSubscription(FireboltSubscription subscription);
    ~VoiceGuidanceSettingsSubscription();

    // Disable copy
    VoiceGuidanceSettingsSubscription(const VoiceGuidanceSettingsSubscription&) = delete;
    VoiceGuidanceSettingsSubscription& operator=(const VoiceGuidanceSettingsSubscription&) = delete;

    // Enable move
    VoiceGuidanceSettingsSubscription(VoiceGuidanceSettingsSubscription&&) noexcept = default;
    VoiceGuidanceSettingsSubscription& operator=(VoiceGuidanceSettingsSubscription&&) noexcept = default;

    bool IsValid() const;
    bool IsActive() const;
    bool Unsubscribe();
    void OnEvent(std::function<void(const VoiceGuidanceSettings&, bool)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


class IAccessibility {
public:
    virtual ~IAccessibility() = default;

    virtual BoolOperation GetAudiodescription() = 0;
    virtual ClosedCaptionsSettingsOperation GetClosedcaptionssettings() = 0;
    virtual BoolOperation GetHighcontrastui() = 0;
    virtual VoiceGuidanceSettingsOperation GetVoiceguidancesettings() = 0;

    virtual BoolSubscription OnAudioDescriptionChanged(std::function<void(bool, bool)> listener) = 0;
    virtual ClosedCaptionsSettingsSubscription OnClosedCaptionsSettingsChanged(std::function<void(const ClosedCaptionsSettings&, bool)> listener) = 0;
    virtual BoolSubscription OnHighContrastUIChanged(std::function<void(bool, bool)> listener) = 0;
    virtual VoiceGuidanceSettingsSubscription OnVoiceGuidanceSettingsChanged(std::function<void(const VoiceGuidanceSettings&, bool)> listener) = 0;
};

class Accessibility : public IAccessibility {
public:
    explicit Accessibility(core::FireboltClient& client);
    ~Accessibility() = default;

    BoolOperation GetAudiodescription() override;
    ClosedCaptionsSettingsOperation GetClosedcaptionssettings() override;
    BoolOperation GetHighcontrastui() override;
    VoiceGuidanceSettingsOperation GetVoiceguidancesettings() override;

    BoolSubscription OnAudioDescriptionChanged(std::function<void(bool, bool)> listener) override;
    ClosedCaptionsSettingsSubscription OnClosedCaptionsSettingsChanged(std::function<void(const ClosedCaptionsSettings&, bool)> listener) override;
    BoolSubscription OnHighContrastUIChanged(std::function<void(bool, bool)> listener) override;
    VoiceGuidanceSettingsSubscription OnVoiceGuidanceSettingsChanged(std::function<void(const VoiceGuidanceSettings&, bool)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


IAccessibility& GetAccessibilityHandle(core::FireboltClient& client);

} // namespace accessibility
} // namespace core
} // namespace firebolt
