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

#include "test_helpers.h"

#include "firebolt/common/FireboltObject.h"
#include "firebolt/core/Device.h"
#include "firebolt/core/VideoOutput.h"
#include "firebolt/core/Accessibility.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace test {

using common::FireboltObject;

TEST(UnitModels, HdrCapabilities_RoundTrip) {
    device::HdrCapabilities original;
    original.hdr10 = true;
    original.hdr10Plus = false;
    original.dolbyVision = true;
    original.hlg = false;

    FireboltObject object;
    original.write(object);

    device::HdrCapabilities parsed;
    parsed.read(object);

    EXPECT_EQ(parsed.hdr10, original.hdr10);
    EXPECT_EQ(parsed.hdr10Plus, original.hdr10Plus);
    EXPECT_EQ(parsed.dolbyVision, original.dolbyVision);
    EXPECT_EQ(parsed.hlg, original.hlg);
}

TEST(UnitModels, VideoResolution_RoundTrip) {
    videooutput::VideoResolution original;
    original.width = 3840;
    original.height = 2160;

    FireboltObject object;
    original.write(object);

    videooutput::VideoResolution parsed;
    parsed.read(object);

    EXPECT_EQ(parsed.width, original.width);
    EXPECT_EQ(parsed.height, original.height);
}

TEST(UnitModels, ClosedCaptionsSettings_RoundTrip) {
    accessibility::ClosedCaptionsSettings original;
    original.enabled = true;
    original.preferredLanguages = {"en", "es"};

    FireboltObject object;
    original.write(object);

    accessibility::ClosedCaptionsSettings parsed;
    parsed.read(object);

    EXPECT_EQ(parsed.enabled, original.enabled);
    EXPECT_EQ(parsed.preferredLanguages, original.preferredLanguages);
}

TEST(UnitModels, VoiceGuidanceSettings_RoundTrip) {
    accessibility::VoiceGuidanceSettings original;
    original.enabled = true;
    original.rate = 1.5;
    original.navigationHints = false;

    FireboltObject object;
    original.write(object);

    accessibility::VoiceGuidanceSettings parsed;
    parsed.read(object);

    EXPECT_EQ(parsed.enabled, original.enabled);
    EXPECT_DOUBLE_EQ(parsed.rate, original.rate);
    EXPECT_EQ(parsed.navigationHints, original.navigationHints);
}

TEST(UnitModels, ReadMissingFieldsKeepsDefaults) {
    FireboltObject object;
    object.set("hdr10", true);

    device::HdrCapabilities parsed{};
    parsed.read(object);

    EXPECT_TRUE(parsed.hdr10);
    EXPECT_FALSE(parsed.hdr10Plus);
    EXPECT_FALSE(parsed.dolbyVision);
    EXPECT_FALSE(parsed.hlg);
}

} // namespace test
} // namespace core
} // namespace firebolt
