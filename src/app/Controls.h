#pragma once
#include "Session.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <charconv>
#include <cmath>

namespace summit {
using namespace juce;
using Rect = Rectangle<int>;
inline const Colour background{0xff101318}, surface{0xff1c2028}, edge{0xff343945},
    textColour{0xfff2f4f8}, soft{0xffabb4c4}, mint{0xff58cbec}, purple{0xffb8a0ff},
    orange{0xffffb477}, blue{0xff7bb8ff};

inline String str(std::string_view s) { return String::fromUTF8(s.data(), int(s.size())); }
inline Font font(float size, bool bold = false) {
    return Font(FontOptions(size, bold ? Font::bold : Font::plain));
}
inline void label(Graphics& g, Rect r, const String& s, float size = 15, Colour color = textColour,
                  bool bold = false, Justification align = Justification::centredLeft) {
    g.setColour(color);
    g.setFont(font(size, bold));
    g.drawFittedText(s, r, align, 1, 0.86f);
}

class Theme final : public LookAndFeel_V4 {
public:
    Theme() {
        setColour(TextButton::buttonColourId, Colour(0xff2b303b));
        setColour(TextButton::buttonOnColourId, mint.withAlpha(0.14f));
        setColour(TextButton::textColourOnId, mint);
        setColour(TextButton::textColourOffId, textColour);
        setColour(ComboBox::backgroundColourId, Colour(0xff252933));
        setColour(ComboBox::outlineColourId, edge);
        setColour(PopupMenu::backgroundColourId, surface);
        setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xff395a58));
        setColour(TextEditor::backgroundColourId, background);
        setColour(TextEditor::outlineColourId, edge);
        setColour(TextEditor::focusedOutlineColourId, mint);
        setColour(TextEditor::highlightColourId, mint.withAlpha(0.3f));
        setColour(ToggleButton::tickColourId, mint);
    }
    void drawButtonBackground(Graphics& g, Button& b, const Colour& base, bool over, bool down) override {
        auto bounds = b.getLocalBounds().toFloat().reduced(0.6f);
        g.setColour((over ? base.brighter(0.1f) : base).withMultipliedAlpha(b.isEnabled() ? 1.f : 0.4f));
        g.fillRoundedRectangle(bounds, 6.f);
        g.setColour(b.hasKeyboardFocus(true) || down ? mint : edge);
        g.drawRoundedRectangle(bounds, 6.f, 1.f);
    }
    Font getTextButtonFont(TextButton&, int height) override { return font(jmin(15.f, height * 0.48f), true); }
};

inline String valueText(const Parameter& p, std::optional<int> raw) {
    if (p.id=="local_master") return raw ? "M"+String(*raw) : String("HW");
    if (!raw) return str("—");
    if (p.control == Control::toggle) return *raw == 1 ? "On" : "Off";
    return String(p.display(*raw));
}

