#include "Json.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
const Json kNull;

void escapeTo(std::string& out, const std::string& s) {
    out += '"';
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); out += b; }
                else out += static_cast<char>(c);
        }
    }
    out += '"';
}

struct Parser {
    const std::string& s;
    size_t i = 0;
    int depth = 0;
    explicit Parser(const std::string& str) : s(str) {}

    void ws() { while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) ++i; }
    bool lit(const char* w) {
        size_t n = std::char_traits<char>::length(w);
        if (s.compare(i, n, w) == 0) { i += n; return true; }
        return false;
    }
    static void utf8(std::string& o, unsigned cp) {
        if (cp < 0x80) o += static_cast<char>(cp);
        else if (cp < 0x800) { o += static_cast<char>(0xC0 | (cp >> 6)); o += static_cast<char>(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) { o += static_cast<char>(0xE0 | (cp >> 12)); o += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); o += static_cast<char>(0x80 | (cp & 0x3F)); }
        else { o += static_cast<char>(0xF0 | (cp >> 18)); o += static_cast<char>(0x80 | ((cp >> 12) & 0x3F)); o += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); o += static_cast<char>(0x80 | (cp & 0x3F)); }
    }
    bool hex4(unsigned& v) {
        if (i + 4 > s.size()) return false;
        v = 0;
        for (int k = 0; k < 4; ++k) {
            char c = s[i++]; v <<= 4;
            if (c >= '0' && c <= '9') v |= c - '0';
            else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
            else return false;
        }
        return true;
    }
    bool str(std::string& o) {
        if (i >= s.size() || s[i] != '"') return false;
        ++i;
        while (i < s.size()) {
            char c = s[i++];
            if (c == '"') return true;
            if (c != '\\') { o += c; continue; }
            if (i >= s.size()) return false;
            char e = s[i++];
            switch (e) {
                case '"': o += '"'; break; case '\\': o += '\\'; break; case '/': o += '/'; break;
                case 'b': o += '\b'; break; case 'f': o += '\f'; break; case 'n': o += '\n'; break;
                case 'r': o += '\r'; break; case 't': o += '\t'; break;
                case 'u': {
                    unsigned cp;
                    if (!hex4(cp)) return false;
                    if (cp >= 0xD800 && cp < 0xDC00 && s.compare(i, 2, "\\u") == 0) {
                        i += 2; unsigned lo;
                        if (!hex4(lo)) return false;
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    }
                    utf8(o, cp);
                    break;
                }
                default: return false;
            }
        }
        return false;
    }
    bool value(Json& out) {
        if (++depth > 32) return false;
        ws();
        if (i >= s.size()) return false;
        bool ok = false;
        char c = s[i];
        if (c == '{') {
            ++i; out = Json::object(); ws();
            if (i < s.size() && s[i] == '}') { ++i; ok = true; }
            else while (true) {
                ws(); std::string k; Json v;
                if (!str(k)) break;
                ws();
                if (i >= s.size() || s[i++] != ':') break;
                if (!value(v)) break;
                out.set(k, std::move(v)); ws();
                if (i < s.size() && s[i] == ',') { ++i; continue; }
                if (i < s.size() && s[i] == '}') { ++i; ok = true; }
                break;
            }
        } else if (c == '[') {
            ++i; out = Json::array(); ws();
            if (i < s.size() && s[i] == ']') { ++i; ok = true; }
            else while (true) {
                Json v;
                if (!value(v)) break;
                out.push(std::move(v)); ws();
                if (i < s.size() && s[i] == ',') { ++i; continue; }
                if (i < s.size() && s[i] == ']') { ++i; ok = true; }
                break;
            }
        } else if (c == '"') {
            std::string t; ok = str(t); if (ok) out = Json(t);
        } else if (lit("true")) { out = Json(true); ok = true; }
        else if (lit("false")) { out = Json(false); ok = true; }
        else if (lit("null")) { out = Json(); ok = true; }
        else {
            char* end = nullptr;
            double d = std::strtod(s.c_str() + i, &end);
            if (end != s.c_str() + i) { i = static_cast<size_t>(end - s.c_str()); out = Json(d); ok = true; }
        }
        --depth;
        return ok;
    }
};
}  // namespace

Json& Json::set(const std::string& key, Json v) {
    type_ = Type::Object;
    for (auto& kv : obj_)
        if (kv.first == key) { kv.second = std::move(v); return *this; }
    obj_.emplace_back(key, std::move(v));
    return *this;
}

Json& Json::push(Json v) {
    type_ = Type::Array;
    arr_.push_back(std::move(v));
    return *this;
}

const Json& Json::get(const std::string& key) const {
    if (type_ == Type::Object)
        for (const auto& kv : obj_)
            if (kv.first == key) return kv.second;
    return kNull;
}

const Json& Json::at(size_t i) const { return (type_ == Type::Array && i < arr_.size()) ? arr_[i] : kNull; }

size_t Json::size() const {
    return type_ == Type::Array ? arr_.size() : type_ == Type::Object ? obj_.size() : 0;
}

std::string Json::dump() const {
    std::string out;
    switch (type_) {
        case Type::Null: out = "null"; break;
        case Type::Bool: out = bool_ ? "true" : "false"; break;
        case Type::Number: {
            char b[32];
            if (num_ == std::floor(num_) && std::fabs(num_) < 1e15) std::snprintf(b, sizeof b, "%lld", static_cast<long long>(num_));
            else std::snprintf(b, sizeof b, "%.6g", num_);
            out = b; break;
        }
        case Type::String: escapeTo(out, str_); break;
        case Type::Array:
            out = "[";
            for (size_t k = 0; k < arr_.size(); ++k) { if (k) out += ','; out += arr_[k].dump(); }
            out += ']'; break;
        case Type::Object:
            out = "{";
            for (size_t k = 0; k < obj_.size(); ++k) {
                if (k) out += ',';
                escapeTo(out, obj_[k].first); out += ':'; out += obj_[k].second.dump();
            }
            out += '}'; break;
    }
    return out;
}

bool Json::parse(const std::string& text, Json& out) {
    Parser p(text);
    Json v;
    if (!p.value(v)) return false;
    p.ws();
    if (p.i != text.size()) return false;
    out = std::move(v);
    return true;
}
