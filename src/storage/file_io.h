#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>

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

// ~/Library/Application Support/Royal Checkers/<fileName>; empty if the home directory is unknown.
std::filesystem::path userDataFile(const char* fileName);

}  // namespace checkers
