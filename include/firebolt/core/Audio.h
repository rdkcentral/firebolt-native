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
#include <firebolt/common/operations/UInt64Operation.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>
#include <firebolt/common/subscriptions/UInt64Subscription.h>

namespace firebolt {
namespace core {
namespace audio {

using common::FireboltObject;
using common::FireboltSubscription;
using common::BoolOperation;
using common::UInt64Operation;
using common::BoolSubscription;
using common::UInt64Subscription;

// Primitive type definition
using FireboltString = std::string;

class IAudio {
public:
    virtual ~IAudio() = default;

    virtual UInt64Operation GetVolume() = 0;

    virtual BoolOperation GetMute() = 0;

    virtual UInt64Subscription OnVolumeChanged(std::function<void(uint64_t, bool cancelled)> listener) = 0;

    virtual BoolSubscription OnMuteChanged(std::function<void(bool, bool cancelled)> listener) = 0;

};


class Audio : public IAudio {
public:
    explicit Audio(core::FireboltClient& client);

    ~Audio();

    UInt64Operation GetVolume() override;

    BoolOperation GetMute() override;

    UInt64Subscription OnVolumeChanged(std::function<void(uint64_t, bool cancelled)> listener) override;

    BoolSubscription OnMuteChanged(std::function<void(bool, bool cancelled)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


IAudio& GetAudioHandle(core::FireboltClient& client);

} // namespace audio
} // namespace core
} // namespace firebolt
