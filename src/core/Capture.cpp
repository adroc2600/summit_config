#include "Capture.h"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <system_error>

namespace summit {
namespace {

void appendDecimal(std::string& out, int value) {
    char buffer[24];
    const auto result = std::to_chars(buffer, buffer + sizeof buffer, value);
    out.append(buffer, result.ptr);
}

void appendHex(std::string& out, std::size_t value, int digits) {
    out += "0x";
    for (int i = digits - 1; i >= 0; --i)
        out += "0123456789ABCDEF"[(value >> (i * 4)) & 15];
}

// C++17 exclusive creation mode also rejects a file inserted after mkdir.
bool writeNew(const std::filesystem::path& path, const void* data, std::size_t size) {
#ifdef _WIN32
    auto* file = _wfopen(path.c_str(), L"wbx");
#else
    auto* file = std::fopen(path.c_str(), "wbx");
#endif
    if (!file)
        return false;
    const bool written = std::fwrite(data, 1, size, file) == size;
    return std::fclose(file) == 0 && written;
}

} // namespace

bool Capture::valid(std::span<const std::uint8_t> bytes) {
    return bytes.size() >= 3 && bytes.size() <= maxFrameBytes
        && bytes.front() == 0xF0 && bytes.back() == 0xF7
        && std::all_of(bytes.begin() + 1, bytes.end() - 1,
                       [](std::uint8_t byte) { return byte < 0x80; });
}

bool Capture::receive(std::span<const std::uint8_t> bytes) {
    if (!valid(bytes)) {
        invalidateLatest();
        return false;
    }
    latest_ = Frame(bytes.begin(), bytes.end());
    fresh_ = true;
    return true;
}

void Capture::invalidateLatest() {
    latest_.clear();
    fresh_ = false;
}

bool Capture::setA() {
    if (!fresh_ || latest_.empty())
        return false;
    a_ = latest_;
    b_.clear();
    fresh_ = false;
    return true;
}

bool Capture::setB() {
    if (a_.empty() || !fresh_ || latest_.empty())
        return false;
    b_ = latest_;
    fresh_ = false;
    return true;
}

void Capture::reset() {
    invalidateLatest();
    a_.clear();
    b_.clear();
}

std::string Capture::diff() const {
    return diff(maxFrameBytes);
}

std::string Capture::diff(std::size_t maxRows) const {
    if (a_.empty() || b_.empty())
        return {};

    std::string out = "offset_dec\toffset_hex\told_hex\tnew_hex\tdelta_dec\n";
    std::size_t changes = 0;
    const auto shared = std::min(a_.size(), b_.size());
    const auto length = std::max(a_.size(), b_.size());
    for (std::size_t i = 0; i < length; ++i) {
        if (i < shared && a_[i] == b_[i])
            continue;
        if (++changes > maxRows)
            continue;
        appendDecimal(out, static_cast<int>(i));
        out += '\t';
        appendHex(out, i, 6);
        out += '\t';
        if (i < a_.size())
            appendHex(out, a_[i], 2);
        out += '\t';
        if (i < b_.size())
            appendHex(out, b_[i], 2);
        out += '\t';
        if (i < shared)
            appendDecimal(out, b_[i] - a_[i]);
        out += '\n';
    }
    out += "# A=" + std::to_string(a_.size()) + " bytes, B=" + std::to_string(b_.size())
         + " bytes, changes=" + std::to_string(changes) + ". F0 is offset 0. Delta is B minus A.\n";
    if (changes > maxRows)
        out += "# Preview only. Export the pair for all rows.\n";
    if (a_.size() != b_.size())
        out += "# Unequal lengths. Positional differences can reflect shifted bytes. Empty fields mean absent.\n";
    else if (changes == 0)
        out += "# Identical frames. No candidate offsets.\n";
    else
        out += "# Candidate offsets only. Repeat at several known values and without changes before interpreting bytes.\n";
    return out;
}

std::string Capture::exportPair(const std::filesystem::path& newDirectory,
                                const std::string& metadata) const {
    namespace fs = std::filesystem;
    if (a_.empty() || b_.empty())
        return "Capture both A and B before exporting.";
    if (newDirectory.native().find(fs::path::value_type{}) != fs::path::string_type::npos)
        return "Invalid capture directory.";
    std::error_code error;
    if (!fs::create_directory(newDirectory, error))
        return error ? "Cannot create capture directory. " + error.message()
                     : "Capture directory already exists. Choose a new name.";

    const auto report = diff();
    if (!writeNew(newDirectory / "A.syx", a_.data(), a_.size())
        || !writeNew(newDirectory / "B.syx", b_.data(), b_.size())
        || !writeNew(newDirectory / "diff.tsv", report.data(), report.size())
        || !writeNew(newDirectory / "metadata.txt", metadata.data(), metadata.size()))
        return "Incomplete export. Check the destination and retry with a new directory.";
    return {};
}

} // namespace summit
