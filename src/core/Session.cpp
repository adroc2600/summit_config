#include "Session.h"
#include <algorithm>
#include <sstream>

namespace summit {
using std::to_string;

// Dual filter shape and the additional filter separation destination are display-only.
static bool acceptsObservation(const Parameter& p,int value) {
    return p.accepts(value) || (p.id=="filter_shape" && value==3) ||
        (p.control==Control::matrix && p.id.starts_with("mod_matrix_") && p.id.ends_with("_destination") && value==37);
}

bool Routing::valid() const {
    auto inRange = [](int ch) { return ch > 0 && ch <= 16; };
    return inRange(global) && (!multi || shared() || (inRange(a) && inRange(b) && distinct()));
}

int Routing::channel(Part part) const {
    if (!valid()) return 0;
    if (!multi) return part == Part::single ? global : 0;
    return part == Part::a ? a : part == Part::b ? b : 0;
}

int Routing::modeChannel(Part source, bool nextMulti) const {
    // Validate all three channels even when retrying a mode already selected locally.
    auto both=*this;
    both.multi=true;
    // Multi dispatches Global before either part. It drops panel NRPNs
    // on that path even if both parts have the same channel as Global.
    if (!both.valid() || (!nextMulti && shared())) return 0;
    return nextMulti ? (source==Part::single ? global : 0) : both.channel(source);
}

std::optional<Part> Routing::destination(int ch) const {
    // A shared channel identifies the instrument, never an individual Multi part.
    if (sharedMulti()) return {};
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

// Keep the troubleshooting summary independent of the full export. Only
// short, decoded panel selectors are relevant. No notes, patch data or names.
std::string Session::selectorHistory() const {
    int count=0;
    std::string events;
    for (auto i=log.rbegin();i!=log.rend() && count<8;++i) {
        if (i->bytes.size()!=3 || (i->bytes[0]&0xf0)!=0xb0 || i->bytes[1]!=6) continue;
        const auto& d=i->description;
        if (!d.starts_with("Request ") && !d.starts_with("Summit ") &&
            d.find("Mod Matrix Selection")==std::string::npos) continue;
        events=i->direction+" ch "+to_string(i->channel)+" / "+d+"\n"+events;
        ++count;
    }
    return events;
}

void Session::invalidate() {
    decoder.clear();
    incomingNotes={};
    wheels={};
    keyboardLayout=-1;
    panelInput.reset();
    slotCheck.reset();
    incomingScreen={};
    settingsRow=0;
    if (channels==ChannelRead::queued || channels==ChannelRead::waiting) channels=ChannelRead::idle;
    enable(false);
    states = {};
    fourth={};
    program.reset();
    programChannel = 0;
    observedSlot.reset();
    sentSlot.reset();
    selection.reset();
    singleResult=SingleCheck::none;
    retrySingle.reset();
    initResult=InitCheck::none;
    allowPatches = false;
    sentAt = -1;
    // Retain only the in-flight deadline so a late untagged reply is discarded.
    readState=PatchRead::idle;
    checking=false;
    lastRead=lastActivity=-1;
    current.reset();
    multi.reset();
    preview=false;
    patchName.clear();
    ++contextId;
    capture.invalidateLatest();
    lastPartial = -1;
    nextSend = 0;
}

void Session::configure(Routing config, bool simulation, bool online, bool firmware, TimeMs now) {
    invalidate();
    channels=ChannelRead::idle;
    autoRead=false;
    playing={};
    gestures={};
    capture.reset();
    singles.clear();
    failedInit={};
    ++backupRevision;
    routing = config;
    simulated = simulation;
    connected = online;
    firmware21 = simulation || firmware;
    record({now, "INFO", 0, {}, (online ? std::string("Online") : "Disconnected")
        + (routing.multi ? " / Multi" : " / Single") + " / Global " + to_string(config.global)
        + " / A " + to_string(config.a) + " / B " + to_string(config.b)
        + (!config.valid() ? " / invalid routing" : config.sharedMulti() ? " / shared Multi, part edits unavailable" : "")});
    if (simulated && online && routing.valid()) simulatePatch(0, now);
}

// Only pointer gestures enter this path. Incoming MIDI never calls the sender.
bool Session::playKey(Part part, int number, int velocity, TimeMs now, const SendNote& send) {
    if (!connected || selection || preview || !routing.channel(part) || number<0 || number>127 ||
        velocity<=0 || velocity>127) return false;
    releaseKey(now,send);
    // In the default Multi route let the Summit apply its own split, layer
    // or selected Dual part. Explicit app layouts still send on part channels.
    retrySingle.reset();
    const bool global=routing.multi && (keyboardLayout<0 || routing.sharedMulti());
    const bool layer=routing.multi && !global && keyboardLayout==0;
    if (routing.multi && keyboardLayout==1) part=number<splitNote ? Part::a : Part::b;
    const std::array targets{layer ? Part::a : part,Part::b};
    for (int i=0;i<(layer?2:1);++i) {
        const Note note{global ? routing.global : routing.channel(targets[i]),number,velocity};
        if (!simulated && (!send || !send(note))) {
            releaseKey(now,send); // Roll back the first Note On if a layered send fails.
            return false;
        }
        playing[i]=note;
        const auto bytes=note.bytes();
        record({now,"OUT",note.channel,Bytes(bytes.begin(),bytes.end()),"Keyboard / note on "+to_string(number)});
    }
    return true;
}

void Session::releaseKey(TimeMs now, const SendNote& send) {
    for (auto& active:playing) if (active) {
        const Note off{active->channel,active->number,0};
        active.reset();
        const auto bytes=off.bytes();
        if (!simulated && (!send || !send(off))) {
            record({now,"WARN",off.channel,{},"Keyboard release failed / check output"});
            continue;
        }
        record({now,"OUT",off.channel,Bytes(bytes.begin(),bytes.end()),"Keyboard / note off "+to_string(off.number)});
    }
}

Session::Keys Session::keys(std::optional<Part> part) const {
    Keys visible{};
    for (int ch=1;ch<=16;++ch) {
        if (ch!=routing.global && (!routing.destination(ch) || (part && routing.destination(ch)!=part))) continue;
        for (size_t n=0;n<visible.size();++n)
            visible[n]=std::max(visible[n],incomingNotes[ch-1][n]);
    }
    for (const auto& note:playing) if (note && (!part || note->channel==routing.global || routing.destination(note->channel)==part))
        visible[note->number]=Byte(note->velocity);
    return visible;
}

void Session::enable(bool on) {
    resumeChannelEdits=false;
    armed = on && connected && routing.valid() && !selection && !preview;
    if (!armed) {
        retrySingle.reset();
        randomUndo={};
        if (selection) selection->resumeEdits=false;
        outgoing.clear();
        replies.clear();
        for (auto& part : states)
            for (auto& state : part) {
                state.pending.reset();
                state.dispatched = false;
            }
        for (auto part:{Part::single,Part::a,Part::b}) syncLfo(part);
    }
}

bool Session::canEdit(Part part, int id) const {
    if (preview || selection || !connected || !routing.channel(part) || id < 0 || id >= int(registry.size())) return false;
    if (registry[id].localOnly()) return simulated || registry[id].id!="local_master";
    if (routing.sharedMulti()) return false;
    return armed && writable(id)
        && (firmware21 || registry[id].firmware != "2.1");
}

const State& Session::get(Part part, int id) const {
    return states.at(static_cast<int>(part)).at(id);
}

bool Session::edit(Part part, int id, int raw, TimeMs now) {
    if (!canEdit(part, id) || !registry[id].accepts(raw)) return false;
    retrySingle.reset();
    auto& state = states[int(part)][id];
    if (registry[id].localOnly()) {
        if (state.local == raw) return false;
        state.restored = state.modified() && state.reference == raw;
        state.local = raw;
        state.lastEdit=now;
        return true;
    }
    // An explicit matrix page selection can restore a page changed on the
    // instrument while its previous selection was still unconfirmed.
    if ((simulated || !registry[id].matrixSelector()) &&
        (state.pending == raw || (!state.pending && state.live == raw))) return false;
    auto same = [=](const Intent& item) { return item.part == part && item.id == id; };
    auto it = std::find_if(outgoing.begin(), outgoing.end(), same);
    if (it != outgoing.end()) *it = {part, id, raw, now};
    else if (registry[id].matrixSelector()) outgoing.push_front({part,id,raw,now});
    else outgoing.push_back({part, id, raw, now});
    std::erase_if(replies, same);
    state.lastEdit = now;
    state.pending = raw;
    if (registry[id].id=="lfo_3_4_select") syncLfo(part);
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
    for (int id=0;id<int(registry.size());++id) {
        if (!registry[id].editable()) continue;
        auto& state = states[int(part)][id];
        if (state.value() && !state.pending) {
            state.reference = state.value();
            state.restored = false;
        }
    }
}

const SinglePatch* Session::savedSingle(PatchSlot slot) const {
    if (routing.multi || !slot.valid()) return nullptr;
    auto it=singles.find((slot.bank-1)*128+slot.number);
    return it==singles.end() ? nullptr : &it->second;
}

const SinglePatch* Session::activeSingle() const {
    if (routing.multi || simulated) return nullptr;
    if (current) return &*current;
    auto slot=displayedSlot();
    return slot ? savedSingle(*slot) : nullptr;
}

std::optional<int> Session::patchValue(Part part, int payload, bool pair) const {
    if (part==Part::single) {
        if (auto* patch=activeSingle()) return patch->read(payload,pair);
    } else if (multi) return multi->read(part==Part::b,payload,pair);
    return {};
}

void Session::observeSlot(Part part,int id,int raw) {
    if (slotCheck && slotCheck->part==part && slotCheck->id==id && !slotCheck->observed)
        slotCheck->observed=raw;
}

void Session::useSnapshot(TimeMs replaceBefore) {
    const auto* single=activeSingle();
    if (!single && !multi) return;
    const bool stored=single && single->slot;
    auto merge=[&](Part part,int id,std::optional<int> value) {
        auto& s=states[int(part)][id];
        s.snapshot=value;
        if (stored) s.stored=value;
        // Only a current read started after submission can supersede that intent.
        // Preserve unsent edits, explicit references and newer input.
        if (value && hasCurrent() && s.pending && s.dispatched && s.lastDispatch>=0 && s.lastDispatch<replaceBefore) {
            if (registry[id].matrixSelector()) observeSlot(part,id,*value);
            s.pending.reset();
            s.dispatched=false;
        }
        if (hasCurrent() && !s.reference) s.reference=value;
        if (s.lastObservation<replaceBefore && !s.pending) s.live.reset();
    };
    for (const auto part:{Part::single,Part::a,Part::b}) {
        if (!routing.channel(part)) continue;
        for (const auto& field:snapshotFields) {
            auto value=patchValue(part,field.payload,field.pair);
            const auto& parameter=registry[field.parameter];
            // Preserve unknown matrix codes from the patch for numeric display.
            // The editor and incoming NRPNs still use the bounded live ranges.
            if (value && parameter.control!=Control::matrix && !acceptsObservation(parameter,*value)) value.reset();
            merge(part,field.parameter,value);
        }
        syncLfo(part);
    }
}

void Session::acceptSingle(SinglePatch patch, TimeMs replaceBefore) {
    if (patch.slot) {
        const auto slot=*patch.slot;
        singles.insert_or_assign((slot.bank-1)*128+slot.number,std::move(patch));
        if (slot==displayedSlot() && !current) useSnapshot();
    } else {
        current=std::move(patch);
        useSnapshot(replaceBefore);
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

bool Session::importMulti(std::span<const Byte> bytes) {
    if (simulated || !routing.multi || !routing.valid() || selection) return false;
    auto patch=MultiPatch::parse(bytes);
    if (!patch) return false;
    invalidate();
    preview=true;
    multi=std::move(patch);
    useSnapshot();
    ++backupRevision;
    return true;
}

bool Session::linkPreview(PatchSlot slot) {
    if (!preview || !current || !slot.valid() || selection || simulated || routing.multi) return false;
    auto copy=*current;
    copy.slot=slot; // Only the in-memory index changes. Preserve all original bytes.
    acceptSingle(std::move(copy));
    return true;
}

// A panel knob keeps its physical ID. Resolve the actual parameter before
// queueing so a later change of source cannot retarget a pending gesture.
int Session::knobTarget(Part part,int id) const {
    struct Binding { int knob, selector, second, third; };
    static const Binding sources[]{
        {findParameter("oscillator_1_manual_shape"),findParameter("oscillator_1_shape_source"),
            findParameter("oscillator_1_modenv1_shape"),findParameter("oscillator_1_lfo1_shape")},
        {findParameter("oscillator_2_manual_shape"),findParameter("oscillator_2_shape_source"),
            findParameter("oscillator_2_modenv1_shape"),findParameter("oscillator_2_lfo1_shape")},
        {findParameter("oscillator_3_manual_shape"),findParameter("oscillator_3_shape_source"),
            findParameter("oscillator_3_modenv1_shape"),findParameter("oscillator_3_lfo1_shape")},
        {findParameter("fm_osc3_1_manual_amount"),findParameter("fm_osc3_1_source"),
            findParameter("fm_osc3_1_modenv_amount"),findParameter("fm_osc3_1_lfo_amount")},
        {findParameter("fm_osc1_2_manual_amount"),findParameter("fm_osc1_2_source"),
            findParameter("fm_osc1_2_modenv_amount"),findParameter("fm_osc1_2_lfo_amount")},
        {findParameter("fm_osc2_3_manual_amount"),findParameter("fm_osc2_3_source"),
            findParameter("fm_osc2_3_modenv_amount"),findParameter("fm_osc2_3_lfo_amount")},
        {findParameter("filter_ampenv_filter"),findParameter("filter_env_select"),findParameter("filter_modenv1_filter"),-1},
        {findParameter("delay_time"),findParameter("delay_sync"),findParameter("delay_sync_time"),-1},
        {findParameter("lfo_1_rate"),findParameter("lfo_1_range"),-1,findParameter("lfo_1_sync_rate")},
        {findParameter("lfo_2_rate"),findParameter("lfo_2_range"),-1,findParameter("lfo_2_sync_rate")},
        {findParameter("lfo_3_rate"),findParameter("lfo_3_sync"),findParameter("lfo_3_sync_rate"),-1},
        {findParameter("lfo_4_rate"),findParameter("lfo_4_sync"),findParameter("lfo_4_sync_rate"),-1}
    };
    static const int global3=findParameter("lfo_3_rate"), global4=findParameter("lfo_4_rate");
    if (id==global3 && showingLfo4(part)) id=global4;
    for (auto& b:sources) if (b.knob==id) {
        const auto& state=get(part,b.selector);
        const auto source=state.pending ? state.pending : state.value();
        if (source==1 && b.second>=0) return b.second;
        if (source==2 && b.third>=0) return b.third;
    }
    return id;
}

void Session::switchLfo(Part part) {
    const auto i=int(part);
    fourth[i]=!fourth[i];
}

void Session::syncLfo(Part part) {
    if (showingLfo4(part)!=(displayValue(part,"lfo_3_4_select")==1)) switchLfo(part);
}

const State* Session::menuState(Part part, const MenuField& field) const {
    if (field.parameter>=0) return &get(part,field.parameter);
    return nullptr;
}

std::optional<int> Session::menuValue(Part part, const MenuField& field) const {
    if (!routing.channel(part)) return {};
    if (auto s=menuState(part,field)) return s->pending ? s->pending : s->value();
    return patchValue(part,field.payload);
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
    // Never issue a delayed mode request over subsequent performance or control activity.
    if (!bytes.empty() && bytes[0]<0xf0) retrySingle.reset();
    if (!bytes.empty() && bytes[0]<0xf8) lastActivity=now;
    if (!bytes.empty() && bytes[0] == 0xf0) {
        lastPartial = -1;
        if (decoded.type==Event::sysex) receiveDump(bytes,now,decoded);
        else capture.invalidateLatest();
    }
    // An intervening selection on Global could retarget the pending Program Change.
    if (selection && decoded.type == Event::bank && decoded.channel == selection->channel
        && (bytes[1] == 0 ? decoded.value != 0 : decoded.value != selection->slot.bank)) {
        enablePatches(false);
        decoded.text += " / conflicting bank, patch request cancelled";
    }
    auto target = routing.destination(decoded.channel);
    if (routing.valid() && (target || decoded.channel==routing.global)) {
        if (decoded.type==Event::note) incomingNotes[decoded.channel-1][decoded.index]=Byte(decoded.value);
        if (decoded.type==Event::cc && (bytes[1]==120 || bytes[1]==123)) incomingNotes[decoded.channel-1]={};
    }
    if (target && !preview) {
        if (decoded.type==Event::pitch || decoded.type==Event::modulation)
            observePerformance(*target,decoded.type==Event::pitch ? Gesture::pitch : Gesture::modulation,decoded.value,now,false);
    }
    if (decoded.type==Event::channelSetting) {
        if (!simulated && connected && !preview && decoded.channel==routing.global) {
            auto next=routing;
            int& channel=decoded.index==1 ? next.a : decoded.index==2 ? next.b : next.global;
            channel=decoded.value;
            applyChannels(next,now);
            incomingScreen="Settings";
            settingsRow=decoded.index;
        } else decoded.text+=" / outside route";
    } else if (decoded.type==Event::menu) {
        settingsRow=0;
        if (connected && !preview && routing.valid() && (target || decoded.channel==routing.global))
            incomingScreen=summitScreens[decoded.value];
        else decoded.text+=" / outside route";
    } else if (decoded.type==Event::mode) {
        // A return to Single can be reported on Global or the active part.
        const bool nextMulti=decoded.value==1;
        const bool source=decoded.channel==routing.global || (!nextMulti && target.has_value());
        // After transmission the provisional route is Single. An indication
        // on either configured part is still relevant to that pending switch.
        if (!nextMulti && !routing.multi && singleResult!=SingleCheck::none &&
            (source || decoded.channel==routing.a || decoded.channel==routing.b))
            singleResult=SingleCheck::none;
        auto next=routing;
        next.multi=nextMulti;
        if (source && !preview && routing.valid() && next.valid()) {
            if (nextMulti!=routing.multi) enterMode(nextMulti,now);
            // The hardware sends the current mode again when leaving a menu.
            if (bytes[1]==6) incomingScreen=summitScreens[decoded.value];
        } else decoded.text+=" / outside route";
    } else if (decoded.type == Event::reset || (decoded.type == Event::program &&
        (target || decoded.channel == routing.global))) {
        const bool browsing = allowPatches && !selection;
        const bool resumeEdits = armed && !selection;
        const bool partChange = decoded.type==Event::program && routing.multi && target.has_value();
        const auto lastObserved=observedSlot;
        const auto lastSent=sentSlot;
        const auto submitted=sentAt;
        const bool initEcho=initResult==InitCheck::sent && lastSent && decoded.type==Event::program &&
            decoded.channel==routing.global && decoded.value==lastSent->number && now-submitted<=500 &&
            (decoded.bank ? decoded.bank==lastSent->bank : !decoded.bankSelected);
        invalidate();
        if (initEcho) initResult=InitCheck::sent;
        if (decoded.type == Event::program) {
            enable(resumeEdits);
            program = decoded.value;
            programChannel = decoded.channel;
            if (partChange) {
                // A part program never addresses the parent Multi. Refresh both
                // sounds, retaining the last Global location and its provenance.
                observedSlot=lastObserved;
                sentSlot=lastSent;
                sentAt=submitted;
                allowPatches=browsing;
                decoded.text+=" / part program, keeping Global position";
            } else if (decoded.channel == routing.global && routing.valid()) {
                allowPatches = browsing;
                if (decoded.bank) observedSlot = PatchSlot{decoded.bank,decoded.value};
                else if (!decoded.bankSelected && lastSent && submitted>=0 && now-submitted<=500 &&
                         lastSent->number==decoded.value) {
                    // A prompt program-only echo cannot confirm the bank. Keep
                    // the submitted position as Sent for the next +/- step.
                    sentSlot=lastSent;
                    sentAt=submitted;
                }
                useSnapshot();
            }
            if (autoRead) requestCurrent(now);
        }
        decoded.text += " / context cleared";
    } else if (!preview && (decoded.type == Event::cc || decoded.type == Event::nrpn ||
                           (decoded.type==Event::pair && decoded.value>=0)) && decoded.index>=0) {
        const int id = decoded.index;
        const auto& parameter=registry[id];
        const bool isPanel=!simulated && (parameter.editable() ||
            std::any_of(std::begin(menuFields),std::end(menuFields),[id](const MenuField& f){return f.parameter==id;}));
        if (!acceptsObservation(registry[id],decoded.value)) decoded.text += " / outside known range";
        else if (routing.sharedMulti() && decoded.channel==routing.global) {
            if (parameter.matrixSelector()) {
                // On a shared channel the Page keys still transmit. Keep this
                // presentation-only so neither part acquires a guessed value.
                panelInput=PanelInput{{},decoded.channel,id,++inputRevision,decoded.value};
                incomingScreen={};
                decoded.text+=" / shared Multi page only, part unknown";
            } else decoded.text += " / shared Multi, part unknown, use current patch read";
        } else if (!target) {
            decoded.text += " / outside route";
            if (isPanel) panelInput=PanelInput{target,decoded.channel,id,++inputRevision};
        } else {
            auto& state = states[int(*target)][id];
            if (now < state.lastObservation || now < state.lastEdit) decoded.text += " / stale";
            else {
                // An observation takes precedence over older queued intent. Never echo it.
                auto same = [&](const Intent& item) { return item.part == *target && item.id == id; };
                std::erase_if(outgoing, same);
                std::erase_if(replies, same);
                state.restored = state.modified() && state.reference == decoded.value;
                if (parameter.matrixSelector() && state.dispatched && state.pending)
                    observeSlot(*target,id,decoded.value);
                state.live = decoded.value;
                state.pending.reset();
                state.dispatched = false;
                state.lastObservation = now;
                if (registry[id].id=="lfo_3_4_select") syncLfo(*target);
                if (isPanel) panelInput=PanelInput{target,decoded.channel,id,++inputRevision};
            }
        }
    }
    record({now, "IN", decoded.channel, Bytes(bytes.begin(), bytes.end()), decoded.text});
}

// Current replies carry no request ID or slot. Coalesce rapid program changes,
// then wait for the previous reply of the same type to drain or expire.
static constexpr TimeMs settleMs=180, readTimeoutMs=1800;

void Session::enableAutoRead(bool on, TimeMs now) {
    autoRead=on && !simulated && connected && routing.valid();
    if (!autoRead) {
        readState=PatchRead::idle;
        retrySingle.reset();
        if (channels==ChannelRead::queued || channels==ChannelRead::waiting) channels=ChannelRead::idle;
    }
    else if (!hasCurrent() || lastRead<0) requestCurrent(now);
}

bool Session::requestChannels() {
    if (simulated || !connected || selection || preview ||
        channels==ChannelRead::waiting || channels==ChannelRead::queued) return false;
    channels=ChannelRead::queued;
    return true;
}

void Session::applyChannels(Routing next,TimeMs now) {
    // A repeated reading still supersedes stale routing shown by the UI.
    ++channelRevision;
    if (routing.global==next.global && routing.a==next.a && routing.b==next.b) return;
    // The dial can pass through temporarily overlapping channels. Discard
    // queued edits before changing the destination and suspend invalid routes.
    const bool editing=armed || resumeChannelEdits;
    invalidate();
    routing=next;
    enable(editing);
    resumeChannelEdits=editing && !routing.valid();
    if (autoRead && routing.valid()) requestCurrent(now);
}

bool Session::requestCurrent(TimeMs now) {
    if (simulated || !connected || !routing.valid() || preview || selection || readPending())
        return false;
    checking=false;
    wrongModeReply=false;
    readState=PatchRead::settling;
    readDue=now+settleMs;
    return true;
}

// Initialise and some matrix edits can be silent on the wire. Only check
// an already responding instrument. One failed check stops the watch.
void Session::checkForSilentChanges(TimeMs now) {
    if (!autoRead || !hasCurrent() || readState!=PatchRead::idle || lastRead<0 ||
        now-lastRead<1500 || now-lastActivity<500 || lastPartial>=0 || !outgoing.empty() ||
        selection || readSent[routing.multi]) return;
    const auto held=keys();
    // The modulation wheel retains its value after release. Moving it delays
    // the next check, but a nonzero resting value must not block it forever.
    if (std::any_of(held.begin(),held.end(),[](Byte v){return v!=0;}) ||
        gestures[int(Gesture::pitch)] || gestures[int(Gesture::animate1)] || gestures[int(Gesture::animate2)]) return;
    if (requestCurrent(now)) {
        checking=true;
        readDue=now;
    }
}

void Session::tickRead(TimeMs now, const ReadCurrent& read) {
    // Replies carry no transaction ID. Let a retired request drain before
    // reissuing the same command, including across port changes.
    if (channelsSent>=0 && now-channelsSent>=readTimeoutMs) {
        channelsSent=-1;
        if (channels==ChannelRead::waiting) {
            channels=ChannelRead::failed;
            record({now,"WARN",0,{},"No settings reply / using app channels"});
        }
    }
    if (channels==ChannelRead::waiting) return;
    auto& sent=readSent[routing.multi];
    if (sent) {
        if (now-*sent<readTimeoutMs) return;
        sent.reset();
        if (readState==PatchRead::waiting) {
            readState=wrongModeReply ? PatchRead::wrongMode : PatchRead::timedOut;
            record({now,"WARN",0,{},wrongModeReply ? "Received only the other patch mode / check Summit mode" :
                                                    "No valid current patch received / check USB ports and mode"});
        }
    }
    if (channels==ChannelRead::queued && channelsSent<0 && lastPartial<0 && outgoing.empty()) {
        if (simulated || !connected || preview || selection || !read || !read(BufferMode::settings)) {
            channels=ChannelRead::failed;
            record({now,"WARN",0,{},"Settings request failed / using app channels"});
        } else {
            const auto request=currentRequest(BufferMode::settings);
            channelsSent=now;
            channels=ChannelRead::waiting;
            record({now,"OUT",0,Bytes(request.begin(),request.end()),"Read Summit MIDI channels"});
        }
        return;
    }
    if (readState!=PatchRead::settling || now<readDue || lastPartial>=0 || !outgoing.empty()) return;
    const auto mode=routing.multi ? BufferMode::multi : BufferMode::single;
    if (simulated || !connected || !routing.valid() || preview || selection || !read || !read(mode)) {
        readState=PatchRead::failed;
        record({now,"WARN",0,{},"Current patch read unavailable"});
        return;
    }
    sent=now;
    readState=PatchRead::waiting;
    const auto request=currentRequest(mode);
    record({now,"OUT",0,Bytes(request.begin(),request.end()),
            routing.multi ? "Read current Summit Multi" : "Read current Summit Single"});
}

void Session::receiveDump(std::span<const Byte> bytes, TimeMs now, Decoded& decoded) {
    if (auto settings=MidiChannels::parse(bytes); settings && channelsSent>=0) {
        if (now<channelsSent || now-channelsSent>=readTimeoutMs ||
            channels!=ChannelRead::waiting || selection || preview || simulated) {
            decoded.text="Stale settings reply / ignored";
            if (now>=channelsSent && channels!=ChannelRead::waiting) channelsSent=-1;
            return;
        }
        channelsSent=-1;
        applyChannels({routing.multi,settings->global,settings->a,settings->b},now);
        channels=ChannelRead::received;
        decoded.text="Summit MIDI channels / Global "+to_string(routing.global)+
            " / A "+to_string(routing.a)+" / B "+to_string(routing.b);
        return;
    }
    auto single=SinglePatch::parse(bytes);
    auto both=MultiPatch::parse(bytes);
    const bool stored=single && single->slot;
    TimeMs replaceBefore=now;
    const bool isCurrent=both || (single && !stored);
    const bool sameMode=bool(both)==routing.multi;
    auto& sent=readSent[bool(both)];
    if (isCurrent && !sameMode && sent && now-*sent>=readTimeoutMs) sent.reset();
    const bool requested=isCurrent && sent.has_value();
    if (!requested && isCurrent && single && initResult==InitCheck::sent &&
        std::equal(bytes.begin(),bytes.end(),singleInitFrame.begin())) {
        decoded.text="Unsolicited Init frame / awaiting requested readback";
        return;
    }
    if (requested) {
        if (now<*sent) {
            decoded.text="Current patch predates request / ignored";
            return;
        }
        replaceBefore=*sent;
        sent.reset();
        if (!sameMode || readState!=PatchRead::waiting || selection || preview || now-replaceBefore>=readTimeoutMs) {
            if (sameMode && readState==PatchRead::waiting) readState=PatchRead::timedOut;
            decoded.text="Retired patch reply / ignored";
            return;
        }
        // Requested responses stay separate from manual comparison frames.
        readState=PatchRead::idle;
    } else {
        capture.receive(bytes);
        if (isCurrent && !sameMode && readState==PatchRead::waiting) {
            wrongModeReply=true;
            decoded.text=routing.multi ? "Received Single while waiting for Multi" : "Received Multi while waiting for Single";
        }
    }
    if (simulated || !routing.valid() || selection || (routing.multi ? !both : !single)) return;
    if (!stored) {
        if (preview) invalidate();
        const bool resetSingle=single && current && single->name=="Init Patch" && current->name!=single->name;
        const bool resetMulti=both && multi && both->name=="Init Multi" && multi->name!=both->name;
        if (resetSingle || resetMulti) {
            // A hardware Initialise has no bank address. Retire the previous
            // patch label, slot and reference without changing USB permissions.
            const bool editing=armed, browsing=allowPatches;
            invalidate();
            enable(editing);
            allowPatches=browsing;
        } else if (both && multi) {
            for (int i=0;i<2;++i) {
                if (both->partNames[i]!="Init Patch" || multi->partNames[i]==both->partNames[i]) continue;
                auto part=i==0 ? Part::a : Part::b;
                states[int(part)]={};
                randomUndo[int(part)].clear();
                std::erase_if(outgoing,[part](const auto& intent){return intent.part==part;});
            }
        }
        readState=PatchRead::idle;
        if (requested) lastRead=now;
        if (single) {
            // Both buffers can be read regardless of the active hardware mode.
            if (singleResult!=SingleCheck::none) singleResult=SingleCheck::bufferOnly;
            retrySingle.reset();
        }
        if (initResult==InitCheck::sent && !requested) initResult=InitCheck::none;
        if (initResult==InitCheck::sent && requested) {
            const auto& name=both ? both->name : single->name;
            const auto slot=displayedSlot();
            const bool match=both ? name=="Init Multi" ||
                (slot && name=="Init Multi 4-"+slot->code().substr(1)) :
                name=="Init Patch" && std::ranges::all_of(snapshotFields,[&](const auto& field) {
                    const auto value=single->read(field.payload,field.pair);
                    // Stock 126.778 returns ArpChance 100 for the template's
                    // legacy zero. Preserve the reply exactly as received.
                    return value==field.simulatedInit || (registry[field.parameter].id=="arp_chance" && value==100);
                });
            initResult=match ? InitCheck::matched : InitCheck::different;
            if (slot && slot->bank==4) {
                failedInit[routing.multi][slot->number]=!match;
                record({now,match?"INFO":"WARN",routing.global,{},"Initialise "+slot->code()+
                    (match ? " / received Init name" : " / unexpected current sound: "+name)});
            } else if (single) record({now,match?"INFO":"WARN",0,{},
                match ? "Single Init name and mapped values match" : "Single Init readback differs"});
        }
        // Keep an unchanged read out of the program browser. Merge it so
        // the hardware can confirm edits even if the value did not change.
        if (requested && checking && receivedPatch() &&
            *receivedPatch()==(both ? both->original : single->original)) {
            useSnapshot(replaceBefore);
            decoded.text="Current Summit patch unchanged";
            return;
        }
    }
    if (both) {
        multi=std::move(both);
        useSnapshot(replaceBefore);
        ++backupRevision;
        decoded.text="Summit Multi / current buffer";
    } else {
        acceptSingle(std::move(*single),replaceBefore);
        decoded.text=stored ? "Summit Single / bank backup" : "Summit Single / current buffer";
    }
}

void Session::enterMode(bool nextMulti,TimeMs now) {
    const bool editing=armed;
    invalidate();
    routing.multi=nextMulti;
    enable(editing);
    // The selected sound has changed. Keep any outstanding old reply retired.
    if (autoRead) requestCurrent(now);
}

bool Session::sendScreen(int channel,int screen,TimeMs now,const Send& send) {
    if (simulated || !connected || !armed || !send || selection || preview || lastPartial>=0 || !channel)
        return false;
    for (auto cc:screenMessages(channel,screen)) {
        if (!send(cc)) {
            invalidate();
            record({now,"WARN",channel,{},"Panel request interrupted / check instrument / output disabled"});
            return false;
        }
        record({now,"OUT",channel,Bytes(cc.begin(),cc.end()),
                "Request "+std::string(summitScreens[screen])+" / unconfirmed"});
    }
    incomingScreen={};
    retrySingle.reset();
    lastActivity=now;
    return true;
}

bool Session::selectScreen(Part source,std::string_view name,TimeMs now,const Send& send) {
    if (routing.sharedMulti()) return false;
    const auto pos=std::find(summitScreens.begin(),summitScreens.end(),name);
    if (pos==summitScreens.end()) return false;
    const int screen=int(pos-summitScreens.begin());
    // Closing a menu selects the current home. A mode change must go
    // through switchMode, which retires the old patch context.
    if (screen<2 && screen!=int(routing.multi)) return false;
    return sendScreen(routing.channel(source),screen,now,send);
}

bool Session::selectMatrixPage(Part source,int id,int page,TimeMs now,const Send& send) {
    if (!canEdit(source,id) || !registry[id].matrixSelector() || !registry[id].accepts(page)) return false;
    // Slot selection alone can change a hidden slot without showing its menu.
    // Give the section its own MIDI dispatch interval. A slot must not
    // get bundled into the same timer tick or wait behind a random patch.
    const auto name=registry[id].id=="mod_matrix_selection" ? "Mod" : "FX Mod";
    if (!selectScreen(source,name,now,send) || !edit(source,id,page,now)) return false;
    nextSend=std::max(nextSend,now+20);
    return true;
}

bool Session::switchMode(Part source,bool nextMulti,TimeMs now,const Send& send) {
    const int channel=routing.modeChannel(source,nextMulti);
    if (!sendScreen(channel,int(nextMulti),now,send)) return false;
    enterMode(nextMulti,now);
    sentAt=now;
    if (!nextMulti) {
        singleResult=SingleCheck::sent;
        if (autoRead) retrySingle=source;
    }
    return true;
}

// A successful MIDI submission proves only that the host accepted the bytes.
// One retry is tied to the original button press and its exact part channel.
void Session::checkSingleRead(TimeMs now,const Send& send) {
    if (singleResult!=SingleCheck::sent && singleResult!=SingleCheck::retrying) return;
    if (readState!=PatchRead::timedOut && readState!=PatchRead::wrongMode && readState!=PatchRead::failed) return;
    const auto source=retrySingle;
    retrySingle.reset();
    singleResult=SingleCheck::failed;
    if (!source || !armed || !autoRead || routing.multi || readState==PatchRead::failed ||
        lastPartial>=0 || now-sentAt>4000 || !outgoing.empty()) return;
    if (!switchMode(*source,false,now,send)) {
        singleResult=SingleCheck::failed;
        return;
    }
    retrySingle.reset();
    singleResult=SingleCheck::retrying;
    record({now,"INFO",routing.modeChannel(*source,false),{},"Retry Single once / no matching readback"});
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
    if (!allowPatches || selection || (sentSlot==slot && sentAt>=0 && now-sentAt<80)) return false;
    const bool resumeEdits=armed;
    enable(false); // Retire edits before the first bank byte.
    selection = Selection{slot, routing.global, now, resumeEdits};
    return true;
}

bool Session::canInitialiseFrom(PatchSlot slot) const {
    if (!slot.valid() || slot.bank!=4 || (!routing.multi && !simulated) || failedInit[routing.multi][slot.number]) return false;
    if (displayedSlot()!=slot || !hasCurrent()) return true;
    return multi && (multi->name=="Init Multi" || multi->name=="Init Multi 4-"+slot.code().substr(1));
}

bool Session::initialiseSingle(TimeMs now,const std::function<bool()>& sendInit) {
    if (simulated || !connected || !allowPatches || routing.multi || !routing.valid() ||
        selection || preview || lastPartial>=0 || !sendInit) return false;
    if (!sendInit()) {
        record({now,"WARN",0,{},"Temporary Single Init was not submitted"});
        return false;
    }
    const bool editing=armed;
    invalidate();
    enable(editing);
    allowPatches=true;
    initResult=InitCheck::sent;
    sentAt=now;
    record({now,"OUT",0,Bytes(singleInitFrame.begin(),singleInitFrame.end()),"Temporary Single Init / unconfirmed"});
    if (autoRead) requestCurrent(now);
    return true;
}

bool Session::requestInitialise(PatchSlot slot,TimeMs now) {
    if (!canInitialiseFrom(slot) || !requestPatch(slot,now)) return false;
    if (selection) selection->initialise=true;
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
        // Keep the minimum gap after a mode or program send without losing a step.
        if (sentAt>=0 && now-sentAt<80) return;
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
    enable(job.resumeEdits);
    sentSlot = job.slot;
    if (job.initialise) initResult=InitCheck::sent;
    useSnapshot();
    if (autoRead) requestCurrent(now);
    sentAt = now;
    allowPatches = true;
    record({now, "OUT", ch, Bytes(pc.begin(),pc.end()), "Program " + job.slot.code() + " / unconfirmed"});
}

void Session::tick(TimeMs now, const Send& send, const SendProgram& sendProgram, const ReadCurrent& read) {
    if (selection) return dispatchPatch(now,send,sendProgram);
    if (lastPartial >= 0 && now - lastPartial > 2000) {
        lastPartial = -1;
        record({now, "WARN", 0, {}, "Incomplete SysEx / timeout"});
    }
    tickRead(now,read);
    checkSingleRead(now,send);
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
        if (registry[item.id].id=="lfo_3_4_select") syncLfo(item.part);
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
    if (!simulated && registry[item.id].matrixSelector())
        slotCheck=SlotCheck{item.part,item.id,item.raw,{}};
    state.dispatched = true;
    state.lastDispatch = now;
    lastActivity=now;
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

std::string Session::simulatedName(PatchSlot slot,bool multiMode) {
    if (!slot.valid()) return {};
    const auto [bank,number]=slot;
    if (bank==4 && number==0) return multiMode ? "Init Multi" : "Init Patch";
    static constexpr const char* colours[] = {"Amber", "Silver", "Indigo", "Copper", "Glass", "Neon", "Velvet", "Polar"};
    static constexpr const char* sounds[] = {"Horizon", "Drift", "Mist", "Cloud", "Rain", "Tide", "Sky", "Light",
                                             "Echo", "Bloom", "Dawn", "Waves", "Glow", "Frost", "Dust", "Haze"};
    auto name = std::string(colours[number % 8]) + " " + sounds[number / 8];
    if (bank > 1) name += " " + std::string(1, "ABCD"[bank-1]);
    return name;
}

void Session::simulatePatch(int number, TimeMs now, int bank) {
    if (!simulated || !connected || !routing.valid() || !PatchSlot{bank,number}.valid()) return;
    receive(CC{Byte(0xb0 + routing.global - 1), 0, 0},now);
    receive(CC{Byte(0xb0 + routing.global - 1), 32, Byte(bank)},now);
    receive(ProgramChange{Byte(0xc0 + routing.global - 1), Byte(number)}, now);
    enable(true);
    patchName = simulatedName({bank,number},routing.multi);
    for (auto part : {Part::single, Part::a, Part::b}) {
        if (!routing.channel(part)) continue;
        if (bank==4 && number==0) {
            for (const auto& field:snapshotFields) {
                const auto& parameter=registry[field.parameter];
                // The legacy Init byte is zero. Stock 126.778 loads it at 100%.
                const int value=parameter.id=="arp_chance" && field.simulatedInit==0 ? 100 : field.simulatedInit;
                if (!acceptsObservation(parameter,value)) continue;
                auto& state=states[int(part)][field.parameter];
                state.live=state.stored=state.reference=value;
                state.lastObservation=now;
            }
            syncLfo(part);
            continue;
        }
        int seed = (number + 128 * (bank - 1)) * 13 + (part == Part::b ? 31 : 0);
        for (int id=0;id<int(registry.size());++id) {
            const auto& p = registry[id];
            if (p.control==Control::matrix) {
                std::array<int,4> slot{0,0,64,0};
                if (p.first==1) slot={8,1,part==Part::b ? 48 : 96,18};
                if (p.first==2) slot={14,0,42,7};
                if (p.first==3) slot={5,0,83,22};
                if (p.first==17) slot={8,0,95,8};
                auto& state=states[int(part)][id];
                state.live=state.stored=state.reference=slot[p.second];
                state.lastObservation=now;
                continue;
            }
            if (!p.editable()) {
                if (p.low>=0 && p.high>=p.low)
                    states[int(part)][id].live=p.low+(seed+id*17)%(p.high-p.low+1);
                continue;
            }
            if (p.control==Control::panel || p.control==Control::menu) {
                auto& state=states[int(part)][id];
                const int value=p.matrixSelector() || p.id=="animate_1_hold" || p.id=="animate_2_hold" ? 0 :
                    p.low+(seed+id*17)%(p.high-p.low+1);
                state.live=state.stored=state.reference=value;
                state.lastObservation=now;
                continue;
            }
            seed = (seed * 7 + 23) % 65521;
            const int value = p.low + seed % (p.high - p.low + 1);
            auto& s = states[int(part)][id];
            if (p.localOnly()) {
                if (p.id!="local_master") s.local = s.reference = value;
                continue;
            }
            s.stored = s.reference = s.live = value;
            s.lastObservation = now;
        }
        syncLfo(part);
    }
    record({now, "INFO", 0, {}, "Synthetic patch loaded / generated values only"});
}
} // namespace summit
