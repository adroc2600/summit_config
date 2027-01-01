#pragma once
#include "Controls.h"

namespace summit {
class ModMap final : public Component,private ListBoxModel {
    ListBox list{"Modulation routes",this};
    TextEditor search;
    ToggleButton filtered{"Active only"};
    TextButton side;
    Routes routes{};
    std::vector<int> rows;
    String title;
    int active=0;
public:
    static String full(const std::string& code) {
        if (code.empty()) return str("—");
        static const std::map<std::string,String> names{
            {"Direct","Direct"},{"AftTouch","Aftertouch"},{"ModWheel","Mod wheel"},
            {"Animate1","Animate 1"},{"Animate2","Animate 2"},{"O123Ptch","All oscillators pitch"},
            {"Osc1Ptch","Osc 1 pitch"},{"Osc2Ptch","Osc 2 pitch"},{"Osc3Ptch","Osc 3 pitch"},
            {"Osc1Shpe","Osc 1 shape"},{"Osc2Shpe","Osc 2 shape"},{"Osc3Shpe","Osc 3 shape"},
            {"Osc1VSnc","Osc 1 virtual sync"},{"Osc2VSnc","Osc 2 virtual sync"},{"Osc3VSnc","Osc 3 virtual sync"},
            {"Osc1 Lev","Osc 1 level"},{"Osc2 Lev","Osc 2 level"},{"Osc3 Lev","Osc 3 level"},{"NoiseLev","Noise level"},
            {"AmpEnv","Amp envelope"},{"ModEnv1","Mod envelope 1"},{"ModEnv2","Mod envelope 2"},
            {"LFO1Rate","LFO 1 rate"},{"LFO2Rate","LFO 2 rate"},{"FiltDist","Filter distortion"},
            {"ModEnv1A","Mod env 1 attack"},{"ModEnv1D","Mod env 1 decay"},{"ModEnv1R","Mod env 1 release"},
            {"ModEnv2A","Mod env 2 attack"},{"ModEnv2D","Mod env 2 decay"},{"ModEnv2R","Mod env 2 release"},
            {"Chor Lev","Chorus level"},{"ChorRate","Chorus rate"},{"Chor Dep","Chorus depth"},
            {"Chor FB","Chorus feedback"},{"Del Time","Delay time"},{"FfreqSep","Filter separation"},
            {"ExprPED1","Expression pedal 1"},{"BrthPED2","Breath pedal 2"},
            {"BndWhl+","Pitch bend up"},{"BndWhl-","Pitch bend down"},
            {"O3>FiltF","Osc 3 to filter"},{"Ns>FiltF","Noise to filter"},
            {"FiltFreq","Filter cutoff"},{"Filt Res","Filter resonance"},{"Filt Drv","Filter drive"},
            {"VcaLevel","VCA level"},{"Ring Lev","Ring level"},{"AmpEnv A","Amp attack"},
            {"AmpEnv D","Amp decay"},{"AmpEnv R","Amp release"},{"Rev Lev","Reverb level"},
            {"Rev Time","Reverb time"},{"Rev LPF","Reverb LPF"},{"Rev HPF","Reverb HPF"},
            {"Dist Lev","Distortion level"},{"Del Lev","Delay level"},{"Del FB","Delay feedback"}
        };
        if (auto it=names.find(code); it!=names.end()) return it->second;
        return str(code).replace("ModEnv","Mod Env ").replace("LFO","LFO ").replace("+/-",str("±"));
    }
private:
    const Session& session;
    const Part& part;
    ComboBox slot;
    std::array<ComboBox,3> choices;
    Slider depth{Slider::LinearHorizontal,Slider::TextBoxRight};
    TextButton panel{"Panel"};
    TextEditor enterDepth;
    unsigned context=0;
    Part displayedPart=Part::single;
    int selectedSlot=0;
    bool pending=false;
    unsigned lastInput=0;

