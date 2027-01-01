#include "Midi.h"
#include "Capture.h"
#include <algorithm>

namespace summit {
using std::to_string;

PatchSlot PatchSlot::step(int direction) const {
    return offset(direction<0 ? -1 : 1,false);
}

PatchSlot PatchSlot::offset(int steps,bool bankOnly) const {
    if (!valid()) return *this;
    if (bankOnly) return {1+(bank-1+steps%4+4)%4,number};
    const int index=((bank-1)*128+number+steps%512+512)%512;
    return {1+index/128,index%128};
}

std::string PatchSlot::code() const {
    if (!valid()) return "----";
    return std::string(1, "ABCD"[bank-1]) + to_string(1000+number).substr(1);
}

std::string Parameter::address() const {
    if (localOnly()) return "Local only";
    if (first < 0) return "Unavailable";
    if (kind == Kind::nrpn) return "NRPN " + to_string(first) + ":" + to_string(second);
    return "CC " + to_string(first) + (kind == Kind::pair ? "/" + to_string(second) : "");
}

int findParameter(std::string_view id) {
    for (int i = 0; i < int(registry.size()); ++i)
        if (registry[i].id == id) return i;
    return -1;
}

bool writable(int index) {
    return index >= 0 && index < int(registry.size()) && registry[index].editable()
        && !registry[index].localOnly();
}

std::vector<CC> encode(int index, int channel, int raw) {
    if (!writable(index) || channel < 1 || channel > 16) return {};
    const auto& p = registry[index];
    if (!p.accepts(raw)) return {};
    const auto status = Byte(0xb0 + channel - 1);
    if (p.kind == Kind::cc) return {CC{status, Byte(p.first), Byte(raw)}};
    // Summit 126.778 reads the eighth bit as 0 or 64. A low byte of
    // 127 can leave the previous bit intact on the instrument.
    if (p.kind == Kind::pair)
        return {CC{status,Byte(p.first),Byte(raw/2)},CC{status,Byte(p.second),Byte(raw%2 ? 64 : 0)}};
    if (p.kind == Kind::nrpn)
        return {CC{status, 99, Byte(p.first)}, CC{status, 98, Byte(p.second)}, CC{status, 6, Byte(raw)}};
    return {};
}

std::string hex(std::span<const Byte> bytes) {
    constexpr auto digits = "0123456789ABCDEF";
    std::string result;
    result.reserve(bytes.size() * 3);
    for (Byte b : bytes) {
        if (!result.empty()) result += ' ';
        result += digits[b >> 4];
        result += digits[b & 15];
    }
    return result;
}

bool Performance::valid() const {
    if (channel<1 || channel>16 || value<0) return false;
    switch (kind) {
        case Gesture::pitch: return value<=16383;
        case Gesture::modulation: return value<=127;
        case Gesture::animate1: case Gesture::animate2: return value<=1;
    }
    return false;
}

CC Performance::bytes() const {
    if (!valid()) return {};
    if (kind==Gesture::pitch) return {Byte(0xe0+channel-1),Byte(value&127),Byte(value>>7)};
    if (kind==Gesture::modulation) return {Byte(0xb0+channel-1),1,Byte(value)};
    const auto id=findParameter(kind==Gesture::animate1 ? "animate_1_hold" : "animate_2_hold");
    auto messages=encode(id,channel,value);
    if (messages.size()!=1) return {};
    auto cc=messages.front();
    if (fullScalePad && value) cc[2]=127;
    return cc;
}

static constexpr Byte modeMsb=62, modeLsb=0;

std::array<CC,3> screenMessages(int channel,int screen) {
    if (channel<1 || channel>16 || screen<0 || screen>=int(summitScreens.size())) return {};
    const Byte status=Byte(0xb0+channel-1);
    return {CC{status,99,modeMsb},CC{status,98,modeLsb},CC{status,6,Byte(screen)}};
}

void Decoder::clear() { channels = {}; }

Decoded Decoder::decode(std::span<const Byte> bytes, TimeMs now) {
    Decoded bad{Event::invalid, 0, -1, -1, "Invalid or truncated MIDI"};
    if (bytes.empty() || bytes[0] < 0x80) return bad;
    const int status = bytes[0], kind = status >> 4, ch = (status & 15) + 1;
    if (status == 0xf0) {
        if (!Capture::valid(bytes)) return bad;
        return {Event::sysex, 0, -1, -1, "SysEx / opaque / " + to_string(bytes.size()) + " bytes"};
    }
    if (!std::all_of(bytes.begin() + 1, bytes.end(), [](Byte b) { return b < 128; })) return bad;
    if (kind == 15) {
        const int lengths[] = {0,2,3,2,0,0,1,0,1,0,1,1,1,0,1,1};
        if (int(bytes.size()) != lengths[status & 15]) return bad;
        if (status == 0xff) { clear(); return {Event::reset, 0, -1, -1, "System reset"}; }
        return {Event::other, 0, -1, -1, status == 0xf8 ? "Clock" : "System MIDI"};
    }
    if (bytes.size() != ((kind == 12 || kind == 13) ? 2u : 3u)) return bad;
    if (kind==8 || kind==9) {
        const int velocity=kind==9 ? bytes[2] : 0;
        return {Event::note,ch,bytes[1],velocity,std::string(velocity?"Note on ":"Note off ")+to_string(bytes[1])
                +" / velocity "+to_string(bytes[2])};
    }
    auto& context = channels[ch - 1];
    if (kind == 12) {
        const auto b = context.bank;
        context = {};
        const int bank = b.high <= 0 && b.low >= 1 && b.low <= 4 && now >= b.time && now-b.time <= 500
            ? b.low : 0;
        return {Event::program, ch, -1, bytes[1],
                "Program " + (bank ? PatchSlot{bank,bytes[1]}.code() : to_string(bytes[1])), bank, b.high>=0 || b.low>=0};
    }
    if (kind==14) {
        const int bend=bytes[1]+128*bytes[2];
        return {Event::pitch,ch,-1,bend,"Pitch bend "+to_string(bend-8192)};
    }
    if (kind != 11) {
        const char* names[] = {"Note off", "Note on", "Poly pressure", "", "", "Channel pressure", "Pitch bend"};
        return {Event::other, ch, -1, -1, names[kind - 8]};
    }
    const int cc = bytes[1], value = bytes[2];
    const auto description = "CC " + to_string(cc) + " = " + to_string(value);
    if (cc==1) return {Event::modulation,ch,-1,value,description+" / modulation wheel"};
    if (cc == 0 || cc == 32) {
        auto& selection = context.bank;
        if (cc == 0) selection = {value, -1, now};
        else {
            if (now < selection.time || now-selection.time > 500) selection = {};
            selection.low = value;
            selection.time = now;
        }
        auto bank = description + (cc == 0 ? " / bank MSB" : " / bank LSB");
        if (cc == 32 && value >= 1 && value <= 4)
            bank += std::string(" / select ") + "ABCD"[value-1];
        return {Event::bank, ch, -1, value, bank};
    }
    if (cc == 121) {
        context = {};
        return {Event::other, ch, -1, value, description + " / reset controllers"};
    }
    auto& nr = context.nrpn;
    if (now < nr.time || now - nr.time > 500) nr = {};
    if (cc == 100 || cc == 101) {
        nr = {};
        return {Event::selector, ch, -1, value, description + " / RPN"};
    }
    if (cc == 99 || cc == 98) {
        // A fresh MSB always invalidates the previous LSB. Require a complete selection.
        if (cc == 99) nr = {value, -1, now};
        else if (nr.high >= 0) { nr.low = value; nr.time = now; }
        else nr = {};
        if (nr.high == 127 && nr.low == 127) nr = {};
        return {Event::selector, ch, -1, value, description + (cc == 99 ? " / NRPN MSB" : " / NRPN LSB")};
    }
    if (cc == 6) {
        if (nr.high < 0 || nr.low < 0) return {Event::other, ch, -1, value, description + " / no full NRPN"};
        nr.time = now;
        if (nr.high==modeMsb && nr.low==modeLsb && value<int(summitScreens.size()))
            return {value<2 ? Event::mode : Event::menu,ch,-1,value,
                    "Summit "+std::string(summitScreens[value])+(value<2 ? " mode" : " menu")};
        // Receive only. Page 4 sends a zero-based channel on the old Global
        // channel. Indices 1, 2 and 3 are the hardware rows A, B and Global.
        if (nr.high==64 && value<16 && (nr.low==41 || nr.low==42 || nr.low==15)) {
            const int row=nr.low==15 ? 3 : nr.low-40;
            return {Event::channelSetting,ch,row,value+1,
                std::string(row==1 ? "Part A" : row==2 ? "Part B" : "Global")+" channel "+to_string(value+1)};
        }
        std::string label = "NRPN " + to_string(nr.high) + ":" + to_string(nr.low) + " = " + to_string(value);
        for (int i = 0; i < int(registry.size()); ++i) {
            const auto& p = registry[i];
            if (p.kind == Kind::nrpn && p.first == nr.high && p.second == nr.low)
                return {Event::nrpn, ch, i, value, label + " / " + std::string(p.name)};
        }
        return {Event::nrpn, ch, -1, value, label + " / unknown"};
    }
    for (int i = 0; i < int(registry.size()); ++i) {
        const auto& p = registry[i];
        if (p.kind == Kind::cc && p.first == cc && value==127 &&
            (p.id=="animate_1_hold" || p.id=="animate_2_hold"))
            return {Event::cc,ch,i,1,description+" / "+std::string(p.name)+" / pressed"};
        if (p.kind == Kind::cc && p.first == cc)
            return {Event::cc, ch, i, value, description + " / " + std::string(p.name)
                + (p.low >= 0 && !p.accepts(value) ? " / outside range" : "")};
        if (p.kind != Kind::pair || (p.first != cc && p.second != cc)) continue;
        auto& pair = context.pairs.at(p.first);
        if (now < pair.time || now - pair.time > 100) pair = {};
        // Summit Exchange reports standalone 62/1 on return to Single.
        // Never infer Multi from 62/0, a legal LFO 1 rate LSB.
        if (cc==62 && value==1 && pair.high<0) {
            pair={};
            return {Event::mode,ch,-1,0,"Summit Single indicator"};
        }
        (cc == p.first ? pair.high : pair.low) = value;
        pair.time = now;
        auto label = description + " / " + std::string(p.name);
        if (pair.high < 0 || pair.low < 0)
            return {Event::pair, ch, i, -1, label + " / partial pair"};
        const int wire = (pair.high << 7) | pair.low;
        // Summit senders use 0/127 or 0/64 for the least significant bit.
        const bool valid=pair.low==0 || pair.low==64 || pair.low==127;
        pair = {};
        return {Event::pair, ch, i, valid ? wire/64 : -1,
                label + (valid ? " / position "+to_string(wire/64) : " / unrecognized pair "+to_string(wire))};
    }
    return {Event::cc, ch, -1, value, description + " / unmapped"};
}
} // namespace summit
