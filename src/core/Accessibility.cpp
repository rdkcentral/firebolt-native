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

namespace firebolt {
namespace core {
namespace accessibility {

using common::FireboltObject;

void ClosedCaptionsSettings::write(FireboltObject& object) const {
    object.set<bool>("enabled", enabled);
    object.set<std::vector<std::string>>("preferredLanguages", preferredLanguages);
}

void ClosedCaptionsSettings::read(const FireboltObject& object) {
    if (object.has("enabled")) {
        enabled = object.get<bool>("enabled");
    }
    if (object.has("preferredLanguages")) {
        preferredLanguages = object.get<std::vector<std::string>>("preferredLanguages");
    }
}

void VoiceGuidanceSettings::write(FireboltObject& object) const {
    object.set<bool>("enabled", enabled);
    object.set<double>("rate", rate);
    object.set<bool>("navigationHints", navigationHints);
}

void VoiceGuidanceSettings::read(const FireboltObject& object) {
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




firebolt::core::accessibility::Accessibility::Accessibility(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<bool> firebolt::core::accessibility::Accessibility::GetAudiodescription()
{
    return m_client.Send<bool>("accessibility.audioDescription", FireboltObject{});
}

FireboltOperation<ClosedCaptionsSettings> firebolt::core::accessibility::Accessibility::GetClosedcaptionssettings()
{
    return m_client.Send<ClosedCaptionsSettings>("accessibility.closedCaptionsSettings", FireboltObject{});
}

FireboltOperation<bool> firebolt::core::accessibility::Accessibility::GetHighcontrastui()
{
    return m_client.Send<bool>("accessibility.highContrastUI", FireboltObject{});
}

FireboltOperation<VoiceGuidanceSettings> firebolt::core::accessibility::Accessibility::GetVoiceguidancesettings()
{
    return m_client.Send<VoiceGuidanceSettings>("accessibility.voiceGuidanceSettings", FireboltObject{});
}

FireboltSubscription firebolt::core::accessibility::Accessibility::OnAudioDescriptionChanged(std::function<void(const bool&, bool cancelled)> listener)
{
    return m_client.Subscribe<bool>("accessibility.onAudioDescriptionChanged", [listener](const bool& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::accessibility::Accessibility::OnClosedCaptionsSettingsChanged(std::function<void(const ClosedCaptionsSettings&, bool cancelled)> listener)
{
    return m_client.Subscribe<ClosedCaptionsSettings>("accessibility.onClosedCaptionsSettingsChanged", [listener](const ClosedCaptionsSettings& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::accessibility::Accessibility::OnHighContrastUIChanged(std::function<void(const bool&, bool cancelled)> listener)
{
    return m_client.Subscribe<bool>("accessibility.onHighContrastUIChanged", [listener](const bool& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::accessibility::Accessibility::OnVoiceGuidanceSettingsChanged(std::function<void(const VoiceGuidanceSettings&, bool cancelled)> listener)
{
    return m_client.Subscribe<VoiceGuidanceSettings>("accessibility.onVoiceGuidanceSettingsChanged", [listener](const VoiceGuidanceSettings& value, bool cancelled) {
        listener(value, cancelled);
    });
}

IAccessibility& GetAccessibilityHandle(core::FireboltClient& client)
{
    return static_cast<IAccessibility&>(client.GetInterface<Accessibility>());
}


} // namespace accessibility
} // namespace core
} // namespace firebolt
