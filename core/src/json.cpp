// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/json.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace dz::core {
namespace {

constexpr int kMaxDepth = 100;

struct Parser {
    std::string_view text;
    std::size_t pos = 0;
    bool ok = true;

    void skipWs() {
        while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t' ||
                                     text[pos] == '\n' || text[pos] == '\r')) ++pos;
    }
    bool consume(char c) {
        skipWs();
        if (pos < text.size() && text[pos] == c) { ++pos; return true; }
        return false;
    }
    bool literal(std::string_view lit) {
        if (text.substr(pos, lit.size()) == lit) { pos += lit.size(); return true; }
        return false;
    }
    static void appendUtf8(std::string& out, unsigned cp) {
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    bool hex4(unsigned& out) {
        if (pos + 4 > text.size()) return false;
        out = 0;
        for (int i = 0; i < 4; ++i) {
            char c = text[pos++];
            out <<= 4;
            if (c >= '0' && c <= '9') out += static_cast<unsigned>(c - '0');
            else if (c >= 'a' && c <= 'f') out += static_cast<unsigned>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') out += static_cast<unsigned>(c - 'A' + 10);
            else return false;
        }
        return true;
    }
    std::optional<std::string> parseString() {
        if (pos >= text.size() || text[pos] != '"') return std::nullopt;
        ++pos;
        std::string out;
        while (pos < text.size()) {
            char c = text[pos++];
            if (c == '"') return out;
            if (static_cast<unsigned char>(c) < 0x20) return std::nullopt;
            if (c != '\\') { out.push_back(c); continue; }
            if (pos >= text.size()) return std::nullopt;
            char e = text[pos++];
            switch (e) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    unsigned cp = 0;
                    if (!hex4(cp)) return std::nullopt;
                    if (cp >= 0xD800 && cp <= 0xDBFF) {
                        // High surrogate: try to pair with a following \uXXXX.
                        std::size_t save = pos;
                        if (pos + 2 <= text.size() && text[pos] == '\\' && text[pos + 1] == 'u') {
                            pos += 2;
                            unsigned lo = 0;
                            if (hex4(lo) && lo >= 0xDC00 && lo <= 0xDFFF) {
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                            } else {
                                pos = save;
                                cp = 0xFFFD;
                            }
                        } else {
                            cp = 0xFFFD;
                        }
                    } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                        cp = 0xFFFD;
                    }
                    appendUtf8(out, cp);
                    break;
                }
                default: return std::nullopt;
            }
        }
        return std::nullopt;
    }
    std::optional<JsonValue> parseNumber() {
        std::size_t start = pos;
        if (pos < text.size() && text[pos] == '-') ++pos;
        if (pos >= text.size()) return std::nullopt;
        if (text[pos] == '0') {
            ++pos;
        } else if (text[pos] >= '1' && text[pos] <= '9') {
            while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') ++pos;
        } else {
            return std::nullopt;
        }
        if (pos < text.size() && text[pos] == '.') {
            ++pos;
            if (pos >= text.size() || text[pos] < '0' || text[pos] > '9') return std::nullopt;
            while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') ++pos;
        }
        if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
            ++pos;
            if (pos < text.size() && (text[pos] == '+' || text[pos] == '-')) ++pos;
            if (pos >= text.size() || text[pos] < '0' || text[pos] > '9') return std::nullopt;
            while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') ++pos;
        }
        std::string num(text.substr(start, pos - start));
        char* end = nullptr;
        double v = std::strtod(num.c_str(), &end);
        if (end == num.c_str() || !std::isfinite(v)) return std::nullopt;
        return JsonValue(v);
    }
    std::optional<JsonValue> parseValue(int depth) {
        if (depth > kMaxDepth) { ok = false; return std::nullopt; }
        skipWs();
        if (pos >= text.size()) return std::nullopt;
        char c = text[pos];
        if (c == 'n') { if (literal("null")) return JsonValue(); return std::nullopt; }
        if (c == 't') { if (literal("true")) return JsonValue(true); return std::nullopt; }
        if (c == 'f') { if (literal("false")) return JsonValue(false); return std::nullopt; }
        if (c == '"') {
            auto s = parseString();
            if (!s) return std::nullopt;
            return JsonValue(std::move(*s));
        }
        if (c == '[') {
            ++pos;
            JsonValue::Array arr;
            skipWs();
            if (consume(']')) return JsonValue(std::move(arr));
            while (true) {
                auto v = parseValue(depth + 1);
                if (!v) return std::nullopt;
                arr.push_back(std::move(*v));
                skipWs();
                if (consume(']')) break;
                if (!consume(',')) return std::nullopt;
            }
            return JsonValue(std::move(arr));
        }
        if (c == '{') {
            ++pos;
            JsonValue::Object obj;
            skipWs();
            if (consume('}')) return JsonValue(std::move(obj));
            while (true) {
                skipWs();
                auto key = parseString();
                if (!key) return std::nullopt;
                if (!consume(':')) return std::nullopt;
                auto v = parseValue(depth + 1);
                if (!v) return std::nullopt;
                obj.emplace_back(std::move(*key), std::move(*v));
                skipWs();
                if (consume('}')) break;
                if (!consume(',')) return std::nullopt;
            }
            return JsonValue(std::move(obj));
        }
        return parseNumber();
    }
};

void appendEscaped(std::string& out, const std::string& s) {
    out.push_back('"');
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    out.push_back('"');
}

void stringifyInto(std::string& out, const JsonValue& v) {
    if (v.isNull()) { out += "null"; return; }
    if (v.isBool()) { out += v.asBool() ? "true" : "false"; return; }
    if (v.isNumber()) {
        double d = v.asNumber();
        if (!std::isfinite(d)) { out += "null"; return; }
        if (d == std::trunc(d) && std::fabs(d) < 9.0e15) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(d));
            out += buf;
        } else {
            char buf[40];
            std::snprintf(buf, sizeof(buf), "%.17g", d);
            out += buf;
        }
        return;
    }
    if (v.isString()) { appendEscaped(out, v.asString()); return; }
    if (v.isArray()) {
        out.push_back('[');
        bool first = true;
        for (const auto& e : v.asArray()) {
            if (!first) out.push_back(',');
            first = false;
            stringifyInto(out, e);
        }
        out.push_back(']');
        return;
    }
    out.push_back('{');
    bool first = true;
    for (const auto& [k, val] : v.asObject()) {
        if (!first) out.push_back(',');
        first = false;
        appendEscaped(out, k);
        out.push_back(':');
        stringifyInto(out, val);
    }
    out.push_back('}');
}

} // namespace

std::optional<JsonValue> parse(std::string_view text) {
    Parser p{text, 0, true};
    auto v = p.parseValue(0);
    if (!v) return std::nullopt;
    p.skipWs();
    if (p.pos != text.size()) return std::nullopt;
    return v;
}

std::optional<JsonValue> JsonValue::parse(std::string_view text) { return dz::core::parse(text); }

std::string JsonValue::stringify() const {
    std::string out;
    stringifyInto(out, *this);
    return out;
}

std::string stringify(const JsonValue& value) { return value.stringify(); }

} // namespace dz::core
