#include "Patch.h"
#include "Capture.h"
#include <algorithm>

namespace summit {
namespace {
constexpr std::array<Byte,8> header{0xf0,0,0x20,0x29,1,0x11,1,0x33};
constexpr size_t payloadStart = 14;
}

// Common main-matrix codes in two independent Summit implementations.
// Do not use the alphabetical guide inventory as an index table or a send map.
std::string_view matrixLabel(const MenuField& field, int code) {
    if (field.menu!="Mod" || code<0) return {};
    static constexpr std::string_view sources[]{
        "Direct","ModWheel","AftTouch","ExprPED1","BrthPED2","Velocity","Keyboard",
        "LFO1+","LFO1+/-","LFO2+","LFO2+/-","AmpEnv","ModEnv1","ModEnv2","Animate1","Animate2",
        "CV +/-","LFO3 +","LFO3 +/-","LFO4 +","LFO4 +/-","BndWhl+","BndWhl-"
    };
    static constexpr std::string_view destinations[]{
        "O123Ptch","Osc1Ptch","Osc2Ptch","Osc3Ptch","Osc1VSnc","Osc2VSnc","Osc3VSnc",
        "Osc1Shpe","Osc2Shpe","Osc3Shpe","Osc1 Lev","Osc2 Lev","Osc3 Lev","NoiseLev","Ring Lev",
        "VcaLevel","Filt Drv","FiltDist","FiltFreq","Filt Res","LFO1Rate","LFO2Rate",
        "AmpEnv A","AmpEnv D","AmpEnv R","ModEnv1A","ModEnv1D","ModEnv1R"
    };
    if ((field.field=="sA" || field.field=="sB") && size_t(code)<std::size(sources)) return sources[code];
    if (field.field=="Destin" && size_t(code)<std::size(destinations)) return destinations[code];
    return {};
}

std::optional<SinglePatch> SinglePatch::parse(std::span<const Byte> bytes) {
    if (bytes.size()!=size || !Capture::valid(bytes) ||
        !std::equal(header.begin(),header.end(),bytes.begin()) ||
        bytes[8]>1 || bytes[9] || bytes[10] || bytes[11] || bytes[14] || bytes[15]) return {};
    SinglePatch patch;
    if (bytes[12]) {
        patch.slot=PatchSlot{bytes[12],bytes[13]};
        if (!patch.slot->valid()) return {};
    } else if (bytes[8] || bytes[13]) return {};
    for (auto c : bytes.subspan(16,16)) {
        if (c<32 || c>126) return {};
        patch.name.push_back(char(c));
    }
    patch.name.erase(patch.name.find_last_not_of(' ')+1);
    if (patch.name.empty()) return {};
    patch.original.assign(bytes.begin(),bytes.end());
    return patch;
}

std::optional<int> SinglePatch::read(int payload, bool pair) const {
    if (original.size()!=size || payload<0 || payload>=512-int(pair)) return {};
    const size_t i=payloadStart+size_t(payload);
    if (!pair) return original[i];
    // This applies to the dump only. Live paired CCs have a separate wire representation.
    if (original[i+1]!=0 && original[i+1]!=64) return {};
    return 2*original[i]+(original[i+1]>>6);
}
} // namespace summit
