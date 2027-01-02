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
    {"Performance", {205,1070,154,357}}
};

class Panel final : public Component, public SettableTooltipClient {
public:
    Panel();
    void setView(int);
    void setDisplay(const Session&, Part, const String& title,TimeMs now);
    const String& valueReadout() const {return encoderValue;}
    String displaySummary() const;
    void showAdjustment(int id,TimeMs now);
    void followField(const MenuField&, bool request=false);
    void resized() override;
    void paint(Graphics&) override;
    void mouseMove(const MouseEvent&) override;
    void mouseDown(const MouseEvent&) override;
    void mouseDrag(const MouseEvent&) override;
    void mouseUp(const MouseEvent&) override;
    void focusLost(FocusChangeType) override;
    bool keyPressed(const KeyPress&) override;
    bool keyStateChanged(bool) override;
    void visibilityChanged() override;
    void releaseKey();
    void closeDisplay();
    void openMenu(String,int page=0,int row=1);
    void openSection(std::string_view);
    const MenuField* recalledField(const String& section) const;
    void resetPages() { rememberedPages.clear(); }
    int soundPageCount() const { return oled.soundMenu() && !adjusting() ? oled.size() : 0; }
    int soundPage() const { return soundPageCount() ? oled.index() : -1; }
    void chooseSoundPage(int index);
    void chooseSoundRow(int row);
    bool showingMenu() const {return oled.active() || inspected || adjustment>=0;}
    bool adjusting() const {return adjustment>=0;}
    int adjustmentId() const {return adjustment;}
    bool inspectingAnimate() const {return inspected && inspected->section=="Animate";}
    std::array<int,2> activeLights() const {return voices;}
    bool saving() const { return oled.name()=="Save"; }
    int inspectedSwitch() const;
    bool patchSelection() const { return oled.patchSelection(); }
    std::array<String,7> switchLabels() const;
    const Screen& lines() const {return display;}
    std::function<void(int,int)> onKey;
    std::function<void(int,int)> onEdit;
    const MenuField* selectedField() const {return oled.selectedField();}
    int matrixSlot() const {return oled.matrix() ? oled.index()+(oled.name()=="FX Mod" ? 16 : 0) : -1;}
    std::function<void(Gesture,int)> onGesture;
    std::function<void(bool)> onCompare;
    std::function<void(int)> onLayout, onSplit;
    std::function<void(int)> onStep;
    void releaseControls();
    void cancelHold();
    void setCompare(bool active) { comparing=active; repaint(); }
    std::function<void()> onName, onInitialise;
    std::function<void(String)> onMenu;
    std::function<void(std::string_view)> onScreenButton;
    std::function<void()> onLfo;
    std::function<void(bool)> onMode;
    std::function<void(int)> onPatch;
    void mouseDoubleClick(const MouseEvent&) override;
    Rect itemBounds(const PanelItem&) const;
    const PanelItem* buttonAt(Point<int> point) const {return itemAt(point);}
    Rect optionBounds(const PanelItem&,int raw) const;
    Rect controlBounds(int id) const;
    void drawEditor(Graphics&, const Component&, int, int, const State&, bool focused);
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
    std::array<int,2> voices{};
    unsigned context=0, inputRevision=0;
    int held=-1;
    bool keyGesture=false, latch=false, comparing=false;
    const PanelItem* dragging=nullptr;
    std::array<bool,2> latched{}, shortcut{};
    bool releaseShortcuts(bool all);
    int alternateId=-1;
    std::array<int,2> matrixPages{-1,-1};
    std::map<String,int> rememberedPages;
    void rememberPage();
    void stepPage(int delta);
    void dragController(const MouseEvent&);
    int parameterId(const PanelItem&) const;
    int dragStep=0,dragField=-1;
    int keyAt(Point<int>) const;
    void dragKey(const MouseEvent&);
    String setting(const PanelItem&) const;
    std::array<State,4> modulation{};
    bool secondEnvelope=false, fourthLfo=false;
    bool simulated=false, draggingPatch=false;
    int adjustment=-1;
    TimeMs adjustmentUntil=0;
    std::optional<PatchSlot> currentSlot;
    String encoderValue;
    Colour encoderColour;
    const PanelItem* itemAt(Point<int>,int* value=nullptr) const;
    String describe(const PanelItem&) const;
};
} // namespace hardware
} // namespace summit
