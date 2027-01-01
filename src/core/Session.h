#pragma once
#include "Capture.h"
#include "Patch.h"
#include <map>
#include <deque>
#include <functional>
#include <optional>

namespace summit {
enum class Part { single, a, b };
enum class InitCheck { none, sent, matched, different };
enum class SingleCheck { none, sent, retrying, bufferOnly, failed };
enum class PatchRead { idle, settling, waiting, timedOut, wrongMode, failed };
enum class ChannelRead { idle, queued, waiting, received, failed };

struct Routing {
    bool multi = false;
    int global = 1, a = 2, b = 3;
    bool valid() const;
    bool shared() const {return global==a && a==b;}
    bool sharedMulti() const {return multi && shared();}
    bool distinct() const {return global!=a && global!=b && a!=b;}
    int channel(Part) const;
    int modeChannel(Part source, bool nextMulti) const;
    std::optional<Part> destination(int ch) const;
};

struct State {
    std::optional<int> stored, reference, live, physical, pending, init, local, snapshot;
    TimeMs lastObservation = -1, lastEdit = -1, lastDispatch = -1;
    bool dispatched = false;
    bool restored = false;
    std::optional<int> value() const { return local ? local : live ? live : snapshot; }
    bool fromPatch() const { return !local && !live && snapshot.has_value(); }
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

// -1 denotes an unavailable indication. These readings have no send capability.
struct PerformanceState {
    int pitch=8192, modulation=0;
    bool operator==(const PerformanceState&) const = default;
};
struct PanelReadings {
    PerformanceState wheels;
    bool pending=false;
    bool assignmentsKnown=false;
    int voice=-1, glide=-1, octave=-1, multiMode=-1, keyboardLayout=-1, splitNote=60;
    std::array<int,3> range{}, wave{}, loop{}, shapeSource{}, fmSource{};
    int modEnvelope=-1;
    std::array<int,4> lfoType{}, lfoSync{};
    std::array<int,2> animate{}, assignments{}, attack{}, release{};
    int slope=-1, shape=-1, env=-1, arp=-1, latch=-1, delay=-1, reverb=-1, chorus=-1, bypass=-1;
    bool operator==(const PanelReadings&) const = default;
};

struct ModRoute {
    std::string a, b, destination;
    std::optional<int> depth;
    bool active() const { return depth && *depth!=0; }
    bool usesAnimate(int index) const {
        const auto pad=index==0 ? "Animate1" : "Animate2";
        return a==pad || b==pad;
    }
    bool operator==(const ModRoute&) const = default;
};
using Routes=std::array<ModRoute,20>;

class Session {
public:
    using SendNote = std::function<bool(Note)>;
    using Keys = std::array<Byte,128>;
    bool playKey(Part, int number, int velocity, TimeMs, const SendNote&);
    void releaseKey(TimeMs, const SendNote&);
    Keys keys(std::optional<Part> part={}) const;
    // Estimate active voices from held pitches and the selected sound. The
    // Summit does not report individual voice allocation or release tails.
    static constexpr std::array<int,5> unisonVoices{1,2,3,4,8};
    std::array<int,2> voiceActivity(Part selected) const;
    int multiMode() const;
    bool fullScalePads=true;
    PerformanceState wheelPositions(Part part) const { return wheels[int(part)]; }
    using SendPerformance=std::function<bool(Performance)>;
    bool perform(Part, Gesture, int value, TimeMs, const SendPerformance&);
    void releasePerformance(TimeMs, const SendPerformance&);
    void clearGesture(Gesture, TimeMs, const SendPerformance&);
    std::optional<int> displayValue(Part part, std::string_view key) const;
    PanelReadings indicators(Part,bool compare=false) const;
    Routes routes(Part) const;
    struct PanelInput {
        std::optional<Part> part;
        int channel, id;
        unsigned revision;
        // A matrix Page message can identify a slot without identifying a part.
        std::optional<int> sharedSlot{};
    };
    std::optional<PanelInput> lastPanelInput() const { return panelInput; }
    struct SlotCheck {
        Part part;
        int id, requested;
        std::optional<int> observed;
    };
    std::optional<SlotCheck> lastSlotCheck() const { return slotCheck; }
    using ReadCurrent = std::function<bool(BufferMode)>;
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
    void enableAutoRead(bool on, TimeMs now);
    bool autoReading() const { return autoRead; }
    PatchRead readStatus() const { return readState; }
    bool readPending() const { return readState==PatchRead::settling || readState==PatchRead::waiting; }
    bool requestCurrent(TimeMs now);
    bool requestChannels();
    ChannelRead channelStatus() const { return channels; }
    void checkForSilentChanges(TimeMs now);
    bool backgroundRead() const { return checking && readPending(); }
    bool requestPatch(PatchSlot, TimeMs);
    bool requestInitialise(PatchSlot, TimeMs);
    bool initialiseSingle(TimeMs,const std::function<bool()>& sendInit);
    bool canInitialiseFrom(PatchSlot) const;
    InitCheck initCheck() const {return initResult;}
    SingleCheck singleCheck() const {return singleResult;}
    bool switchMode(Part source,bool multi,TimeMs,const Send&);
    bool selectScreen(Part,std::string_view,TimeMs,const Send&);
    bool selectMatrixPage(Part,int id,int page,TimeMs,const Send&);
    std::string_view takeScreen() { auto name=incomingScreen; incomingScreen={}; return name; }
    int channelRow() const { return settingsRow; }
    unsigned channelRevision=0;
    std::optional<PatchSlot> displayedSlot() const { return observedSlot ? observedSlot : sentSlot; }
    std::string patchName; // Simulator name or user-supplied session label, never decoded.
    unsigned contextId = 0, backupRevision = 0;
    int importSingles(std::span<const Byte> bytes);
    bool importMulti(std::span<const Byte> bytes);
    const MultiPatch* activeMulti() const { return multi ? &*multi : nullptr; }
    const Bytes* receivedPatch() const {
        if (preview || simulated) return nullptr;
        if (multi) return &multi->original;
        return current ? &current->original : nullptr;
    }
    bool hasCurrent() const { return receivedPatch()!=nullptr; }
    bool previewing() const { return preview; }
    bool linkPreview(PatchSlot);
    const SinglePatch* activeSingle() const;
    const SinglePatch* savedSingle(PatchSlot) const;
    const State* menuState(Part, const MenuField&) const;
    std::optional<int> menuValue(Part, const MenuField&) const;
    int knobTarget(Part part,int id) const;
    bool showingLfo4(Part part) const { return fourth[int(part)]; }
    void switchLfo(Part);
    // -1 uses Global so the Summit can apply its layout. 0, 1 and 2 override the note route.
    int keyboardLayout=-1, splitNote=60;
    bool simulated = false, connected = false, armed = false, firmware21 = false;
    int delayMs = 100;
    unsigned discarded = 0;

