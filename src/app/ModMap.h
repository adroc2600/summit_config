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
    void showAnimate(int pad) {
        filtered.setToggleState(false,dontSendNotification);
        search.setText("Animate "+String(pad+1),false);
        rebuild();
        list.setVerticalPosition(0);
    }
    int visibleRoutes() const { return int(rows.size()); }
private:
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
        list.updateContent();
        list.deselectAllRows();
        list.repaint();
        repaint();
    }
    int getNumRows() override {return int(rows.size());}
    void listBoxItemClicked(int i,const MouseEvent&) override {
        if (i>=0 && i<getNumRows() && inspect) inspect(rows[i]);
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
    std::function<void(int)> inspect;
    std::function<void()> switchPart;
    ModMap() {
        addAndMakeVisible(list);
        addAndMakeVisible(search);
        addAndMakeVisible(filtered);
        addAndMakeVisible(side);
        list.setRowHeight(45);
        list.setColour(ListBox::backgroundColourId,background);
        search.setTextToShowWhenEmpty("Find a source or destination",soft);
        search.onTextChange=[this]{rebuild();};
        search.onEscapeKey=[this]{search.clear();};
        filtered.setToggleState(true,dontSendNotification);
        filtered.onClick=[this]{rebuild();};
        side.onClick=[this]{switchPart();};
        rebuild();
    }
    void update(const Session& session,Part part,String patch) {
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
        list.setBounds(r.withTrimmedTop(40).withTrimmedBottom(35));
    }
    void paint(Graphics& g) override {
        auto head=getLocalBounds().removeFromTop(34).withRight(side.getX()-12);
        label(g,head,title+"    /    "+String(active)+" active",19,textColour,true);
        const auto w=list.getVisibleRowWidth();
        auto bar=Rect(15,50,w-30,40);
        for (auto [name,percent]:{std::pair{"SLOT",10},{"SOURCE A",19},{"SOURCE B",23},{"DESTINATION",24},{"DEPTH",20}})
            label(g,bar.removeFromLeft(w*percent/100),name,13,soft,true);
        if (rows.empty()) {
            auto msg=search.getText().isNotEmpty()?"No matching routes":
                routes[0].depth?"No nonzero routes. Clear Active only to see every slot.":"Waiting for patch data. Read a patch or import a backup.";
            label(g,getLocalBounds().removeFromBottom(34),msg,15,orange,true);
        } else label(g,getLocalBounds().removeFromBottom(34),
            "Select a route to open its panel display.     /     Cyan = positive depth     /     Orange = negative depth",14,soft);
    }
};
} // namespace summit
