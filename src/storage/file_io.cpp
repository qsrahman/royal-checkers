#include "storage/file_io.h"

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <system_error>

namespace checkers {

std::optional<std::string> writeFileAtomically(const std::filesystem::path& path,
                                               const std::string& text) {
    if (path.empty()) {
        return "no location is available for the file";
    }
    std::error_code error;
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) {
            return "could not create " + path.parent_path().string() + ": " + error.message();
        }
    }

    std::filesystem::path temporary = path;
    temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        out << text;
        out.flush();
        if (!out) {
            out.close();
            std::filesystem::remove(temporary, error);
            return "could not write " + temporary.string();
        }
    }
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        return "could not replace " + path.string() + ": " + error.message();
    }
    return std::nullopt;
}

FileText readSmallFile(const std::filesystem::path& path, std::size_t maxBytes) {
    FileText result;
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error)) {
        return result;  // Missing
    }
    result.status = FileText::Status::Unusable;
    const std::uintmax_t size = std::filesystem::file_size(path, error);
    if (error || size > maxBytes) {
        result.error = "the file is not a usable size";
        return result;
    }
    std::ifstream in(path, std::ios::binary);
    result.text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    if (in.bad()) {
        result.error = "the file could not be read";
        result.text.clear();
        return result;
    }
    result.status = FileText::Status::Ok;
    return result;
}

std::optional<std::filesystem::path> setAsideDamagedFile(const std::filesystem::path& path) {
    std::filesystem::path aside = path;
    aside += ".damaged";
    std::error_code error;
    std::filesystem::rename(path, aside, error);
    if (error) {
        return std::nullopt;
    }
    return aside;
}

std::filesystem::path userDataFile(const char* fileName) {
    const char* home = std::getenv("HOME");
    if (home == nullptr || *home == '\0') {
        return {};
    }
    return std::filesystem::path(home) / "Library" / "Application Support" / "Royal Checkers" /
           fileName;
}

}  // namespace checkers
