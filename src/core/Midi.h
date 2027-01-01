#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace summit {
using Byte = std::uint8_t;
using Bytes = std::vector<Byte>;
using CC = std::array<Byte, 3>;
using ProgramChange = std::array<Byte, 2>;
using TimeMs = std::int64_t;

enum class Gesture { pitch, modulation, animate1, animate2 };
struct Performance {
    Gesture kind;
    int channel, value;
    bool fullScalePad=false; // Performance press only. Parameter edits stay in the published 0..1 range.
    int neutral() const { return kind==Gesture::pitch ? 8192 : 0; }
    bool valid() const;
    CC bytes() const;
};

struct Note {
    int channel, number, velocity; // velocity zero releases the key
    bool valid() const { return channel>=1 && channel<=16 && number>=0 && number<128 && velocity>=0 && velocity<128; }
    std::array<Byte,3> bytes() const {
        return {Byte((velocity ? 0x90 : 0x80)+channel-1),Byte(number),Byte(velocity)};
    }
};

// Firmware 2.2 panel selector order, including the two home screens.
inline constexpr std::array<std::string_view,11> summitScreens{
    "Single","Multi","Osc","Env","LFO","Arp/Clock","Mod","Voice","FX","FX Mod","Settings"
};
std::array<CC,3> screenMessages(int channel,int screen);

struct PatchSlot {
    int bank, number; // A-D = 1-4, program = 0-127
    bool valid() const { return bank >= 1 && bank <= 4 && number >= 0 && number <= 127; }
    bool operator==(const PatchSlot&) const = default;
    PatchSlot step(int direction) const;
    PatchSlot offset(int steps,bool bankOnly) const;
    std::string code() const;
};

enum class Kind { none, cc, pair, nrpn };
enum class Control { none, knob, fader, toggle, panel, menu, alternate, matrix };

struct Parameter {
    std::string_view id, section, name, range, publishedDefault, verification, source, caveat;
    std::string_view label, help, firmware;
    Kind kind;
    Control control;
    int first, second, low, high, bias;
    bool accepts(int raw) const { return low >= 0 && raw >= low && raw <= high; }
    int display(int raw) const { return raw - bias; }
    bool editable() const { return control != Control::none; }
    bool matrixSelector() const { return id=="mod_matrix_selection" || id=="fx_mod_matrix_selection"; }
    bool localOnly() const { return editable() && kind == Kind::none; }
    std::string address() const;
};

#include "Registry.inc"

int findParameter(std::string_view id);
bool writable(int index);
std::vector<CC> encode(int index, int channel, int raw);
std::string hex(std::span<const Byte> bytes);

enum class Event { invalid, other, note, pitch, modulation, cc, selector, nrpn, mode, menu, channelSetting, pair, bank, program, sysex, reset };

struct Decoded {
    Event type = Event::invalid;
    int channel = 0;
    int index = -1;
    int value = -1;
    std::string text;
    int bank = 0; // Only a fresh, same-channel bank selection preceding a program.
    bool bankSelected = false; // Also true for invalid or expired bank bytes.
};

class Decoder {
public:
    Decoded decode(std::span<const Byte>, TimeMs);
    void clear();
private:
    struct Selector { int high = -1, low = -1; TimeMs time = 0; };
    struct Channel {
        Selector nrpn, bank;
        std::array<Selector, 32> pairs;
    };
    std::array<Channel, 16> channels {};
};
} // namespace summit
