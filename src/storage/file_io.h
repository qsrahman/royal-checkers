#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>

namespace checkers {

// Writes `text` through a temporary file next to `path` and renames it into place, creating the
// directory if needed, so a failure leaves any earlier file as it was. Returns an error message,
// or nothing on success.
std::optional<std::string> writeFileAtomically(const std::filesystem::path& path,
                                               const std::string& text);

struct FileText {
    enum class Status { Ok, Missing, Unusable };
    Status status = Status::Missing;
    std::string text;
    // Set when the status is Unusable.
    std::string error;
};

// Reads a regular file of at most `maxBytes`. A missing file is reported as such, not as an error.
FileText readSmallFile(const std::filesystem::path& path, std::size_t maxBytes);

// A Result (see loadWithParser) that carries only an error message, for refusing input.
template <typename Result>
Result refused(std::string message) {
    Result result;
    result.error = std::move(message);
    return result;
}

// Loads a small file of the given kind ("settings", "statistics") through `parse`, which turns its
// text into a Result. A missing file is not an error: it gives a default-constructed Result. A file
// that cannot be read gives a Result whose `error` says so. `Result` needs a default constructor
// and a string member `error`.
template <typename Result, typename Parse>
Result loadWithParser(const std::filesystem::path& path, std::size_t maxBytes, const char* kind,
                      Parse parse) {
    const FileText file = readSmallFile(path, maxBytes);
    switch (file.status) {
        case FileText::Status::Missing:
            return {};
        case FileText::Status::Unusable:
            return refused<Result>(std::string("the ") + kind + " file is not usable: " +
                                   file.error);
        case FileText::Status::Ok:
            break;
    }
    return parse(file.text);
}

// Renames a file we could not use to `path` + ".damaged", replacing an earlier one, so that it is
// kept for the user instead of being overwritten. Returns the new path, or nothing if the rename
// failed.
std::optional<std::filesystem::path> setAsideDamagedFile(const std::filesystem::path& path);

// ~/Library/Application Support/Royal Checkers/<fileName>; empty if the home directory is unknown.
std::filesystem::path userDataFile(const char* fileName);

}  // namespace checkers
