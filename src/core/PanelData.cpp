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

PanelReadings Session::indicators(Part part,bool compare) const {
    PanelReadings r;
    r.wheels=wheels[int(part)];
    const auto value=[&](std::string_view name) {
        const int id=findParameter(name);
        if (id>=0 && compare && get(part,id).reference) return *get(part,id).reference;
        if (id>=0 && get(part,id).pending) r.pending=true;
        return displayValue(part,name).value_or(-1);
    };
    r.voice=value("voice_mode");
    r.glide=value("glide_on");
    r.octave=value("voice_keyboard_octave");
    if (multi && multi->original[429]<=2) r.multiMode=multi->original[429];
    r.keyboardLayout=keyboardLayout;
    r.splitNote=splitNote;
    if (simulated && connected && routing.multi) r.multiMode=keyboardLayout>=0 ? keyboardLayout : program.value_or(0)%3;
    for (int i=0;i<3;++i) {
        const auto prefix="oscillator_"+std::to_string(i+1)+"_";
        r.range[i]=value(prefix+"range");
        r.wave[i]=value(prefix+"wave");
        r.shapeSource[i]=value(prefix+"shape_source");
    }
    r.fmSource={value("fm_osc3_1_source"),value("fm_osc1_2_source"),value("fm_osc2_3_source")};
    r.loop={value("amp_envelope_loop"),value("mod_envelope_1_loop"),value("mod_envelope_2_loop")};
    r.lfoType={value("lfo_1_wave"),value("lfo_2_wave"),value("lfo_3_wave"),value("lfo_4_wave")};
    r.lfoSync={value("lfo_1_range"),value("lfo_2_range"),value("lfo_3_sync"),value("lfo_4_sync")};
    value("lfo_3_4_select");
    r.slope=value("filter_slope");
    r.shape=value("filter_shape");
    r.env=value("filter_env_select");
    r.modEnvelope=value("mod_envelope_select");
    r.arp=value("arp_clock_on");
    r.latch=value("arp_clock_key_latch");
    r.delay=value("delay_sync");
    r.reverb=value("reverb_type");
    r.chorus=value("chorus_type");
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
