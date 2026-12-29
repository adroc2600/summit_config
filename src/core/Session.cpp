#include "Session.h"
#include <algorithm>
#include <sstream>

namespace summit {
using std::to_string;

bool Routing::valid() const {
    auto inRange = [](int ch) { return ch > 0 && ch <= 16; };
    return inRange(global) && (!multi || (inRange(a) && inRange(b) && a != b && global != a && global != b));
}

int Routing::channel(Part part) const {
    if (!valid()) return 0;
    if (!multi) return part == Part::single ? global : 0;
    return part == Part::a ? a : part == Part::b ? b : 0;
}

std::optional<Part> Routing::destination(int ch) const {
    for (auto part : {Part::single, Part::a, Part::b})
        if (ch != 0 && channel(part) == ch) return part;
    return {};
}

void Session::record(Record entry) {
    if (simulated) entry.direction = "SIM " + entry.direction;
    logBytes += entry.bytes.size();
    log.push_back(std::move(entry));
    while (log.size() > 4096 || logBytes > 4 * Capture::maxFrameBytes) {
        logBytes -= log.front().bytes.size();
        log.pop_front();
        ++discarded;
    }
}

void Session::clearLog() {
    log.clear();
    logBytes = 0;
    discarded = 0;
}

std::string Session::exportLog() const {
    std::ostringstream out;
    out << "monotonic_ms\tdirection\tchannel\thex\tdecoded\n";
    for (const auto& item : log)
        out << item.time << '\t' << item.direction << '\t' << item.channel << '\t'
            << hex(item.bytes) << '\t' << item.description << '\n';
    return out.str();
}

void Session::invalidate() {
    decoder.clear();
    enable(false);
    states = {};
    otherRate={};
    fourth=false;
    program.reset();
    programChannel = 0;
    observedSlot.reset();
    sentSlot.reset();
    selection.reset();
    allowPatches = false;
    sentAt = -1;
    current.reset();
    preview=false;
    patchName.clear();
    ++contextId;
    capture.invalidateLatest();
    lastPartial = -1;
    nextSend = 0;
}

void Session::configure(Routing config, bool simulation, bool online, bool firmware, TimeMs now) {
    invalidate();
    capture.reset();
    singles.clear();
    ++backupRevision;
    routing = config;
    simulated = simulation;
    connected = online;
    firmware21 = simulation || firmware;
    record({now, "INFO", 0, {}, (online ? std::string("Online") : "Disconnected")
        + (routing.multi ? " / Multi" : " / Single") + " / Global " + to_string(config.global)
        + " / A " + to_string(config.a) + " / B " + to_string(config.b)
        + (config.valid() ? "" : " / invalid routing")});
    if (simulated && online && routing.valid()) simulatePatch(0, now);
}

void Session::enable(bool on) {
    armed = on && connected && routing.valid() && !selection && !preview;
    if (!armed) {
        outgoing.clear();
        replies.clear();
        for (auto& part : states)
            for (auto& state : part) {
                state.pending.reset();
                state.dispatched = false;
            }
    }
}

bool Session::canEdit(Part part, int id) const {
    if (preview || selection || !connected || !routing.channel(part) || id < 0 || id >= int(registry.size())) return false;
    if (registry[id].localOnly()) return true;
    return armed && writable(id)
        && (firmware21 || registry[id].firmware != "2.1");
}

const State& Session::get(Part part, int id) const {
    return states.at(static_cast<int>(part)).at(id);
}

bool Session::edit(Part part, int id, int raw, TimeMs now) {
    if (!canEdit(part, id) || !registry[id].accepts(raw)) return false;
    auto& state = states[int(part)][id];
    if (registry[id].localOnly()) {
        if (state.local == raw) return false;
        state.restored = state.modified() && state.reference == raw;
        state.local = raw;
        return true;
    }
    if (state.pending == raw || (!state.pending && state.live == raw)) return false;
    auto same = [=](const Intent& item) { return item.part == part && item.id == id; };
    auto it = std::find_if(outgoing.begin(), outgoing.end(), same);
    if (it != outgoing.end()) *it = {part, id, raw, now};
    else outgoing.push_back({part, id, raw, now});
    std::erase_if(replies, same);
    state.lastEdit = now;
    state.pending = raw;
    state.dispatched = false;
    return true;
}

bool Session::restore(Part part, int id, TimeMs now) {
    if (!canEdit(part, id)) return false;
    const auto& ref = get(part, id).reference;
    return ref && edit(part, id, *ref, now);
}

void Session::baseline(Part part) {
    if (!connected || !routing.channel(part)) return;
    for (int id : controlIds) {
        auto& state = states[int(part)][id];
        if (state.value() && !state.pending) {
            state.reference = state.value();
            state.restored = false;
        }
    }
}

const SinglePatch* Session::savedSingle(PatchSlot slot) const {
    if (!slot.valid()) return nullptr;
    auto it=singles.find((slot.bank-1)*128+slot.number);
    return it==singles.end() ? nullptr : &it->second;
}

const SinglePatch* Session::activeSingle() const {
    if (routing.multi || simulated) return nullptr;
    if (current) return &*current;
    auto slot=displayedSlot();
    return slot ? savedSingle(*slot) : nullptr;
}

void Session::useSnapshot(bool refreshed) {
    const auto* patch=activeSingle();
    if (!patch) return;
    // LFO 3 and 4 have separate free rates but share one panel control.
    for (const auto& field:menuFields) {
        if (field.menu!="LFO" || (field.field!="L3Rate" && field.field!="L4Rate")) continue;
        auto& rate=(field.field=="L4Rate")==fourth ? states[int(Part::single)][findParameter("local_global_rate")]
                                                  : otherRate[int(Part::single)];
        rate.snapshot=patch->read(field.payload);
        if (patch->slot) rate.stored=rate.snapshot;
    }
    for (const auto& field:snapshotFields) {
        auto& s=states[int(Part::single)][field.parameter];
        auto value=patch->read(field.payload,field.pair);
        if (value && !registry[field.parameter].accepts(*value)) value.reset();
        s.snapshot=value;
        if (patch->slot) s.stored=value;
        // Preserve explicit baselines, in-flight edits and local overrides.
        if (refreshed && !s.pending) s.live.reset();
    }
}

void Session::acceptSingle(SinglePatch patch) {
    if (patch.slot) {
        const auto slot=*patch.slot;
        singles.insert_or_assign((slot.bank-1)*128+slot.number,std::move(patch));
        if (slot==displayedSlot() && !current) useSnapshot(false);
    } else {
        current=std::move(patch);
        useSnapshot(true);
    }
    ++backupRevision;
}

// One complete current buffer or a collection of uniquely addressed stored Singles.
// Validate the entire file before changing a single value.
int Session::importSingles(std::span<const Byte> bytes) {
    if (simulated || routing.multi || !routing.valid() || selection || bytes.empty()
        || bytes.size()%SinglePatch::size || bytes.size()>512*SinglePatch::size) return 0;
    std::array<bool,512> seen{};
    std::vector<SinglePatch> decoded;
    for (size_t i=0;i<bytes.size();i+=SinglePatch::size) {
        auto patch=SinglePatch::parse(bytes.subspan(i,SinglePatch::size));
        if (!patch) return 0;
        if (patch->slot) {
            const int index=(patch->slot->bank-1)*128+patch->slot->number;
            if (seen[index]) return 0;
            seen[index]=true;
        } else if (bytes.size()!=SinglePatch::size) return 0;
        decoded.push_back(std::move(*patch));
    }
    if (!decoded.front().slot) {
        // An unaddressed file cannot establish which program is on the instrument.
        // Give it its own read-only context until the next program or current dump.
        invalidate();
        preview=true;
    }
    for (auto& patch:decoded) acceptSingle(std::move(patch));
    return int(decoded.size());
}

bool Session::linkPreview(PatchSlot slot) {
    if (!preview || !current || !slot.valid() || selection || simulated || routing.multi) return false;
    auto copy=*current;
    copy.slot=slot; // Only the in-memory index changes. Preserve all original bytes.
    acceptSingle(std::move(copy));
    return true;
}

void Session::switchLfo() {
    static const int rate=findParameter("local_global_rate");
    for (size_t i=0;i<states.size();++i) std::swap(states[i][rate],otherRate[i]);
    fourth=!fourth;
}

const State* Session::menuState(Part part, const MenuField& field) const {
    if (field.parameter>=0) return &get(part,field.parameter);
    if (field.menu=="LFO" && (field.field=="L3Rate" || field.field=="L4Rate")) {
        if ((field.field=="L4Rate")!=fourth) return &otherRate[int(part)];
        return &get(part,findParameter("local_global_rate"));
    }
    return nullptr;
}

std::optional<int> Session::menuValue(Part part, const MenuField& field) const {
    if (!routing.channel(part)) return {};
    if (auto s=menuState(part,field)) return s->value();
    const auto* patch=activeSingle();
    return patch ? patch->read(field.payload) : std::nullopt;
}

void Session::partial(int count, TimeMs now) {
    if (!connected || count <= 0) return;
    capture.invalidateLatest();
    if (lastPartial < 0) record({now, "IN", 0, {}, "Partial SysEx / " + to_string(count) + " bytes so far"});
    lastPartial = now;
}

void Session::loss(unsigned count, TimeMs now) {
    invalidate();
    record({now, "WARN", 0, {}, "Input loss / " + to_string(count) + " dropped / output disabled"});
}

void Session::receive(std::span<const Byte> bytes, TimeMs now) {
    if (!connected) return;
    if (bytes.size() > Capture::maxFrameBytes) { loss(1, now); return; }
    if (now < sentAt) {
        record({now, "IN", 0, Bytes(bytes.begin(), bytes.end()), "Stale input before patch change"});
        return;
    }
    auto decoded = decoder.decode(bytes, now);
    if (!bytes.empty() && bytes[0] == 0xf0) {
        lastPartial = -1;
        if (decoded.type == Event::sysex) {
            capture.receive(bytes);
            if (!simulated && !routing.multi && routing.valid() && !selection) {
                if (auto backup=SinglePatch::parse(bytes)) {
                    if (!backup->slot && preview) invalidate();
                    const bool stored=backup->slot.has_value();
                    acceptSingle(std::move(*backup));
                    decoded.text=stored ? "Summit Single / bank backup" : "Summit Single / current buffer";
                }
            }
        } else capture.invalidateLatest();
    }
    // An intervening selection on Global could retarget the pending Program Change.
    if (selection && decoded.type == Event::bank && decoded.channel == selection->channel
        && (bytes[1] == 0 ? decoded.value != 0 : decoded.value != selection->slot.bank)) {
        enablePatches(false);
        decoded.text += " / conflicting bank, patch request cancelled";
    }
    auto target = routing.destination(decoded.channel);
    if (decoded.type == Event::reset || (decoded.type == Event::program &&
        (target || decoded.channel == routing.global))) {
        const bool browsing = allowPatches && !selection;
        invalidate();
        if (decoded.type == Event::program) {
            program = decoded.value;
            programChannel = decoded.channel;
            if (decoded.channel == routing.global && routing.valid()) {
                allowPatches = browsing;
                if (decoded.bank) observedSlot = PatchSlot{decoded.bank,decoded.value};
                useSnapshot(false);
            }
        }
        decoded.text += " / context cleared";
    } else if (!preview && (decoded.type == Event::cc || decoded.type == Event::nrpn) && decoded.index>=0) {
        const int id = decoded.index;
        if (!target) decoded.text += " / outside route";
        else if (registry[id].accepts(decoded.value)) {
            auto& state = states[int(*target)][id];
            if (now < state.lastObservation || now < state.lastEdit) decoded.text += " / stale";
            else {
                // An observation takes precedence over older queued intent. Never echo it.
                auto same = [&](const Intent& item) { return item.part == *target && item.id == id; };
                std::erase_if(outgoing, same);
                std::erase_if(replies, same);
                state.restored = state.modified() && state.reference == decoded.value;
                state.live = decoded.value;
                state.pending.reset();
                state.dispatched = false;
                state.lastObservation = now;
            }
        }
    }
    record({now, "IN", decoded.channel, Bytes(bytes.begin(), bytes.end()), decoded.text});
}

void Session::enablePatches(bool on) {
    allowPatches = on && !simulated && connected && routing.valid();
    if (!allowPatches) selection.reset();
}

bool Session::requestPatch(PatchSlot slot, TimeMs now) {
    if (!slot.valid() || !connected || !routing.valid() || lastPartial >= 0) return false;
    if (simulated) {
        simulatePatch(slot.number,now,slot.bank);
        return true;
    }
    if (!allowPatches || selection || (sentAt >= 0 && now-sentAt < 80)) return false;
    enable(false); // Retire knob edits before the first bank byte.
    selection = Selection{slot, routing.global, now};
    return true;
}

// Novation's C017 example: CC 0 = 0, CC 32 = 3, then PC 17 just after the bank.
// Only an explicit UI request enters this path. Never send from receive().
void Session::dispatchPatch(TimeMs now, const Send& send, const SendProgram& sendProgram) {
    const auto job = *selection;
    const int ch = job.channel;
    auto abort = [&] {
        invalidate();
        record({now, "WARN", ch, {}, "Patch request interrupted / selection unknown / outputs disabled"});
    };
    if (simulated || !connected || !allowPatches || !routing.valid() || ch != routing.global
        || !send || !sendProgram || lastPartial >= 0 || now < job.started || now-job.started > 500)
        return abort();
    if (job.bankSent < 0) {
        const auto status = Byte(0xb0 + ch - 1);
        for (const auto& cc : {CC{status,0,0}, CC{status,32,Byte(job.slot.bank)}}) {
            if (!send(cc)) return abort();
            record({now, "OUT", ch, Bytes(cc.begin(),cc.end()), "Bank select / " + job.slot.code()});
        }
        selection->bankSent = now;
        return;
    }
    if (now-job.bankSent < 2) return; // A later timer tick, without blocking MIDI input.
    const ProgramChange pc{Byte(0xc0 + ch - 1),Byte(job.slot.number)};
    if (!sendProgram(pc)) return abort();
    invalidate();
    sentSlot = job.slot;
    useSnapshot(false);
    sentAt = now;
    allowPatches = true;
    record({now, "OUT", ch, Bytes(pc.begin(),pc.end()), "Program " + job.slot.code() + " / unconfirmed"});
}

void Session::tick(TimeMs now, const Send& send, const SendProgram& sendProgram) {
    if (selection) return dispatchPatch(now,send,sendProgram);
    if (lastPartial >= 0 && now - lastPartial > 2000) {
        lastPartial = -1;
        record({now, "WARN", 0, {}, "Incomplete SysEx / timeout"});
    }
    if (!armed || !connected) return;
    while (!replies.empty() && replies.front().time <= now) {
        const auto reply = replies.front();
        replies.pop_front();
        applySimulation(reply, false, now);
    }
    if (outgoing.empty() || now < nextSend) return;
    const Intent item = outgoing.front();
    outgoing.pop_front();
    auto& state = states[int(item.part)][item.id];
    if (!canEdit(item.part, item.id) || now - item.time > 1500) {
        state.pending.reset();
        record({now, "WARN", 0, {}, "Queued edit expired"});
        return;
    }
    const int channel = routing.channel(item.part);
    for (const auto& cc : encode(item.id, channel, item.raw)) {
        if (!simulated && (!send || !send(cc))) {
            enable(false);
            enablePatches(false);
            record({now, "WARN", channel, {}, "Output unavailable / disarmed"});
            return;
        }
        record({now, "OUT", channel, Bytes(cc.begin(), cc.end()),
                registry[item.id].address() + " / " + std::string(registry[item.id].name)
                + " = " + to_string(item.raw) + " / unconfirmed"});
    }
    state.dispatched = true;
    nextSend = now + 20;
    if (simulated) replies.push_back({item.part, item.id, item.raw, now + delayMs});
}

void Session::applySimulation(const Intent& item, bool movement, TimeMs now) {
    if (!simulated || !canEdit(item.part, item.id) || !registry[item.id].accepts(item.raw)) return;
    if (registry[item.id].localOnly()) {
        edit(item.part, item.id, item.raw, now);
        return;
    }
    for (const auto& message : encode(item.id, routing.channel(item.part), item.raw))
        receive(message, now);
    if (movement) states[int(item.part)][item.id].physical = item.raw;
}

void Session::simulateMove(Part part, int id, int raw, TimeMs now) {
    applySimulation({part, id, raw, now}, true, now);
}

void Session::simulatePatch(int number, TimeMs now, int bank) {
    if (!simulated || !connected || !routing.valid() || !PatchSlot{bank,number}.valid()) return;
    receive(CC{Byte(0xb0 + routing.global - 1), 0, 0},now);
    receive(CC{Byte(0xb0 + routing.global - 1), 32, Byte(bank)},now);
    receive(ProgramChange{Byte(0xc0 + routing.global - 1), Byte(number)}, now);
    enable(true);
    static constexpr const char* colours[] = {"Amber", "Silver", "Indigo", "Copper", "Glass", "Neon", "Velvet", "Polar"};
    static constexpr const char* sounds[] = {"Horizon", "Drift", "Mist", "Cloud", "Rain", "Tide", "Sky", "Light",
                                             "Echo", "Bloom", "Dawn", "Waves", "Glow", "Frost", "Dust", "Haze"};
    patchName = std::string(colours[number % 8]) + " " + sounds[number / 8];
    if (bank > 1) patchName += " " + std::string(1, "ABCD"[bank-1]);
    for (auto part : {Part::single, Part::a, Part::b}) {
        if (!routing.channel(part)) continue;
        int seed = (number + 128 * (bank - 1)) * 13 + (part == Part::b ? 31 : 0);
        auto& alternate=otherRate[int(part)];
        alternate.local=alternate.reference=(seed+31)%128;
        for (int id=0;id<int(registry.size());++id) {
            const auto& p = registry[id];
            if (!p.editable()) {
                if (p.low>=0 && p.high>=p.low)
                    states[int(part)][id].live=p.low+(seed+id*17)%(p.high-p.low+1);
                continue;
            }
            seed = (seed * 7 + 23) % 65521;
            const int value = p.low + seed % (p.high - p.low + 1);
            auto& s = states[int(part)][id];
            if (p.localOnly()) {
                s.local = s.reference = value;
                continue;
            }
            s.stored = s.reference = s.live = value;
            s.lastObservation = now;
        }
    }
    record({now, "INFO", 0, {}, "Synthetic patch loaded / generated values only"});
}
} // namespace summit
