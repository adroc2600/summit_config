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
using TimeMs = std::int64_t;

enum class Kind { none, cc, pair, nrpn };
enum class Control { none, knob, fader, toggle };

struct Parameter {
    std::string_view id, section, name, range, publishedDefault, verification, source, caveat;
    std::string_view label, help, firmware;
    Kind kind;
    Control control;
    int first, second, low, high, bias;
    bool accepts(int raw) const { return low >= 0 && raw >= low && raw <= high; }
    int display(int raw) const { return raw - bias; }
    bool editable() const { return control != Control::none; }
    bool localOnly() const { return editable() && kind == Kind::none; }
    std::string address() const;
};

#include "Registry.inc"

int findParameter(std::string_view id);
bool writable(int index);
std::vector<CC> encode(int index, int channel, int raw);
std::string hex(std::span<const Byte> bytes);

enum class Event { invalid, other, cc, selector, nrpn, pair, bank, program, sysex, reset };

struct Decoded {
    Event type = Event::invalid;
    int channel = 0;
    int index = -1;
    int value = -1;
    std::string text;
};

class Decoder {
public:
    Decoded decode(std::span<const Byte>, TimeMs);
    void clear();
private:
    struct Selector { int high = -1, low = -1; TimeMs time = 0; };
    struct Channel {
        Selector nrpn;
        std::array<Selector, 32> pairs;
    };
    std::array<Channel, 16> channels {};
};
} // namespace summit
