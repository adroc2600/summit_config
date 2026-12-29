#include "Session.h"
#include <charconv>

namespace summit {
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
    const auto value=[&](std::string_view name) {
        const int id=findParameter(name);
        return id<0 ? -1 : get(part,id).value().value_or(-1);
    };
    // Additional dump-only flags have no CC/NRPN writer. See TRANSFER_RESEARCH.
    const auto field=[&](int offset,int high) {
        if (simulated && connected) return (offset+program.value_or(0)+int(part))%(high+1);
        const auto raw=patchValue(part,offset);
        return raw && *raw<=high ? *raw : -1;
    };
    r.voice=value("voice_mode");
    r.octave=value("voice_keyboard_octave");
    if (multi && multi->original[429]<=2) r.multiMode=multi->original[429];
    if (simulated && connected && routing.multi) r.multiMode=program.value_or(0)%3;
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
    r.chorus=simulated ? field(230,2) : value("chorus_type");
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
