#include "Session.h"
#include <charconv>

namespace summit {
static std::string performanceDescription(Performance event) {
    constexpr const char* label[]{"Pitch bend","Modulation","Animate 1","Animate 2"};
    return std::string(label[int(event.kind)])+" "+std::to_string(event.value-event.neutral())+" / unconfirmed";
}

void Session::observePerformance(Part part,Gesture kind,int value,TimeMs now,bool sent) {
    if (kind==Gesture::pitch) wheels[int(part)].pitch=value;
    else if (kind==Gesture::modulation) wheels[int(part)].modulation=value;
    else {
        auto& state=states[int(part)][findParameter(kind==Gesture::animate1?"animate_1_hold":"animate_2_hold")];
        if (sent) {
            state.pending=value;
            state.lastEdit=now;
            state.dispatched=true;
        } else {
            state.live=value;
            state.lastObservation=now;
            state.pending.reset();
            state.dispatched=false;
        }
    }
}

bool Session::perform(Part part,Gesture kind,int value,TimeMs now,const SendPerformance& send) {
    const Performance event{kind,routing.channel(part),value};
    if (!connected || preview || selection || !event.valid()) return false;
    auto& active=gestures[int(kind)];
    if (active && active->channel!=event.channel) clearGesture(kind,now,send);
    if (active && active->channel!=event.channel) return false;
    if (active && active->value==value) return true;
    if (!simulated && (!send || !send(event))) return false;
    if (value==event.neutral()) active.reset();
    else active=event;
    observePerformance(part,kind,value,now,!simulated);
    const auto data=event.bytes();
    record({now,"OUT",event.channel,Bytes(data.begin(),data.end()),performanceDescription(event)});
    return true;
}

void Session::clearGesture(Gesture kind,TimeMs now,const SendPerformance& send) {
    auto& active=gestures[int(kind)];
    if (!active) return;
    Performance reset{kind,active->channel,active->neutral()};
    if (!simulated && (!send || !send(reset))) {
        record({now,"WARN",reset.channel,{},"Performance reset failed"});
        return;
    }
    active.reset();
    if (auto part=routing.destination(reset.channel))
        observePerformance(*part,kind,reset.value,now,!simulated);
    const auto data=reset.bytes();
    record({now,"OUT",reset.channel,Bytes(data.begin(),data.end()),performanceDescription(reset)});
}

void Session::releasePerformance(TimeMs now,const SendPerformance& send) {
    for (auto kind:{Gesture::pitch,Gesture::modulation,Gesture::animate1,Gesture::animate2})
        clearGesture(kind,now,send);
}

std::optional<int> Session::displayValue(Part part,std::string_view key) const {
    auto id=findParameter(key);
    if (id<0) return {};
    const auto& state=get(part,id);
    return state.pending ? state.pending : state.value();
}

int Session::panelField(Part part,int offset,int high) const {
    const auto& local=localFields[int(part)];
    if (auto entry=local.find(offset);entry!=local.end()) return entry->second;
    if (simulated && connected) return (offset+program.value_or(0)+int(part))%(high+1);
    const auto raw=patchValue(part,offset);
    return raw && *raw<=high ? *raw : -1;
}

static int localOffset(LocalPanel key) {
    static constexpr int offsets[]{-1,230,360,364,368,348,351,373,374,375,376,377};
    return size_t(key)<std::size(offsets)?offsets[int(key)]:-1;
}

bool Session::localIndicator(Part part,LocalPanel key) const {
    const int offset=localOffset(key);
    return localFields[int(part)].contains(offset);
}

bool Session::cycleLocal(Part part,LocalPanel key) {
    const int offset=localOffset(key);
    if (!routing.channel(part) || preview || selection || !connected) return false;
    int high=0;
    switch (offset) {
        case 348: case 351: high=3; break;
        case 360: case 364: case 368: case 230: high=2; break;
        case 373: case 374: case 375: case 376: case 377: high=1; break;
        default: return false;
    }
    const int prior=panelField(part,offset,high);
    localFields[int(part)][offset]=(prior+1)%(high+1);
    return true;
}

Routes Session::routes(Part part) const {
    Routes result{};
    if (!routing.channel(part)) return result;
    for (const auto& field:menuFields) {
        const bool fx=field.menu=="FX Mod";
        if (!fx && field.menu!="Mod") continue;
        if (!field.group.starts_with("Slot ")) continue;
        const auto number=field.group.substr(5);
        int slot=0;
        if (std::from_chars(number.data(),number.data()+number.size(),slot).ec!=std::errc{}
            || slot<1 || slot>(fx ? 4 : 16)) continue;
        auto& row=result[slot-1+(fx ? 16 : 0)];
        const auto raw=menuValue(part,field);
        if (!raw) continue;
        if (field.field=="Depth") row.depth=*raw-field.bias;
        else {
            auto& value=field.field=="sA" ? row.a : field.field=="sB" ? row.b : row.destination;
            value=matrixLabel(field,*raw);
            if (value.empty()) value="Code "+std::to_string(*raw);
        }
    }
    return result;
}

PanelReadings Session::indicators(Part part) const {
    PanelReadings r;
    r.wheels=wheels[int(part)];
    const auto value=[&](std::string_view name) {
        const int id=findParameter(name);
        if (id>=0 && get(part,id).pending) r.pending=true;
        return displayValue(part,name).value_or(-1);
    };
    // Additional dump-only flags have no CC/NRPN writer. See TRANSFER_RESEARCH.
    const auto field=[&](int offset,int high) {
        return panelField(part,offset,high);
    };
    r.voice=value("voice_mode");
    r.octave=value("voice_keyboard_octave");
    if (multi && multi->original[429]<=2) r.multiMode=multi->original[429];
    if (simulated && connected && routing.multi) r.multiMode=simulatedLayout>=0 ? simulatedLayout : program.value_or(0)%3;
    for (int i=0;i<3;++i) {
        const auto prefix="oscillator_"+std::to_string(i+1)+"_";
        r.range[i]=value(prefix+"range");
        r.wave[i]=value(prefix+"wave");
        r.shapeSource[i]=value(prefix+"shape_source");
        r.fmSource[i]=field(360+4*i,2);
        r.loop[i]=field(375+i,1);
    }
    r.lfoType={value("lfo_1_wave"),value("lfo_2_wave"),field(348,3),field(351,3)};
    r.lfoSync={value("lfo_1_range"),value("lfo_2_range"),field(373,1),field(374,1)};
    r.slope=value("filter_slope");
    r.shape=value("filter_shape");
    r.env=value("filter_env_select");
    r.modEnvelope=value("mod_envelope_select");
    r.arp=value("arp_clock_on");
    r.latch=value("arp_clock_key_latch");
    r.delay=value("delay_sync");
    r.reverb=value("reverb_type");
    r.chorus=simulated || localIndicator(part,LocalPanel::chorus) ? field(230,2) : value("chorus_type");
    r.bypass=value("effects_master_bypass");
    r.animate={value("animate_1_hold"),value("animate_2_hold")};
    r.attack={value("animate_1_att"),value("animate_2_att")};
    r.release={value("animate_1_rel"),value("animate_2_rel")};
    r.assignmentsKnown=activeSingle() || multi || (simulated && connected);
    for (auto& slot:routes(part)) if (slot.active()) {
        if (slot.a=="Animate1" || slot.b=="Animate1") ++r.assignments[0];
        if (slot.a=="Animate2" || slot.b=="Animate2") ++r.assignments[1];
    }
    return r;
}
} // namespace summit
