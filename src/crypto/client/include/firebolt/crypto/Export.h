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

// Symbol visibility for the firebolt-crypto-client shared library.
// The library is built with -fvisibility=hidden (or equivalent); only symbols
// marked FIREBOLT_CRYPTO_API are part of the public ABI.

#if defined(_WIN32)
#  if defined(FIREBOLT_CRYPTO_BUILDING)
#    define FIREBOLT_CRYPTO_API __declspec(dllexport)
#  else
#    define FIREBOLT_CRYPTO_API __declspec(dllimport)
#  endif
#elif defined(__GNUC__) || defined(__clang__)
// Always request default visibility, even for consumers: a caller that
// compiles with -fvisibility=hidden must still emit visible type
// information, or dynamic_cast across the boundary fails (ABI rule CPP29).
#  define FIREBOLT_CRYPTO_API __attribute__((visibility("default")))
#else
#  define FIREBOLT_CRYPTO_API
#endif
