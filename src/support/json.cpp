#include "support/json.hpp"

#include <charconv>

namespace scopecov::json {

namespace {

class Parser {
public:
    explicit Parser(std::string_view text) : text_(text) {}

    Value document() {
        Value value = parse_value();
        skip_space();
        if (pos_ != text_.size()) {
            fail("unexpected text after the document");
        }
        return value;
    }

private:
    std::string_view text_;
    std::size_t pos_ = 0;

    [[noreturn]] void fail(const std::string &what) const {
        throw Error("JSON: " + what + " at offset " + std::to_string(pos_));
    }

    void skip_space() {
        while (pos_ < text_.size() && (text_[pos_] == ' ' || text_[pos_] == '\t' ||
                                       text_[pos_] == '\n' || text_[pos_] == '\r')) {
            ++pos_;
        }
    }

    char peek() {
        skip_space();
        if (pos_ == text_.size()) {
            fail("unexpected end of input");
        }
        return text_[pos_];
    }

    void expect(char c) {
        if (peek() != c) {
            fail(std::string("expected '") + c + "'");
        }
        ++pos_;
    }

    bool consume(char c) {
        if (peek() != c) {
            return false;
        }
        ++pos_;
        return true;
    }

    Value parse_value() {
        switch (peek()) {
        case '{':
            return {parse_object()};
        case '[':
            return {parse_array()};
        case '"':
            return {parse_string()};
        case 't':
            return {literal("true", true)};
        case 'f':
            return {literal("false", false)};
        case 'n':
            literal("null", true);
            return {nullptr};
        default:
            return {parse_number()};
        }
    }

    bool literal(std::string_view word, bool result) {
        if (text_.substr(pos_, word.size()) != word) {
            fail("invalid literal");
        }
        pos_ += word.size();
        return result;
    }

    Object parse_object() {
        expect('{');
        Object object;
        if (consume('}')) {
            return object;
        }
        do {
            if (peek() != '"') {
                fail("expected a member name");
            }
            std::string key = parse_string();
            expect(':');
            object.emplace_back(std::move(key), parse_value());
        } while (consume(','));
        expect('}');
        return object;
    }

    Array parse_array() {
        expect('[');
        Array array;
        if (consume(']')) {
            return array;
        }
        do {
            array.push_back(parse_value());
        } while (consume(','));
        expect(']');
        return array;
    }

    Number parse_number() {
        const std::size_t start = pos_;
        while (pos_ < text_.size() &&
               std::string_view("+-0123456789.eE").find(text_[pos_]) != std::string_view::npos) {
            ++pos_;
        }
        if (start == pos_) {
            fail("unexpected character");
        }
        return {std::string(text_.substr(start, pos_ - start))};
    }

    unsigned hex4() {
        unsigned value = 0;
        const std::string_view digits = text_.substr(pos_, 4);
        const auto [end, error] =
            std::from_chars(digits.data(), digits.data() + digits.size(), value, 16);
        if (error != std::errc() || end != digits.data() + 4) {
            fail("invalid \\u escape");
        }
        pos_ += 4;
        return value;
    }

    static void append_utf8(std::string &out, unsigned code) {
        const auto byte = [&out](unsigned bits) { out += static_cast<char>(bits); };
        if (code < 0x80) {
            byte(code);
        } else if (code < 0x800) {
            byte(0xC0 | (code >> 6));
            byte(0x80 | (code & 0x3F));
        } else if (code < 0x10000) {
            byte(0xE0 | (code >> 12));
            byte(0x80 | ((code >> 6) & 0x3F));
            byte(0x80 | (code & 0x3F));
        } else {
            byte(0xF0 | (code >> 18));
            byte(0x80 | ((code >> 12) & 0x3F));
            byte(0x80 | ((code >> 6) & 0x3F));
            byte(0x80 | (code & 0x3F));
        }
    }

    std::string parse_string() {
        expect('"');
        std::string out;
        while (true) {
            if (pos_ == text_.size()) {
                fail("unterminated string");
            }
            const char c = text_[pos_++];
            if (c == '"') {
                return out;
            }
            if (c != '\\') {
                out += c;
                continue;
            }
            if (pos_ == text_.size()) {
                fail("unterminated string");
            }
            const char e = text_[pos_++];
            switch (e) {
            case '"':
            case '\\':
            case '/':
                out += e;
                break;
            case 'b':
                out += '\b';
                break;
            case 'f':
                out += '\f';
                break;
            case 'n':
                out += '\n';
                break;
            case 'r':
                out += '\r';
                break;
            case 't':
                out += '\t';
                break;
            case 'u': {
                unsigned code = hex4();
                if (code >= 0xD800 && code < 0xDC00 && text_.substr(pos_, 2) == "\\u") {
                    pos_ += 2;
                    code = 0x10000 + ((code - 0xD800) << 10) + (hex4() - 0xDC00);
                }
                append_utf8(out, code);
                break;
            }
            default:
                fail("invalid escape");
            }
        }
    }
};

template <typename T> const T &get(const Value &value, const char *type) {
    if (const T *result = std::get_if<T>(&value.data)) {
        return *result;
    }
    throw Error(std::string("JSON: expected ") + type);
}

} // namespace

Value parse(std::string_view text) { return Parser(text).document(); }

const Object &as_object(const Value &value) { return get<Object>(value, "an object"); }
const Array &as_array(const Value &value) { return get<Array>(value, "an array"); }
const std::string &as_string(const Value &value) { return get<std::string>(value, "a string"); }
bool as_bool(const Value &value) { return get<bool>(value, "a boolean"); }

std::uint64_t as_uint(const Value &value) {
    const std::string &text = get<Number>(value, "a number").text;
    std::uint64_t result = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), result);
    if (error != std::errc() || end != text.data() + text.size()) {
        throw Error("JSON: expected a non-negative integer, got " + text);
    }
    return result;
}

const Value *find(const Value &object, std::string_view key) {
    for (const auto &[name, member] : as_object(object)) {
        if (name == key) {
            return &member;
        }
    }
    return nullptr;
}

const Value &at(const Value &object, std::string_view key) {
    if (const Value *member = find(object, key)) {
        return *member;
    }
    throw Error("JSON: missing member \"" + std::string(key) + "\"");
}

} // namespace scopecov::json
