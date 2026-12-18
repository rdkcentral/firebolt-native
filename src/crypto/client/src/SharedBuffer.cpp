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

#include "firebolt/crypto/SharedBuffer.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace firebolt {
namespace crypto {

class SharedBuffer::Impl {
public:
    ~Impl() { release(); }

    bool open(const std::string& name) {
        if (fd >= 0) return false;
        int newFd = ::shm_open(name.c_str(), O_RDWR, 0);
        if (newFd < 0) return false;
        struct stat st {};
        if (::fstat(newFd, &st) != 0) {
            ::close(newFd);
            return false;
        }
        fd = newFd;
        shmName = name;
        size = static_cast<size_t>(st.st_size);
        closed = false;
        return true;
    }

    bool map() {
        if (fd < 0 || closed) return false;
        if (mapped != nullptr) return true;
        if (size == 0) return false;
        void* ptr = ::mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (ptr == MAP_FAILED) return false;
        mapped = static_cast<uint8_t*>(ptr);
        return true;
    }

    bool close() {
        bool wasOpen = fd >= 0 || mapped != nullptr;
        release();
        return wasOpen;
    }

    bool isOpen() const { return fd >= 0 && !closed; }

private:
    void release() {
        if (mapped != nullptr) {
            ::munmap(mapped, size);
            mapped = nullptr;
        }
        if (fd >= 0) {
            ::close(fd);
            fd = -1;
        }
        closed = true;
    }

    int fd = -1;
    uint8_t* mapped = nullptr;
    size_t size = 0;
    bool closed = false;
    std::string shmName;
    std::string bufferId;

    friend class SharedBuffer;
};

SharedBuffer::SharedBuffer(const SharedBuffer& other) = default;
SharedBuffer& SharedBuffer::operator=(const SharedBuffer& other) = default;
SharedBuffer::SharedBuffer(SharedBuffer&& other) noexcept = default;
SharedBuffer& SharedBuffer::operator=(SharedBuffer&& other) noexcept = default;
SharedBuffer::~SharedBuffer() = default;

SharedBuffer::SharedBuffer(std::string bufferId, std::string shmName, uint32_t size)
    : m_impl(std::make_shared<Impl>()) {
    m_impl->bufferId = std::move(bufferId);
    m_impl->shmName = std::move(shmName);
    m_impl->size = size;
    if (!m_impl->open(m_impl->shmName)) {
        m_impl->close();
        return;
    }
    // open() derives the size from fstat, which is the real object size. The
    // gateway-reported size may shrink the usable region but must never grow
    // it: mmap() past the object end succeeds, yet touching those pages
    // raises SIGBUS.
    if (size > m_impl->size) {
        m_impl->close();
        return;
    }
    m_impl->size = size;
    m_impl->map();
}

bool SharedBuffer::open(const std::string& shmName) {
    if (!m_impl) m_impl = std::make_shared<Impl>();
    return m_impl->open(shmName);
}

bool SharedBuffer::map() {
    return m_impl && m_impl->map();
}

uint8_t* SharedBuffer::data() {
    return (m_impl && m_impl->mapped) ? m_impl->mapped : nullptr;
}

size_t SharedBuffer::size() const {
    return (m_impl && m_impl->isOpen()) ? m_impl->size : 0;
}

const std::string& SharedBuffer::bufferId() const {
    static const std::string empty;
    return m_impl ? m_impl->bufferId : empty;
}

const std::string& SharedBuffer::name() const {
    static const std::string empty;
    return m_impl ? m_impl->shmName : empty;
}

bool SharedBuffer::close() {
    return m_impl && m_impl->close();
}

bool SharedBuffer::isOpen() const {
    // Public readiness requires a live mapping, not just a descriptor:
    // allocateSharedBuffer() callers rely on data() being usable.
    return m_impl && m_impl->isOpen() && m_impl->mapped != nullptr;
}

} // namespace crypto
} // namespace firebolt
