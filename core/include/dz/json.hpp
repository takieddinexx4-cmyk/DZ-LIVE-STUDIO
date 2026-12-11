// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace dz::core {

class JsonValue {
public:
    using Array = std::vector<JsonValue>;
    using Object = std::vector<std::pair<std::string, JsonValue>>;
    using Storage = std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;

    JsonValue() : value_(nullptr) {}
    JsonValue(std::nullptr_t) : value_(nullptr) {}
    JsonValue(bool v) : value_(v) {}
    JsonValue(double v) : value_(v) {}
    JsonValue(int v) : value_(static_cast<double>(v)) {}
    JsonValue(long long v) : value_(static_cast<double>(v)) {}
    JsonValue(std::size_t v) : value_(static_cast<double>(v)) {}
    JsonValue(const char* v) : value_(std::string(v ? v : "")) {}
    JsonValue(std::string v) : value_(std::move(v)) {}
    JsonValue(Array v) : value_(std::move(v)) {}
    JsonValue(Object v) : value_(std::move(v)) {}

    static JsonValue object() { return JsonValue(Object{}); }
    static JsonValue array() { return JsonValue(Array{}); }
    static std::optional<JsonValue> parse(std::string_view text);

    bool isNull() const { return std::holds_alternative<std::nullptr_t>(value_); }
    bool isBool() const { return std::holds_alternative<bool>(value_); }
    bool isNumber() const { return std::holds_alternative<double>(value_); }
    bool isString() const { return std::holds_alternative<std::string>(value_); }
    bool isArray() const { return std::holds_alternative<Array>(value_); }
    bool isObject() const { return std::holds_alternative<Object>(value_); }

    std::string asString(const std::string& fallback = {}) const {
        if (const auto* p = std::get_if<std::string>(&value_)) return *p;
        return fallback;
    }
    double asNumber(double fallback = 0.0) const {
        if (const auto* p = std::get_if<double>(&value_)) return *p;
        return fallback;
    }
    long long asInt(long long fallback = 0) const {
        if (const auto* p = std::get_if<double>(&value_)) return static_cast<long long>(*p);
        return fallback;
    }
    bool asBool(bool fallback = false) const {
        if (const auto* p = std::get_if<bool>(&value_)) return *p;
        return fallback;
    }
    const Array& asArray() const {
        static const Array empty;
        if (const auto* p = std::get_if<Array>(&value_)) return *p;
        return empty;
    }
    Array& asArrayMut() {
        if (!isArray()) value_ = Array{};
        return std::get<Array>(value_);
    }
    const Object& asObject() const {
        static const Object empty;
        if (const auto* p = std::get_if<Object>(&value_)) return *p;
        return empty;
    }
    Object& asObjectMut() {
        if (!isObject()) value_ = Object{};
        return std::get<Object>(value_);
    }

    const JsonValue* find(std::string_view key) const {
        if (!isObject()) return nullptr;
        for (const auto& [k, v] : std::get<Object>(value_)) {
            if (k == key) return &v;
        }
        return nullptr;
    }
    JsonValue* find(std::string_view key) {
        if (!isObject()) return nullptr;
        for (auto& [k, v] : std::get<Object>(value_)) {
            if (k == key) return &v;
        }
        return nullptr;
    }
    bool contains(std::string_view key) const { return find(key) != nullptr; }
    // Set (replace existing or append, preserving insertion order of first set).
    void set(std::string key, JsonValue value) {
        auto& obj = asObjectMut();
        for (auto& [k, v] : obj) {
            if (k == key) { v = std::move(value); return; }
        }
        obj.emplace_back(std::move(key), std::move(value));
    }
    void push(JsonValue value) { asArrayMut().push_back(std::move(value)); }

    std::string stringify() const;
    bool operator==(const JsonValue& other) const { return value_ == other.value_; }
    bool operator!=(const JsonValue& other) const { return !(*this == other); }
    const Storage& storage() const { return value_; }

private:
    Storage value_;
};

std::optional<JsonValue> parse(std::string_view text);
std::string stringify(const JsonValue& value);

} // namespace dz::core
