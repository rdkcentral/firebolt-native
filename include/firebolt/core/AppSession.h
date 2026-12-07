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
namespace appsession {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class RefreshRate {
    _23_976,  // 23.976 Hz (film)
    _24,  // 24 Hz (film)
    _25,  // 25 Hz (PAL)
    _29_97,  // 29.97 Hz (NTSC)
    _30,  // 30 Hz
    _50,  // 50 Hz (PAL)
    _59_94,  // 59.94 Hz (NTSC)
    _60,  // 60 Hz
};

inline static std::string RefreshRateToString(RefreshRate value) {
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

inline static RefreshRate RefreshRateFromString(const std::string& str) {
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

struct SetOutputRefreshRateParams {
    RefreshRate rate;

    void write(FireboltObject& object) const {
        object.set<std::string>("rate", RefreshRateToString(rate));
    }

    void read(const FireboltObject& object) {
        if (object.has("rate")) {
            rate = RefreshRateFromString(object.get<std::string>("rate"));
        }
    }
};
struct SetAtmosLockParams {
    bool atmosLock;

    void write(FireboltObject& object) const {
        object.set<bool>("atmosLock", atmosLock);
    }

    void read(const FireboltObject& object) {
        if (object.has("atmosLock")) {
            atmosLock = object.get<bool>("atmosLock");
        }
    }
};
struct SetLowLatencyModeParams {
    bool lowLatencyMode;

    void write(FireboltObject& object) const {
        object.set<bool>("lowLatencyMode", lowLatencyMode);
    }

    void read(const FireboltObject& object) {
        if (object.has("lowLatencyMode")) {
            lowLatencyMode = object.get<bool>("lowLatencyMode");
        }
    }
};


class IAppSession {
public:
    virtual ~IAppSession() = default;

    virtual FireboltOperation<void> Setoutputrefreshrate(RefreshRate rate) = 0;

    virtual FireboltOperation<void> Setatmoslock(bool atmosLock) = 0;

    virtual FireboltOperation<void> Setlowlatencymode(bool lowLatencyMode) = 0;

};

class AppSession : public IAppSession {
public:
    explicit AppSession(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<void> Setoutputrefreshrate(RefreshRate rate) override
    {
        SetOutputRefreshRateParams params;
        params.rate = rate;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("appsession.setOutputRefreshRate", request);
    }

    FireboltOperation<void> Setatmoslock(bool atmosLock) override
    {
        SetAtmosLockParams params;
        params.atmosLock = atmosLock;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("appsession.setAtmosLock", request);
    }

    FireboltOperation<void> Setlowlatencymode(bool lowLatencyMode) override
    {
        SetLowLatencyModeParams params;
        params.lowLatencyMode = lowLatencyMode;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("appsession.setLowLatencyMode", request);
    }

private:
    core::FireboltClient& m_client;
};

inline IAppSession& AppSessionInterface(core::FireboltClient& client)
{
    return client.GetInterface<AppSession>();
}

} // namespace appsession
} // namespace core
} // namespace firebolt
