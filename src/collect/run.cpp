#include "collect/run.hpp"

namespace scopecov {

namespace fs = std::filesystem;

namespace {

std::string text_of(const fs::path &path) {
    const std::u8string text = path.u8string();
    return {text.begin(), text.end()};
}

} // namespace

Output run_with_prefix(Command command, const fs::path &prefix) {
    command.env.emplace_back("GCOV_PREFIX", text_of(prefix));
    command.env.emplace_back("GCOV_PREFIX_STRIP", "0");
    return run(command);
}

std::vector<fs::path> mirror_notes(const std::vector<fs::path> &notes, const fs::path &dir,
                                   bool data_only) {
    std::vector<fs::path> copies;
    for (const fs::path &note : notes) {
        const fs::path copy = dir / note.relative_path();
        if (data_only && !fs::exists(fs::path(copy).replace_extension(".gcda"))) {
            continue;
        }
        fs::create_directories(copy.parent_path());
        fs::copy_file(note, copy, fs::copy_options::overwrite_existing);
        copies.push_back(copy);
    }
    return copies;
}

} // namespace scopecov
