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

#include "firebolt/core/Localization.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace core {
namespace localization {

using common::FireboltObject;





firebolt::core::localization::Localization::Localization(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<std::string> firebolt::core::localization::Localization::GetCountry()
{
    return m_client.Send<std::string>("localization.country", FireboltObject{});
}

FireboltOperation<std::vector<std::string>> firebolt::core::localization::Localization::GetPreferredaudiolanguages()
{
    return m_client.Send<std::vector<std::string>>("localization.preferredAudioLanguages", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::localization::Localization::GetPresentationlanguage()
{
    return m_client.Send<std::string>("localization.presentationLanguage", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::localization::Localization::GetTimezone()
{
    return m_client.Send<std::string>("localization.timeZone", FireboltObject{});
}

FireboltSubscription firebolt::core::localization::Localization::OnCountryChanged(std::function<void(const std::string&, bool cancelled)> listener)
{
    return m_client.Subscribe<std::string>("localization.onCountryChanged", [listener](const std::string& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::localization::Localization::OnPreferredAudioLanguagesChanged(std::function<void(const std::vector<std::string>&, bool cancelled)> listener)
{
    return m_client.Subscribe<std::vector<std::string>>("localization.onPreferredAudioLanguagesChanged", [listener](const std::vector<std::string>& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::localization::Localization::OnPresentationLanguageChanged(std::function<void(const std::string&, bool cancelled)> listener)
{
    return m_client.Subscribe<std::string>("localization.onPresentationLanguageChanged", [listener](const std::string& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::localization::Localization::OnTimeZoneChanged(std::function<void(const std::string&, bool cancelled)> listener)
{
    return m_client.Subscribe<std::string>("localization.onTimeZoneChanged", [listener](const std::string& value, bool cancelled) {
        listener(value, cancelled);
    });
}

ILocalization& GetLocalizationHandle(core::FireboltClient& client)
{
    return static_cast<ILocalization&>(client.GetInterface<Localization>());
}


} // namespace localization
} // namespace core
} // namespace firebolt
