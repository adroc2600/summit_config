#pragma once
#include "Oled.h"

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
    {"Performance", {205,1070,154,357}},
    {"Panel with shapes", {172,872,2056,356}}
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
    void mouseUp(const MouseEvent&) override;
    void focusLost(FocusChangeType) override;
    void visibilityChanged() override;
    void releaseKey();
    void closeDisplay();
    void openMenu(String,int page=0);
    bool showingMenu() const {return oled.active() || inspected;}
    const Screen& lines() const {return display;}
    std::function<void(int,int)> onKey;
    std::function<void(int,int)> onEdit;
    std::function<void(LocalPanel)> onLocal;
    std::function<void(Gesture,int)> onGesture;
    std::function<void(bool)> onCompare;
    std::function<void(bool,int)> onSimMode;
    std::function<void(int)> onStep;
    void releaseControls();
    void cancelHold();
    void setCompare(bool active) { comparing=active; repaint(); }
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
    Screen display;
    Oled oled;
    const PanelItem* inspected=nullptr;
    PanelReadings lights;
    Session::Keys keys{};
    unsigned context=0;
    int held=-1;
    bool keyGesture=false, latch=false, comparing=false;
    const PanelItem* dragging=nullptr;
    std::array<bool,2> latched{};
    int alternateId=-1, slot=-1;
    void stepPage(int delta);
    void dragController(const MouseEvent&);
    int parameterId(const PanelItem&) const;
    LocalPanel localChoice(const PanelItem&) const;
    int keyAt(Point<int>) const;
    void dragKey(const MouseEvent&);
    String setting(const PanelItem&) const;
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
