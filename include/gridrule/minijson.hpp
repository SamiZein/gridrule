#pragma once

// Lightweight JSON reader for GridRule game definitions.
// Supports the JSON value types used by the game-definition format:
// objects, arrays, and strings.

#include <cctype>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace gridrule::minijson {

struct Value {
    using Array = std::vector<Value>;
    using Object = std::map<std::string, Value>;
    std::variant<std::string, Array, Object> data;

    [[nodiscard]] bool isString() const { return std::holds_alternative<std::string>(data); }
    [[nodiscard]] bool isArray() const { return std::holds_alternative<Array>(data); }
    [[nodiscard]] bool isObject() const { return std::holds_alternative<Object>(data); }

    [[nodiscard]] const std::string& asString() const {
        if (!isString()) throw std::runtime_error("Expected a JSON string.");
        return std::get<std::string>(data);
    }
    [[nodiscard]] const Array& asArray() const {
        if (!isArray()) throw std::runtime_error("Expected a JSON array.");
        return std::get<Array>(data);
    }
    [[nodiscard]] const Object& asObject() const {
        if (!isObject()) throw std::runtime_error("Expected a JSON object.");
        return std::get<Object>(data);
    }
};

class Parser {
public:
    explicit Parser(std::string_view input) : input_(input) {}

    [[nodiscard]] Value parse() {
        skipWhitespace();
        Value value = parseValue();
        skipWhitespace();
        if (!atEnd()) fail("Unexpected trailing characters");
        return value;
    }

private:
    std::string_view input_;
    std::size_t position_{};

    [[nodiscard]] bool atEnd() const { return position_ >= input_.size(); }
    [[nodiscard]] char peek() const { return atEnd() ? '\0' : input_[position_]; }
    char take() {
        if (atEnd()) fail("Unexpected end of input");
        return input_[position_++];
    }

    [[noreturn]] void fail(const std::string& message) const {
        throw std::runtime_error("JSON parse error at byte " +
                                 std::to_string(position_) + ": " + message);
    }

    void skipWhitespace() {
        while (!atEnd() && std::isspace(static_cast<unsigned char>(peek())) != 0) {
            ++position_;
        }
    }

    void expect(char expected) {
        if (take() != expected) fail(std::string("Expected '") + expected + "'");
    }

    [[nodiscard]] Value parseValue() {
        skipWhitespace();
        switch (peek()) {
        case '"': return Value{parseString()};
        case '[': return Value{parseArray()};
        case '{': return Value{parseObject()};
        default: fail("Only strings, arrays, and objects are supported by the game-definition format");
        }
    }

    [[nodiscard]] std::string parseString() {
        expect('"');
        std::string result;
        while (!atEnd()) {
            const char c = take();
            if (c == '"') return result;
            if (c != '\\') {
                if (static_cast<unsigned char>(c) < 0x20U) fail("Control character in string");
                result.push_back(c);
                continue;
            }

            const char escaped = take();
            switch (escaped) {
            case '"': result.push_back('"'); break;
            case '\\': result.push_back('\\'); break;
            case '/': result.push_back('/'); break;
            case 'b': result.push_back('\b'); break;
            case 'f': result.push_back('\f'); break;
            case 'n': result.push_back('\n'); break;
            case 'r': result.push_back('\r'); break;
            case 't': result.push_back('\t'); break;
            case 'u': appendUnicodeEscape(result); break;
            default: fail("Invalid string escape");
            }
        }
        fail("Unterminated string");
    }

    void appendUnicodeEscape(std::string& output) {
        std::uint32_t codepoint = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = take();
            codepoint <<= 4U;
            if (c >= '0' && c <= '9') codepoint |= static_cast<std::uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f') codepoint |= static_cast<std::uint32_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') codepoint |= static_cast<std::uint32_t>(c - 'A' + 10);
            else fail("Invalid hexadecimal digit in Unicode escape");
        }

        // Encode a single UTF-16 code unit as UTF-8. Surrogate-pair escapes are
        // outside the supported game-definition string format.
        if (codepoint >= 0xD800U && codepoint <= 0xDFFFU) {
            fail("UTF-16 surrogate escapes are not supported by the game-definition reader");
        }
        if (codepoint <= 0x7FU) {
            output.push_back(static_cast<char>(codepoint));
        } else if (codepoint <= 0x7FFU) {
            output.push_back(static_cast<char>(0xC0U | (codepoint >> 6U)));
            output.push_back(static_cast<char>(0x80U | (codepoint & 0x3FU)));
        } else {
            output.push_back(static_cast<char>(0xE0U | (codepoint >> 12U)));
            output.push_back(static_cast<char>(0x80U | ((codepoint >> 6U) & 0x3FU)));
            output.push_back(static_cast<char>(0x80U | (codepoint & 0x3FU)));
        }
    }

    [[nodiscard]] Value::Array parseArray() {
        expect('[');
        skipWhitespace();
        Value::Array result;
        if (peek() == ']') { take(); return result; }
        while (true) {
            result.push_back(parseValue());
            skipWhitespace();
            const char separator = take();
            if (separator == ']') return result;
            if (separator != ',') fail("Expected ',' or ']' in array");
            skipWhitespace();
        }
    }

    [[nodiscard]] Value::Object parseObject() {
        expect('{');
        skipWhitespace();
        Value::Object result;
        if (peek() == '}') { take(); return result; }
        while (true) {
            if (peek() != '"') fail("Object keys must be strings");
            std::string key = parseString();
            skipWhitespace();
            expect(':');
            Value value = parseValue();
            if (!result.emplace(std::move(key), std::move(value)).second) {
                fail("Duplicate object key");
            }
            skipWhitespace();
            const char separator = take();
            if (separator == '}') return result;
            if (separator != ',') fail("Expected ',' or '}' in object");
            skipWhitespace();
        }
    }
};

[[nodiscard]] inline Value parse(std::string_view input) {
    return Parser(input).parse();
}

} // namespace gridrule::minijson
