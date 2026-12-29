#pragma once
#include "Controls.h"

namespace summit {
namespace hardware {
enum class Shape { volume, knob, encoder, button, slider, led, display, wheel, key };
enum class Finish { black, white, pad, small };
struct PanelItem {
    std::string_view section, name, caption, context, access;
    Shape shape;
    Finish finish;
    int x, y, id;
    Rectangle<float> bounds() const;
};
#include "Panel.inc"

struct Focus {
    const char* name;
    Rect area;
};
inline const Focus views[] {
    {"Full Summit", {172,866,2056,636}},
    {"Master & menu", {201,880,421,334}},
    {"Voice & arp", {601,895,194,278}},
    {"Oscillators & FM", {790,895,495,278}},
    {"Mixer & filter", {1278,895,276,278}},
    {"Envelopes", {1554,895,216,278}},
    {"LFOs & effects", {1769,882,419,291}},
    {"Performance", {205,1070,154,357}}
};

class Panel final : public Component, public SettableTooltipClient {
public:
    Panel();
    void setView(int);
    void setDisplay(const Session&, Part, int selected, const String& title, const String& program);
    void resized() override;
    void paint(Graphics&) override;
    void mouseMove(const MouseEvent&) override;
    void mouseDown(const MouseEvent&) override;
    void mouseDrag(const MouseEvent&) override;
    std::function<void(const MouseEvent&,bool)> onValue;
    std::function<void()> onName;
    std::function<void(String)> onMenu;
    std::function<void()> onLfo;
    std::function<void(int)> onPatch;
    void mouseDoubleClick(const MouseEvent&) override;
    Rect itemBounds(const PanelItem&) const;
    Rect controlBounds(int id) const;
    void drawEditor(Graphics&, const Component&, int, const State&, bool focused);
    std::function<void(String)> onInfo;
    std::function<void(int)> onZoom;
    std::function<void(Part)> onPart;
private:
    int view = 0;
    Part part = Part::single;
    AffineTransform transform;
    std::array<String,4> display;
    std::array<State,4> modulation{};
    bool secondEnvelope=false, fourthLfo=false;
    bool simulated = false, draggingValue = false;
    String encoderValue;
    Colour encoderColour;
    const PanelItem* itemAt(Point<int>) const;
    String describe(const PanelItem&) const;
};
} // namespace hardware
} // namespace summit
