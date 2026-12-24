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

#include <string>
#include <cstdint>
#include <vector>
#include <memory>

namespace firebolt {
namespace common {

/**
 * @brief JSON utility class that abstracts the JSON library from generated models
 *
 * Internally uses a JSON library implementation but provides a type-safe interface that can
 * be switched to a different JSON library implementation in the future.
 * Uses Pimpl pattern to hide implementation details for ABI stability.
 * No templates at library boundary for ABI compatibility.
 */
class FireboltObject {
public:
    FireboltObject();
    ~FireboltObject();

    // Disable copy
    FireboltObject(const FireboltObject&) = delete;
    FireboltObject& operator=(const FireboltObject&) = delete;

    // Enable move
    FireboltObject(FireboltObject&&) noexcept;
    FireboltObject& operator=(FireboltObject&&) noexcept;

    // Set overloads
    void set(const std::string& name, const std::string& value);
    void set(const std::string& name, const char* value);
    void set(const std::string& name, int32_t value);
    void set(const std::string& name, uint32_t value);
    void set(const std::string& name, int64_t value);
    void set(const std::string& name, uint64_t value);
    void set(const std::string& name, bool value);
    void set(const std::string& name, double value);
    void set(const std::string& name, const std::vector<std::string>& value);

    // Get overloads
    std::string get(const std::string& name) const;
    int32_t getInt32(const std::string& name) const;
    uint32_t getUint32(const std::string& name) const;
    int64_t getInt64(const std::string& name) const;
    uint64_t getUint64(const std::string& name) const;
    bool getBool(const std::string& name) const;
    double getDouble(const std::string& name) const;
    std::vector<std::string> getStringVector(const std::string& name) const;

    // Convenience method for int (maps to int32_t)
    int getInt(const std::string& name) const;

    /**
     * @brief Converts the object to a JSON string
     * @return JSON string representation
     */
    std::string toString() const;

    /**
     * @brief Populates the object from a JSON string
     * @param payload JSON string to parse
     */
    void fromString(const std::string& payload);

    /**
     * @brief Checks whether a field exists in the object
     * @param name Field name
     * @return true if the field is present
     */
    bool has(const std::string& name) const;

    /**
     * @brief Gets a nested object field
     * @param name Field name
     * @return FireboltObject wrapping the nested value
     */
    FireboltObject getObject(const std::string& name) const;

    /**
     * @brief Sets a nested object field
     * @param name Field name
     * @param value FireboltObject to set as the nested value
     */
    void setObject(const std::string& name, const FireboltObject& value);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace common
} // namespace firebolt
