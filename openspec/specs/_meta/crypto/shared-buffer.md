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
        └── ~SharedBuffer()                 client munmap/close (RAII)
```

## Class Shape

```cpp
// include/firebolt/crypto/v1/SharedBuffer.h
namespace firebolt::crypto::v1 {

class SharedBuffer {
public:
    SharedBuffer() = default;
    ~SharedBuffer();                    // auto-close if still open (RAII)

    SharedBuffer(const SharedBuffer&) = delete;
    SharedBuffer& operator=(const SharedBuffer&) = delete;

    bool open(const std::string& shmName);   // shm_open + mmap
    bool map();

    uint8_t* data();                    // mapped memory base
    size_t size() const;

    const std::string& bufferId() const; // proto buffer_id (wire identity)
    const std::string& name() const;     // POSIX shm name

    void close();                       // manual: munmap + close fd
    bool isOpen() const;

private:
    int m_fd = -1;
    uint8_t* m_mappedData = nullptr;
    size_t m_size = 0;
    std::string m_bufferId;
    std::string m_shmName;
    bool m_closed = false;
};

} // namespace firebolt::crypto::v1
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
- `SharedBuffer` is move-only — copying would double-`munmap`.
- `releaseSharedBuffer` frees the **gateway** allocation; `close()`/`~` only
  releases the **local** mapping. Both are needed for full cleanup.
