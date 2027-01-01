#include "Session.h"
#include <random>

namespace summit {
bool Session::canRandomize(Part part) const {
    return armed && connected && routing.channel(part) && !routing.sharedMulti() &&
           !preview && !selection && lastPartial<0 && outgoing.empty();
}

int Session::randomize(Part part, std::uint32_t seed, TimeMs now) {
    if (!canRandomize(part)) return 0;
    std::mt19937 engine(seed);
    auto pick=[&](int lo, int hi) { return std::uniform_int_distribution<int>(lo,hi)(engine); };

    // Couple the filter sweep and envelopes to the articulation. Start with
    // a clearly audible fundamental and share a level budget across voices.
    enum Style { pluck, pad, bass, lead };
    const auto style=static_cast<Style>(pick(pluck,lead));
    const int octave=style==bass ? 63 : 64;
    const int second=pick(30,78), third=pick(8,46);
    const int attack=style==pad ? pick(38,78) : pick(0,style==lead ? 18 : 6);
    const int decay=pick(32,style==pluck ? 65 : 96);
    const int release=style==pad ? pick(65,100) : pick(18,style==bass ? 39 : 64);
    const bool bandpass=style!=bass && pick(0,4)==0;
    struct Setting { std::string_view key; int value; };
    const Setting sound[] {
        {"filter_resonance",pick(4,45)},
        {"mixer_osc1",250-second-third},
        {"mixer_osc2",second},
        {"mixer_osc3",third},
        {"oscillator_1_wave",pick(0,3)},
        {"oscillator_2_wave",pick(0,3)},
        {"oscillator_3_wave",pick(0,3)},
        {"oscillator_1_range",octave},
        {"oscillator_2_range",octave+pick(0,1)},
        {"oscillator_3_range",pick(63,65)},
        {"oscillator_2_fine",128+(pick(0,1) ? 1 : -1)*pick(2,style==pad ? 16 : 8)},
        {"filter_shape",bandpass ? 1 : 0},
        {"filter_slope",pick(0,1)},
        {"filter_frequency",style==bass ? pick(68,110) : pick(98,bandpass ? 155 : 195)},
        {"filter_modenv1_filter",64+pick(10,style==pluck || style==bass ? 48 : 26)},
        {"amp_envelope_attack",attack},
        {"amp_envelope_decay",decay},
        {"amp_envelope_sustain",style==pluck ? pick(0,31) : pick(65,116)},
        {"amp_envelope_release",release},
        {"mod_envelope_1_attack",pick(0,attack+5)},
        {"mod_envelope_1_decay",pick(decay/2,decay)},
        {"mod_envelope_1_sustain",pick(0,style==pad ? 72 : 24)},
        {"mod_envelope_1_release",pick(release/2,release)},
        {"lfo_1_range",0},
        {"lfo_1_wave",pick(0,3)},
        {"lfo_1_rate",pick(35,style==pad ? 85 : 148)},
        {"filter_lfo1_filter",128+pick(-18,18)},
        {"chorus_level",pick(0,style==pad ? 42 : 24)},
        {"reverb_level",style==pad ? pick(25,52) : pick(0,style==bass ? 12 : 35)}
    };

    // Validate the whole plan before queueing ordinary part edits. A
    // display-only reading (e.g. Dual filter) must never become an undo send.
    std::vector<RandomEdit> edits;
    bool reversible=true;
    for (const auto& [key,value]:sound) {
        const int id=findParameter(key);
        if (!canEdit(part,id) || !registry[id].accepts(value)) return 0;
        const auto previous=displayValue(part,key);
        if (previous==value || (previous && !registry[id].accepts(*previous))) continue;
        if (!previous) reversible=false;
        edits.push_back({id,previous.value_or(-1),value});
    }
    for (const auto& change:edits) edit(part,change.id,change.after,now);
    const int count=int(edits.size());
    if (!reversible) edits.clear();
    randomUndo[int(part)]=std::move(edits);
    return count;
}

int Session::undoRandom(Part part, TimeMs now) {
    if (!canRandomize(part)) return 0;
    auto& undo=randomUndo[int(part)];
    int count=0;
    for (const auto& change:undo) {
        // Preserve manual tweaks made after the roll, including hardware edits.
        if (displayValue(part,registry[change.id].id)==change.after && edit(part,change.id,change.before,now))
            ++count;
    }
    undo.clear();
    return count;
}
} // namespace summit
