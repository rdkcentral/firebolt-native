---
module: Crypto
version: "9.0"
platform: native
stability: stable
description: |
  Provides cryptographic operations for secure key management, signing, verification,
  encryption, decryption, and random number generation. Uses shared memory for
  large data transfers to avoid socket buffering overhead.

  Obtain the interface via CryptoClient::getCryptoInterfaceV1(). All operations
  are asynchronous: results arrive via Then()/OnError() callbacks, or callers
  may block with get(timeoutMs) and inspect getError(). Large data is exchanged
  through SharedBuffer regions: allocateSharedBuffer returns an opened, mapped
  buffer; write inputs via data() and pass offset/length pairs in requests,
  read outputs at the offsets returned in results, then call
  releaseSharedBuffer(bufferId) and close() the SharedBuffer when done.

actions:
  - name: loadKey
    description: Load a pre-provisioned key into the secure environment.
    since: "9.0.0"
    params:
      - name: keyName
        type: string
        required: true
        description: Key name/locator for the pre-provisioned key
      - name: provisionType
        type: ProvisionType
        required: false
        description: Type of key provisioning (optional)
    result:
      type: unsigned
      description: Key ID for subsequent operations
    examples:
      - description: Load a pre-provisioned key
        params:
          keyName: "key-locator-123"
          provisionType: "PRE_PROVISIONED_GLOBAL"
        result: 1

  - name: keyExists
    description: Check if a key exists in the secure environment.
    since: "9.0.0"
    params:
      - name: keyName
        type: string
        required: true
        description: Key name/locator for the key to check
    result:
      type: object
      properties:
        - name: exists
          type: bool
          description: Whether the key exists
        - name: keyId
          type: unsigned
          description: Key ID if key exists
    examples:
      - description: Check if key exists
        params:
          keyName: "key-locator-123"
        result:
          exists: true
          keyId: 1

  - name: unloadKey
    description: Unload a key from the secure environment.
    since: "9.0.0"
    params:
      - name: keyId
        type: unsigned
        required: true
        description: Key ID to unload
    result: null
    examples:
      - description: Unload a key
        params:
          keyId: 1
        result: null

  - name: flushKeys
    description: Flush all keys from the secure environment.
    since: "9.0.0"
    params: []
    result: null
    examples:
      - description: Flush all keys
        params: []
        result: null

  - name: generateKeyPair
    description: Generate a key pair (e.g., for Diffie-Hellman).
    since: "9.0.0"
    params:
      - name: algorithm
        type: KeyPairAlgorithm
        required: false
        description: Algorithm for key pair generation (optional; proto enum defaults to UNSPECIFIED when unset)
      - name: parameters
        type: object
        required: false
        description: Algorithm-specific parameters (optional; mirrors proto oneof)
        properties:
          - name: authDh
            type: object
            description: Parameters for AUTH_DH key pair generation
            properties:
              - name: primeP
                type: bytes
                description: DH prime modulus, list of bytes ordered most-significant first
              - name: generatorG
                type: unsigned
                description: DH generator
    result:
      type: object
      properties:
        - name: privateKeyId
          type: unsigned
          description: Private key ID
        - name: publicKeyId
          type: unsigned
          description: Public key ID
    examples:
      - description: Generate AUTH_DH key pair
        params:
          algorithm: "AUTH_DH"
          parameters:
            authDh:
              primeP: "base64-encoded-prime"
              generatorG: 2
        result:
          privateKeyId: 1
          publicKeyId: 2

  - name: generateKey
    description: Generate a symmetric key.
    since: "9.0.0"
    params:
      - name: keyParam
        type: GenerateKeyAlgorithm
        required: true
        description: Algorithm for key generation
      - name: keyUsage
        type: array
        items:
          type: KeyUsage
        required: false
        description: Allowed key usages (optional; if omitted, platform assumes all usages for the keyParam)
    result:
      type: unsigned
      description: Generated key ID
    examples:
      - description: Generate AES-256 key
        params:
          keyParam: "AES256"
          keyUsage: ["ENCRYPT", "DECRYPT"]
        result: 1

  - name: deriveSessionKeys
    description: Derive session keys from a key pair for secure communication.
    since: "9.0.0"
    params:
      - name: algorithm
        type: KeyPairAlgorithm
        required: true
        description: Key pair algorithm (e.g., AUTH_DH)
      - name: privateKeyId
        type: unsigned
        required: true
        description: Private key ID from generateKeyPair
      - name: peerPublicKeyId
        type: unsigned
        required: true
        description: Peer's public key ID
      - name: derivationKeyId
        type: unsigned
        required: true
        description: Key ID used for derivation
    result:
      type: object
      properties:
        - name: encryptionKeyId
          type: unsigned
          description: Derived encryption key ID
        - name: hmacKeyId
          type: unsigned
          description: Derived HMAC key ID
        - name: wrappingKeyId
          type: unsigned
          description: Derived wrapping key ID
    examples:
      - description: Derive session keys
        params:
          algorithm: "AUTH_DH"
          privateKeyId: 1
          peerPublicKeyId: 2
          derivationKeyId: 3
        result:
          encryptionKeyId: 4
          hmacKeyId: 5
          wrappingKeyId: 6

  - name: getKeyInfo
    description: Get information about a key.
    since: "9.0.0"
    params:
      - name: keyId
        type: unsigned
        required: true
        description: Key ID to query
    result:
      type: object
      properties:
        - name: keyType
          type: KeyType
          description: Type of key
        - name: keyUsage
          type: array
          items:
            type: KeyUsage
          description: Allowed key usages
        - name: keyAlgorithm
          type: KeyAlgorithm
          description: Key algorithm
    examples:
      - description: Get key info
        params:
          keyId: 1
        result:
          keyType: "SYMMETRIC"
          keyUsage: ["ENCRYPT", "DECRYPT"]
          keyAlgorithm: "AES_CBC"

  - name: importKey
    description: Import a key from a blob.
    since: "9.0.0"
    params:
      - name: keyType
        type: KeyType
        required: true
        description: Type of key to import
      - name: importExportType
        type: ImportExportType
        required: false
        description: Import/export type (protected or clear); optional per proto, gateway applies default when unset
      - name: keyBlob
        type: bytes
        required: true
        description: Key blob to import
    result:
      type: unsigned
      description: Imported key ID
    examples:
      - description: Import a key
        params:
          keyType: "SYMMETRIC"
          importExportType: "PROTECTED"
          keyBlob: "base64-encoded-key"
        result: 1

  - name: exportKey
    description: Export a key as a blob.
    since: "9.0.0"
    params:
      - name: keyId
        type: unsigned
        required: true
        description: Key ID to export
      - name: importExportType
        type: ImportExportType
        required: false
        description: Import/export type (protected or clear); optional per proto, gateway applies default when unset
    result:
      type: bytes
      description: Exported key blob
    examples:
      - description: Export a key
        params:
          keyId: 1
          importExportType: "PROTECTED"
        result: "base64-encoded-key"

  - name: generateRandom
    description: Generate cryptographically secure random bytes.
    since: "9.0.0"
    params:
      - name: numOfBytes
        type: unsigned
        required: true
        description: Number of random bytes to generate
    result:
      type: bytes
      description: Random bytes
    examples:
      - description: Generate 32 random bytes
        params:
          numOfBytes: 32
        result: "base64-encoded-random"

  - name: sign
    description: Sign data using HMAC.
    since: "9.0.0"
    params:
      - name: buffer
        type: SharedBuffer
        required: true
        description: Shared buffer containing input data; signature is written into it
      - name: algorithm
        type: SignatureAlgorithm
        required: true
        description: Signature algorithm (HMAC)
      - name: keyId
        type: unsigned
        required: true
        description: Key ID for signing
      - name: digestAlgorithm
        type: DigestAlgorithm
        required: true
        description: Digest algorithm (SHA256)
      - name: inputDataOffset
        type: unsigned
        required: true
        description: Offset in shared buffer containing data to sign
      - name: inputDataLength
        type: unsigned
        required: true
        description: Length of data to sign
    result:
      type: object
      properties:
        - name: outputDataOffset
          type: unsigned
          description: Offset in buffer containing signature
        - name: outputDataLength
          type: unsigned
          description: Length of signature
    examples:
      - description: Sign data
        params:
          buffer: "<SharedBuffer buffer-123>"
          algorithm: "HMAC"
          keyId: 1
          digestAlgorithm: "SHA256"
          inputDataOffset: 0
          inputDataLength: 1024
        result:
          outputDataOffset: 2048
          outputDataLength: 32

  - name: verify
    description: Verify a signature using HMAC.
    since: "9.0.0"
    params:
      - name: buffer
        type: SharedBuffer
        required: true
        description: Shared buffer containing data and expected signature
      - name: algorithm
        type: SignatureAlgorithm
        required: true
        description: Signature algorithm (HMAC)
      - name: keyId
        type: unsigned
        required: true
        description: Key ID for verification
      - name: digestAlgorithm
        type: DigestAlgorithm
        required: true
        description: Digest algorithm (SHA256)
      - name: inputDataOffset
        type: unsigned
        required: true
        description: Offset in shared buffer containing data to verify
      - name: inputDataLength
        type: unsigned
        required: true
        description: Length of data to verify
      - name: expectedSignatureOffset
        type: unsigned
        required: true
        description: Offset in buffer containing expected signature
      - name: expectedSignatureLength
        type: unsigned
        required: true
        description: Length of expected signature
    result:
      type: bool
      description: Whether signature is valid
    examples:
      - description: Verify signature
        params:
          buffer: "<SharedBuffer buffer-123>"
          algorithm: "HMAC"
          keyId: 1
          digestAlgorithm: "SHA256"
          inputDataOffset: 0
          inputDataLength: 1024
          expectedSignatureOffset: 2048
          expectedSignatureLength: 32
        result: true

  - name: encrypt
    description: Encrypt data using AES-CBC.
    since: "9.0.0"
    params:
      - name: buffer
        type: SharedBuffer
        required: true
        description: Shared buffer containing input data; encrypted data is written into it
      - name: cipherAlgorithm
        type: CipherAlgorithm
        required: true
        description: Cipher algorithm (AES_CBC)
      - name: keyId
        type: unsigned
        required: true
        description: Key ID for encryption
      - name: initDataOffset
        type: unsigned
        required: false
        description: Offset in buffer containing initialization vector (optional)
      - name: initDataLength
        type: unsigned
        required: false
        description: Length of initialization vector (optional)
      - name: inputDataOffset
        type: unsigned
        required: true
        description: Offset in buffer containing data to encrypt
      - name: inputDataLength
        type: unsigned
        required: true
        description: Length of data to encrypt
    result:
      type: object
      properties:
        - name: encryptDataOffset
          type: unsigned
          description: Offset in buffer containing encrypted data
        - name: encryptDataLength
          type: unsigned
          description: Length of encrypted data
    examples:
      - description: Encrypt data
        params:
          buffer: "<SharedBuffer buffer-123>"
          cipherAlgorithm: "AES_CBC"
          keyId: 1
          initDataOffset: 0
          initDataLength: 16
          inputDataOffset: 16
          inputDataLength: 1024
        result:
          encryptDataOffset: 2048
          encryptDataLength: 1040

  - name: decrypt
    description: Decrypt data using AES-CBC.
    since: "9.0.0"
    params:
      - name: buffer
        type: SharedBuffer
        required: true
        description: Shared buffer containing encrypted data; decrypted data is written into it
      - name: algorithm
        type: CipherAlgorithm
        required: true
        description: Cipher algorithm (AES_CBC)
      - name: keyId
        type: unsigned
        required: true
        description: Key ID for decryption
      - name: initDataOffset
        type: unsigned
        required: true
        description: Offset in buffer containing initialization vector
      - name: initDataLength
        type: unsigned
        required: true
        description: Length of initialization vector
      - name: encryptDataOffset
        type: unsigned
        required: true
        description: Offset in buffer containing encrypted data
      - name: encryptDataLength
        type: unsigned
        required: true
        description: Length of encrypted data
    result:
      type: object
      properties:
        - name: outputDataOffset
          type: unsigned
          description: Offset in buffer containing decrypted data
        - name: outputDataLength
          type: unsigned
          description: Length of decrypted data
    examples:
      - description: Decrypt data
        params:
          buffer: "<SharedBuffer buffer-123>"
          algorithm: "AES_CBC"
          keyId: 1
          initDataOffset: 0
          initDataLength: 16
          encryptDataOffset: 16
          encryptDataLength: 1040
        result:
          outputDataOffset: 2048
          outputDataLength: 1024

  - name: allocateSharedBuffer
    description: Allocate a shared memory buffer for large data transfers.
    since: "9.0.0"
    params:
      - name: requestedSize
        type: unsigned
        required: true
        description: Requested buffer size in bytes
    result:
      type: SharedBuffer
      description: Shared buffer handle for use with crypto operations
    examples:
      - description: Allocate shared buffer
        params:
          requestedSize: 1048576
        result: "<SharedBuffer buffer-123 size=1048576>"

  - name: releaseSharedBuffer
    description: Release a shared memory buffer.
    since: "9.0.0"
    params:
      - name: bufferId
        type: string
        required: true
        description: Buffer ID to release
    result: null
    examples:
      - description: Release shared buffer
        params:
          bufferId: "buffer-123"
        result: null

