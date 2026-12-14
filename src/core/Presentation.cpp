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

#include "firebolt/core/Presentation.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace core {
namespace presentation {

using common::FireboltObject;





firebolt::core::presentation::Presentation::Presentation(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<bool> firebolt::core::presentation::Presentation::GetFocused()
{
    return m_client.Send<bool>("presentation.focused", FireboltObject{});
}

FireboltSubscription firebolt::core::presentation::Presentation::OnFocusedChanged(std::function<void(const bool&, bool cancelled)> listener)
{
    return m_client.Subscribe<bool>("presentation.onFocusedChanged", [listener](const bool& value, bool cancelled) {
        listener(value, cancelled);
    });
}

IPresentation& GetPresentationHandle(core::FireboltClient& client)
{
    return static_cast<IPresentation&>(client.GetInterface<Presentation>());
}


} // namespace presentation
} // namespace core
} // namespace firebolt
