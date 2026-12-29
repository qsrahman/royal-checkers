#include "storage/file_io.h"

#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <system_error>

namespace checkers {

namespace {

// Writes the text and forces it to disk, so a power cut after the rename that follows cannot leave
// a renamed but empty file. std::ofstream cannot flush to the device, hence the POSIX calls.
bool writeAndSync(const std::filesystem::path& path, const std::string& text) {
    const int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        return false;
    }
    bool ok = true;
    for (std::size_t done = 0; ok && done < text.size();) {
        const ssize_t written = ::write(fd, text.data() + done, text.size() - done);
        if (written >= 0) {
            done += static_cast<std::size_t>(written);
        } else if (errno != EINTR) {
            ok = false;
        }
    }
#ifdef F_FULLFSYNC
    // On macOS plain fsync leaves the data in the drive's own cache.
    ok = ok && (::fcntl(fd, F_FULLFSYNC) != -1 || ::fsync(fd) == 0);
#else
    ok = ok && ::fsync(fd) == 0;
#endif
    return ::close(fd) == 0 && ok;
}

}  // namespace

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
    if (!writeAndSync(temporary, text)) {
        std::filesystem::remove(temporary, error);
        return "could not write " + temporary.string();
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
