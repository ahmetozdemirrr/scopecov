#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace scopecov {

// One object of a gcov stream: where its .gcda belongs and its content.
struct StreamObject {
    std::string filename; // the .gcda path the object was compiled for
    std::string data;     // the .gcda file, byte for byte
};

// The objects of a gcov stream (__gcov_info_to_gcda with
// __gcov_filename_to_gcfn, e.g. target/scopecov_target.c), in either byte
// order. std::runtime_error for a malformed stream.
std::vector<StreamObject> decode_stream(std::string_view bytes);

// Whether bytes start like a gcov stream.
bool is_stream(std::string_view bytes);

// The bytes of every hex block in text, between "scopecov-stream-begin" and
// "scopecov-stream-end" lines (scopecov_dump_text), concatenated. Lines
// between them that are not hex are ignored.
std::string text_streams(std::string_view text);

// Writes each object's .gcda under prefix, where GCOV_PREFIX would have put
// it (prefix/<filename without its root>); a later object of the same file
// replaces an earlier one. Returns how many were written.
std::size_t write_objects(const std::vector<StreamObject> &objects,
                          const std::filesystem::path &prefix);

// Every gcov stream under dir, as files (binary or text), and in output (a
// test's console output), written as .gcda files under dir. Returns how many
// objects were written. std::runtime_error for a malformed stream.
std::size_t unpack_streams(const std::filesystem::path &dir, std::string_view output);

} // namespace scopecov
