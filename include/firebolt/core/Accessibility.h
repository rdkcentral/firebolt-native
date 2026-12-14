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

#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltModel.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>

namespace firebolt {
namespace core {
namespace accessibility {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

struct ClosedCaptionsSettings : public FireboltModel<ClosedCaptionsSettings> {
    bool enabled;
    std::vector<std::string> preferredLanguages;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct VoiceGuidanceSettings : public FireboltModel<VoiceGuidanceSettings> {
    bool enabled;
    double rate;  // Constraints: minimum=0.1, maximum=10
    bool navigationHints;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};


class IAccessibility {
public:
    virtual ~IAccessibility() = default;

    virtual FireboltOperation<bool> GetAudiodescription() = 0;

    virtual FireboltOperation<ClosedCaptionsSettings> GetClosedcaptionssettings() = 0;

    virtual FireboltOperation<bool> GetHighcontrastui() = 0;

    virtual FireboltOperation<VoiceGuidanceSettings> GetVoiceguidancesettings() = 0;

    virtual FireboltSubscription OnAudioDescriptionChanged(std::function<void(const bool&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnClosedCaptionsSettingsChanged(std::function<void(const ClosedCaptionsSettings&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnHighContrastUIChanged(std::function<void(const bool&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnVoiceGuidanceSettingsChanged(std::function<void(const VoiceGuidanceSettings&, bool cancelled)> listener) = 0;

};


class Accessibility : public IAccessibility {
public:
    explicit Accessibility(core::FireboltClient& client);

    FireboltOperation<bool> GetAudiodescription() override;

    FireboltOperation<ClosedCaptionsSettings> GetClosedcaptionssettings() override;

    FireboltOperation<bool> GetHighcontrastui() override;

    FireboltOperation<VoiceGuidanceSettings> GetVoiceguidancesettings() override;

    FireboltSubscription OnAudioDescriptionChanged(std::function<void(const bool&, bool cancelled)> listener) override;

    FireboltSubscription OnClosedCaptionsSettingsChanged(std::function<void(const ClosedCaptionsSettings&, bool cancelled)> listener) override;

    FireboltSubscription OnHighContrastUIChanged(std::function<void(const bool&, bool cancelled)> listener) override;

    FireboltSubscription OnVoiceGuidanceSettingsChanged(std::function<void(const VoiceGuidanceSettings&, bool cancelled)> listener) override;

protected:
    core::FireboltClient& m_client;

private:
};


IAccessibility& GetAccessibilityHandle(core::FireboltClient& client);

} // namespace accessibility
} // namespace core
} // namespace firebolt