class ParameterView final : public Component, public SettableTooltipClient {
public:
    ParameterView(int index, Colour accent) : id(index), p(registry[id]), color(accent) {
        setWantsKeyboardFocus(true);
        setTitle(str(p.name));
        setTooltip(str(p.help) + "  " + p.address() + "  /  " + str(p.range));
        addChildComponent(entry);
        entry.setJustification(Justification::centred);
        entry.setInputRestrictions(4, "-0123456789");
        entry.onReturnKey = [this] {
            auto s = entry.getText().toStdString();
            int value = 0;
            auto end = s.data() + s.size();
            auto [tail, ec] = std::from_chars(s.data(), end, value);
            if (ec == std::errc{} && tail == end && p.accepts(value + p.bias)) {
                entry.setVisible(false);
                grabKeyboardFocus();
                change(value + p.bias);
            } else entry.selectAll();
        };
        entry.onEscapeKey = [this] { entry.setVisible(false); grabKeyboardFocus(); };
        entry.onFocusLost = [this] { entry.setVisible(false); };
    }
    void update(int target,const State& state, bool enabled, bool highlighted) {
        if (registry[target].id!=p.id) {
            p=registry[target];
            setTitle(str(p.name));
            entry.setVisible(false);
            dragging=false;
        } else if (s == state && enabled == active && selected == highlighted) return;
        s = state;
        auto tip = str(p.name) + "   " + valueText(p, s.value());
        if (s.pending) tip += str(" → ") + valueText(p,s.pending) + " (pending)";
        setTooltip(tip + "   /   " + p.address() + "   /   " + str(p.range) + "\n" + str(p.help));
        active = enabled;
        selected = highlighted;
        if (!active || !selected) entry.setVisible(false);
        setMouseCursor(active ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
        repaint();
    }
    void setCompact(bool enabled) {
        if (compact == enabled) return;
        compact=enabled;
        entry.setVisible(false);
        // A native-size number field must remain usable even at full-instrument zoom.
        if (compact) getParentComponent()->addChildComponent(entry);
        else addChildComponent(entry);
        resized();
    }
    void visibilityChanged() override { if (!isVisible()) entry.setVisible(false); }
    void resized() override {
        if (compact) entry.setBounds(getBounds().withSizeKeepingCentre(72,28));
        else entry.setBounds(getWidth()/2 - 35, getHeight()-56, 70, 28);
    }
    void moved() override { if (compact) resized(); }
    void focusGained(FocusChangeType) override { select(); }
    void mouseDown(const MouseEvent& e) override {
        select();
        if (e.mods.isPopupMenu()) { restore(); return; }
        dragging=active;
        start = suggested();
        if (active && p.control == Control::toggle) change(1 - start);
    }
    void mouseDrag(const MouseEvent& e) override {
        if (!dragging || !active || !selected || p.control == Control::toggle || e.mods.isPopupMenu()) return;
        const float scale = e.mods.isShiftDown() ? 0.1f : 0.8f;
        change(jlimit(p.low, p.high, start - roundToInt(e.getDistanceFromDragStartY() * scale)));
    }
    void mouseUp(const MouseEvent&) override { dragging=false; }
    void mouseDoubleClick(const MouseEvent&) override { editNumber(); }
    bool keyPressed(const KeyPress& key) override {
        if (key == KeyPress::returnKey) { editNumber(); return true; }
        if (key == KeyPress::backspaceKey) { restore(); return true; }
        int code = key.getKeyCode();
        int sign = code == KeyPress::upKey || code == KeyPress::rightKey ? 1 :
                   code == KeyPress::leftKey || code == KeyPress::downKey ? -1 : 0;
        if (!active || !sign) return false;
        change(jlimit(p.low, p.high, suggested() + sign * (key.getModifiers().isShiftDown() ? 1 : 4)));
        return true;
    }

    void paint(Graphics& g) override {
        if (compact) {
            drawCompact(g,*this,id,s,selected || isMouseOver() || hasKeyboardFocus(true));
            return;
        }
        auto r = getLocalBounds().reduced(3, 2);
        if (selected || hasKeyboardFocus(true)) {
            g.setColour(color.withAlpha(0.05f));
            g.fillRoundedRectangle(r.toFloat(), 8);
            g.setColour(color.withAlpha(hasKeyboardFocus(true) ? 0.8f : 0.35f));
            g.drawRoundedRectangle(r.toFloat(), 8, 1);
        }
        label(g, r.removeFromTop(26), str(p.label), 16, color, true, Justification::centred);
        auto ref = r.removeFromBottom(23);
        auto value = r.removeFromBottom(26);
        auto base = "Ref  " + valueText(p, s.reference);
        if (s.reference && s.value()) {
            const int d = *s.value() - *s.reference;
            base += str("     Δ ") + (d > 0 ? "+" : "") + String(d);
        }
        label(g, ref, base, 13, s.modified() ? orange : soft, false, Justification::centred);
        String v = (s.fromPatch() ? "Patch  " : "") + valueText(p, s.value());
        if (s.pending) v += str(" → ") + valueText(p, s.pending);
        label(g, value, v, 21, s.pending ? orange : s.restored ? mint : textColour, true, Justification::centred);
        if (p.control == Control::fader) drawFader(g, r);
        else if (p.control == Control::toggle) drawSwitch(g, r);
        else drawKnob(g, r);
    }

    void mouseEnter(const MouseEvent&) override { repaint(); }
    void mouseExit(const MouseEvent&) override { repaint(); }
    std::function<void(Graphics&,const Component&,int,const State&,bool)> drawCompact;
    const int id;
    std::function<void()> select, restore;
    std::function<void(int)> change;

private:
    Parameter p;
    const Colour color;
    State s;
    bool dragging=false;
    int start = 0;
    bool selected = false, active = false, compact = false;
    TextEditor entry;
    int suggested() const { return s.pending.value_or(s.value().value_or(p.bias ? p.bias : p.low)); }
    float norm(int raw) const { return float(raw - p.low) / (p.high - p.low); }
    void editNumber() {
        if (!active || p.control == Control::toggle) return;
        entry.setText(String(p.display(suggested())), false);
        entry.setVisible(true);
        entry.toFront(false);
        entry.grabKeyboardFocus();
        entry.selectAll();
    }
    void drawSwitch(Graphics& g, Rect r) {
        auto track = r.withSizeKeepingCentre(64, 30).toFloat();
        g.setColour(background);
        g.fillRoundedRectangle(track, 15);
        const auto value=s.pending ? s.pending : s.value();
        g.setColour(s.pending ? orange : color);
        if (value) g.fillEllipse(track.getX() + (*value ? 37.f : 3.f), track.getY()+3.f, 24.f, 24.f);
        else label(g, r, str("—"), 16, soft, false, Justification::centred);
    }
    void drawKnob(Graphics& g, Rect r) {
        const auto centre = r.toFloat().getCentre();
        const auto radius = jmin(49.f, jmin(r.getWidth(), r.getHeight()) * 0.44f);
        constexpr float angle = 2.39f;
        auto theta = [&](int raw) { return (norm(raw) * 2 - 1) * angle; };
        auto mark = [&](float t, float from, float to, Colour c, float width) {
            g.setColour(c);
            g.drawLine({centre.getPointOnCircumference(radius * from, t),
                        centre.getPointOnCircumference(radius * to, t)}, width);
        };
        auto arc = [&](float a, float b, Colour c, float width) {
            Path path;
            path.addCentredArc(centre.x, centre.y, radius * 0.90f, radius * 0.90f, 0, a, b, true);
            g.setColour(c);
            g.strokePath(path, PathStrokeType(width, PathStrokeType::curved, PathStrokeType::rounded));
        };
        for (int i=0; i<=20; ++i) mark(-angle + angle*i/10, 1.02f, 1.10f, i%5 == 0 ? soft : edge, 1.2f);
        arc(-angle, angle, edge, 3.2f);
        if (s.value()) arc(-angle, theta(*s.value()), color, 3.2f);
        if (s.modified()) arc(theta(*s.reference), theta(*s.value()), *s.value() > *s.reference ? orange : blue, 4);
        if (s.reference) mark(theta(*s.reference), 0.81f, 1.11f, purple, 3);
        if (s.physical) mark(theta(*s.physical), 0.68f, 0.81f, blue, 3);
        if (s.pending) mark(theta(*s.pending), 0.7f, 1.1f, orange, 3);
        auto knob = r.toFloat().withSizeKeepingCentre(radius*1.42f, radius*1.42f);
        g.setColour(Colours::black.withAlpha(0.55f));
        g.fillEllipse(knob.translated(0, 3).expanded(2));
        g.setGradientFill(ColourGradient(Colour(0xff454c5a), centre.x, knob.getY(),
                                         Colour(0xff242834), centre.x, knob.getBottom(), false));
        g.fillEllipse(knob);
        g.setColour(Colour(0xff525a66));
        g.drawEllipse(knob, 1);
        if (s.value()) mark(theta(*s.value()), 0.26f, 0.64f, textColour, 3);
        else label(g, r, p.id=="local_master" ? "HW" : str("—"), 17, soft, false, Justification::centred);
    }
    void drawFader(Graphics& g, Rect r) {
        const int cx = r.getCentreX();
        auto track = r.withSizeKeepingCentre(6, jmin(106, r.getHeight()-18));
        auto pos = [&](int raw) { return track.getBottom() - roundToInt(norm(raw) * track.getHeight()); };
        g.setColour(background);
        g.fillRoundedRectangle(track.toFloat(), 3);
        for (int i=0; i<=10; ++i) {
            const int y = track.getY()+i*track.getHeight()/10;
            g.setColour(i%5 == 0 ? soft : edge);
            g.fillRect(cx-28, y, 12, 1);
            g.fillRect(cx+16, y, 12, 1);
        }
        if (s.value()) {
            const int y = pos(*s.value());
            g.setColour(color);
            g.fillRect(cx-1, y, 2, track.getBottom()-y);
            g.setColour(Colour(0xff464e5c));
            g.fillRoundedRectangle(float(cx-19), float(y-8), 38, 16, 3);
            g.setColour(textColour);
            g.fillRect(cx-16, y-1, 32, 2);
        } else label(g, r, str("—"), 16, soft, false, Justification::centred);
        if (s.reference) { g.setColour(purple); g.fillRect(cx-31, pos(*s.reference)-1, 15, 3); }
        if (s.physical) { g.setColour(blue); g.fillRect(cx+19, pos(*s.physical)-1, 12, 3); }
        if (s.pending) { g.setColour(orange); g.fillRect(cx-18, pos(*s.pending)-1, 36, 2); }
    }
};
} // namespace summit
