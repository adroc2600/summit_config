#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace summit {

// Owned by the session thread. Copy a completed pair before exporting on a worker.
// An accepted frame has valid framing only. It need not be a Summit patch.
class Capture {
public:
    using Frame = std::vector<std::uint8_t>;
    static constexpr std::size_t maxFrameBytes = 1024 * 1024;

    static bool valid(std::span<const std::uint8_t> bytes);
    bool receive(std::span<const std::uint8_t> bytes);
    void invalidateLatest();

    // Each received frame can be pinned only once. Identical repeats are useful
    // observations when checking for bytes that vary without a parameter edit.
    bool setA();
    bool setB();
    void reset();

    const Frame& latest() const { return latest_; }
    const Frame& a() const { return a_; }
    const Frame& b() const { return b_; }
    std::string diff() const;
    std::string diff(std::size_t maxRows) const;

    // Returns an empty string on success. Never reuses an existing directory.
    std::string exportPair(const std::filesystem::path& newDirectory,
                           const std::string& metadata) const;

private:
    Frame latest_, a_, b_;
    bool fresh_ = false;
};

} // namespace summit
