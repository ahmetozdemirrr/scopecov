#include "discover/notes.hpp"

#include <algorithm>
#include <stdexcept>

namespace scopecov {

std::vector<std::filesystem::path> find_notes(const std::filesystem::path &build_dir) {
    namespace fs = std::filesystem;
    if (!fs::is_directory(build_dir)) {
        throw std::runtime_error("not a directory: " + build_dir.string());
    }
    std::vector<fs::path> notes;
    for (const fs::directory_entry &entry : fs::recursive_directory_iterator(
             build_dir, fs::directory_options::skip_permission_denied)) {
        if (entry.is_regular_file() && entry.path().extension() == ".gcno") {
            notes.push_back(fs::absolute(entry.path()));
        }
    }
    std::ranges::sort(notes);
    return notes;
}

} // namespace scopecov
