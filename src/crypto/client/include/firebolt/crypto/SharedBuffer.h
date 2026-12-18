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

#include "Export.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace firebolt {
namespace crypto {

/**
 * @brief Handle to a gateway-allocated POSIX shared memory buffer.
 *
 * Obtained from IFireboltCrypto::allocateSharedBuffer(). Exposes the mapped
 * memory via data()/size() so the caller can write input and read output at
 * the offsets returned by crypto operations. The adapter layer extracts
 * bufferId() (the proto buffer_id) and name() (the POSIX shm name) when
 * building requests.
 *
 * Closing the handle (explicitly via close() or implicitly when the last
 * copy is destroyed) does not release the gateway buffer; call
 * IFireboltCrypto::releaseSharedBuffer() with bufferId() to free it.
 *
 * Copies share the same underlying mapping: closing one copy closes them all.
 *
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API SharedBuffer {
public:
    SharedBuffer() = default;
    SharedBuffer(const SharedBuffer& other);
    SharedBuffer& operator=(const SharedBuffer& other);
    SharedBuffer(SharedBuffer&& other) noexcept;
    SharedBuffer& operator=(SharedBuffer&& other) noexcept;
    ~SharedBuffer();

    /**
     * @brief Opens an existing POSIX shared memory segment by name.
     * @param shmName POSIX shared memory name (from the gateway).
     * @return true on success.
     */
    bool open(const std::string& shmName);

    /**
     * @brief Maps the opened segment into the process address space.
     * @return true on success.
     */
    bool map();

    /**
     * @brief Pointer to the mapped buffer memory.
     * @return Pointer to the mapped memory, or nullptr if not mapped.
     */
    uint8_t* data();

    /**
     * @brief Actual buffer size in bytes.
     * @return Buffer size in bytes, or 0 if not opened.
     */
    size_t size() const;

    /**
     * @brief Wire identity of the buffer (proto buffer_id).
     * @return The buffer ID string.
     */
    const std::string& bufferId() const;

    /**
     * @brief POSIX shared memory name used with shm_open().
     * @return The shared memory name.
     */
    const std::string& name() const;

    /**
     * @brief Releases the local mapping and file descriptor.
     * Idempotent; safe to call on a closed or default-constructed buffer.
     * @retval true A segment was open and has been released.
     * @retval false The buffer was already closed.
     */
    bool close();

    /**
     * @brief true if the segment is open and mapped.
     * @return true when open and mapped, false otherwise.
     */
    bool isOpen() const;

    /**
     * @brief Attaches to a gateway-allocated buffer and opens/maps it.
     * Intended for materializing allocateSharedBuffer() results; regular
     * users should obtain buffers through the crypto interface.
     * @param bufferId Wire identity (proto buffer_id).
     * @param shmName POSIX shared memory name.
     * @param size Buffer size in bytes.
     */
    SharedBuffer(std::string bufferId, std::string shmName, uint32_t size);

private:
    class Impl;
    std::shared_ptr<Impl> m_impl;
};

} // namespace crypto
} // namespace firebolt
