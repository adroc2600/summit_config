#pragma once
#include "Midi.h"
#include <optional>

namespace summit {
// Payload indices follow the single-patch table in docs/TRANSFER_RESEARCH.md.
// A dump mapping never authorizes an outgoing MIDI message.
struct SnapshotField {
    int parameter, payload;
    bool pair;
};

struct MenuField {
    std::string_view menu, group, field, options, initial, kind, notes;
    int parameter, payload, bias;
};
#include "Displays.inc"

std::string_view matrixLabel(const MenuField&, int code);

struct SinglePatch {
    static constexpr size_t size = 527;
    std::optional<PatchSlot> slot;
    std::string name;
    Bytes original;
    static std::optional<SinglePatch> parse(std::span<const Byte>);
    std::optional<int> read(int payload, bool pair = false) const;
};
} // namespace summit
