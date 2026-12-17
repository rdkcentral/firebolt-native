# Pimpl Pattern for ABI Compatibility

**Requirement**: *Pimpl Pattern for ABI Compatibility* — public headers must
not expose implementation details that could break ABI across releases.

## Why

Any change to a class's data members changes its size and layout. If a public
header exposes those members, every consumer must recompile — and worse, a
mismatched binary breaks silently. Pimpl moves all of that behind a single
pointer whose target type is invisible to consumers.

## Structure

```
include/firebolt/crypto/
├── CryptoClient.h            # public: declarations only
└── v1/
    ├── IFireboltCrypto.h     # public interface
    └── ...

src/crypto/client/
├── CryptoClient.cpp          # public class + Impl definition
└── CryptoClientImpl.h        # private: internal members
```

## Public Header

```cpp
// include/firebolt/crypto/CryptoClient.h
#pragma once

#include <memory>

namespace firebolt::crypto {

class IFireboltBufferTransport;   // forward declaration only
namespace v1 { class IFireboltCrypto; }

class CryptoClient {
public:
    explicit CryptoClient(std::shared_ptr<IFireboltBufferTransport> transport);
    ~CryptoClient();                       // out-of-line: Impl must be complete

    CryptoClient(const CryptoClient&) = delete;
    CryptoClient& operator=(const CryptoClient&) = delete;

    // Cached; invalid once this client is destroyed.
    std::shared_ptr<v1::IFireboltCrypto> getCryptoInterface();

private:
    class Impl;                            // incomplete type — ABI stable
    std::unique_ptr<Impl> m_impl;
    std::weak_ptr<v1::IFireboltCrypto> m_v1Interface;
};

} // namespace firebolt::crypto
```

## Private Implementation

```cpp
// src/crypto/client/CryptoClientImpl.h  (never installed)
#pragma once

#include "firebolt/crypto/CryptoClient.h"
#include "firebolt/IFireboltBufferTransport.h"
#include "firebolt/crypto/v1/IFireboltCrypto.h"

namespace firebolt::crypto {

class CryptoClient::Impl {
public:
    explicit Impl(std::shared_ptr<IFireboltBufferTransport> transport);

    std::shared_ptr<v1::IFireboltCrypto> cryptoInterface();

private:
    std::shared_ptr<IFireboltBufferTransport> m_transport;
    std::shared_ptr<v1::IFireboltCrypto> m_interface;
    // ... anything else; consumers never see this header
};

} // namespace firebolt::crypto
```

## Implementation File

```cpp
// src/crypto/client/CryptoClient.cpp
#include "CryptoClientImpl.h"

namespace firebolt::crypto {

CryptoClient::CryptoClient(std::shared_ptr<IFireboltBufferTransport> transport)
    : m_impl(std::make_unique<Impl>(std::move(transport))) {}

CryptoClient::~CryptoClient() = default;   // Impl complete here → safe

std::shared_ptr<v1::IFireboltCrypto> CryptoClient::getCryptoInterface() {
    if (auto cached = m_v1Interface.lock())
        return cached;
    auto iface = m_impl->cryptoInterface();
    m_v1Interface = iface;
    return iface;
}

} // namespace firebolt::crypto
```

## Rules

- The destructor **must** be defined in the `.cpp` where `Impl` is complete —
  otherwise `unique_ptr<Impl>` can't be destroyed.
- No private headers, protobuf types, or transport details in public headers.
- `m_impl` is the only data member — adding members later changes nothing ABI-wise.
