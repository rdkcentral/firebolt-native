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
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>
#include <firebolt/common/operations/StringOperation.h>
#include <firebolt/common/operations/StringArrayOperation.h>
#include <firebolt/common/subscriptions/StringArraySubscription.h>
#include <firebolt/common/subscriptions/StringSubscription.h>

namespace firebolt {
namespace core {
namespace localization {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::StringOperation;
using common::StringArrayOperation;

// Primitive type definition
using FireboltString = std::string;
using common::StringArraySubscription;
using common::StringSubscription;

class ILocalization {
public:
    virtual ~ILocalization() = default;

    virtual StringOperation GetCountry() = 0;

    virtual StringArrayOperation GetPreferredaudiolanguages() = 0;

    virtual StringOperation GetPresentationlanguage() = 0;

    virtual StringOperation GetTimezone() = 0;

    virtual StringSubscription OnCountryChanged(std::function<void(const std::string&, bool)> listener) = 0;

    virtual StringArraySubscription OnPreferredAudioLanguagesChanged(std::function<void(const std::vector<std::string>&, bool)> listener) = 0;

    virtual StringSubscription OnPresentationLanguageChanged(std::function<void(const std::string&, bool)> listener) = 0;

    virtual StringSubscription OnTimeZoneChanged(std::function<void(const std::string&, bool)> listener) = 0;

};


class Localization : public ILocalization {
public:
    explicit Localization(core::FireboltClient& client);

    ~Localization();

    StringOperation GetCountry() override;

    StringArrayOperation GetPreferredaudiolanguages() override;

    StringOperation GetPresentationlanguage() override;

    StringOperation GetTimezone() override;

    StringSubscription OnCountryChanged(std::function<void(const std::string&, bool)> listener) override;

    StringArraySubscription OnPreferredAudioLanguagesChanged(std::function<void(const std::vector<std::string>&, bool)> listener) override;

    StringSubscription OnPresentationLanguageChanged(std::function<void(const std::string&, bool)> listener) override;

    StringSubscription OnTimeZoneChanged(std::function<void(const std::string&, bool)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


ILocalization& GetLocalizationHandle(core::FireboltClient& client);

} // namespace localization
} // namespace core
} // namespace firebolt
