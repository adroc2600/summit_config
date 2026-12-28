#include "Capture.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {
namespace fs = std::filesystem;
using summit::Capture;
using Frame = Capture::Frame;

// Synthetic non-commercial ID. No production Summit layout is implied.
const Frame original{0xF0, 0x7D, 0x7F, 0x00, 0x41, 0xF7};
const Frame modified{0xF0, 0x7D, 0x00, 0x01, 0x41, 0xF7};

void check(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}

void testFrames() {
    check(Capture::valid(original), "valid unknown payload rejected");
    check(Capture::valid(Frame{0xF0, 0x7D, 0xF7}), "short frame rejected");
    check(!Capture::valid({}), "empty input accepted");
    check(!Capture::valid(Frame{0xF0, 0xF7}), "empty payload accepted");
    check(!Capture::valid(Frame{0xF0, 0x7D, 0x01}), "truncated frame accepted");
    check(!Capture::valid(Frame{0xB0, 0x7D, 0xF7}), "incorrect start accepted");
    Frame candidate = original;
    for (int bad = 128; bad < 256; ++bad) {
        candidate[3] = static_cast<std::uint8_t>(bad);
        check(!Capture::valid(candidate), "status byte in frame accepted");
    }
    candidate = original;
    candidate.insert(candidate.end(), original.begin(), original.end());
    check(!Capture::valid(candidate), "concatenated frames accepted");

    Frame big(1024 * 1024, 0x7D);
    big.front() = 0xF0;
    big.back() = 0xF7;
    Capture capture;
    check(capture.receive(big) && capture.setA(), "1 MiB limit rejected");
    big[big.size() - 2] = 0;
    check(capture.receive(big) && capture.setB(), "large repeat rejected");
    check(capture.diff().find("1048574\t0x0FFFFE\t0x7D\t0x00\t-125\n") != std::string::npos,
          "large offset truncated");
    big.insert(big.begin() + 1, 0);
    check(!capture.receive(big) && capture.latest().empty(), "oversized frame accepted");
}

void testSession() {
    Capture capture;
    check(!capture.setA() && !capture.setB() && capture.diff().empty(), "empty pins");
    Frame input = original;
    check(capture.receive(input) && !capture.setB(), "B before A");
    input[3] = 1;
    check(capture.setA() && capture.a() == original, "A aliases caller");
    check(!capture.setA() && !capture.setB(), "same receive reused");
    check(capture.receive(modified), "fresh B rejected");
    capture.invalidateLatest();
    check(capture.latest().empty() && !capture.setB(), "stale observation reused");
    check(capture.receive(modified) && !capture.receive(Frame{0xF0}), "bad frame accepted");
    check(!capture.setB() && capture.a() == original, "invalid observation reused or A lost");
    check(capture.receive(original) && capture.setB(), "identical repeat rejected");
    check(capture.diff().find("Identical frames") != std::string::npos, "identical diff");
    check(capture.receive(modified) && capture.setB() && !capture.setB(), "B freshness");
    check(capture.a() == original && capture.b() == modified, "pinned content lost");
    const auto full = capture.diff();
    check(full.find("2\t0x000002\t0x7F\t0x00\t-127\n") != std::string::npos, "negative delta");
    check(full.find("3\t0x000003\t0x00\t0x01\t1\n") != std::string::npos, "positive delta");
    check(full.find("changes=2") != std::string::npos, "change count");
    const auto preview = capture.diff(1);
    check(preview.find("Preview only") != std::string::npos
          && preview.find("0x000003") == std::string::npos, "unbounded preview");
    check(capture.receive(modified) && capture.setA() && capture.b().empty(), "new A kept old B");
    const Frame shorter{0xF0, 0x7D, 0xF7};
    check(capture.receive(shorter) && capture.setB(), "short B");
    check(capture.diff().find("5\t0x000005\t0xF7\t\t\n") != std::string::npos, "missing B byte");
    check(capture.receive(shorter) && capture.setA(), "short A");
    check(capture.receive(original) && capture.setB(), "long B");
    check(capture.diff().find("5\t0x000005\t\t0xF7\t\n") != std::string::npos, "missing A byte");
    capture.reset();
    check(capture.latest().empty() && capture.a().empty() && capture.b().empty()
          && capture.diff().empty() && !capture.setA(), "reset did not clear captures");
}

struct TempDirectory {
    const fs::path path = fs::temp_directory_path() /
        ("summit-capture-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    TempDirectory() { check(fs::create_directory(path), "test directory unavailable"); }
    ~TempDirectory() {
        std::error_code ignored;
        fs::remove_all(path, ignored);
    }
};

std::string read(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    check(file.is_open(), "missing export file");
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

void testExport() {
    TempDirectory scratch;
    const auto path = scratch.path / u8"capture 01 Δ 音";
    const std::string metadata = "Origin = synthetic\nTest = two bytes\n";
    Capture capture;
    check(!capture.exportPair(path, metadata).empty() && !fs::exists(path), "incomplete pair exported");
    check(capture.receive(original) && capture.setA()
          && capture.receive(modified) && capture.setB(), "cannot pin test pair");
    check(!capture.exportPair(scratch.path, metadata).empty(), "existing directory accepted");
    check(!capture.exportPair(scratch.path / "missing" / "child", metadata).empty(), "missing parent");
    Capture snapshot = capture;
    capture.reset();
    check(snapshot.exportPair(path, metadata).empty(), "pair export failed");
    const auto a = read(path / "A.syx");
    const auto b = read(path / "B.syx");
    check(Frame(a.begin(), a.end()) == original && Frame(b.begin(), b.end()) == modified,
          "unknown bytes changed");
    check(read(path / "diff.tsv") == snapshot.diff(), "report changed");
    check(read(path / "metadata.txt") == metadata, "metadata changed");
    check(!snapshot.exportPair(path, "replacement").empty(), "overwrite succeeded");
    check(read(path / "metadata.txt") == metadata, "existing metadata overwritten");
    check(!snapshot.exportPair(path / "A.syx", metadata).empty(), "file path accepted");
}
} // namespace

int main() {
    try {
        testFrames();
        testSession();
        testExport();
        std::cout << "Capture tests passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
