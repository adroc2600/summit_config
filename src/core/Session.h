#pragma once
#include "Capture.h"
#include "Midi.h"
#include <deque>
#include <functional>
#include <optional>

namespace summit {
enum class Part { single, a, b };

struct Routing {
    bool multi = false;
    int global = 1, a = 2, b = 3;
    bool valid() const;
    int channel(Part) const;
    std::optional<Part> destination(int ch) const;
};

struct State {
    std::optional<int> stored, reference, live, physical, pending, init, local;
    TimeMs lastObservation = -1, lastEdit = -1;
    bool dispatched = false;
    bool restored = false;
    std::optional<int> value() const { return local ? local : live; }
    bool operator==(const State&) const = default;
    bool modified() const { return reference && value() && reference != value(); }
};

struct Record {
    TimeMs time;
    std::string direction;
    int channel;
    Bytes bytes;
    std::string description;
};

class Session {
public:
    using SendProgram = std::function<bool(const ProgramChange&)>;
    using Send = std::function<bool(const CC&)>;
    Routing routing;
    Capture capture;
    std::deque<Record> log;
    std::optional<int> program; // Received PC, never populated by a hardware send.
    int programChannel = 0;
    std::optional<PatchSlot> observedSlot, sentSlot;
    bool patchOutput() const { return allowPatches; }
    bool patchPending() const { return selection.has_value(); }
    void enablePatches(bool);
    bool requestPatch(PatchSlot, TimeMs);
    std::optional<PatchSlot> displayedSlot() const { return observedSlot ? observedSlot : sentSlot; }
    std::string patchName; // Simulator name or user-supplied session label, never decoded.
    unsigned contextId = 0;
    bool simulated = false, connected = false, armed = false, firmware21 = false;
    int delayMs = 100;
    unsigned discarded = 0;

    void configure(Routing, bool simulation, bool online, bool firmware, TimeMs);
    void enable(bool);
    bool canEdit(Part, int id) const;
    const State& get(Part, int id) const;
    bool edit(Part, int id, int raw, TimeMs);
    bool restore(Part, int id, TimeMs);
    void baseline(Part);
    void receive(std::span<const Byte>, TimeMs);
    void partial(int count, TimeMs);
    void loss(unsigned count, TimeMs);
    void tick(TimeMs, const Send& send, const SendProgram& = {});
    void simulatePatch(int number, TimeMs, int bank = 1);
    void simulateMove(Part, int id, int raw, TimeMs);
    void clearLog();
    std::string exportLog() const;
private:
    struct Selection { PatchSlot slot; int channel; TimeMs started; TimeMs bankSent = -1; };
    std::optional<Selection> selection;
    bool allowPatches = false;
    TimeMs sentAt = -1;
    void dispatchPatch(TimeMs, const Send&, const SendProgram&);
    struct Intent { Part part; int id, raw; TimeMs time; };
    std::array<std::array<State, registry.size()>, 3> states {};
    Decoder decoder;
    std::deque<Intent> outgoing, replies;
    TimeMs nextSend = 0, lastPartial = -1;
    std::size_t logBytes = 0;
    void record(Record);
    void invalidate();
    void applySimulation(const Intent&, bool movement, TimeMs);
};
} // namespace summit