    void select(int index) {
        if (index<0 || index>=20) return;
        for (auto& box:choices) box.hidePopup();
        enterDepth.clear();
        selectedSlot=index;
        slot.setSelectedId(index+1,dontSendNotification);
        const auto& fields=matrixFields()[index];
        for (int c=0;c<3;++c) {
            auto& box=choices[c];
            box.clear(dontSendNotification);
            const auto& p=registry[fields[c]->parameter];
            for (int v=p.low;v<=p.high;++v)
                box.addItem(full(std::string(matrixLabel(*fields[c],v))),v+1);
        }
        refreshEditor();
        highlight(true);
    }
    void highlight(bool scroll=false) {
        auto it=std::find(rows.begin(),rows.end(),selectedSlot);
        if (it==rows.end()) list.deselectAllRows();
        else list.selectRow(int(it-rows.begin()),!scroll);
    }
    void refreshEditor() {
        const auto& fields=matrixFields()[selectedSlot];
        bool waiting=false;
        for (int c=0;c<4;++c) {
            const auto& field=*fields[c];
            const auto raw=session.menuValue(part,field);
            const bool edit=session.canEdit(part,field.parameter);
            waiting|=session.get(part,field.parameter).pending.has_value();
            if (c==depthColumn) {
                depth.setEnabled(edit && raw.has_value());
                depth.setVisible(raw.has_value());
                enterDepth.setEnabled(edit);
                enterDepth.setVisible(!raw);
                if (raw) {
                    if (!enterDepth.isEmpty()) enterDepth.clear();
                    depth.setValue(*raw-field.bias,dontSendNotification);
                }
            } else {
                auto& box=choices[c];
                box.setEnabled(edit);
                if (raw && !registry[field.parameter].accepts(*raw)) {
                    const auto code=matrixLabel(field,*raw);
                    auto name=code.empty() ? "Code "+String(*raw) : full(std::string(code));
                    if (box.getText()!=name) box.setText(name,dontSendNotification);
                } else box.setSelectedId(raw.value_or(-1)+1,dontSendNotification);
            }
        }
        if (pending!=waiting) { pending=waiting; repaint(); }
    }
    void rebuild() {
        rows.clear();
        auto term=search.getText().trim().removeCharacters(" ");
        active=0;
        for (int i=0;i<20;++i) {
            const auto& r=routes[i];
            if (r.active()) ++active;
            if (filtered.getToggleState() && !r.active()) continue;
            const auto match=[&](const std::string& name) {
                return full(name).removeCharacters(" ").containsIgnoreCase(term) || str(name).containsIgnoreCase(term);
            };
            if (term.isEmpty() || match(r.a) || match(r.b) || match(r.destination)) rows.push_back(i);
        }
        list.deselectAllRows();
        list.updateContent();
        highlight();
        list.repaint();
        repaint();
    }
    int getNumRows() override {return int(rows.size());}
    void selectedRowsChanged(int i) override {
        if (i>=0 && i<getNumRows() && rows[i]!=selectedSlot) select(rows[i]);
    }
    // Selection also changes during filtering and MIDI input. Only deliberate
    // gestures may ask the Summit to open a slot.
    void listBoxItemClicked(int i,const MouseEvent& event) override {
        if (i>=0 && i<getNumRows() && event.getNumberOfClicks()==1 && onChoose) onChoose(rows[i]);
    }
    void returnKeyPressed(int i) override {
        if (i>=0 && i<getNumRows() && onChoose) onChoose(rows[i]);
    }
    void listBoxItemDoubleClicked(int i,const MouseEvent&) override {
        // The first click already selected the slot on both devices.
        if (i>=0 && i<getNumRows() && showPanel) showPanel();
    }
    void paintListBoxItem(int row,Graphics& g,int w,int h,bool selected) override {
        if (row<0 || row>=getNumRows()) return;
        const auto index=rows[row];
        const auto& route=routes[index];
        g.fillAll(selected?Colour(0xff213641):row%2?Colour(0xff171c24):surface);
        g.setColour(route.active()?(index<16?mint:purple):edge);
        g.fillRect(0,0,3,h);
        auto r=Rect(15,0,w-30,h);
        const auto colour=route.active()?textColour:soft;
        label(g,r.removeFromLeft(w*10/100),String(index<16?"MOD  ":"FX    ")+String(index%16+1).paddedLeft('0',2),
              14,index<16?mint:purple,true);
        label(g,r.removeFromLeft(w*19/100),full(route.a),16,colour,true);
        label(g,r.removeFromLeft(w*19/100),full(route.b),16,colour,true);
        label(g,r.removeFromLeft(w*4/100),str("→"),20,soft);
        label(g,r.removeFromLeft(w*24/100),full(route.destination),16,colour,true);
        auto number=r.removeFromRight(60);
        auto rail=r.withSizeKeepingCentre(r.getWidth(),4);
        g.setColour(edge);
        g.fillRoundedRectangle(rail.toFloat(),2);
        int mid=rail.getCentreX();
        g.setColour(soft);
        g.fillRect(mid,h/2-6,1,12);
        if (route.depth) {
            const int d=*route.depth;
            const auto accent=d<0 ? orange : mint;
            int amount=roundToInt(std::abs(d)*(rail.getWidth()/2.f)/(d<0?64.f:63.f));
            g.setColour(accent);
            if (amount) g.fillRect(d<0?mid-amount:mid,rail.getY(),amount,rail.getHeight());
            label(g,number,(d>0?"+":String{})+String(d),16,d?accent:soft,true,Justification::centredRight);
        } else label(g,number,str("—"),16,soft,false,Justification::centredRight);
    }
public:
    std::function<void(int)> onChoose;
    std::function<void()> showPanel, switchPart;
    void followPanel(int index) {
        if (index>=0 && index!=selectedSlot) select(index);
    }
    void inspect(int index) {
        onChoose(index);
        showPanel();
    }
    std::function<void(int,int)> onEdit;
    ModMap(const Session& s,const Part& p):session(s),part(p) {
        addAndMakeVisible(slot);
        slot.setComponentID("slot");
        slot.setName("Edit slot");
        for (int i=0;i<20;++i) slot.addItem(String(i<16 ? "Mod " : "FX ")+String(i%16+1),i+1);
        slot.onChange=[this]{
            const int index=slot.getSelectedItemIndex();
            if (index<0) return;
            select(index);
            if (onChoose) onChoose(index);
        };
        for (int i=0;i<3;++i) {
            auto& box=choices[i];
            addAndMakeVisible(box);
            box.setTextWhenNothingSelected(str("—"));
            box.setName(i==0?"Source A":i==1?"Source B":"Destination");
            box.setComponentID(box.getName());
            box.onChange=[this,i] {
                if (choices[i].getSelectedId() && onEdit)
                    onEdit(matrixFields()[selectedSlot][i]->parameter,choices[i].getSelectedId()-1);
            };
        }
        addAndMakeVisible(panel);
        panel.onClick=[this]{inspect(selectedSlot);};
        addChildComponent(enterDepth);
        enterDepth.setComponentID("newDepth");
        enterDepth.setTextToShowWhenEmpty(str("Set depth (−64 to +63)"),soft);
        enterDepth.setInputRestrictions(3,"-0123456789");
        enterDepth.onEscapeKey=[this]{enterDepth.clear();};
        enterDepth.onReturnKey=[this] {
            const auto text=enterDepth.getText().toStdString();
            const auto& f=*matrixFields()[selectedSlot][depthColumn];
            int amount=0;
            const auto end=text.data()+text.size();
            const auto [tail,error]=std::from_chars(text.data(),end,amount);
            if (error!=std::errc{} || tail!=end || !registry[f.parameter].accepts(amount+f.bias)) {
                enterDepth.selectAll();
                return;
            }
            if (onEdit && enterDepth.isVisible() && enterDepth.isEnabled()) onEdit(f.parameter,amount+f.bias);
        };
        addAndMakeVisible(depth);
        depth.setName("Depth");
        depth.setComponentID("depth");
        depth.setTextBoxStyle(Slider::TextBoxRight,false,54,30);
        depth.setRange(-64,63,1);
        depth.setDoubleClickReturnValue(true,0);
        depth.setColour(Slider::thumbColourId,mint);
        depth.onValueChange=[this] {
            const auto& field=*matrixFields()[selectedSlot][depthColumn];
            if (onEdit) onEdit(field.parameter,int(depth.getValue())+field.bias);
        };
        select(0);
        addAndMakeVisible(list);
        addAndMakeVisible(search);
        addAndMakeVisible(filtered);
        addAndMakeVisible(side);
        list.setRowHeight(45);
        list.setColour(ListBox::backgroundColourId,background);
        search.setTextToShowWhenEmpty("Find a source or destination",soft);
        search.onTextChange=[this]{rebuild();};
        search.onEscapeKey=[this]{search.clear();};
        filtered.onClick=[this]{rebuild();};
        side.onClick=[this]{switchPart();};
        rebuild();
    }
    void update(String patch) {
        if (context!=session.contextId || displayedPart!=part) {
            context=session.contextId;
            displayedPart=part;
            enterDepth.clear();
            for (auto& box:choices) box.hidePopup();
        }
        if (auto input=session.lastPanelInput(); input && input->revision!=lastInput) {
            lastInput=input->revision;
            if (input->sharedSlot && !depth.isMouseButtonDown()) {
                select((registry[input->id].id=="fx_mod_matrix_selection"?16:0)+*input->sharedSlot);
            } else if (part==input->part && !depth.isMouseButtonDown()) {
                if (registry[input->id].control==Control::matrix) {
                    for (int i=0;i<20;++i) for (auto* field:matrixFields()[i])
                        if (field->parameter==input->id && selectedSlot!=i) select(i);
                } else if (registry[input->id].matrixSelector()) {
                    const auto id=registry[input->id].id;
                    select((id=="fx_mod_matrix_selection" ? 16 : 0)+session.displayValue(part,id).value_or(0));
                }
            }
        }
        refreshEditor();
        auto next=session.routes(part);
        side.setVisible(session.routing.multi);
        side.setButtonText(part==Part::a?"Show part B":"Show part A");
        auto nextTitle=patch+String(part==Part::a?"   /   Part A":part==Part::b?"   /   Part B":"   /   Single");
        if (routes==next && title==nextTitle) return;
        title=nextTitle;
        routes=std::move(next);
        rebuild();
    }
    void resized() override {
        auto r=getLocalBounds();
        auto top=r.removeFromTop(50).withHeight(34);
        search.setBounds(top.removeFromRight(242));
        filtered.setBounds(top.removeFromRight(122));
        side.setBounds(top.removeFromRight(124).withTrimmedRight(10));
        auto editor=r.removeFromBottom(98).withTrimmedTop(28).withHeight(34);
        auto w=editor.getWidth();
        slot.setBounds(editor.removeFromLeft(w/10).withTrimmedRight(9));
        for (auto& box:choices) box.setBounds(editor.removeFromLeft(w/5).withTrimmedRight(9));
        panel.setBounds(editor.removeFromRight(78));
        depth.setBounds(editor.withTrimmedRight(12));
        enterDepth.setBounds(depth.getBounds());
        list.setBounds(r.withTrimmedTop(40).withTrimmedBottom(6));
    }
    void paint(Graphics& g) override {
        auto head=getLocalBounds().removeFromTop(34).withRight(side.getX()-12);
        label(g,head,title+"    /    "+String(active)+" active",19,textColour,true);
        const auto w=list.getVisibleRowWidth();
        auto bar=Rect(15,50,w-30,40);
        for (auto [name,percent]:{std::pair{"SLOT",10},{"SOURCE A",19},{"SOURCE B",23},{"DESTINATION",24},{"DEPTH",20}})
            label(g,bar.removeFromLeft(w*percent/100),name,13,soft,true);
        auto footer=getLocalBounds().removeFromBottom(98);
        g.setColour(edge);
        g.fillRect(footer.removeFromTop(1));
        for (auto item:{std::pair<Component*,const char*>{&slot,"EDIT SLOT"},{&choices[0],"SOURCE A"},
                       {&choices[1],"SOURCE B"},{&choices[2],"DESTINATION"},{&depth,"DEPTH"}})
            label(g,item.first->getBounds().translated(0,-27).withHeight(27),item.second,13,soft,true);
        const bool editable=choices[0].isEnabled();
        auto help=rows.empty() ? "No matching routes. Clear the search or Active only to see more." :
                  !editable ? "Read only. Connect and enable parameter output, or choose the simulator." :
                  pending ? "Edit pending. The current patch read or a MIDI response will update this route." :
                  "Select a row to edit. Double-click to open it on the panel. Zero depth disables a route.";
        label(g,footer.removeFromBottom(30),help,14,pending?orange:soft);
    }
};
} // namespace summit
