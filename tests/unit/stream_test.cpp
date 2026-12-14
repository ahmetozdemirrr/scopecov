#include "cli/config.hpp"
#include "collect/stream.hpp"
#include "collect/target.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

using namespace scopecov;

namespace {

void word(std::string &out, std::uint32_t value, bool big) {
    for (int i = 0; i < 4; ++i) {
        const int shift = big ? (3 - i) * 8 : i * 8;
        out += static_cast<char>((value >> shift) & 0xff);
    }
}

// What __gcov_info_to_gcda writes for one object with one function: a
// counter record with two values and one all-zero (negative length) record.
std::string object(const std::string &filename, bool big, std::string *gcda = nullptr) {
    std::string out;
    word(out, 0x6763666e, big); // "gcfn"
    word(out, 0x4232352a, big); // version
    word(out, static_cast<std::uint32_t>(filename.size() + 1), big);
    out += filename;
    out += '\0';
    const std::size_t start = out.size();
    word(out, 0x67636461, big); // "gcda"
    word(out, 0x4232352a, big);
    word(out, 7, big);          // stamp
    word(out, 9, big);          // checksum
    word(out, 0x01000000, big); // function
    word(out, 12, big);
    word(out, 1, big);
    word(out, 2, big);
    word(out, 3, big);
    word(out, 0x01a10000, big); // arcs
    word(out, 16, big);
    for (std::uint32_t v : {5u, 0u, 6u, 0u}) {
        word(out, v, big);
    }
    word(out, 0x01a30000, big);                      // another counter kind
    word(out, static_cast<std::uint32_t>(-16), big); // all zero: no payload
    word(out, 0, big);                               // end of object
    if (gcda) {
        *gcda = out.substr(start);
    }
    return out;
}

std::string hex(const std::string &bytes) {
    static const char digits[] = "0123456789abcdef";
    std::string out;
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        out += digits[static_cast<unsigned char>(bytes[i]) >> 4];
        out += digits[static_cast<unsigned char>(bytes[i]) & 15];
        if (i % 32 == 31) {
            out += "\r\n";
        }
    }
    return out + "\r\n";
}

} // namespace

TEST_CASE("stream: objects in either byte order") {
    std::string first_gcda;
    const std::string bytes = object("/b/a.gcda", false, &first_gcda) + object("/b/c.gcda", true);
    CHECK(is_stream(bytes));
    const auto objects = decode_stream(bytes);
    REQUIRE(objects.size() == 2);
    CHECK(objects[0].filename == "/b/a.gcda");
    CHECK(objects[0].data == first_gcda);
    CHECK(objects[1].filename == "/b/c.gcda");
    CHECK(objects[1].data.substr(0, 4) == "gcda");
    CHECK(decode_stream("").empty());
}

TEST_CASE("stream: malformed input") {
    const std::string bytes = object("/b/a.gcda", false);
    CHECK_THROWS_AS(decode_stream(bytes.substr(0, bytes.size() - 2)), std::runtime_error);
    CHECK_THROWS_AS(decode_stream("nope"), std::runtime_error);
    CHECK_FALSE(is_stream("gcda"));
}

TEST_CASE("stream: hex blocks in console text") {
    const std::string bytes = object("/b/a.gcda", false);
    const std::string text = "boot\n[0.1] scopecov-stream-begin\n" + hex(bytes) +
                             "not hex at all\nscopecov-stream-end\nafter: 00ff\n";
    CHECK(text_streams(text) == bytes);
    CHECK(text_streams("abcd\n").empty());
}

TEST_CASE("stream: unpacked where GCOV_PREFIX would put it") {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "scopecov_stream_test";
    fs::remove_all(dir);
    fs::create_directories(dir / "fetched");
    std::string gcda;
    const std::string bytes = object("/b/sub/a.gcda", false, &gcda);
    {
        std::ofstream(dir / "fetched" / "dump.bin", std::ios::binary) << object("/b/x.gcda", true);
        std::ofstream(dir / "fetched" / "console.log", std::ios::binary)
            << "scopecov-stream-begin\n"
            << hex(object("/b/y.gcda", false)) << "scopecov-stream-end\n";
    }
    const std::string console = "scopecov-stream-begin\n" + hex(bytes) + "scopecov-stream-end\n";
    CHECK(unpack_streams(dir, console) == 3);
    std::ifstream in(dir / "b" / "sub" / "a.gcda", std::ios::binary);
    const std::string written{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    CHECK(written == gcda);
    CHECK(fs::exists(dir / "b" / "x.gcda"));
    CHECK(fs::exists(dir / "b" / "y.gcda"));
    in.close();
    fs::remove_all(dir);
}

TEST_CASE("config: target commands and placeholders") {
    const Config config = parse_config(R"y(
build:
  dir: b
target:
  setup: boot
  reset: reset-board
  fetch: fetch --to {out} --name {test}
  teardown: halt
scope: [a.c]
)y",
                                       "/p");
    CHECK(config.target.setup == "boot");
    CHECK(config.target.reset == "reset-board");
    CHECK(config.target.teardown == "halt");
    CHECK(expand(config.target.fetch, "/w/1", "t/c") == "fetch --to /w/1 --name t/c");
    CHECK(expand("{out}{out}{tes", "o", "t") == "oo{tes");
    CHECK_THROWS_WITH_AS(
        parse_config("build:\n  dir: b\ntarget:\n  flash: x\nscope: [a.c]\n", "/p"),
        "config line 4: unknown key flash", std::runtime_error);
}
