#include "Patch.h"
#include "Capture.h"
#include <algorithm>

namespace summit {
namespace {
constexpr std::array<Byte,8> header{0xf0,0,0x20,0x29,1,0x11,1,0x33};
constexpr size_t payloadStart = 14;

std::string patchName(std::span<const Byte> bytes, size_t start) {
    std::string name;
    for (auto c : bytes.subspan(start,16)) {
        if (c<32 || c>126) return {};
        name.push_back(char(c));
    }
    name.erase(name.find_last_not_of(' ')+1);
    return name;
}

std::optional<int> readField(std::span<const Byte> block, int payload, bool pair) {
    if (payload<0 || payload>=512-int(pair)) return {};
    const size_t i=payloadStart+size_t(payload);
    if (!pair) return block[i];
    // Dump packing only. Live paired CCs have a different representation.
    if (block[i+1]!=0 && block[i+1]!=64) return {};
    return 2*block[i]+(block[i+1]>>6);
}
}

// SummitDump indices, cross-checked against Twinpeaks and the Summit guide lists.
// Do not use the alphabetical guide inventory as an index table or a send map.
std::string_view matrixLabel(const MenuField& field, int code) {
    if (code<0) return {};
    if (field.menu=="FX Mod") {
        static constexpr std::string_view sources[]{
            "Direct","ModWheel","AftTouch","ExprPED1","BrthPED2","Velocity","Keyboard","Animate1",
            "Animate2","CV +/-","LFO3 +","LFO3 +/-","LFO4 +","LFO4 +/-","BndWhl+","BndWhl-"
        };
        static constexpr std::string_view destinations[]{
            "Dist Lev","Chor Lev","ChorRate","Chor Dep","Chor FB","Del Lev","Del Time","Del FB",
            "Rev Lev","Rev Time","Rev LPF","Rev HPF"
        };
        if ((field.field=="sA" || field.field=="sB") && size_t(code)<std::size(sources)) return sources[code];
        if (field.field=="FX Destin" && size_t(code)<std::size(destinations)) return destinations[code];
        return {};
    }
    if (field.menu!="Mod") return {};
    static constexpr std::string_view sources[]{
        "Direct","ModWheel","AftTouch","ExprPED1","BrthPED2","Velocity","Keyboard",
        "LFO1+","LFO1+/-","LFO2+","LFO2+/-","AmpEnv","ModEnv1","ModEnv2","Animate1","Animate2",
        "CV +/-","LFO3 +","LFO3 +/-","LFO4 +","LFO4 +/-","BndWhl+","BndWhl-"
    };
    static constexpr std::string_view destinations[]{
        "O123Ptch","Osc1Ptch","Osc2Ptch","Osc3Ptch","Osc1VSnc","Osc2VSnc","Osc3VSnc",
        "Osc1Shpe","Osc2Shpe","Osc3Shpe","Osc1 Lev","Osc2 Lev","Osc3 Lev","NoiseLev","Ring Lev",
        "VcaLevel","Filt Drv","FiltDist","FiltFreq","Filt Res","LFO1Rate","LFO2Rate",
        "AmpEnv A","AmpEnv D","AmpEnv R","ModEnv1A","ModEnv1D","ModEnv1R",
        "ModEnv2A","ModEnv2D","ModEnv2R","FM O1>O2","FM O2>O3","FM O3>O1","FM Ns>O1",
        "O3>FiltF","Ns>FiltF","FfreqSep"
    };
    if ((field.field=="sA" || field.field=="sB") && size_t(code)<std::size(sources)) return sources[code];
    if (field.field=="Destin" && size_t(code)<std::size(destinations)) return destinations[code];
    return {};
}

std::optional<MidiChannels> MidiChannels::parse(std::span<const Byte> bytes) {
    if (bytes.size()!=527 || !Capture::valid(bytes) ||
        !std::equal(header.begin(),header.end(),bytes.begin()) || bytes[8]!=4 ||
        !std::all_of(bytes.begin()+9,bytes.begin()+14,[](Byte b){return b==0;}) ||
        bytes[31]>15 || bytes[57]>15 || bytes[58]>15) return {};
    return MidiChannels{bytes[31]+1,bytes[57]+1,bytes[58]+1};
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
    patch.name=patchName(bytes,16);
    if (patch.name.empty()) return {};
    patch.original.assign(bytes.begin(),bytes.end());
    return patch;
}

std::optional<int> SinglePatch::read(int payload, bool pair) const {
    if (original.size()!=size) return {};
    return readField(original,payload,pair);
}

std::optional<MultiPatch> MultiPatch::parse(std::span<const Byte> bytes) {
    // Mcurrent contains two independent 512-byte part payloads. Preserve the
    // entire frame and use the Multi title from the first block only.
    if (bytes.size()!=size || !Capture::valid(bytes) ||
        !std::equal(header.begin(),header.end(),bytes.begin()) || bytes[8]!=2 ||
        !std::all_of(bytes.begin()+9,bytes.begin()+16,[](Byte b){return b==0;})) return {};
    MultiPatch patch;
    patch.name=patchName(bytes,411);
    patch.partNames={patchName(bytes,16),patchName(bytes,528)};
    if (patch.name.empty() || patch.partNames[0].empty() || patch.partNames[1].empty()) return {};
    patch.original.assign(bytes.begin(),bytes.end());
    return patch;
}

std::optional<int> MultiPatch::read(bool partB, int payload, bool pair) const {
    if (original.size()!=size) return {};
    return readField(std::span<const Byte>(original).subspan(partB ? 512 : 0),payload,pair);
}
} // namespace summit
