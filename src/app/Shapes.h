#pragma once
#include "Controls.h"
#include "Curves.h"

namespace summit {
class Shapes final : public Component, public SettableTooltipClient {
    using Area=Rectangle<float>;
    struct Lfo {
        int wave=-1,rate=-1,mode=-1;
        bool operator==(const Lfo&) const = default;
    };
    struct Readings {
        curves::Filter filter;
        std::array<curves::Envelope,3> envelopes{};
        std::array<Lfo,4> lfos{};
        bool operator==(const Readings&) const = default;
    } data;
    static String number(int v) { return v<0?str("—"):String(v); }
    static std::string prefix(int i) { return i ? "mod_envelope_"+std::to_string(i)+"_" : "amp_envelope_"; }
    Rect filterBox() const { return getLocalBounds().withWidth(getWidth()*43/100); }
    Rect smallBox(bool isLfo,int index) const {
        auto right=getLocalBounds().withTrimmedLeft(filterBox().getWidth()+10);
        auto row=right.removeFromTop((getHeight()-9)/2);
        if (isLfo) row=right.withTrimmedTop(9);
        const int count=isLfo?4:3;
        const auto left=row.getWidth()*index/count,next=row.getWidth()*(index+1)/count;
        return row.withTrimmedLeft(left).withWidth(next-left-(index+1<count ? 8 : 0));
    }
    Area plot() const { return filterBox().reduced(16,0).withTrimmedLeft(22).withTrimmedTop(57).withTrimmedBottom(56).toFloat(); }
    static void card(Graphics& g,Rect box) {
        g.setColour(Colour(0xff181e26));
        g.fillRoundedRectangle(box.toFloat(),7);
        g.setColour(edge);
        g.drawRoundedRectangle(box.toFloat().reduced(.5f),7,1);
    }
    static void grid(Graphics& g,Area r,int divisions) {
        g.setColour(Colour(0xff303945));
        for (int i=0;i<=divisions;++i) {
            auto x=r.getX()+r.getWidth()*i/divisions;
            g.drawLine(x,r.getY(),x,r.getBottom(),.75f);
        }
        for (float f:{0.f,.5f,1.f}) {
            auto y=r.getY()+r.getHeight()*f;
            g.drawLine(r.getX(),y,r.getRight(),y,.75f);
        }
    }
    static void trace(Graphics& g,Path line,Area r,Colour c,float width=2) {
        g.setColour(c.withAlpha(.10f));
        g.strokePath(line,PathStrokeType(width+4));
        g.setColour(c);
        g.strokePath(line,PathStrokeType(width,PathStrokeType::curved,PathStrokeType::rounded));
        line.lineTo(r.getRight(),r.getBottom());
        line.lineTo(r.getX(),r.getBottom());
        line.closeSubPath();
        g.setGradientFill(ColourGradient(c.withAlpha(.23f),0,r.getY(),c.withAlpha(.01f),0,r.getBottom(),false));
        g.fillPath(line);
    }
    void drawFilter(Graphics& g) const {
        const auto& f=data.filter;
        auto box=filterBox();
        card(g,box);
        auto h=box.reduced(16,5);
        auto title=h.removeFromTop(26);
        label(g,title.removeFromLeft(131),"FILTER RESPONSE",14,mint,true);
        const String modes[]{"Low pass","Band pass","High pass","Dual"};
        String mode=f.shape>=0 && f.shape<4 ? modes[f.shape] : "Unknown";
        if (f.shape==3 && f.dual>=0 && f.dual<=8)
            mode=StringArray{"LP > HP","LP > BP","HP > BP","LP + HP","LP + BP","HP + BP","LP + LP","BP + BP","HP + HP"}[f.dual];
        else if (f.slope>=0) mode+=f.slope?"    24 dB/oct":"    12 dB/oct";
        label(g,title,mode,15,textColour,true,Justification::centredRight);
        label(g,h.removeFromTop(19),"Cutoff   "+number(f.cutoff)+"       Resonance   "+number(f.resonance),15,soft,true);
        const auto r=plot();
        auto y=[&](double db){return r.getY()+r.getHeight()*float((36.-std::clamp(db,-48.,36.))/84.);};
        g.setColour(Colour(0xff0e141b));
        g.fillRect(r);
        for (int d=36;d>=-48;d-=12) {
            float row=y(d);
            g.setColour(d==0?Colour(0xff596979):Colour(0xff26303a));
            g.drawLine(r.getX(),row,r.getRight(),row);
            label(g,{box.getX()+2,roundToInt(row)-8,30,16},String(d),11,soft,false,Justification::centredRight);
        }
        for (int i=0;i<=8;++i) {
            const float x=r.getX()+r.getWidth()*i/8;
            g.setColour(edge);
            g.drawLine(x,r.getY(),x,r.getBottom(),.65f);
            label(g,{roundToInt(x)-15,roundToInt(r.getBottom())+3,30,16},String(jmin(i*32,255)),12,soft,false,Justification::centred);
        }
        if (!f.ready()) {
            label(g,r.toNearestInt(),"Waiting for filter data",15,soft,false,Justification::centred);
            return;
        }
        Path p;
        const int steps=jmax(512,int(r.getWidth()));
        int span=0;
        const auto threshold=f.shape==1 ? f.response(f.cutoff)-3 : -3;
        for (int i=0;i<=steps;++i) {
            auto db=f.response(255.*i/steps);
            const auto x=r.getX()+r.getWidth()*i/steps;
            if (i==0) p.startNewSubPath(x,y(db)); else p.lineTo(x,y(db));
            if (db>=threshold && i<steps) {
                ++span;
                g.setColour(mint.withAlpha(.07f));
                g.fillRect(x,r.getY(),r.getWidth()/steps,r.getHeight());
            }
        }
        trace(g,p,r,mint,2.3f);
        const float x=r.getX()+r.getWidth()*f.cutoff/255.f;
        g.setColour(orange);
        g.drawLine(x,r.getY(),x,r.getBottom(),1.6f);
        g.fillEllipse(x-4,y(f.response(f.cutoff))-4,8,8);
        auto footer=h.removeFromBottom(25);
        label(g,footer.removeFromLeft(footer.getWidth()/2),str("Model  ·  dB vs position"),13,soft);
        label(g,footer,(f.shape==1 ? str("−3 dB width   ") : str("Above −3 dB   "))+String(roundToInt(span*100./steps))+"% of range",13,mint,true,Justification::centredRight);
    }
    void drawEnv(Graphics& g,int index) const {
        auto b=smallBox(false,index);
        card(g,b);
        const auto& e=data.envelopes[index];
        auto r=b.reduced(11,6);
        auto title=r.removeFromTop(20);
        label(g,title,index?"MOD ENV "+String(index):String("AMP ENV"),14,purple,true);
        if (e.loop==1) label(g,title,"LOOP",12,orange,true,Justification::centredRight);
        auto footer=r.removeFromBottom(19);
        for (auto item:{std::pair{"A",e.attack},{"D",e.decay},{"S",e.sustain},{"R",e.release}})
            label(g,footer.removeFromLeft((b.getWidth()-22)/4),String(item.first)+" "+number(item.second),13,soft,true);
        auto chart=r.reduced(1,6).toFloat();
        grid(g,chart,6);
        if (!e.ready()) return;
        const float delay=jmax(0,e.delay)*.4f,hold=jmax(0,e.hold)*.4f;
        const float a=e.attack+5.f,d=e.decay+5.f,rel=e.release+5.f;
        const float unit=chart.getWidth()/(delay+hold+a+d+rel+66);
        const auto base=chart.getBottom(),peak=chart.getY(),sustain=base-chart.getHeight()*e.sustain/127.f;
        float x=chart.getX();
        Path curve;
        curve.startNewSubPath(x,base);
        x+=delay*unit;
        curve.lineTo(x,base);
        curve.quadraticTo(x+.32f*a*unit,peak,x+a*unit,peak);
        x+=(a+hold)*unit;
        curve.lineTo(x,peak);
        curve.quadraticTo(x+.22f*d*unit,sustain,x+d*unit,sustain);
        x+=d*unit;
        curve.lineTo(x+66*unit,sustain);
        x+=66*unit;
        curve.quadraticTo(x+.22f*rel*unit,base,chart.getRight(),base);
        trace(g,curve,chart,purple);
        g.setColour(textColour);
        g.fillEllipse(x-2.5f,sustain-2.5f,5,5);
    }
    void drawLfo(Graphics& g,int i) const {
        auto b=smallBox(true,i);
        card(g,b);
        const auto& l=data.lfos[i];
        auto r=b.reduced(11,6);
        auto title=r.removeFromTop(20);
        label(g,title.removeFromLeft(45),"LFO "+String(i+1),14,orange,true);
        if (l.wave>=0 && l.wave<4) label(g,title,StringArray{"Triangle","Saw","Square","S & H"}[l.wave],13,textColour,true,Justification::centredRight);
        auto footer=r.removeFromBottom(19);
        auto mode=l.mode<0 ? "Rate" : l.mode==2 ? "Sync" : i>=2 ? "Free" : l.mode?"High":"Low";
        label(g,footer,String(mode)+"   "+number(l.rate),13,soft,true);
        auto chart=r.reduced(1,6).toFloat();
        grid(g,chart,5);
        if (l.wave<0 || l.wave>3) return;
        const double amount=l.rate<0?.3:jlimit(0.,1.,l.rate/(l.mode==2?34.:i<2?255.:127.));
        const double cycles=(l.wave==3?3.:1.)+amount*(l.wave==3?8.:3.);
        Path p;
        for (int n=0;n<=400;++n) {
            const float x=chart.getX()+chart.getWidth()*n/400;
            const float y=chart.getCentreY()-.46f*chart.getHeight()*float(curves::lfo(l.wave,cycles*n/400.));
            if (n==0) p.startNewSubPath(x,y); else p.lineTo(x,y);
        }
        trace(g,p,chart,orange,1.8f);
    }
    bool dragging=false;
public:
    std::function<void(int,int)> onEdit;
    Shapes() { setTooltip("Drag horizontally in the filter plot for cutoff. Hold Shift and drag vertically for resonance. Timings and response are illustrative."); }
    void update(const Session& session,Part part) {
        Readings next;
        const auto lamps=session.indicators(part);
        auto value=[&](const std::string& key){return session.displayValue(part,key).value_or(-1);};
        next.filter={lamps.shape,lamps.slope,value("local_filter_frequency"),value("filter_resonance")};
        for (int i=0;i<3;++i) {
            auto key=prefix(i);
            next.envelopes[i]={value(key+"attack"),value(key+"decay"),value(key+"sustain"),value(key+"release"),-1,-1,lamps.loop[i]};
        }
        for (int i=0;i<4;++i) {
            auto& l=next.lfos[i];
            l.wave=lamps.lfoType[i];
            l.mode=lamps.lfoSync[i];
            if (i>=2 && l.mode==1) l.mode=2;
            if (i<2) l.rate=value(l.mode==2?"lfo_"+std::to_string(i+1)+"_sync_rate":"local_lfo_"+std::to_string(i+1)+"_rate");
        }
        for (const auto& f:menuFields) {
            if (f.menu=="Env" && (f.field=="Delay" || f.field=="HoldTime")) {
                auto& e=next.envelopes[f.group=="Amp"?0:f.group=="Mod 1"?1:2];
                (f.field=="Delay"?e.delay:e.hold)=session.menuValue(part,f).value_or(-1);
            }
            if (f.field=="FltShpMore") next.filter.dual=session.menuValue(part,f).value_or(-1);
            if (f.field=="FltFreqSep") next.filter.separation=session.menuValue(part,f).value_or(64)-64;
            if (f.menu=="LFO" && (f.group=="LFO 3" || f.group=="LFO 4")) {
                auto& l=next.lfos[f.group=="LFO 3"?2:3];
                if (f.field.ends_with(l.mode==2?"RateSync":"Rate")) l.rate=session.menuValue(part,f).value_or(-1);
            }
        }
        if (data!=next) { data=next; repaint(); }
    }
    void mouseDown(const MouseEvent& e) override {
        dragging=plot().contains(e.position);
        if (dragging) mouseDrag(e);
    }
    void mouseDrag(const MouseEvent& e) override {
        if (!dragging) return;
        const auto r=plot();
        if (e.mods.isShiftDown())
            onEdit(findParameter("filter_resonance"),jlimit(0,127,roundToInt(127*(r.getBottom()-e.position.y)/r.getHeight())));
        else onEdit(findParameter("local_filter_frequency"),jlimit(0,255,roundToInt(255*(e.position.x-r.getX())/r.getWidth())));
    }
    void mouseUp(const MouseEvent&) override { dragging=false; }
    void paint(Graphics& g) override {
        drawFilter(g);
        for (int i=0;i<3;++i) drawEnv(g,i);
        for (int i=0;i<4;++i) drawLfo(g,i);
    }
};
} // namespace summit
