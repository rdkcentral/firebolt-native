# Core Path

The core path sends JSON-RPC messages over a text transport (`IFireboltTextTransport`).
`FireboltClient` correlates responses and events by JSON-RPC `id`, and the generated
module interfaces (for example `lifecycle2::Lifecycle2`) expose the typed APIs on top of it.

## Usage

```cpp
#include <chrono>
#include <iostream>

#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Lifecycle2.h"
#include "firebolt/transport/ExampleTransport.h"

int main() {
    auto transport = std::make_shared<firebolt::transport::ExampleTransport>();
    firebolt::core::FireboltClient client(transport);
    auto& lifecycle = firebolt::core::lifecycle2::GetLifecycle2Handle(client);

    auto state = lifecycle.State().Get(std::chrono::milliseconds(500));
    std::cout << "state: " << state << "\n";

    auto subscription = lifecycle.OnStateChanged(
        [](const firebolt::core::lifecycle2::StateChangedEvent& event, bool cancelled) {
            if (!cancelled) {
                std::cout << "changed to: "
                          << firebolt::core::lifecycle2::LifecycleStateToString(event.newState)
                          << "\n";
            }
        });

    return 0;
}
```

`ExampleTransport` echoes each sent message back to the client, so the request above
returns a failure result. Use a transport connected to a real device to receive lifecycle
values.

## Linking

Link against `firebolt-core-client` and `firebolt-common`. The example transport is
`firebolt-example-transport`. Add `include/` to the include path.
