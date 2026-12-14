#include "collect/stream.hpp"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace scopecov {

namespace fs = std::filesystem;

namespace {

constexpr std::uint32_t filename_magic = 0x6763666e; // "gcfn"
constexpr std::uint32_t data_magic = 0x67636461;     // "gcda"

std::uint32_t swapped(std::uint32_t word) {
    return (word >> 24) | ((word >> 8) & 0xff00) | ((word << 8) & 0xff0000) | (word << 24);
}

std::uint32_t little_endian(std::string_view bytes, std::size_t at) {
    std::uint32_t word = 0;
    for (std::size_t i = 4; i-- > 0;) {
        word = (word << 8) | static_cast<unsigned char>(bytes[at + i]);
    }
    return word;
}

// Reads the words of a stream in the byte order its first magic shows.
class Reader {
public:
    explicit Reader(std::string_view bytes) : bytes_(bytes) {}

    bool done() const { return at_ == bytes_.size(); }
    std::size_t at() const { return at_; }

    std::uint32_t word() {
        need(4);
        std::uint32_t value = little_endian(bytes_, at_);
        at_ += 4;
        return swap_ ? swapped(value) : value;
    }

    // The first word of an object: the magic, which also tells the order.
    void magic(std::uint32_t expected) {
        need(4);
        const std::uint32_t value = little_endian(bytes_, at_);
        if (value == expected) {
            swap_ = false;
        } else if (swapped(value) == expected) {
            swap_ = true;
        } else {
            fail("bad magic");
        }
        at_ += 4;
    }

    std::string_view take(std::size_t size) {
        need(size);
        const std::string_view part = bytes_.substr(at_, size);
        at_ += size;
        return part;
    }

    [[noreturn]] void fail(const std::string &what) const {
        throw std::runtime_error("gcov stream, byte " + std::to_string(at_) + ": " + what);
    }

private:
    std::string_view bytes_;
    std::size_t at_ = 0;
    bool swap_ = false;

    void need(std::size_t size) const {
        if (bytes_.size() - at_ < size) {
            fail("truncated");
        }
    }
};

int hex_digit(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

std::string_view trimmed(std::string_view line) {
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) {
        line.remove_suffix(1);
    }
    while (!line.empty() && (line.front() == ' ' || line.front() == '\t')) {
        line.remove_prefix(1);
    }
    return line;
}

std::string read_file(const fs::path &path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

} // namespace

bool is_stream(std::string_view bytes) {
    if (bytes.size() < 4) {
        return false;
    }
    const std::uint32_t word = little_endian(bytes, 0);
    return word == filename_magic || swapped(word) == filename_magic;
}

std::vector<StreamObject> decode_stream(std::string_view bytes) {
    std::vector<StreamObject> objects;
    Reader in(bytes);
    while (!in.done()) {
        in.magic(filename_magic);
        in.word();                              // version
        const std::uint32_t length = in.word(); // with the terminating NUL
        std::string_view name = in.take(length);
        if (!name.empty() && name.back() == '\0') {
            name.remove_suffix(1);
        }
        const std::size_t start = in.at();
        in.magic(data_magic);
        for (int i = 0; i < 3; ++i) {
            in.word(); // version, stamp, checksum
        }
        // Records: tag, length in bytes, payload; a negative length (all
        // counters zero) has none. Tag 0 ends the object.
        while (const std::uint32_t tag = in.word()) {
            (void)tag;
            const auto size = static_cast<std::int32_t>(in.word());
            if (size > 0) {
                in.take(static_cast<std::size_t>(size));
            }
        }
        objects.push_back({std::string(name), std::string(bytes.substr(start, in.at() - start))});
    }
    return objects;
}

std::string text_streams(std::string_view text) {
    std::string bytes;
    bool inside = false;
    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        const std::string_view line = trimmed(text.substr(0, end));
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        if (line.ends_with("scopecov-stream-begin")) {
            inside = true;
        } else if (line.ends_with("scopecov-stream-end")) {
            inside = false;
        } else if (inside && !line.empty() && line.size() % 2 == 0) {
            std::string decoded;
            for (std::size_t i = 0; i < line.size(); i += 2) {
                const int high = hex_digit(line[i]);
                const int low = hex_digit(line[i + 1]);
                if (high < 0 || low < 0) {
                    decoded.clear();
                    break;
                }
                decoded += static_cast<char>(high * 16 + low);
            }
            bytes += decoded;
        }
    }
    return bytes;
}

std::size_t write_objects(const std::vector<StreamObject> &objects, const fs::path &prefix) {
    for (const StreamObject &object : objects) {
        const fs::path name(std::u8string(object.filename.begin(), object.filename.end()));
        const fs::path file = prefix / name.relative_path();
        fs::create_directories(file.parent_path());
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(object.data.data(), static_cast<std::streamsize>(object.data.size()));
        if (!out) {
            throw std::runtime_error("cannot write " + file.string());
        }
    }
    return objects.size();
}

std::size_t unpack_streams(const fs::path &dir, std::string_view output) {
    std::vector<StreamObject> objects = decode_stream(text_streams(output));
    if (fs::is_directory(dir)) {
        std::vector<fs::path> files;
        for (const auto &entry : fs::recursive_directory_iterator(dir)) {
            const fs::path extension = entry.path().extension();
            if (entry.is_regular_file() && extension != ".gcda" && extension != ".gcno") {
                files.push_back(entry.path());
            }
        }
        std::ranges::sort(files);
        for (const fs::path &file : files) {
            const std::string bytes = read_file(file);
            std::vector<StreamObject> found =
                is_stream(bytes) ? decode_stream(bytes) : decode_stream(text_streams(bytes));
            objects.insert(objects.end(), found.begin(), found.end());
        }
    }
    return write_objects(objects, dir);
}

} // namespace scopecov
