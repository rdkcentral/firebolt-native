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

    void write(FireboltObject& object) const {
        object.set<bool>("enabled", enabled);
        object.set<std::vector<std::string>>("preferredLanguages", preferredLanguages);
    }

    void read(const FireboltObject& object) {
        if (object.has("enabled")) {
            enabled = object.get<bool>("enabled");
        }
        if (object.has("preferredLanguages")) {
            preferredLanguages = object.get<std::vector<std::string>>("preferredLanguages");
        }
    }
};

struct VoiceGuidanceSettings : public FireboltModel<VoiceGuidanceSettings> {
    bool enabled;
    double rate;  // Constraints: minimum=0.1, maximum=10
    bool navigationHints;

    void write(FireboltObject& object) const {
        object.set<bool>("enabled", enabled);
        object.set<double>("rate", rate);
        object.set<bool>("navigationHints", navigationHints);
    }

    void read(const FireboltObject& object) {
        if (object.has("enabled")) {
            enabled = object.get<bool>("enabled");
        }
        if (object.has("rate")) {
            rate = object.get<double>("rate");
        }
        if (object.has("navigationHints")) {
            navigationHints = object.get<bool>("navigationHints");
        }
    }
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
    explicit Accessibility(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<bool> GetAudiodescription() override
    {
        return m_client.Send<bool>("accessibility.audioDescription", FireboltObject{});
    }

    FireboltOperation<ClosedCaptionsSettings> GetClosedcaptionssettings() override
    {
        return m_client.Send<ClosedCaptionsSettings>("accessibility.closedCaptionsSettings", FireboltObject{});
    }

    FireboltOperation<bool> GetHighcontrastui() override
    {
        return m_client.Send<bool>("accessibility.highContrastUI", FireboltObject{});
    }

    FireboltOperation<VoiceGuidanceSettings> GetVoiceguidancesettings() override
    {
        return m_client.Send<VoiceGuidanceSettings>("accessibility.voiceGuidanceSettings", FireboltObject{});
    }

    FireboltSubscription OnAudioDescriptionChanged(std::function<void(const bool&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<bool>("accessibility.onAudioDescriptionChanged", [listener](const bool& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnClosedCaptionsSettingsChanged(std::function<void(const ClosedCaptionsSettings&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<ClosedCaptionsSettings>("accessibility.onClosedCaptionsSettingsChanged", [listener](const ClosedCaptionsSettings& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnHighContrastUIChanged(std::function<void(const bool&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<bool>("accessibility.onHighContrastUIChanged", [listener](const bool& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnVoiceGuidanceSettingsChanged(std::function<void(const VoiceGuidanceSettings&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<VoiceGuidanceSettings>("accessibility.onVoiceGuidanceSettingsChanged", [listener](const VoiceGuidanceSettings& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

private:
    core::FireboltClient& m_client;
};

inline IAccessibility& AccessibilityInterface(core::FireboltClient& client)
{
    return client.GetInterface<Accessibility>();
}

} // namespace accessibility
} // namespace core
} // namespace firebolt
