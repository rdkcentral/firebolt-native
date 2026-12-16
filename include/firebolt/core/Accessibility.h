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

namespace firebolt {
namespace core {
namespace accessibility {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::BoolSubscription;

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
    std::unique_ptr<Impl> m_impl;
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
    std::unique_ptr<Impl> m_impl;
};


class IAccessibility {
public:
    virtual ~IAccessibility() = default;

    virtual FireboltOperation GetAudiodescription() = 0;
    virtual ClosedCaptionsSettingsOperation GetClosedcaptionssettings() = 0;
    virtual FireboltOperation GetHighcontrastui() = 0;
    virtual VoiceGuidanceSettingsOperation GetVoiceguidancesettings() = 0;

    virtual BoolSubscription OnAudioDescriptionChanged(std::function<void(bool, bool)> listener) = 0;
    virtual FireboltSubscription OnClosedCaptionsSettingsChanged(std::function<void(const std::string&)> listener) = 0;
    virtual BoolSubscription OnHighContrastUIChanged(std::function<void(bool, bool)> listener) = 0;
    virtual FireboltSubscription OnVoiceGuidanceSettingsChanged(std::function<void(const std::string&)> listener) = 0;
};

class Accessibility : public IAccessibility {
public:
    explicit Accessibility(core::FireboltClient& client);
    ~Accessibility() = default;

    FireboltOperation GetAudiodescription() override;
    ClosedCaptionsSettingsOperation GetClosedcaptionssettings() override;
    FireboltOperation GetHighcontrastui() override;
    VoiceGuidanceSettingsOperation GetVoiceguidancesettings() override;

    BoolSubscription OnAudioDescriptionChanged(std::function<void(bool, bool)> listener) override;
    FireboltSubscription OnClosedCaptionsSettingsChanged(std::function<void(const std::string&)> listener) override;
    BoolSubscription OnHighContrastUIChanged(std::function<void(bool, bool)> listener) override;
    FireboltSubscription OnVoiceGuidanceSettingsChanged(std::function<void(const std::string&)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


IAccessibility& GetAccessibilityHandle(core::FireboltClient& client);

} // namespace accessibility
} // namespace core
} // namespace firebolt
