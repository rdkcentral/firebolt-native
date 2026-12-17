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

// Internal protobuf adapter. Not part of the public API: converts between the
// public C++ types (firebolt::crypto) and the generated crypto.proto messages
// (global namespace, from crypto.pb.h).

#include "firebolt/crypto/Errors.h"
#include "firebolt/crypto/SharedBuffer.h"
#include "firebolt/crypto/Types.h"

#include "crypto.pb.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace firebolt {
namespace crypto {
namespace adapter {

/**
 * @brief Internal adapter-only region type; mirrors proto BufferRegion.
 * Not exposed in the public API — public requests use flat offset/length
 * fields that the adapter packs into proto BufferRegion messages.
 */
struct BufferRegion {
    uint32_t offset = 0;
    uint32_t length = 0;
};

// ---------------------------------------------------------------------------
// Request conversions (C++ API types -> ::CryptoRequest on the wire)
// ---------------------------------------------------------------------------

::CryptoRequest toProto(const LoadKeyRequest& request);
::CryptoRequest toProto(const KeyExistsRequest& request);
::CryptoRequest toProtoUnloadKey(uint32_t keyId);
::CryptoRequest toProtoFlushKeys();
::CryptoRequest toProto(const GenerateKeyPairRequest& request);
::CryptoRequest toProto(const DeriveSessionKeysRequest& request);
::CryptoRequest toProto(const GenerateKeyRequest& request);
::CryptoRequest toProtoGetKeyInfo(uint32_t keyId);
::CryptoRequest toProto(const ImportKeyRequest& request);
::CryptoRequest toProtoExportKey(uint32_t keyId, std::optional<ImportExportType> type);
::CryptoRequest toProtoGenerateRandom(uint32_t numOfBytes);
::CryptoRequest toProto(const SignRequest& request);
::CryptoRequest toProto(const VerifyRequest& request);
::CryptoRequest toProto(const EncryptRequest& request);
::CryptoRequest toProto(const DecryptRequest& request);
::CryptoRequest toProtoAllocateSharedBuffer(uint32_t requestedSize);
::CryptoRequest toProtoReleaseSharedBuffer(const std::string& bufferId);

// ---------------------------------------------------------------------------
// Response conversions (::CryptoResponse payload -> C++ result types)
// ---------------------------------------------------------------------------

LoadKeyResult fromProto(const ::LoadKeyResponse& response);
KeyExistsResult fromProto(const ::KeyExistsResponse& response);
GenerateKeyPairResult fromProto(const ::GenerateKeyPairResponse& response);
DeriveSessionKeysResult fromProto(const ::DeriveSessionKeysResponse& response);
GenerateKeyResult fromProto(const ::GenerateKeyResponse& response);
GetKeyInfoResult fromProto(const ::GetKeyInfoResponse& response);
ImportKeyResult fromProto(const ::ImportKeyResponse& response);
ExportKeyResult fromProto(const ::ExportKeyResponse& response);
GenerateRandomResult fromProto(const ::GenerateRandomResponse& response);
SignResult fromProto(const ::SignResponse& response);
bool fromProto(const ::VerifyResponse& response);
EncryptResult fromProto(const ::EncryptResponse& response);
DecryptResult fromProto(const ::DecryptResponse& response);
AllocateSharedBufferResult fromProto(const ::AllocateSharedBufferResponse& response);

/**
 * @brief Returns the serialized bytes of whichever payload oneof member is
 * set on the response. Used to implement CryptoOperation::get().
 */
std::vector<uint8_t> responsePayloadBytes(const ::CryptoResponse& response);

// ---------------------------------------------------------------------------
// Error conversions (values match crypto.proto exactly -> static_cast)
// ---------------------------------------------------------------------------

CryptoError fromProto(::CryptoError error);
::CryptoError toProto(CryptoError error);

} // namespace adapter
} // namespace crypto
} // namespace firebolt
