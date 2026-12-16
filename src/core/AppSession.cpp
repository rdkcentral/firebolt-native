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

#include "firebolt/core/AppSession.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace core {
namespace appsession {

using common::FireboltObject;
using common::FireboltOperation;
using common::BoolOperation;

std::string RefreshRateToString(RefreshRate value) {
    switch (value) {
        case RefreshRate::_23_976: return "23.976";
        case RefreshRate::_24: return "24";
        case RefreshRate::_25: return "25";
        case RefreshRate::_29_97: return "29.97";
        case RefreshRate::_30: return "30";
        case RefreshRate::_50: return "50";
        case RefreshRate::_59_94: return "59.94";
        case RefreshRate::_60: return "60";
    }
    return "23.976";  // default
}

RefreshRate RefreshRateFromString(const std::string& str) {
    if (str == "23.976") return RefreshRate::_23_976;
    if (str == "24") return RefreshRate::_24;
    if (str == "25") return RefreshRate::_25;
    if (str == "29.97") return RefreshRate::_29_97;
    if (str == "30") return RefreshRate::_30;
    if (str == "50") return RefreshRate::_50;
    if (str == "59.94") return RefreshRate::_59_94;
    if (str == "60") return RefreshRate::_60;
    return RefreshRate::_23_976;  // default
}

void firebolt::core::appsession::SetOutputRefreshRateParams::write(FireboltObject& object) const {
    object.set("rate", RefreshRateToString(rate));
}

void firebolt::core::appsession::SetOutputRefreshRateParams::read(const FireboltObject& object) {
    if (object.has("rate")) {
        rate = RefreshRateFromString(object.get("rate"));
    }
}
void firebolt::core::appsession::SetAtmosLockParams::write(FireboltObject& object) const {
    object.set("atmosLock", atmosLock);
}

void firebolt::core::appsession::SetAtmosLockParams::read(const FireboltObject& object) {
    if (object.has("atmosLock")) {
        atmosLock = object.getBool("atmosLock");
    }
}
void firebolt::core::appsession::SetLowLatencyModeParams::write(FireboltObject& object) const {
    object.set("lowLatencyMode", lowLatencyMode);
}

void firebolt::core::appsession::SetLowLatencyModeParams::read(const FireboltObject& object) {
    if (object.has("lowLatencyMode")) {
        lowLatencyMode = object.getBool("lowLatencyMode");
    }
}

struct AppSession::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::appsession::AppSession::AppSession(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::appsession::AppSession::~AppSession() = default;

BoolOperation firebolt::core::appsession::AppSession::Setoutputrefreshrate(RefreshRate rate)
{
    FireboltObject request;
    request.set("rate", RefreshRateToString(rate));
    return BoolOperation(m_impl->client->Send("appsession.setOutputRefreshRate", request.toString()));
}

BoolOperation firebolt::core::appsession::AppSession::Setatmoslock(bool atmosLock)
{
    FireboltObject request;
    request.set("atmosLock", atmosLock);
    return BoolOperation(m_impl->client->Send("appsession.setAtmosLock", request.toString()));
}

BoolOperation firebolt::core::appsession::AppSession::Setlowlatencymode(bool lowLatencyMode)
{
    FireboltObject request;
    request.set("lowLatencyMode", lowLatencyMode);
    return BoolOperation(m_impl->client->Send("appsession.setLowLatencyMode", request.toString()));
}

IAppSession& GetAppSessionHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<AppSession>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<AppSession>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace appsession
} // namespace core
} // namespace firebolt
