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
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/StringOperation.h>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace core {
namespace localization {

using common::FireboltObject;
using common::FireboltOperation;
using common::StringOperation;
using common::FireboltSubscription;
using common::StringSubscription;

struct Localization::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::localization::Localization::Localization(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::localization::Localization::~Localization() = default;

StringOperation firebolt::core::localization::Localization::GetCountry()
{
    return StringOperation(m_impl->client->Send("localization.country", "{}"));
}

FireboltOperation firebolt::core::localization::Localization::GetPreferredaudiolanguages()
{
    return m_impl->client->Send("localization.preferredAudioLanguages", "{}");
}

StringOperation firebolt::core::localization::Localization::GetPresentationlanguage()
{
    return StringOperation(m_impl->client->Send("localization.presentationLanguage", "{}"));
}

StringOperation firebolt::core::localization::Localization::GetTimezone()
{
    return StringOperation(m_impl->client->Send("localization.timeZone", "{}"));
}

StringSubscription firebolt::core::localization::Localization::OnCountryChanged(std::function<void(const std::string&, bool)> listener)
{
    return StringSubscription(m_impl->client->Subscribe("localization.onCountryChanged", [listener](const std::string& value) {
        listener(value, false);
    }));
}

StringArraySubscription firebolt::core::localization::Localization::OnPreferredAudioLanguagesChanged(std::function<void(const std::vector<std::string>&, bool)> listener)
{
    return StringArraySubscription(m_impl->client->Subscribe("localization.onPreferredAudioLanguagesChanged", [listener](const std::string& value) {
        // Note: The callback would need to parse the JSON string to vector of strings
        // For now, this is a placeholder - the actual parsing would happen through
        // the StringArraySubscription wrapper
        std::vector<std::string> empty;
        listener(empty, false);
    }));
}

StringSubscription firebolt::core::localization::Localization::OnPresentationLanguageChanged(std::function<void(const std::string&, bool)> listener)
{
    return StringSubscription(m_impl->client->Subscribe("localization.onPresentationLanguageChanged", [listener](const std::string& value) {
        listener(value, false);
    }));
}

FireboltSubscription firebolt::core::localization::Localization::OnTimeZoneChanged(std::function<void(const std::string&, bool cancelled)> listener)
{
    return m_impl->client->Subscribe("localization.onTimeZoneChanged", [listener](const std::string& value) {
        listener(value, false);
    });
}

ILocalization& GetLocalizationHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Localization>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Localization>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace localization
} // namespace core
} // namespace firebolt
