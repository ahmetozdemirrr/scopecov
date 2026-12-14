#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

// A small JSON reader: enough for gcov's JSON output (ADR 0002).
namespace scopecov::json {

struct Value;
using Array = std::vector<Value>;
using Object = std::vector<std::pair<std::string, Value>>;

// Numbers keep their text, so that 64-bit counters lose nothing.
struct Number {
    std::string text;
};

struct Value {
    std::variant<std::nullptr_t, bool, Number, std::string, Array, Object> data;
};

class Error : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// One JSON document; anything but whitespace after it is an error.
Value parse(std::string_view text);

const Object &as_object(const Value &value);
const Array &as_array(const Value &value);
const std::string &as_string(const Value &value);
bool as_bool(const Value &value);
std::uint64_t as_uint(const Value &value);

// The member key of object, or nullptr.
const Value *find(const Value &object, std::string_view key);
// The member key of object; Error naming the key when it is missing.
const Value &at(const Value &object, std::string_view key);

} // namespace scopecov::json
