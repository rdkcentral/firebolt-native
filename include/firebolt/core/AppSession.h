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
#include <firebolt/common/FireboltSubscription.h>
#include <firebolt/common/operations/BoolOperation.h>

namespace firebolt {
namespace core {
namespace appsession {

using common::FireboltObject;
using common::FireboltSubscription;
using common::BoolOperation;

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

std::string RefreshRateToString(RefreshRate value);
RefreshRate RefreshRateFromString(const std::string& str);

struct SetOutputRefreshRateParams {
    RefreshRate rate;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

struct SetAtmosLockParams {
    bool atmosLock;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

struct SetLowLatencyModeParams {
    bool lowLatencyMode;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};


class IAppSession {
public:
    virtual ~IAppSession() = default;

    virtual BoolOperation Setoutputrefreshrate(RefreshRate rate) = 0;

    virtual BoolOperation Setatmoslock(bool atmosLock) = 0;

    virtual BoolOperation Setlowlatencymode(bool lowLatencyMode) = 0;

};


class AppSession : public IAppSession {
public:
    explicit AppSession(core::FireboltClient& client);

    ~AppSession();

    BoolOperation Setoutputrefreshrate(RefreshRate rate);

    BoolOperation Setatmoslock(bool atmosLock);

    BoolOperation Setlowlatencymode(bool lowLatencyMode);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


IAppSession& GetAppSessionHandle(core::FireboltClient& client);

} // namespace appsession
} // namespace core
} // namespace firebolt
