#include "HardwarePanel.h"

namespace summit::hardware {
namespace {
using Area = Rectangle<float>;
using XY = Point<float>;
const Colour ink(0xfff0f1f2), cyan(0xff53cbea), amber(0xffff672b), black(0xff09090b);
constexpr float pi = MathConstants<float>::pi;
Area box(float x,float y,float w,float h) { return {x-w/2,y-h/2,w,h}; }
void print(Graphics& g, float x, float y, String name, float size=8.8f, float w=54,
           Justification align=Justification::centred, Colour colour=ink) {
    g.setColour(colour);
    g.setFont(font(size,true).withHorizontalScale(.89f));
    g.drawFittedText(name,box(x,y,w,size+4).toNearestInt(),align,1,.7f);
}
void shade(Graphics& g,Area r,Colour top,Colour bottom,float radius=0) {
    g.setGradientFill(ColourGradient(top,r.getX(),r.getY(),bottom,r.getX(),r.getBottom(),false));
    g.fillRoundedRectangle(r,radius);
}
void lamp(Graphics& g,float x,float y,bool lit=false,Colour c=amber) {
    if (lit) {
        g.setGradientFill(ColourGradient(c.withAlpha(.58f),x,y,c.withAlpha(0.f),x+10,y,true));
        g.fillEllipse(box(x,y,20,17));
    }
    shade(g,box(x,y,9,4.6f),lit ? c : Colour(0xff07080a),lit ? c.brighter(.45f) : Colour(0xff373b3f),2);
    g.setColour(lit ? Colour(0xffffdfa3) : Colour(0x484e5054));
    g.fillRoundedRectangle(box(x,y,5,1.4f),.7f);
}
void rule(Graphics& g,float x,float y,float end,String title, float thickness=3.3f) {
    g.setColour(cyan);
    g.fillRect(x,y,end-x,thickness);
    float w=title.contains("ENVELOPE") ? 55.f : end-x;
    print(g,x+w/2,y+8,title,9.7f,w,Justification::centredLeft);
}
void bracket(Graphics& g,float x,float end,float y, String text) {
    g.setColour(ink.withAlpha(.83f));
    if (text.isEmpty()) {
        const bool forward=x==1118 || x==1213;
        const float from=forward?x:end, to=forward?end-17:x+17;
        g.drawLine(from,y-6,from,y,.95f);
        g.drawLine(from,y,to,y,.95f);
        return;
    }
    g.drawLine(x,y-8,x,y,.95f);
    g.drawLine(end,y-8,end,y,.95f);
    auto m=(x+end)/2;
    g.drawLine(x,y,m-12,y,.95f);
    g.drawLine(m+12,y,end,y,.95f);
    print(g,m,y,text,8,24);
}
void button(Graphics& g, const PanelItem& c, bool on=false, Colour light=amber) {
    const bool pad=c.finish==Finish::pad, small=c.finish==Finish::small;
    const bool white=c.finish==Finish::white;
    float x=c.x, y=c.y;
    auto r=box(x,y,pad || small ? 24.f : 28.f, pad ? 24.f : 11.f);
    g.setColour(Colour(0x8c000000));
    g.fillRoundedRectangle(r.expanded(3,2).translated(1,2),3);
    g.setColour(black);
    g.fillRoundedRectangle(r.expanded(pad ? 3.f : 1.4f),2);
    if (on) {
        g.setColour(light.withAlpha(.22f));
        g.fillRoundedRectangle(r.expanded(3),4);
    }
    auto a=white ? Colour(0xfffbffff) : pad||small ? Colour(0xff788792) : Colour(0xff38393c);
    auto b=white ? Colour(0xffcbd4d7) : pad||small ? Colour(0xffb4c3cd) : Colour(0xff17181a);
    shade(g,r,on ? light.brighter(.22f) : a, on ? light : b,1.7f);
    g.setColour(Colours::white.withAlpha(white ? .7f : .15f));
    g.drawRoundedRectangle(r.reduced(.35f),1.3f,.65f);
    if (pad || small) print(g,x,y,str(c.caption),8.6f,21,Justification::centred,black);
    else print(g,x,y+11,str(c.caption),8.55f,36);
}
void readout(Graphics& g, float x, float y, const String& value, Colour colour, float scale,float width=36) {
    const float size=jlimit(13.f,18.f,10.5f/scale);
    g.setColour(Colour(0xff101417));
    g.fillRoundedRectangle(box(x,y,width,14),3);
    print(g,x,y,value,size,width-1,Justification::centred,colour);
}
void knob(Graphics& g, const PanelItem& c, const State* state=nullptr, bool focus=false, float scale=1.f) {
    const bool large=c.name=="Frequency" || c.shape==Shape::volume;
    const float x=c.x, y=c.y, radius=large ? 22.f : 16.6f;
    const XY centre{x,y};
    auto point=[&](float d,float angle){return centre.getPointOnCircumference(d,angle);};
    auto line=[&](float angle,float start,float end,float thickness,Colour colour) {
        g.setColour(colour);
        g.drawLine({point(start,angle),point(end,angle)},thickness);
    };
    const float tick=radius+4.1f;
    if (c.shape!=Shape::encoder) {
        for (int i=-5;i<=5;++i) {
            const auto p=point(tick,i*.486f);
            g.setColour(ink);
            if (!i && (c.name=="Fine" || c.name=="Coarse" || c.name=="Env Depth"))
                g.fillRect(box(p.x,p.y,1.7f,4));
            else g.fillEllipse(box(p.x,p.y,2.3f,2.3f));
        }
    }
    g.setGradientFill(ColourGradient(Colour(0xe5000000),x+5,y+5,Colours::transparentBlack,x+radius*1.9f,y+5,true));
    g.fillEllipse(box(x+5,y+5,3*radius,3*radius));
    auto rim=box(x,y,2*radius,2*radius);
    shade(g,rim,Colour(0xff383839),Colour(0xff030304),radius);
    for (int i=0;i<52;++i) {
        float t=i*pi/26;
        line(t,radius-2.4f,radius-.6f,1,Colour(0x6a000000));
    }
    const float metal=radius*.63f;
    g.setColour(black);
    g.fillEllipse(box(x,y,metal*2+3,metal*2+3));
    // A brushed metal reflection. The reflection never encodes a parameter value.
    g.saveState();
    Path cap;
    cap.addEllipse(box(x,y,metal*2,metal*2));
    g.reduceClipRegion(cap);
    g.setColour(Colour(0xffc8c9c7));
    g.fillPath(cap);
    for (int i=0;i<96;++i) {
        const float t=i*pi/48.f;
        float l=.79f+.16f*std::cos(4*t-1.7f)+.045f*std::cos(8*t+.3f);
        line(t,0,metal+1,metal*.095f,Colour::fromFloatRGBA(l,l,l*.985f,1));
    }
    g.restoreState();
    g.setColour(Colour(0x99f5f5ed));
    g.strokePath(cap, PathStrokeType(.62f));
    if (state) {
        const auto& p=registry[c.id];
        auto angle=[&](int value){return 4.86f*(value-p.low)/(p.high-p.low)-2.43f;};
        const auto current=state->value();
        if (current) {
            auto a=angle(*current);
            line(a,1.4f,metal,1.85f,black);
            line(a,metal,radius,2.4f,c.shape==Shape::volume ? purple : ink);
        }
        if (state->modified()) {
            Path arc;
            arc.addCentredArc(x,y,tick-2,tick-2,0,angle(*state->reference),angle(*current),true);
            g.setColour(*current>*state->reference ? orange : blue);
            g.strokePath(arc,PathStrokeType(1.9f));
        }
        if (state->reference) line(angle(*state->reference),tick-3,tick+2,3,purple);
        if (state->physical) line(angle(*state->physical),tick+2,tick+4,3,blue);
        if (state->pending) line(angle(*state->pending),metal,tick+2,2.5f,orange);
        if (focus) {
            Path outline;
            outline.addCentredArc(x,y,radius+6,radius+6,0,-2.15f,2.15f,true);
            g.setColour(p.localOnly()?purple:cyan);
            g.strokePath(outline,PathStrokeType(1.4f));
        }
        readout(g,x,y+(large?18:14),valueText(p,state->pending ? state->pending : current),
                state->pending ? orange : state->fromPatch() ? blue : p.localOnly() ? purple : cyan,scale);
    }
    if (c.shape==Shape::volume) {
        print(g,x,y+30,"Master");
        print(g,x,y+39,"Volume");
    } else print(g,x,y+(large?30:26),str(c.caption),8.65f,c.section=="Filter" ? 52:46);
}
void fader(Graphics& g,const PanelItem& c,const State* s=nullptr, bool focus=false, float scale=1) {
    float x=c.x,y=c.y;
    g.setColour(ink.withAlpha(.85f));
    for (int i=-5;i<=5;++i) g.fillRect(box(x,y+9.25f*i,29,1.15f));
    g.setColour(Colour(0xff040405));
    g.fillRoundedRectangle(box(x,y,9,105),1.6f);
    auto pos=[&](int raw){return y+46-92.f*raw/127;};
    // A translucent cap indicates that the position is unavailable.
    const auto value=s ? (s->pending ? s->pending : s->value()) : std::nullopt;
    float handle=value ? pos(*value) : y;
    g.saveState();
    if (!value) g.beginTransparencyLayer(.46f);
    auto slot=box(x,handle,28,15);
    g.setColour(Colour(0x90000000));
    g.fillRoundedRectangle(slot.translated(1,3).expanded(2),3);
    shade(g,slot,Colour(0xff64676b),black,1.4f);
    shade(g,slot.withTrimmedTop(8),black,Colour(0xff58595e),1.f);
    g.setColour(ink);
    g.fillRect(box(x,handle,27,1.8f));
    if (!value) g.endTransparencyLayer();
    g.restoreState();
    if (s) {
        if (s->reference) {g.setColour(purple);g.fillRect(box(x-11,pos(*s->reference),13,2.5f));}
        if (s->pending) {g.setColour(orange);g.fillRect(box(x,pos(*s->pending),27,2.5f));}
        if (s->physical) {g.setColour(blue);g.fillRect(box(x+12,pos(*s->physical),10,2.5f));}
        if (focus) {g.setColour(cyan);g.drawRoundedRectangle(slot.expanded(1.8f),2,1.4f);}
    }
    if (s) readout(g,x,handle+(handle<y-18 ? 19 : -19),value ? String(*value) : str("—"),s->pending ? orange : s->fromPatch() ? blue : cyan,scale);
    print(g,x,y+59,str(c.caption),8.8f,37);
}
void wheel(Graphics& g,const PanelItem& c,const PerformanceState& state) {
    const float x=c.x, y=c.y;
    g.setColour(black);
    g.fillRoundedRectangle(box(x,y,35,122),3);
    auto r=box(x-2,y,31,118);
    ColourGradient rubber(Colour(0xff101113),x,y-60,Colour(0xff050506),x,y+60,false);
    rubber.addColour(.22,Colour(0xff47484a));
    rubber.addColour(.48,Colour(0xff151518));
    rubber.addColour(.7,Colour(0xff3a3c3f));
    g.setGradientFill(rubber);
    g.fillRoundedRectangle(r,11);
    for (int i=-1;i<2;i+=2) {
        Path stripe;
        stripe.startNewSubPath(x-7,y+i*25);
        stripe.quadraticTo(x-6,y+i*47,x+2,y+i*58);
        g.setColour(amber);
        g.strokePath(stripe,PathStrokeType(5));
    }
    const bool bend=c.name=="Pitch";
    const float position=bend ? state.pitch/16383.f : state.modulation/127.f;
    const float top=y+48-96*position;
    shade(g,box(x-1,top,31,13),Colour(0xff4d5058),black,3);
    g.setColour(bend ? amber : cyan);
    g.fillRoundedRectangle(box(x-1,top,28,3),1);
    print(g,x,y+69,str(c.caption));
    print(g,x,y+81,bend ? String(state.pitch-8192) : String(state.modulation),10,42);
}
constexpr float keyWidth=1734.f/36;
constexpr int naturals[]{0,2,4,5,7,9,11};
constexpr int accidentals[]{1,3,6,8,10};
constexpr float sharpCentres[]{.84f,2.04f,3.86f,4.98f,6.13f};
Area sharpKey(int oct,int k) {return box(412+keyWidth*(oct*7+sharpCentres[k]),1309,30,184);}
int whiteNote(int key) {return 36+12*(key/7)+naturals[key%7];}
int blackNote(int oct,int key) {return 36+12*oct+accidentals[key];}
void keybed(Graphics& g,const Session::Keys& notes) {
    constexpr float w=keyWidth;
    g.setColour(black);
    g.fillRect(402,1214,1754,286);
    for (int i=0;i<36;++i) {
        const float x=412+i*w;
        auto key=Area{x,1218,w-1.4f,282};
        shade(g,key,Colour(0xffb3b3ae),Colour(0xffdadbd7),4);
        ColourGradient ivory(Colour(0xff898b89),x,1218,Colour(0xfffafaf8),x,1497,false);
        ivory.addColour(.06,Colour(0xffe8e9e8));
        ivory.addColour(.6,Colour(0xfff6f6f4));
        g.setGradientFill(ivory);
        g.fillRoundedRectangle(key.withTrimmedBottom(3),3.4f);
        g.setColour(Colour(0x28ffffff));
        g.drawRoundedRectangle(key.reduced(1),3,1);
        if (notes[whiteNote(i)]) {
            g.setColour(cyan.withAlpha(.65f));
            g.fillRoundedRectangle(key,3);
            g.setColour(cyan.darker(.35f));
            g.fillRoundedRectangle(key.removeFromBottom(12),3);
        }
    }
    for (int oct=0;oct<5;++oct) {
        for (int k=0;k<5;++k) {
            auto key=sharpKey(oct,k);
            float x=key.getCentreX();
            g.setGradientFill(ColourGradient(Colour(0x89000000),x-13,1309,Colours::transparentBlack,x-26,1309,false));
            g.fillRect(key.expanded(12,0).withRight(x));
            g.setGradientFill(ColourGradient(Colour(0x59000000),x+15,1309,Colours::transparentBlack,x+21,1309,false));
            g.fillRect(key.expanded(6,0).withLeft(x));
            g.setColour(Colour(0x54000000));
            g.fillRoundedRectangle(key.translated(0,3),3);
            g.setColour(Colour(0xff030304));
            g.fillRoundedRectangle(key,1.8f);
            ColourGradient ebony(Colour(0xff09090a),x-15,1309,Colour(0xff1a1b1c),x+15,1309,false);
            ebony.addColour(.15,Colour(0xff26272a));
            ebony.addColour(.2,Colour(0xff070709));
            ebony.addColour(.89,Colour(0xff070709));
            g.setGradientFill(ebony);
            g.fillRoundedRectangle(key.reduced(1,0).withTrimmedBottom(12),1.7f);
            shade(g,box(x,1390,21,13),Colour(0xff303133),Colour(0xff08090b),2);
            if (notes[blackNote(oct,k)]) {
                g.setColour(cyan.withAlpha(.84f));
                g.fillRoundedRectangle(key,2);
            }
        }
    }
}
void chassis(Graphics& g) {
    shade(g,{188,877,2024,621},Colour(0xff252628),Colour(0xff19191b),4);
    g.setColour(Colour(0xff747477));
    g.fillRect(193,877,2015,2);
    shade(g,{2033,871,72,6},Colour(0xff616364),black,1);
    shade(g,{2128,869,20,8},Colour(0xff616364),black,2);
    Random grain(846);
    for (float x : {172.f,2206.f}) {
        Area wood{x,877,22,621};
        shade(g,wood,Colour(0xffb57647),Colour(0xff865537),3);
        for (int i=0;i<155;++i) {
            float u=x+1+grain.nextFloat()*19,y=877+grain.nextFloat()*567;
            g.setColour(Colour(0xff37231c).withAlpha(.04f+grain.nextFloat()*.18f));
            g.drawLine(u,y,u+grain.nextFloat()*1.8f,y+grain.nextFloat()*51,.4f+grain.nextFloat()*1.5f);
        }
        g.setColour(Colour(0xffd5a477));
        g.drawRoundedRectangle(wood.reduced(.5f),2,.85f);
        g.setColour(Colour(0x9b130f0c));
        g.fillRect(x==172?191:2206,878,3,618);
    }
    // Original letterforms and mark drawn with strokes, independent of the product photo.
    g.setColour(ink);
    g.fillRoundedRectangle(220,887,21,21,2);
    g.setColour(black);
    g.drawLine(223,900,232,890,4);
    g.drawLine(229,905,238,895,4);
    Path word;
    word.startNewSubPath(2055,891); word.lineTo(2039,891);
    word.quadraticTo(2033,894,2039,897); word.lineTo(2051,897);
    word.quadraticTo(2057,900,2051,903); word.lineTo(2034,903);
    word.startNewSubPath(2060,889); word.lineTo(2060,899);
    word.quadraticTo(2060,904,2067,904); word.lineTo(2072,904);
    word.quadraticTo(2078,904,2078,899); word.lineTo(2078,889);
    for (float x : {2080.f,2109.f}) {
        word.startNewSubPath(x,905); word.lineTo(x+10,891); word.lineTo(x+19,905);
        word.startNewSubPath(x+14,897);word.lineTo(x+19,891);word.lineTo(x+29,905);
    }
    word.startNewSubPath(2144,889); word.lineTo(2144,905);
    word.startNewSubPath(2150,891); word.lineTo(2177,891);
    word.startNewSubPath(2163,891); word.lineTo(2163,905);
    g.setColour(ink);
    g.strokePath(word,PathStrokeType(5,PathStrokeType::curved));
    print(g,463,1197,"OXFORD OSCILLATORS",12.6f,125,Justification::centredLeft);
    print(g,2059,1196,"BI-TIMBRAL POLYPHONIC SYNTHESISER",12.4f,200,Justification::centredRight);
}

// One layout for both drawing and hit testing. The tiny labels and their LEDs
// select an explicit value. The button below them still cycles the setting.
struct Option {
    std::string_view section, button;
    const char* label;
    int raw, selected, x, y, width;
    Area bounds() const {
        return {float(x+(width<0 ? width-6 : -4)), y-4.5f, float(std::abs(width)+10),9.f};
    }
    void draw(Graphics& g) const {
        lamp(g,x,y,selected==raw);
        print(g,x+(width<0 ? -5 : 6)+width*.5f,y,label,7.9f,float(std::abs(width)),Justification::centredLeft);
    }
};

template<class Visit>
void options(int view,const PanelReadings& r,bool fourth,bool second,Visit visit) {
    auto list=[&](std::string_view group,std::string_view name,int x,int y,int width,
                  std::initializer_list<const char*> labels,int lit,int base=0) {
        for (auto label:labels) {
            visit(Option{group,name,label,base++,lit,x,y,width});
            y+=9;
        }
    };
    auto waves=[&](std::string_view group,int x,int y,bool oscillator,int lit) {
        static constexpr const char* osc[]{"Sin","Tri","Saw","Sqr","More"};
        static constexpr const char* lfo[]{"Tri","Saw","Sqr","S+H"};
        for (int k=0;k<(oscillator ? 5 : 4);++k)
            visit(Option{group,oscillator ? "Wave" : "Type",oscillator ? osc[k] : lfo[k],
                         k,lit,x+22*(k%2),y+9*(k/2),k==4 ? 19 : 12});
    };
    if (!view || view==2) {
        list("Voice","Voice Mode",657,935,30,{"Poly","Poly 2"},r.voice,3);
        visit(Option{"Voice","Voice Mode","Mono",0,r.voice,638,935,-26});
        visit(Option{"Voice","Voice Mode","Mono 2",2,r.voice,638,945,-26});
        visit(Option{"Voice","Voice Mode","Mono LG",1,r.voice,638,955,-26});
    }
    if (!view || view==3) {
        static constexpr const char* oscillators[]{"Oscillator 1","Oscillator 2","Oscillator 3"};
        static constexpr const char* fm[]{"Osc 3 to Osc 1 Source","Osc 1 to Osc 2 Source","Osc 2 to Osc 3 Source"};
        for (int i=0;i<3;++i) {
            const int y=934+i*90;
            const auto group=oscillators[i];
            list(group,"Range",798,y+10,11,{"16'","8'"},r.range[i],63);
            list(group,"Range",819,y+10,11,{"4'","2'"},r.range[i],65);
            waves(group,947,y,true,r.wave[i]);
            list(group,"Source",1152,y,31,{"Manual","Mod Env 1","LFO 1"},r.shapeSource[i]);
            list("FM",fm[i],1247,y,27,{"Manual","Mod Env 2","LFO 2"},r.fmSource[i]);
        }
    }
    if (!view || view==4) {
        list("Filter","Source",1406,1068,30,{"Amp Env","Mod Env"},r.env);
        list("Filter","Slope",1406,1122,30,{"12 dB","24 dB"},r.slope);
        list("Filter","Shape",1514,1103,30,{"LP","BP","HP","more"},r.shape);
    }
    if (!view || view==5) list("Mod Envelopes","Select",1569,1122,12,{"1","2"},int(second));
    if (!view || view==6) {
        for(int i=0;i<2;++i) {
            const auto group=i ? "LFO 2" : "LFO 1";
            waves(group,1779,942+i*90,false,r.lfoType[i]);
            list(group,"Range",1877,934+i*90,19,{"Low","High","Sync"},r.lfoSync[i]);
        }
        list("LFO 3 and 4","Select",1782,1122,12,{"3","4"},int(fourth));
        waves("LFO 3 and 4",1824,1122,false,r.lfoType[fourth?3:2]);
        list("Chorus","Type",2077,934,30,{"2 Tap","4 Tap","Ensemble"},r.chorus);
        list("Reverb","Size",2077,1112,13,{"1","2","3"},r.reverb);
    }
}

void printing(Graphics& g,int view) {
    if (!view || view==1) {
        rule(g,220,910,347,"MASTER");
        rule(g,352,910,605,"MENU");
        print(g,312,1010,"-     Patch     +",9,60);
        print(g,475,1095,"<     Page     >",9,58);
        print(g,584,1095,"-     Value     +",9,58);
        for(int i=0;i<3;++i) {
            g.setColour(ink);
            g.drawLine(388,1017+i*26,399,1020+i*11,.9f);
        }
        rule(g,222,1021,347,"ACTIVE VOICES",1.5f);
    }
    if (!view || view==1 || view==7) {
        rule(g,222,1073,347,"MULTI PART CONTROL",1.5f);
        bracket(g,271,310,1119,"Both");
        rule(g,222,1125,347,"MULTI MODE",1.5f);
        rule(g,222,1177,347,"ANIMATES",1.5f);
        print(g,292,1260,"Octave");
    }
    if (!view || view==2) {
        rule(g,612,909,787,"VOICE");
        rule(g,612,998,787,"ARP");
        for (int i=0;i<7;++i) {
            auto pos=XY(702,1124).getPointOnCircumference(27,-1.91f+.5f*i);
            print(g,pos.x,pos.y,String(i+1),8,9);
        }
        print(g,756,1099,"Play",8,17);
        print(g,778,1102,"Random",8,24);
        print(g,778,1111,"Chord",8,19);
        print(g,730,1105,str("▲▼"),7,15);
    }
    if (!view || view==3) {
        rule(g,1189,908,1276,"FM");
        for (int i=0;i<3;++i) {
            const int y=934+i*90;
            rule(g,793,y-26,1183,"OSCILLATOR "+String(i+1));
            bracket(g,1011,1065,y+48,"Pitch");
            bracket(g,1118,1161,y+48,"");
            bracket(g,1213,1256,y+48,"");
        }
    }
    if (!view || view==4) {
        rule(g,1282,908,1386,"MIXER");
        rule(g,1392,908,1552,"FILTER");
    }
    if (!view || view==5) {
        rule(g,1557,908,1766,"AMP ENVELOPE");
        rule(g,1557,1038,1766,"MOD ENVELOPES");
    }
    if (!view || view==6) {
        for(int i=0;i<2;++i) {
            const int y=934+i*90;
            rule(g,1772,y-26,1955,"LFO "+String(i+1));
            bracket(g,1886,1930,y+48,"");
        }
        rule(g,1772,1087,1955,"GLOBAL LFO 3 & 4");
        bracket(g,1885,1930,1160,"");
        rule(g,1960,908,2006,"DISTORTION");
        rule(g,2012,908,2177,"CHORUS");
        rule(g,1960,998,2177,"DELAY");
        bracket(g,2036,2086,1071,"");
        rule(g,1960,1087,2006,"EFFECTS");
        rule(g,2012,1087,2177,"REVERB");
    }
}
void screen(Graphics& g,const std::array<String,4>& lines) {
    Area area{398,1011,153,48};
    shade(g,area.expanded(2),black,Colour(0xff36383a),2);
    shade(g,area,Colour(0xff0e1214),Colour(0xff1b1d1d),1);
    g.setColour(Colour(0xffc5efff));
    g.setFont(Font(FontOptions(Font::getDefaultMonospacedFontName(),13,Font::plain)));
    for(int i=0;i<4;++i)
        g.drawFittedText(lines[i],401,1012+i*11,147,13,Justification::centredLeft,1);
}
} // namespace

Area PanelItem::bounds() const {
    switch (shape) {
        case Shape::volume: return box(x,y+7,54,76);
        case Shape::knob: return box(x,y+3,50,60);
        case Shape::encoder: return box(x,y,44,44);
        case Shape::slider: return box(x,y+4,38,124);
        case Shape::button: return box(x,y+3,36,finish==Finish::pad?36:26);
        case Shape::display: return box(x,y,153,48);
        case Shape::led: return box(x,y,120,33);
        case Shape::key: return box(x,y,1734,282);
        case Shape::wheel: return box(x,y,40,130);
    }
    return {};
}

Panel::Panel() {
    setBufferedToImage(true);
    setWantsKeyboardFocus(true);
    setTitle("Summit front panel");
}

void Panel::setView(int i) {
    if (i == view) return;
    view=jlimit(0,int(std::size(views))-1,i);
    resized();
    repaint();
}
void Panel::resized() {
    auto source=views[view].area.toFloat();
    auto dest=getLocalBounds().toFloat().reduced(5);
    float scale=jmin(dest.getWidth()/source.getWidth(),dest.getHeight()/source.getHeight());
    transform=AffineTransform::translation(-source.getCentreX(),-source.getCentreY())
        .scaled(scale).translated(dest.getCentreX(),dest.getCentreY());
}
String Panel::setting(const PanelItem& c) const {
    auto flag=[](int v){return choice(v,{"Off","On"});};
    auto id=c.name, section=c.section;
    if (c.shape==Shape::wheel) return id=="Pitch" ? signedText(lights.wheels.pitch-8192) : String(lights.wheels.modulation);
    if (id=="Glide On") return flag(lights.glide);
    if (id=="Voice Mode") return choice(lights.voice,{"Mono","Mono LG","Mono 2","Poly","Poly 2"});
    if (section=="Multimode") return choice(lights.multiMode,{"Layer","Split","Dual"});
    if (section.starts_with("Oscillator ")) {
        int i=section.back()-'1';
        if (id=="Range") return choice(lights.range[i]-63,{"16'","8'","4'","2'"});
        if (id=="Wave") return choice(lights.wave[i],{"Sine","Triangle","Saw","Square","More"});
        if (id=="Source") return choice(lights.shapeSource[i],{"Manual","Mod Env 1","LFO 1"});
    }
    if (section=="FM") {
        const int i=id.starts_with("Osc 3") ? 0 : id.starts_with("Osc 1") ? 1 : 2;
        return choice(lights.fmSource[i],{"Manual","Mod Env 2","LFO 2"});
    }
    if (section.starts_with("LFO ")) {
        const int i=section=="LFO 1"?0:section=="LFO 2"?1:fourthLfo?3:2;
        if (id=="Type") return choice(lights.lfoType[i],{"Triangle","Saw","Square","Sample & hold"});
        if (id=="Range") return choice(lights.lfoSync[i],{"Low","High","Sync"});
        if (id=="Sync") return flag(lights.lfoSync[i]);
    }
    if (section=="Animate") {
        if (id=="Hold") return "1 "+flag(lights.animate[0])+"   2 "+flag(lights.animate[1]);
        int i=id=="Animate 2";
        auto count=lights.assignmentsKnown ? String(lights.assignments[i]) : str("—");
        return count+(count=="1" ? " route   Hold " : " routes  Hold ")+flag(lights.animate[i]);
    }
    if (section=="Performance" && id.starts_with("Octave")) return lights.octave<0?str("—"):signedText(lights.octave-64);
    if (id=="Loop") return flag(lights.loop[section=="Amp Envelope"?0:secondEnvelope?2:1]);
    if (id=="Slope") return choice(lights.slope,{"12 dB","24 dB"});
    if (id=="Shape") return choice(lights.shape,{"LP","BP","HP","Dual"});
    if (section=="Filter" && id=="Source") return choice(lights.env,{"Amp Env","Mod Env 1"});
    if (id=="Key Latch") return flag(lights.latch);
    if (id=="Arp On") return flag(lights.arp);
    if (id=="Bypass") return flag(lights.bypass);
    if (section=="Delay" && id=="Sync") return flag(lights.delay);
    if (id=="Size") return choice(lights.reverb,{"1","2","3"});
    if (section=="Chorus" && id=="Type") return choice(lights.chorus,{"2 Tap","4 Tap","Ensemble"});
    return {};
}
String Panel::displaySummary() const {
    if (adjusting()) return str(registry[adjustment].name)+"    "+encoderValue;
    if (auto* field=oled.selectedField()) {
        auto text=oled.name()+"    /    "+str(field->field)+"    "+encoderValue;
        if (field->parameter>=0) text+="    /    "+str(registry[field->parameter].address());
        return text;
    }
    if (inspected) return str(inspected->section)+"    /    "+str(inspected->name)+"    "+setting(*inspected);
    return display[0];
}

void Panel::closeDisplay() { adjustment=-1; oled.close(); inspected=nullptr; repaint(); }

void Panel::rememberPage() {
    if (oled.soundMenu() || (!simulated && oled.name()=="Settings"))
        rememberedPages[oled.name()]=oled.index();
}

const MenuField* Panel::recalledField(const String& section) const {
    if (oled.soundMenu() && oled.name()==section) return oled.selectedField();
    const auto it=rememberedPages.find(section);
    if (it==rememberedPages.end()) return nullptr;
    Oled location;
    location.open(section,it->second);
    return location.soundMenu() ? location.selectedField() : nullptr;
}

void Panel::followField(const MenuField& field,bool request) {
    if ((field.menu=="Single" && part!=Part::single) || (field.menu=="Multi" && part==Part::single)) return;
    adjustment=-1;
    inspected=nullptr;
    const bool found=oled.select(field);
    if (found) rememberPage();
    repaint();
    if (!found || !request || simulated || field.menu=="Save" || field.menu=="Single" || field.menu=="Multi") return;
    if (oled.matrix()) {
        onEdit(findParameter(field.menu=="Mod" ? "mod_matrix_selection" : "fx_mod_matrix_selection"),oled.index());
    } else {
        onScreenButton(field.menu);
    }
}

static bool isContinuous(const Parameter& p) {
    return p.control==Control::knob || p.control==Control::alternate || p.control==Control::fader ||
        (p.id.starts_with("mod_envelope_") && p.control==Control::panel && !p.id.ends_with("_loop")
         && p.id!="mod_envelope_select");
}

void Panel::showAdjustment(int id,TimeMs now) {
    if (!isContinuous(registry[id]) || registry[id].id=="local_master") return;
    if (auto* field=oled.selectedField(); field && field->parameter==id) return;
    inspected=nullptr;
    adjustment=id;
    adjustmentUntil=now+1500;
}
void Panel::openMenu(String menu,int index,int row) {
    adjustment=-1;
    inspected=nullptr;
    oled.open(menu,index);
    if (row>1) oled.rowSelect(row);
    if (oled.soundMenu()) rememberPage();
    repaint();
}

void Panel::openSection(std::string_view name) {
    const auto section=str(name);
    // A section message and its Value observation can arrive in the same
    // timer tick. Keep the more specific page and row in that case.
    if (soundPageCount() && oled.name()==section) return;
    if (name=="Mod" || name=="FX Mod")
        openMenu(section,jmax(0,matrixPages[name=="FX Mod"]));
    else
        openMenu(section,rememberedPages[section]);
}

int Panel::keyAt(Point<int> point) const {
    if (view) return -1;
    const auto p=point.toFloat().transformedBy(transform.inverted());
    if (!Area(412,1218,1734,282).contains(p)) return -1;
    for (int o=0;o<5;++o) for (int k=0;k<5;++k)
        if (sharpKey(o,k).contains(p)) return blackNote(o,k);
    return whiteNote(jlimit(0,35,int((p.x-412)/keyWidth)));
}
void Panel::dragKey(const MouseEvent& e) {
    const int number=keyAt(e.getPosition());
    if (held==number) return;
    held=number;
    const auto p=e.position.transformedBy(transform.inverted());
    const int velocity=jlimit(44,120,44+roundToInt((p.y-1218)*.27f));
    if (onKey) onKey(number,velocity);
}
// Keep the mouse available to sustain a note while auditioning a pad.
// Only own a shortcut while this panel owns the on-screen key.
bool Panel::keyPressed(const KeyPress& key) {
    const int pad=key.getKeyCode()-'1';
    if (!keyGesture || held<0 || pad<0 || pad>1 || key.getModifiers().isAnyModifierKeyDown()) return false;
    if (!shortcut[pad] && !latched[pad]) {
        shortcut[pad]=true;
        onGesture(pad ? Gesture::animate2 : Gesture::animate1,1);
    }
    return true;
}
bool Panel::releaseShortcuts(bool all) {
    bool released=false;
    for (int i=0;i<2;++i) if (shortcut[i] && (all || !KeyPress::isKeyCurrentlyDown('1'+i))) {
        shortcut[i]=false;
        onGesture(i ? Gesture::animate2 : Gesture::animate1,0);
        released=true;
    }
    return released;
}
bool Panel::keyStateChanged(bool down) {return !down && releaseShortcuts(false);}
void Panel::releaseKey() {
    keyGesture=false;
    releaseShortcuts(true);
    if (held<0) return;
    held=-1;
    if (onKey) onKey(-1,0);
}
int Panel::parameterId(const PanelItem& c) const {
    const auto name=c.name, section=c.section;
    if (name=="Glide On") return findParameter("glide_on");
    if (section=="Animate" && name=="Animate 1") return findParameter("animate_1_hold");
    if (section=="Animate" && name=="Animate 2") return findParameter("animate_2_hold");
    if (name=="Voice Mode") return findParameter("voice_mode");
    if (section=="Performance" && name.starts_with("Octave")) return findParameter("voice_keyboard_octave");
    if (section.starts_with("Oscillator ") && c.shape==Shape::button) {
        const auto prefix=std::string("oscillator_")+section.back()+"_";
        return findParameter(prefix+(name=="Range" ? "range" : name=="Wave" ? "wave" : "shape_source"));
    }
    if (section=="FM" && name.ends_with("Source"))
        return findParameter(name.starts_with("Osc 3") ? "fm_osc3_1_source" :
                             name.starts_with("Osc 1") ? "fm_osc1_2_source" : "fm_osc2_3_source");
    if (name=="Loop") return findParameter(section=="Amp Envelope" ? "amp_envelope_loop" :
        secondEnvelope ? "mod_envelope_2_loop" : "mod_envelope_1_loop");
    if (section=="LFO 3 and 4") {
        if (name=="Select") return findParameter("lfo_3_4_select");
        if (name=="Type") return findParameter(fourthLfo ? "lfo_4_wave" : "lfo_3_wave");
        if (name=="Sync") return findParameter(fourthLfo ? "lfo_4_sync" : "lfo_3_sync");
    }
    if (section=="LFO 1" || section=="LFO 2")
        return findParameter(std::string("lfo_")+section.back()+(name=="Type" ? "_wave" : "_range"));
    if (section=="Filter" && c.shape==Shape::button)
        return findParameter(name=="Source" ? "filter_env_select" : name=="Slope" ? "filter_slope" : "filter_shape");
    if (name=="Key Latch") return findParameter("arp_clock_key_latch");
    if (name=="Arp On") return findParameter("arp_clock_on");
    if (name=="Bypass") return findParameter("effects_master_bypass");
    if (name=="Sync" && section=="Delay") return findParameter("delay_sync");
    if (section=="Chorus" && name=="Type") return findParameter("chorus_type");
    if (name=="Size") return findParameter("reverb_type");
    if (section=="Mod Envelopes") {
        if (name=="Select") return findParameter("mod_envelope_select");
        if (c.shape==Shape::slider) return findParameter(std::string(secondEnvelope?"mod_envelope_2_":"mod_envelope_1_")+
            str(name).toLowerCase().toStdString());
    }
    return -1;
}

int Panel::inspectedSwitch() const {
    if (!inspected || inspected->shape!=Shape::button || inspected->section=="Animate") return -1;
    const int id=parameterId(*inspected);
    return id>=0 && registry[id].high-registry[id].low<7 ? id : -1;
}

std::array<String,7> Panel::switchLabels() const {
    std::array<String,7> names;
    const int id=inspectedSwitch();
    if (id<0) return names;
    const auto& param=registry[id];
    if (param.id=="voice_keyboard_octave")
        for (int i=0;i<7;++i) names[i]=signedText(i-3);
    if (param.high==1) { names[0]="Off"; names[1]="On"; }
    options(0,lights,fourthLfo,secondEnvelope,[&](const Option& o) {
        if (o.section!=inspected->section || o.button!=inspected->name || !param.accepts(o.raw)) return;
        names[o.raw-param.low]=o.label;
    });
    for (auto& name:names) {
        if (name=="Sin") name="Sine";
        if (name=="Tri") name="Triangle";
        if (name=="Sqr") name="Square";
        if (name=="S+H") name="S & H";
    }
    return names;
}

void Panel::dragController(const MouseEvent& e) {
    if (!dragging) return;
    const float y=e.position.transformedBy(transform.inverted()).y;
    if (dragging->shape==Shape::wheel) {
        const bool bend=dragging->name=="Pitch";
        const float pos=jlimit(0.f,1.f,.5f+(dragging->y-y)/96.f);
        onGesture(bend?Gesture::pitch:Gesture::modulation,roundToInt(pos*(bend?16383.f:127.f)));
    } else if (dragging->shape==Shape::slider && alternateId>=0) {
        const int raw=jlimit(0,127,roundToInt((dragging->y+46-y)*127.f/92.f));
        onEdit(alternateId,raw);
    }
}

void Panel::releaseControls() {
    releaseKey();
    draggingPatch=false;
    dragField=-1;
    auto* item=dragging;
    dragging=nullptr;
    alternateId=-1;
    if (!item) return;
    if (item->shape==Shape::wheel && item->name=="Pitch") onGesture(Gesture::pitch,8192);
    if (item->section=="Animate") onGesture(item->name=="Animate 1"?Gesture::animate1:Gesture::animate2,0);
    if (item->name=="Compare") onCompare(false);
}
void Panel::cancelHold() {
    if (!latch && !latched[0] && !latched[1]) return;
    latch=false;
    latched={};
    repaint();
}
void Panel::focusLost(FocusChangeType) { releaseControls(); }
void Panel::visibilityChanged() { if (!isShowing()) releaseControls(); }
void Panel::mouseUp(const MouseEvent&) {
    const int move=draggingPatch && oled.patchSelection() ? dragStep : 0;
    releaseControls();
    if (move) onStep(move); // One selection on release, never a burst of programs.
}
void Panel::setDisplay(const Session& session, Part target, const String& title,TimeMs now) {
    const bool changed=context!=session.contextId || target!=part;
    if (now>=adjustmentUntil && dragField!=adjustment) adjustment=-1;
    if (changed) {
        adjustment=-1;
        draggingPatch=false;
        dragField=-1;
    }
    if (context!=session.contextId) {
        latch=false;
        latched={};
        context=session.contextId;
        if (!oled.patchSelection() || target!=part) closeDisplay();
        secondEnvelope=false;
    }
    const std::array nextPages{session.displayValue(target,"mod_matrix_selection").value_or(-1),
                               session.displayValue(target,"fx_mod_matrix_selection").value_or(-1)};
    if (oled.matrix()) {
        const auto index=oled.name()=="FX Mod";
        if ((changed || nextPages[index]!=matrixPages[index]) && nextPages[index]>=0 && oled.index()!=nextPages[index])
            oled.open(oled.name(),nextPages[index]);
    }
    matrixPages=nextPages;
    auto indications=session.indicators(target,comparing);
    if (changed || indications.modEnvelope!=lights.modEnvelope)
        secondEnvelope=indications.modEnvelope==1;
    const bool lfoChanged=fourthLfo!=session.showingLfo4(target);
    fourthLfo=session.showingLfo4(target);
    // Follow a real routed parameter observation once. Never synthesize a click,
    // change part, or infer a screen change from an entire patch snapshot.
    if (auto input=session.lastPanelInput(); input && inputRevision!=input->revision) {
        inputRevision=input->revision;
        if (input->sharedSlot) {
            openMenu(registry[input->id].id=="mod_matrix_selection" ? "Mod" : "FX Mod",*input->sharedSlot);
        } else if (target==input->part && !session.get(target,input->id).pending) {
            draggingPatch=false;
            adjustment=-1;
            const auto& param=registry[input->id];
            const auto raw=session.displayValue(target,param.id);
            if (param.id.starts_with("oscillator_") && param.id.ends_with("_wave") && raw==4)
                openMenu("Osc",2+2*(param.id[11]-'1'));
            else if (param.id=="filter_shape" && raw==3) openMenu("Voice",4);
            else if (param.matrixSelector() && raw) openMenu(param.id=="mod_matrix_selection" ? "Mod" : "FX Mod",*raw);
            else if (registry[input->id].id=="mod_envelope_select") openMenu("Env",secondEnvelope?4:2);
            else if (registry[input->id].id=="lfo_3_4_select") openMenu("LFO",fourthLfo?8:6);
            else if (oled.follow(input->id)) {
                inspected=nullptr;
                rememberPage();
            }
            else if (isContinuous(param)) showAdjustment(input->id,now);
            else for (const auto& c:panelItems) {
                if (c.shape!=Shape::button || parameterId(c)!=input->id) continue;
                oled.close();
                inspected=&c;
                break;
            }
        }
    }
    auto noteState=session.keys();
    const auto activity=session.voiceActivity(target);
    const bool redraw=indications!=lights || noteState!=keys || activity!=voices || lfoChanged;
    voices=activity;
    lights=indications;
    keys=noteState;
    auto value=oled.selectedValue(session,target,title);
    auto colour=cyan;
    if (auto* field=oled.selectedField()) {
        if (auto* state=session.menuState(target,*field))
            colour=state->pending ? orange : state->fromPatch() ? blue : state->local ? purple : cyan;
    }
    currentSlot=session.displayedSlot();
    auto next=oled.active() ? oled.render(session,target,title) : Oled::home(session,title);
    if (draggingPatch && currentSlot && dragStep && oled.patchSelection()) {
        const bool bank=oled.selectedField()->field=="Bank";
        const auto candidate=currentSlot->offset(dragStep,bank);
        value=bank ? String::charToString("ABCD"[candidate.bank-1]) : String(candidate.number).paddedLeft('0',3);
        next=Oled::home(session,"Release to load",1+int(session.routing.multi)+int(bank),candidate);
        colour=orange;
    }
    if (!oled.active() && inspected) {
        next={str(inspected->section).toUpperCase(),str(inspected->name),setting(*inspected),title};
        const int id=parameterId(*inspected);
        value=inspectedSwitch()>=0 || inspected->shape==Shape::wheel ? setting(*inspected) : str("—");
        if (id>=0 && session.get(target,id).pending) colour=orange;
        if (id>=0 && session.get(target,id).pending) next[3]=session.simulated ? "Simulator" : "Edit / unconfirmed";
        if (inspected->name.ends_with("Source")) {
            next[3]="Knob  "+setting(*inspected);
        }
        if (inspected->section=="Multimode" && target!=Part::single) {
            next={"MULTI   KEYBOARD","Summit  "+setting(*inspected),
                "App     "+(lights.keyboardLayout<0 ? String("Global") : choice(lights.keyboardLayout,{"Layer","Split","Dual"})),
                lights.keyboardLayout==1 ? "Split   MIDI "+String(lights.splitNote) : "App keys only"};
        }
        if (inspected->section=="Animate" && inspected->name=="Hold") next[1]=latch ? "Latch on" : "Latch off";
        if (inspected->section=="Animate" && inspected->name!="Hold") {
            int i=inspected->name=="Animate 2";
            auto num=[](int v){return v<0 ? str("—"):String(v);};
            next={str(inspected->name).toUpperCase(),setting(*inspected),
                  "Attack     "+num(lights.attack[i]),"Release    "+num(lights.release[i])};
            int row=2;
            for (const auto& route:session.routes(target)) if (route.usesAnimate(i) && route.active()) {
                next[row++]=str(route.destination).paddedRight(' ',11)+signedText(*route.depth);
                if (row==4) break;
            }
            if (row==3) next[3]="Atk "+num(lights.attack[i])+"   Rel "+num(lights.release[i]);
        }
    }
    if (adjustment>=0) {
        const auto& param=registry[adjustment];
        const auto& state=session.get(target,adjustment);
        value=valueText(param,state.pending ? state.pending : state.value());
        colour=state.pending ? orange : state.fromPatch() ? blue : param.localOnly() ? purple : cyan;
        next={str(param.section).toUpperCase().substring(0,20),str(param.label).substring(0,20),
              String(state.pending?"Edit       ":"Value      ")+value,
              "Saved      "+valueText(param,state.stored)};
    }
    static const int ids[2][4]{
        {findParameter("mod_envelope_1_attack"),findParameter("mod_envelope_1_decay"),
         findParameter("mod_envelope_1_sustain"),findParameter("mod_envelope_1_release")},
        {findParameter("mod_envelope_2_attack"),findParameter("mod_envelope_2_decay"),
         findParameter("mod_envelope_2_sustain"),findParameter("mod_envelope_2_release")}
    };
    std::array<State,4> mod;
    for (int n=0;n<4;++n) {
        mod[n]=session.get(target,ids[secondEnvelope][n]);
        if (comparing && mod[n].reference) {
            mod[n].local=mod[n].reference;
            mod[n].pending.reset();
        }
    }
    if (!redraw && next==display && target==part && value==encoderValue && colour==encoderColour && session.simulated==simulated && mod==modulation) return;
    modulation=mod;
    encoderValue=value;
    encoderColour=colour;
    display=next;
    part=target;
    simulated=session.simulated;
    repaint();
}
void Panel::paint(Graphics& g) {
    g.addTransform(transform);
    g.reduceClipRegion(views[view].area);
    chassis(g);
    printing(g,view);
    options(view,lights,fourthLfo,secondEnvelope,[&](const Option& o){ o.draw(g); });
    for (const auto& item : panelItems) {
        if (item.id>=0 || !views[view].area.contains(item.x,item.y)) continue;
        if (view==2 && item.section=="Menu") continue;
        switch(item.shape) {
            case Shape::encoder:
                knob(g,item);
                readout(g,item.x,item.y+19,encoderValue,encoderColour,transform.mat00,56);
                break;
            case Shape::volume:
            case Shape::knob: knob(g,item); break;
            case Shape::slider: {
                const auto index=item.name=="Attack"?0:item.name=="Decay"?1:item.name=="Sustain"?2:3;
                fader(g,item,&modulation[index],false,transform.mat00);
                break;
            }
            case Shape::key: keybed(g,keys); break;
            case Shape::wheel: wheel(g,item,lights.wheels); break;
            case Shape::display: screen(g,display); break;
            case Shape::led:
                for(int i=0;i<16;++i) {
                    int x=232+(i%8)*14;
                    const auto tint=part!=Part::single && i<8 ? blue : amber;
                    lamp(g,x,1047+(i/8)*9,i%8<voices[i/8],tint);
                    print(g,x,i<8 ? 1039:1063,String(i+1),7.8f,12);
                }
                break;
            case Shape::button: {
                const bool a=part==Part::a && item.name=="A";
                const bool b=part==Part::b && item.name=="B";
                const bool mode=part==Part::single ? item.name=="Single" : item.name=="Multi";
                bool on=a || b || mode;
                Colour tint=a ? blue : amber;
                if (item.section=="Menu") on=oled.name()==str(item.name);
                if (item.section=="Multimode") on=setting(item)==str(item.name);
                if (item.section=="Animate") {
                    if (item.name=="Hold") on=latch || lights.animate[0]==1 || lights.animate[1]==1;
                    else {
                        int i=item.name=="Animate 2";
                        on=lights.assignments[i]>0 || lights.animate[i]==1;
                        if (lights.animate[i]!=1) tint=cyan;
                    }
                }
                if (item.section=="Performance" && lights.octave>=0)
                    on=item.name=="Octave -" ? lights.octave<64 : lights.octave>64;
                if (item.name=="Loop" || item.name=="Bypass" || item.name=="Sync" || item.section=="Arp")
                    on=setting(item)=="On";
                if (item.name=="Compare") on=comparing;
                button(g,item,on,tint);
                if (item.section=="Multimode" && choice(lights.keyboardLayout,{"Layer","Split","Dual"})==str(item.name)) {
                    g.setColour(cyan);
                    g.drawRoundedRectangle(box(item.x,item.y,30,30),3,1.8f);
                }
                if (item.section=="LFO 3 and 4" && item.name=="Select")
                    print(g,item.x,item.y,fourthLfo?"4":"3",10,22);
                if (item.section=="Mod Envelopes" && item.name=="Select")
                    print(g,item.x,item.y,secondEnvelope?"2":"1",10,22);
                break;
            }
        }
    }
}
Rect Panel::optionBounds(const PanelItem& item,int raw) const {
    Rect bounds;
    options(view,lights,fourthLfo,secondEnvelope,[&](const Option& o) {
        if (item.section==o.section && item.name==o.button && raw==o.raw)
            bounds=o.bounds().transformedBy(transform).getSmallestIntegerContainer().translated(getX(),getY());
    });
    return bounds;
}
Rect Panel::itemBounds(const PanelItem& item) const {
    if (!views[view].area.contains(item.x,item.y)) return {};
    return item.bounds().transformedBy(transform).getSmallestIntegerContainer().translated(getX(),getY());
}
Rect Panel::controlBounds(int id) const {
    for (const auto& item:panelItems)
        if (item.id==id) return itemBounds(item);
    return {};
}
void Panel::drawEditor(Graphics& g,const Component& child,int id,int target,const State& state,bool focused) {
    for (const auto& item:panelItems) {
        if (item.id!=id) continue;
        g.addTransform(transform.translated(float(getX()-child.getX()),float(getY()-child.getY())));
        if (item.shape==Shape::knob || item.shape==Shape::volume) {
            auto bound=item;
            bound.id=target;
            knob(g,bound,&state,focused,transform.mat00);
            return;
        }
        if (item.shape==Shape::slider) fader(g,item,&state,focused,transform.mat00);
        if (item.shape==Shape::button) {
            button(g,item,(state.pending ? state.pending : state.value())==1);
            if (focused) {
                g.setColour(cyan);
                g.drawRoundedRectangle(box(item.x,item.y,32,16),2,1.5f);
            }
        }
        g.setColour(state.pending ? orange : state.restored ? mint : cyan);
        if (item.shape==Shape::button)
            g.fillRoundedRectangle(box(item.x,item.y-8,14,2),1);
        else
            g.fillRoundedRectangle(box(item.x,item.bounds().getBottom()-1.5f,14,2),1);
        return;
    }
}

const PanelItem* Panel::itemAt(Point<int> point,int* value) const {
    auto p=point.toFloat().transformedBy(transform.inverted());
    if (!views[view].area.toFloat().contains(p)) return nullptr;
    const PanelItem* choice=nullptr;
    options(view,lights,fourthLfo,secondEnvelope,[&](const Option& o) {
        if (!o.bounds().contains(p)) return;
        for (const auto& c:panelItems) if (c.section==o.section && c.name==o.button) {
            choice=&c;
            if (value) *value=o.raw;
            break;
        }
    });
    if (choice) return choice;
    for (const auto& c:panelItems)
        if (views[view].area.contains(c.x,c.y) && !(view==2 && c.section=="Menu")
            && c.bounds().contains(p)) return &c;
    return nullptr;
}
static bool opensMenu(const PanelItem& c) {
    return (c.section=="Menu" && (c.context=="Menu selection" || c.name=="Save"))
        || (c.section=="Master" && (c.name=="Single" || c.name=="Multi"));
}
static bool isLfoSelect(const PanelItem& item) {
    return item.section=="LFO 3 and 4" && item.name=="Select";
}
static bool isModSelect(const PanelItem& c) {
    return c.section=="Mod Envelopes" && c.name=="Select";
}
static bool isPatchButton(const PanelItem& item) {
    return item.access=="program_change";
}
String Panel::describe(const PanelItem& c) const {
    const String title=str(c.section)+" / "+str(c.name);
    if (c.section=="Multipart Control" && part!=Part::single)
        return title+"   Select the editor part. No mode message is sent.";
    if (c.name=="Initialise") return part==Part::single ? "Load Init Patch in temporary memory. Save any edits first." :
        "Load Init Multi from Bank D. Save any edits first.";
    if (c.name=="Save") return "Open Save and export the last received patch as a .syx file.";
    if (c.section=="Master" && (c.name=="Multi" || c.name=="Single"))
        return simulated ? "Select mode or open its patch page." :
            title+"   /   Switch immediately on firmware 2.2. Save any changes first.";
    if (opensMenu(c)) return "Open "+str(c.name)+" on both displays with USB edits enabled. Press again to return.";
    if (c.name=="Compare") return "Hold to see the reference values, then release to see the current controls.";
    if (c.shape==Shape::key) return "Play with a click or drag. Release to stop.";
    if (!simulated && c.section=="Menu" && c.name.starts_with("Page "))
        return oled.matrix() ? "Select a slot on both displays. In Multi, select the same part on the Summit." :
            "Browse the app display. Use Page on the Summit separately for this menu.";
    if (c.section=="Menu" && c.context=="Navigation") return title+" / Browse the on-panel display.";
    if (c.shape==Shape::wheel) return title+"   /   Drag vertically. Double-click to reset.";
    if (c.section=="Multimode") return "Route app keys in Multi. Shift-click a key to set the app split. The Summit layout stays unchanged.";
    if (c.section=="Animate") return c.name=="Hold" ? "Toggle latching. Turn Hold off to release both pads." :
        "Hold while playing, or use Hold to latch. Search for Animate in Mod Map to see every route.";
    if (auto value=setting(c); value.isNotEmpty()) return title+"   /   "+value+
        (parameterId(c)>=0 ? "   /   Click to change" : "   /   Inspect");
    if (isLfoSelect(c)) return "Choose LFO 3 or 4 for the editor Rate knob.";
    if (isModSelect(c)) return "Show modulation envelope 1 or 2 in the editor.";
    if (c.section=="Mod Envelopes" && c.shape==Shape::slider) return title+" / Drag the selected envelope slider";
    if (isPatchButton(c)) return title+"   /   Switch patches immediately. Save edits on the Summit first.";
    if (c.shape==Shape::display) return showingMenu() ? "Return to patch display" : "Click to label this patch locally.";
    if (c.shape==Shape::encoder) return "Value   /   "+encoderValue+
        (adjusting() ? "   /   Drag to edit this value." : oled.patchSelection() || !showingMenu() ? "   /   Drag to browse. Release to select a patch or bank." :
            "   /   Drag to edit the selected row. Hold Shift for finer steps.");
    if (c.shape==Shape::led) return "Estimated from held notes, voice mode and Unison. In Multi, the blue row shows A and the orange row shows B.";
    return title+"   /   Hardware only in this build"+(c.context.empty()?String():"   /   "+str(c.context));
}
void Panel::mouseMove(const MouseEvent& e) {
    auto* c=itemAt(e.getPosition());
    const int note=keyAt(e.getPosition());
    setTooltip(note>=0 ? "Play MIDI "+String(note)+". Hold 1 or 2 on the computer keyboard to trigger Animate." : c ? describe(*c):"Double-click a section to zoom. Double-click again for the full Summit.");
    setMouseCursor(c && (note>=0 || c->section=="Master" || setting(*c).isNotEmpty() || c->section=="Menu" || isPatchButton(*c) || opensMenu(*c) || isModSelect(*c) || isLfoSelect(*c) || c->shape==Shape::display || c->shape==Shape::encoder ||
                    (c->section=="Multipart Control" && part!=Part::single)) ?
                    MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
}
void Panel::chooseSoundPage(int index) {
    if (index>=0 && index<soundPageCount()) stepPage(index-oled.index());
}
void Panel::chooseSoundRow(int row) {
    if (!soundPageCount() || row<1 || row>3 || display[row].isEmpty()) return;
    oled.rowSelect(row);
    onMenu(oled.name());
}
void Panel::stepPage(int delta) {
    if (!delta) return;
    if (!oled.active() && !inspected) openMenu(part==Part::single?"Single":"Multi");
    if (!oled.active()) { onInfo("Choose a menu first to browse its pages."); return; }
    const int previous=oled.index();
    oled.step(delta);
    if (previous==oled.index()) return;
    const auto section=oled.name();
    const int index=oled.index();
    rememberPage();
    onMenu(section);
    if (section=="Mod" || section=="FX Mod") {
        onEdit(findParameter(section=="Mod" ? "mod_matrix_selection" : "fx_mod_matrix_selection"),index);
    } else if (!simulated && oled.size()>1 && oled.name()!="Save") {
        onInfo(oled.name()+" "+String(oled.index()+1)+"/"+String(oled.size())+
               " in the app. Use the Summit's Page buttons to move its display.");
    }
}
void Panel::mouseDown(const MouseEvent& e) {
    draggingPatch=false;
    dragField=-1;
    if (const int key=keyAt(e.getPosition()); key>=0) {
        if (e.mods.isShiftDown() && lights.keyboardLayout==1) { onSplit(key); return; }
        grabKeyboardFocus();
        keyGesture=true;
        dragKey(e);
        return;
    }
    int raw=-1;
    if (auto* c=itemAt(e.getPosition(),&raw)) {
        if (adjusting()) {
            if (c->shape==Shape::encoder) {
                dragField=adjustment;
                dragStep=0;
                return;
            }
            if (c->name=="Value +" || c->name=="Value -") {
                onStep(c->name=="Value +" ? 1 : -1);
                return;
            }
            adjustment=-1;
            if (c->shape==Shape::display) { onMenu(oled.name()); return; }
        }
        if (c->shape==Shape::wheel || c->shape==Shape::slider) {
            grabKeyboardFocus();
            dragging=c;
            if (c->shape==Shape::wheel) { closeDisplay(); inspected=c; }
            else alternateId=parameterId(*c);
            onMenu({});
            dragController(e);
        }
        else if (c->section=="Animate") {
            grabKeyboardFocus();
            oled.close();
            inspected=c;
            if (c->name=="Hold") {
                latch=!latch;
                if (!latch) {
                    for (int i=0;i<2;++i) if (latched[i]) onGesture(i?Gesture::animate2:Gesture::animate1,0);
                    latched={};
                }
                onMenu({});
            } else {
                const int i=c->name=="Animate 2";
                if (latch) latched[i]=!latched[i];
                else dragging=c;
                onMenu({});
                onGesture(i?Gesture::animate2:Gesture::animate1,!latch || latched[i] ? 1 : 0);
            }
        }
        else if (c->name=="Compare") {
            grabKeyboardFocus();
            dragging=c;
            closeDisplay();
            onCompare(true);
        }
        else if (c->name=="Initialise") {
            closeDisplay();
            onInitialise();
        }
        else if (opensMenu(*c)) {
            if (c->section=="Master" && (!simulated || (c->name=="Single")!=(part==Part::single))) {
                onMode(c->name=="Multi");
                if (!simulated) return;
            }
            if (oled.name()==str(c->name)) closeDisplay();
            else openSection(c->name);
            onMenu(oled.name());
            if (!simulated) {
                if (c->name=="Save") {
                    if (oled.active()) onInfo("Export the last received patch from the full panel. Use Save on the Summit to store it in memory.");
                } else if (onScreenButton) {
                    // A second press selects the home screen. Repeating the
                    // same NRPN leaves the instrument in the open menu.
                    onScreenButton(oled.active() ? c->name : part==Part::single ? "Single" : "Multi");
                }
            }
        }
        else if (c->section=="Menu" && c->name.starts_with("Page ")) {
            stepPage(c->name=="Page Next"?1:-1);
        }
        else if (c->section=="Menu" && c->name.starts_with("Row ")) {
            if (!oled.active()) openMenu(part==Part::single ? "Single" : "Multi");
            oled.rowSelect(c->name.back()-'1');
            onMenu(oled.name());
            if (!oled.selectedField()) onInfo("This page has no setting on that row.");
        }
        else if (oled.active() && (c->name=="Value +" || c->name=="Value -")) {
            if (oled.selectedField()) onStep(c->name=="Value +"?1:-1);
            else onInfo("Choose a populated row beside the screen.");
        }
        else if (c->name=="Value +" || c->name=="Value -") {
            if (inspected && inspectedSwitch()<0) onInfo("Use this control directly or select a menu row.");
            else {
                if (!inspected) openMenu(part==Part::single ? "Single" : "Multi");
                onStep(c->name=="Value +"?1:-1);
            }
        }
        else if (isLfoSelect(*c)) {
            if (raw<0 || raw!=int(fourthLfo)) onLfo();
            openMenu("LFO",fourthLfo?8:6);
            onMenu(oled.name());
        }
        else if (isModSelect(*c)) {
            const bool requested=raw<0 ? !secondEnvelope : raw==1;
            onEdit(parameterId(*c),int(requested));
            openMenu("Env",secondEnvelope?4:2);
            onMenu(oled.name());
            repaint();
        }
        else if (isPatchButton(*c)) onPatch(c->name=="Patch -" ? -1 : 1);
        else if (c->shape==Shape::button && setting(*c).isNotEmpty()) {
            oled.close();
            inspected=c;
            onMenu({});
            if (c->section=="Filter" && c->name=="Shape" && raw==3)
                onInfo("Select Dual on the Summit. Its MIDI chart only lists LP, BP and HP for sending.");
            else if (const int id=parameterId(*c); id>=0) onEdit(id,c->name=="Octave -"?-2:raw);
            else if (c->section=="Multimode") {
                onLayout(c->name=="Layer"?0:c->name=="Split"?1:2);
            }

        }
        else if (c->shape==Shape::encoder) {
            if (!showingMenu()) openMenu(part==Part::single ? "Single" : "Multi");
            dragStep=0;
            if (oled.patchSelection()) {
                if (!currentSlot) onInfo("Select a known bank and patch before scrolling with Value.");
                else draggingPatch=true;
            } else {
                dragField=oled.selectedField()?oled.selectedField()->parameter:inspectedSwitch();
                if (dragField<0) onInfo("This row has no verified MIDI control.");
            }
        } else if (c->shape==Shape::display) {
            if (showingMenu()) {closeDisplay(); onMenu({});}
            else onName();
        }
        else if (c->section=="Multipart Control") {
            if (part==Part::single) onInfo("Use Multi mode to select Part A or B.");
            else onPart(c->name=="A" ? Part::a : Part::b);
        }
        else onInfo(describe(*c));
    }
}
void Panel::mouseDrag(const MouseEvent& e) {
    if (keyGesture) dragKey(e);
    else if (dragging) dragController(e);
    else if (dragField>=0) {
        if (dragField!=(adjusting()?adjustment:oled.selectedField()?oled.selectedField()->parameter:inspectedSwitch())) return;
        const int delta=-e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?12:4);
        if (delta!=dragStep) onStep(delta-dragStep);
        dragStep=delta;
    } else if (draggingPatch) {
        dragStep=-e.getDistanceFromDragStartY()/(e.mods.isShiftDown()?18:7);
    }
}
void Panel::mouseDoubleClick(const MouseEvent& e) {
    if (auto* c=itemAt(e.getPosition()); c && c->shape==Shape::wheel) {
        const bool bend=c->name=="Pitch";
        onGesture(bend?Gesture::pitch:Gesture::modulation,bend?8192:0);
        return;
    }
    if (auto* c=itemAt(e.getPosition()); c && (c->shape==Shape::button || c->shape==Shape::slider ||
        c->shape==Shape::key || c->shape==Shape::encoder || c->shape==Shape::display)) return;
    if (view) { onZoom(0); return; }
    auto p=e.getPosition().toFloat().transformedBy(transform.inverted());
    for (int i=int(std::size(views))-1;i>0;--i)
        if (views[i].area.toFloat().contains(p)) {onZoom(i);return;}
}
} // namespace summit::hardware
