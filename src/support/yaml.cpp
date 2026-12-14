#include "support/yaml.hpp"

namespace scopecov::yaml {

namespace {

struct SourceLine {
    unsigned number;
    std::size_t indent;
    std::string text; // without indentation, comment and trailing space
};

[[noreturn]] void fail(unsigned line, const std::string &what) {
    throw Error("YAML line " + std::to_string(line) + ": " + what);
}

// The position of the first c outside quotes, or npos. A '#' counts only at
// the start or after a space; a ':' only before a space or at the end.
std::size_t find_unquoted(std::string_view text, char c) {
    char quote = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char here = text[i];
        if (quote) {
            quote = here == quote ? 0 : quote;
        } else if (here == '"' || here == '\'') {
            quote = here;
        } else if (here == c) {
            if (c == '#' && i > 0 && text[i - 1] != ' ') {
                continue;
            }
            if (c == ':' && i + 1 < text.size() && text[i + 1] != ' ') {
                continue;
            }
            return i;
        }
    }
    return std::string_view::npos;
}

std::string_view trim(std::string_view text) {
    const std::size_t first = text.find_first_not_of(' ');
    if (first == std::string_view::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(' ') - first + 1);
}

std::vector<SourceLine> split_lines(std::string_view text) {
    std::vector<SourceLine> lines;
    unsigned number = 0;
    while (!text.empty()) {
        ++number;
        const std::size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        if (line.ends_with('\r')) {
            line.remove_suffix(1);
        }
        const std::size_t indent = line.find_first_not_of(' ');
        if (indent == std::string_view::npos) {
            continue;
        }
        if (line[indent] == '\t') {
            fail(number, "tabs are not allowed for indentation");
        }
        line = trim(line.substr(0, find_unquoted(line, '#')));
        if (line.empty()) {
            continue;
        }
        if (line == "---" || line == "...") {
            fail(number, "several documents are not supported");
        }
        lines.push_back({number, indent, std::string(line)});
    }
    return lines;
}

std::string scalar(std::string_view text, unsigned line) {
    if (text.empty()) {
        return {};
    }
    const char first = text.front();
    if (first == '"' || first == '\'') {
        if (text.size() < 2 || text.back() != first) {
            fail(line, "unterminated quoted scalar");
        }
        const std::string_view body = text.substr(1, text.size() - 2);
        std::string out;
        for (std::size_t i = 0; i < body.size(); ++i) {
            if (first == '\'' && body[i] == '\'' && i + 1 < body.size() && body[i + 1] == '\'') {
                out += '\'';
                ++i;
            } else if (first == '"' && body[i] == '\\' && i + 1 < body.size()) {
                const char e = body[++i];
                out += e == 'n' ? '\n' : e == 't' ? '\t' : e;
            } else {
                out += body[i];
            }
        }
        return out;
    }
    if (std::string_view("&*!|>{%@`").find(first) != std::string_view::npos) {
        fail(line, std::string("'") + first + "' is not supported");
    }
    return std::string(text);
}

Node value(std::string_view text, unsigned line) {
    if (!text.starts_with('[')) {
        return {scalar(text, line), line};
    }
    if (!text.ends_with(']')) {
        fail(line, "unterminated flow sequence");
    }
    Sequence items;
    std::string_view rest = trim(text.substr(1, text.size() - 2));
    while (!rest.empty()) {
        const std::size_t comma = find_unquoted(rest, ',');
        const std::string_view item = trim(rest.substr(0, comma));
        if (item.empty() || item.front() == '[') {
            fail(line, "flow sequences hold scalars only");
        }
        items.push_back({scalar(item, line), line});
        rest = comma == std::string_view::npos ? std::string_view() : rest.substr(comma + 1);
    }
    return {std::move(items), line};
}

bool is_item(const SourceLine &line) { return line.text == "-" || line.text.starts_with("- "); }

class Parser {
public:
    explicit Parser(std::vector<SourceLine> lines) : lines_(std::move(lines)) {}

    Node document() {
        if (lines_.empty()) {
            return {Mapping{}, 1};
        }
        Node node = block(lines_[0].indent);
        if (next_ < lines_.size()) {
            fail(lines_[next_].number, "unexpected indentation");
        }
        return node;
    }

private:
    std::vector<SourceLine> lines_;
    std::size_t next_ = 0;

    bool at(std::size_t indent) const {
        return next_ < lines_.size() && lines_[next_].indent == indent;
    }

    Node block(std::size_t indent) {
        return is_item(lines_[next_]) ? sequence(indent) : mapping(indent);
    }

    // The block nested under the line before next_, or an empty scalar.
    Node nested(std::size_t parent_indent, unsigned line) {
        if (next_ < lines_.size() && lines_[next_].indent > parent_indent) {
            return block(lines_[next_].indent);
        }
        return {std::string(), line};
    }

    Node sequence(std::size_t indent) {
        Node node{Sequence{}, lines_[next_].number};
        auto &items = std::get<Sequence>(node.data);
        while (at(indent) && is_item(lines_[next_])) {
            SourceLine &line = lines_[next_];
            const std::string rest(trim(std::string_view(line.text).substr(1)));
            if (rest.empty()) {
                ++next_;
                items.push_back(nested(indent, line.number));
            } else if (find_unquoted(rest, ':') != std::string_view::npos &&
                       !rest.starts_with('[')) {
                // "- key: value" starts a mapping at the column of key.
                line.indent += line.text.size() - rest.size();
                line.text = rest;
                items.push_back(mapping(line.indent));
            } else {
                ++next_;
                items.push_back(value(rest, line.number));
            }
        }
        return node;
    }

    Node mapping(std::size_t indent) {
        Node node{Mapping{}, lines_[next_].number};
        auto &members = std::get<Mapping>(node.data);
        while (at(indent)) {
            const SourceLine &line = lines_[next_];
            if (is_item(line)) {
                fail(line.number, "a sequence item where a mapping key was expected");
            }
            const std::size_t colon = find_unquoted(line.text, ':');
            if (colon == std::string_view::npos) {
                fail(line.number, "expected 'key: value'");
            }
            std::string key =
                scalar(trim(std::string_view(line.text).substr(0, colon)), line.number);
            for (const auto &[name, member] : members) {
                if (name == key) {
                    fail(line.number, "duplicate key '" + key + "'");
                }
            }
            const std::string_view rest = trim(std::string_view(line.text).substr(colon + 1));
            const unsigned number = line.number;
            ++next_;
            if (!rest.empty()) {
                members.emplace_back(std::move(key), value(rest, number));
            } else if (at(indent) && is_item(lines_[next_])) {
                // "key:" then "- item" lines at the column of key.
                members.emplace_back(std::move(key), sequence(indent));
            } else {
                members.emplace_back(std::move(key), nested(indent, number));
            }
        }
        return node;
    }
};

} // namespace

Node parse(std::string_view text) { return Parser(split_lines(text)).document(); }

} // namespace scopecov::yaml