types:
  - name: ProvisionType
    kind: enum
    description: Type of key provisioning.
    values:
      - id: "UNSPECIFIED"
        description: Unspecified provision type
      - id: "PRE_PROVISIONED_GLOBAL"
        description: Pre-provisioned global key

  - name: SignatureAlgorithm
    kind: enum
    description: Signature algorithm.
    values:
      - id: "UNSPECIFIED"
        description: Unspecified algorithm
      - id: "HMAC"
        description: HMAC signature algorithm

  - name: DigestAlgorithm
    kind: enum
    description: Digest algorithm.
    values:
      - id: "UNSPECIFIED"
        description: Unspecified algorithm
      - id: "SHA256"
        description: SHA-256 digest algorithm

  - name: KeyPairAlgorithm
    kind: enum
    description: Key pair generation algorithm.
    values:
      - id: "UNSPECIFIED"
        description: Unspecified algorithm
      - id: "AUTH_DH"
        description: Authentication Diffie-Hellman algorithm

  - name: KeyType
    kind: enum
    description: Type of cryptographic key.
    values:
      - id: "UNSPECIFIED"
        description: Unspecified key type
      - id: "PUBLIC"
        description: Public key
      - id: "PRIVATE"
        description: Private key
      - id: "SYMMETRIC"
        description: Symmetric key

  - name: KeyUsage
    kind: enum
    description: Key usage permissions.
    values:
      - id: "UNSPECIFIED"
        description: Unspecified usage
      - id: "ENCRYPT"
        description: Key can be used for encryption
      - id: "DECRYPT"
        description: Key can be used for decryption
      - id: "SIGN"
        description: Key can be used for signing
      - id: "VERIFY"
        description: Key can be used for verification
      - id: "DERIVE"
        description: Key can be used for key derivation
      - id: "WRAP"
        description: Key can be used for key wrapping
      - id: "UNWRAP"
        description: Key can be used for key unwrapping

  - name: KeyAlgorithm
    kind: enum
    description: Key algorithm.
    values:
      - id: "UNSPECIFIED"
        description: Unspecified algorithm
      - id: "AES_CBC"
        description: AES in CBC mode
      - id: "AES_CTR"
        description: AES in CTR mode
      - id: "SHA256"
        description: SHA-256 hash
      - id: "SHA384"
        description: SHA-384 hash
      - id: "SHA512"
        description: SHA-512 hash
      - id: "NFLXDH"
        description: Netflix Diffie-Hellman
      - id: "DH"
        description: Diffie-Hellman

  - name: GenerateKeyAlgorithm
    kind: enum
    description: Algorithm for generating symmetric keys.
    values:
      - id: "UNSPECIFIED"
        description: Unspecified algorithm
      - id: "AES128"
        description: AES-128 key
      - id: "AES256"
        description: AES-256 key
      - id: "HMAC128"
        description: HMAC-128 key
      - id: "HMAC160"
        description: HMAC-160 key
      - id: "HMAC256"
        description: HMAC-256 key

  - name: ImportExportType
    kind: enum
    description: Type of key import/export.
    values:
      - id: "UNSPECIFIED"
        description: Unspecified type
      - id: "PROTECTED"
        description: Protected (encrypted) key
      - id: "CLEAR"
        description: Clear (unencrypted) key

  - name: CipherAlgorithm
    kind: enum
    description: Cipher algorithm.
    values:
      - id: "UNSPECIFIED"
        description: Unspecified algorithm
      - id: "AES_CBC"
        description: AES in CBC mode

  - name: SharedBuffer
    kind: object
    description: |
      Handle to a gateway-allocated POSIX shared memory buffer, obtained from
      allocateSharedBuffer. Exposes the mapped memory via data()/size() so the
      caller can write input and read output at the offsets returned by crypto
      operations. Closing the handle (explicitly via close() or implicitly via
      destruction) does not release the gateway buffer; call releaseSharedBuffer
      with the bufferId to free it.
    properties:
      - name: bufferId
        type: string
        description: Buffer identifier used on the wire (proto buffer_id)
      - name: name
        type: string
        description: POSIX shared memory name for shm_open()
      - name: size
        type: unsigned
        description: Actual buffer size in bytes
    methods:
      - name: data
        description: Returns pointer to the mapped buffer memory
        result: pointer
      - name: close
        description: Unmaps and closes the shared memory handle
        result: null

  - name: CryptoError
    kind: enum
    description: |
      Crypto operation error codes. Values map 1:1 to the proto
      CRYPTO_ERROR_* enum and are passed through to the caller unchanged;
      the gateway is the authority on which error applies to each operation.
    values:
      - id: "NONE"
        description: No error
      - id: "AUTHENTICATION_FAILED"
        description: Authentication failed
      - id: "INVALID_PARAMETERS"
        description: Invalid parameters provided
      - id: "OPERATION_FAILED"
        description: Operation failed
      - id: "LOCATOR_NOT_AVAILABLE"
        description: Key locator not available
      - id: "INVALID_KEY_NAME"
        description: Invalid key name
      - id: "INVALID_KEY_TYPE"
        description: Invalid key type
      - id: "INVALID_KEY_ID"
        description: Invalid key ID
      - id: "INVALID_SESSION_STATE"
        description: Invalid session state
      - id: "INVALID_INIT_DATA"
        description: Invalid initialization data
      - id: "OVERSIZED_INPUT_DATA"
        description: Input data too large
      - id: "BUFFER_OVERFLOW"
        description: Buffer overflow
      - id: "KEY_PROVISION_ERROR"
        description: Key provisioning error
      - id: "SEALED_KEY_EXPORT_ERROR"
        description: Sealed key export error
---
