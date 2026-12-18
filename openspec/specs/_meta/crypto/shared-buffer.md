# Shared Buffer Management

**Requirement**: *Shared Buffer Management with Manual and RAII Support* —
callers manage POSIX shared memory for large transfers; both explicit `close()`
and destructor cleanup are required.

## Why

Crypto payloads (sign inputs, encrypt/decrypt data) can be large. Sending them
over the UDS socket wastes copies and hits socket buffer limits. The gateway
allocates a POSIX shared-memory segment; the client maps it and the gateway
reads/writes the same pages — zero-copy on both sides.

The wire protocol references the buffer by `buffer_id` (proto
`SignRequest.buffer_id`, etc.). The `SharedBuffer` object carries that ID so
callers never handle it directly.

## Lifecycle

```
allocateSharedBuffer(size)          gateway allocates shm, returns
        │                           {buffer_id, name, size}
        ▼
SharedBuffer object                 client shm_open(name) + mmap()
        │
        ├── caller writes input via data()[offset..offset+length]
        ├── crypto->sign(buffer, ...)   adapter fills proto buffer_id
        ├── caller reads output via data()[outputOffset..]
        │
        ├── releaseSharedBuffer(bufferId)   gateway frees shm
        └── ~SharedBuffer()                 last copy: client munmap/close (RAII)
```

## Class Shape

```cpp
// include/firebolt/crypto/SharedBuffer.h
namespace firebolt::crypto {

class SharedBuffer {
public:
    SharedBuffer() = default;
    ~SharedBuffer();                    // auto-close when the last copy dies (RAII)

    // Copies share one underlying mapping (shared ownership): copying does
    // not double-munmap — cleanup runs when the last copy is destroyed,
    // and close() on any copy closes the mapping for all copies.
    SharedBuffer(const SharedBuffer&);
    SharedBuffer& operator=(const SharedBuffer&);
    SharedBuffer(SharedBuffer&&) noexcept;
    SharedBuffer& operator=(SharedBuffer&&) noexcept;

    bool open(const std::string& shmName);   // shm_open + mmap
    bool map();

    uint8_t* data();                    // mapped memory base
    size_t size() const;

    const std::string& bufferId() const; // proto buffer_id (wire identity)
    const std::string& name() const;     // POSIX shm name

    bool close();                       // manual: munmap + close fd (all copies)
    bool isOpen() const;

private:
    class Impl;                         // pimpl: fd, mapping, ids, closed flag
    std::shared_ptr<Impl> m_impl;       // shared by every copy of the handle
};

} // namespace firebolt::crypto
```

## Usage

```cpp
// 1. Allocate — returns a ready-to-use SharedBuffer
auto bufOp = crypto->allocateSharedBuffer(1 << 20);
SharedBuffer buf = bufOp.getResult();       // or via Then()

// 2. Write input into shared memory
std::memcpy(buf.data() + inputOffset, payload.data(), payload.size());

// 3. Crypto op takes the SharedBuffer object directly —
//    the adapter extracts bufferId() for the proto request
auto signOp = crypto->sign({
    .buffer           = buf,
    .algorithm        = SignatureAlgorithm::HMAC,
    .key_id           = keyId,
    .digest_algorithm = DigestAlgorithm::SHA256,
    .input_data_offset = inputOffset,
    .input_data_length = payload.size(),
});

// 4. Read output
const uint8_t* sig = buf.data() + result.output_data_offset;

// 5. Release on the gateway, close locally (or let RAII handle it)
crypto->releaseSharedBuffer(buf.bufferId());
buf.close();                                // optional — dtor would do it
```

## Rules

- `close()` must be idempotent; operations on a closed buffer fail cleanly.
- The destructor must release `mmap`/`fd` even if `close()` was never called.
- `SharedBuffer` has **shared ownership**: copies share one `Impl` (one
  `mmap`, one fd). Copying is safe — there is no double-`munmap` because
  cleanup runs when the last copy is destroyed. Calling `close()` on any
  copy releases the mapping for every copy (verified by the
  `CopiesShareMapping` test).
- `releaseSharedBuffer` frees the **gateway** allocation; `close()`/`~` only
  releases the **local** mapping. Both are needed for full cleanup.