    void configure(Routing, bool simulation, bool online, bool firmware, TimeMs);
    void enable(bool);
    bool canEdit(Part, int id) const;
    const State& get(Part, int id) const;
    bool edit(Part, int id, int raw, TimeMs);
    bool canRandomize(Part) const;
    int randomize(Part, std::uint32_t seed, TimeMs);
    bool hasRandomUndo(Part part) const { return !randomUndo[int(part)].empty(); }
    int undoRandom(Part, TimeMs);
    bool restore(Part, int id, TimeMs);
    void baseline(Part);
    void receive(std::span<const Byte>, TimeMs);
    void partial(int count, TimeMs);
    void loss(unsigned count, TimeMs);
    void tick(TimeMs, const Send& send, const SendProgram& = {}, const ReadCurrent& = {});
    static std::string simulatedName(PatchSlot,bool multiMode=false);
    void simulatePatch(int number, TimeMs, int bank = 1);
    void simulateMove(Part, int id, int raw, TimeMs);
    void clearLog();
    std::string exportLog() const;
    std::string selectorHistory() const;
private:
    unsigned inputRevision=0;
    std::optional<PanelInput> panelInput;
    std::optional<SlotCheck> slotCheck;
    void observeSlot(Part,int id,int raw);
    std::string_view incomingScreen;
    int settingsRow=0;
    bool resumeChannelEdits=false;
    ChannelRead channels=ChannelRead::idle;
    TimeMs channelsSent=-1;
    void applyChannels(Routing,TimeMs);
    bool sendScreen(int channel,int screen,TimeMs,const Send&);
    void syncLfo(Part);
    std::array<Keys,16> incomingNotes{};
    std::array<PerformanceState,3> wheels{};
    std::array<std::optional<Performance>,4> gestures{};
    void observePerformance(Part,Gesture,int value,TimeMs,bool sent);
    std::array<std::optional<Note>,2> playing{};
    std::map<int,SinglePatch> singles;
    std::optional<SinglePatch> current;
    std::optional<MultiPatch> multi;
    std::optional<int> patchValue(Part, int payload, bool pair=false) const;
    bool preview = false;
    std::array<bool,3> fourth{};

    void useSnapshot(TimeMs replaceBefore = -1);
    void acceptSingle(SinglePatch, TimeMs replaceBefore = -1);
    struct Selection { PatchSlot slot; int channel; TimeMs started; bool resumeEdits; TimeMs bankSent = -1; bool initialise=false; };
    std::optional<Selection> selection;
    InitCheck initResult=InitCheck::none;
    std::array<std::array<bool,128>,2> failedInit{};
    SingleCheck singleResult=SingleCheck::none;
    std::optional<Part> retrySingle;
    void checkSingleRead(TimeMs,const Send&);
    bool allowPatches = false;
    bool autoRead = false;
    PatchRead readState = PatchRead::idle;
    TimeMs readDue = 0, lastRead = -1, lastActivity = -1;
    bool checking=false;
    // Single and Multi have distinct reply formats. Only one read is active,
    // but a retired request of either type may still need to drain.
    std::array<std::optional<TimeMs>,2> readSent{};
    bool wrongModeReply=false;
    void tickRead(TimeMs, const ReadCurrent&);
    void receiveDump(std::span<const Byte>, TimeMs, Decoded&);
    TimeMs sentAt = -1;
    void dispatchPatch(TimeMs, const Send&, const SendProgram&);
    struct Intent { Part part; int id, raw; TimeMs time; };
    std::array<std::array<State, registry.size()>, 3> states {};
    struct RandomEdit { int id, before, after; };
    std::array<std::vector<RandomEdit>,3> randomUndo;
    Decoder decoder;
    std::deque<Intent> outgoing, replies;
    TimeMs nextSend = 0, lastPartial = -1;
    std::size_t logBytes = 0;
    void record(Record);
    void invalidate();
    void enterMode(bool multi,TimeMs);
    void applySimulation(const Intent&, bool movement, TimeMs);
};
} // namespace summit
