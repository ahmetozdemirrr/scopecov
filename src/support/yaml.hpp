#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

// A reader for the YAML subset of ADR 0002: block mappings and sequences,
// flow sequences of scalars ([a, b]), plain and quoted scalars, # comments.
// Anything else (anchors, tags, block scalars, flow mappings, several
// documents) is an error that names its line.
namespace scopecov::yaml {

struct Node;
using Sequence = std::vector<Node>;
using Mapping = std::vector<std::pair<std::string, Node>>;

struct Node {
    std::variant<std::string, Sequence, Mapping> data;
    unsigned line = 0; // 1-based, for messages
};

class Error : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

Node parse(std::string_view text);

} // namespace scopecov::yaml
