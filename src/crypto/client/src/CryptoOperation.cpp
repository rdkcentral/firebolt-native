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

// Out-of-line definitions of the CryptoOperation delegate overrides declared
// by FIREBOLT_CRYPTO_OPERATION_DELEGATES in the public header. Keeping them
// out of line preserves ABI stability: a change to the delegate bodies does
// not force callers to rebuild (ABI rule CPP11).
#define FIREBOLT_CRYPTO_OPERATION_DEFS(ClassName)                              \
bool ClassName::Then(                                                          \
    std::function<void(const uint8_t* data, size_t size)> callback) {          \
    /* Copy m_impl: the callback may run synchronously and release the last    \
       handle, which must not destroy the impl (and its payload) mid-call. */  \
    auto impl = m_impl;                                                        \
    if (!impl) return false;                                                   \
    impl->Then(std::move(callback));                                           \
    return true;                                                               \
}                                                                              \
bool ClassName::OnError(std::function<void(CryptoError error)> callback) {     \
    auto impl = m_impl;                                                        \
    if (!impl) return false;                                                   \
    impl->OnError(std::move(callback));                                        \
    return true;                                                               \
}                                                                              \
bool ClassName::get(uint8_t* outData, size_t* outSize, uint32_t timeoutMs) {    \
    /* Local copy also keeps the impl alive while get() blocks. */             \
    auto impl = m_impl;                                                        \
    return impl && impl->get(outData, outSize, timeoutMs);                     \
}                                                                              \
bool ClassName::isComplete() const {                                          \
    auto impl = m_impl;                                                        \
    return impl && impl->isComplete();                                         \
}                                                                              \
std::optional<CryptoError> ClassName::getError() const {                      \
    auto impl = m_impl;                                                        \
    if (!impl) return CryptoError::OPERATION_FAILED;                          \
    return impl->getError();                                                   \
}

FIREBOLT_CRYPTO_OPERATION_DEFS(LoadKeyOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(KeyExistsOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(UnloadKeyOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(FlushKeysOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(GenerateKeyPairOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(DeriveSessionKeysOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(GenerateKeyOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(GetKeyInfoOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(ImportKeyOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(ExportKeyOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(GenerateRandomOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(SignOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(VerifyOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(EncryptOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(DecryptOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(AllocateSharedBufferOperation)
FIREBOLT_CRYPTO_OPERATION_DEFS(ReleaseSharedBufferOperation)

#undef FIREBOLT_CRYPTO_OPERATION_DEFS

#define FIREBOLT_DEFINE_TYPED_THEN(OpName, ResultT, CallbackT)                  \
bool OpName::Then(CallbackT callback) {                                        \
    auto impl = std::dynamic_pointer_cast<                                     \
        TypedOperationImpl<ResultT, CallbackT>>(m_impl);                       \
    if (!impl) return false;                                                    \
    impl->setThen(std::move(callback));                                        \
    return true;                                                               \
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
