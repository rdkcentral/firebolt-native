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

#include "firebolt/crypto/CryptoOperation.h"

#include "OperationImpl.h"

namespace firebolt {
namespace crypto {

#define FIREBOLT_DEFINE_TYPED_THEN(OpName, ResultT, CallbackT)                  \
void OpName::Then(CallbackT callback) {                                        \
    auto impl = std::dynamic_pointer_cast<                                     \
        TypedOperationImpl<ResultT, CallbackT>>(m_impl);                       \
    if (impl) impl->setThen(std::move(callback));                              \
}

FIREBOLT_DEFINE_TYPED_THEN(LoadKeyOperation, LoadKeyResult,
                           std::function<void(const LoadKeyResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(KeyExistsOperation, KeyExistsResult,
                           std::function<void(const KeyExistsResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(UnloadKeyOperation, VoidResult, std::function<void()>)
FIREBOLT_DEFINE_TYPED_THEN(FlushKeysOperation, VoidResult, std::function<void()>)
FIREBOLT_DEFINE_TYPED_THEN(GenerateKeyPairOperation, GenerateKeyPairResult,
                           std::function<void(const GenerateKeyPairResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(DeriveSessionKeysOperation, DeriveSessionKeysResult,
                           std::function<void(const DeriveSessionKeysResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(GenerateKeyOperation, GenerateKeyResult,
                           std::function<void(const GenerateKeyResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(GetKeyInfoOperation, GetKeyInfoResult,
                           std::function<void(const GetKeyInfoResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(ImportKeyOperation, ImportKeyResult,
                           std::function<void(const ImportKeyResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(ExportKeyOperation, ExportKeyResult,
                           std::function<void(const ExportKeyResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(GenerateRandomOperation, GenerateRandomResult,
                           std::function<void(const GenerateRandomResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(SignOperation, SignResult,
                           std::function<void(const SignResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(VerifyOperation, bool, std::function<void(bool)>)
FIREBOLT_DEFINE_TYPED_THEN(EncryptOperation, EncryptResult,
                           std::function<void(const EncryptResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(DecryptOperation, DecryptResult,
                           std::function<void(const DecryptResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(AllocateSharedBufferOperation, AllocateSharedBufferResult,
                           std::function<void(const AllocateSharedBufferResult&)>)
FIREBOLT_DEFINE_TYPED_THEN(ReleaseSharedBufferOperation, VoidResult,
                           std::function<void()>)

#undef FIREBOLT_DEFINE_TYPED_THEN

} // namespace crypto
} // namespace firebolt
