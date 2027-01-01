#pragma once
#include "Midi.h"
#include <optional>

namespace summit {
// Payload indices follow the single-patch table in docs/TRANSFER_RESEARCH.md.
// A dump mapping never authorizes an outgoing MIDI message.
struct SnapshotField {
    int parameter, payload;
    bool pair;
    int simulatedInit;
};

struct MenuField {
    std::string_view menu, group, field, options, initial, kind, notes;
    int parameter, payload, bias;
};
#include "Displays.inc"

// Screen order for the 16 main and four FX routes.
enum MatrixColumn { sourceA, sourceB, destinationColumn, depthColumn };
using MatrixFields=std::array<std::array<const MenuField*,4>,20>;
const MatrixFields& matrixFields();
std::string_view matrixLabel(const MenuField&, int code);

// Fixed read requests. The separate Init frame is pinned by tools/displays.py.
enum class BufferMode { single, multi, settings };
constexpr std::array<Byte,15> currentRequest(BufferMode mode) {
    return {0xf0,0x00,0x20,0x29,0x01,0x11,0x01,0x33,
            Byte(mode==BufferMode::settings ? 0x44 : mode==BufferMode::multi ? 0x42 : 0x40),0,0,0,0,0,0xf7};
}

struct MidiChannels {
    int global, a, b;
    static std::optional<MidiChannels> parse(std::span<const Byte>);
};

struct SinglePatch {
    static constexpr size_t size = 527;
    std::optional<PatchSlot> slot;
    std::string name;
    Bytes original;
    static std::optional<SinglePatch> parse(std::span<const Byte>);
    std::optional<int> read(int payload, bool pair = false) const;
};

struct MultiPatch {
    static constexpr size_t size = 1039;
    std::string name;
    std::array<std::string,2> partNames;
    Bytes original;
    static std::optional<MultiPatch> parse(std::span<const Byte>);
    std::optional<int> read(bool partB, int payload, bool pair = false) const;
};
} // namespace summit
