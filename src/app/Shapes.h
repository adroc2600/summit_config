#pragma once
#include "Controls.h"
#include "Motion.h"

namespace summit {
class Shapes final : public Component, public SettableTooltipClient {
    using Area=Rectangle<float>;
    curves::Readings base;
    curves::Motion motion;
    PanelReadings lights;
    Routes routes;
    Session::Keys held{};
    int ampDepth=-1,modDepth=-1,lfoDepth=-1,tracking=-1;
    unsigned context=0;
    Part target=Part::single;
    double last=0;
    static String number(int v) { return v<0?str("—"):String(v); }
    static std::string prefix(int i) { return i ? "mod_envelope_"+std::to_string(i)+"_" : "amp_envelope_"; }
    Rect filterBox() const { return getLocalBounds().withWidth(getWidth()*27/100); }
    Rect smallBox(bool isLfo,int index) const {
        auto right=getLocalBounds().withTrimmedLeft(filterBox().getWidth());
        int i=isLfo ? 3+index : index;
        const int left=right.getWidth()*i/7,next=right.getWidth()*(i+1)/7;
        return right.withTrimmedLeft(left+6).withWidth(next-left-6);
    }
    Area plot() const { return filterBox().reduced(11,0).withTrimmedTop(27).withTrimmedBottom(25).toFloat(); }
    static void marker(Graphics& g,float x,float y,Colour c) {
        g.setColour(c.withAlpha(.25f));
        g.fillEllipse(x-6,y-6,12,12);
        g.setColour(textColour);
        g.fillEllipse(x-3,y-3,6,6);
    }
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
        const auto& f=motion.visual.filter;
        auto box=filterBox();
        card(g,box);
        auto h=box.reduced(11,2);
        auto title=h.removeFromTop(23);
        label(g,title.removeFromLeft(120),"FILTER  /  MODEL",13,mint,true);
        String mode=f.shape<0 ? str("—") : StringArray{"LP","BP","HP","Dual"}[f.shape];
        if (f.shape==3 && f.dual>=0 && f.dual<=8)
            mode=StringArray{"LP > HP","LP > BP","HP > BP","LP + HP","LP + BP","HP + BP","LP + LP","BP + BP","HP + HP"}[f.dual];
        else if (f.slope>=0) mode+=f.slope?"  24 dB/oct":"  12 dB/oct";
        label(g,title,mode,13,textColour,true,Justification::centredRight);
        const auto r=plot();
        auto y=[&](double db){return r.getY()+r.getHeight()*float((36.-std::clamp(db,-48.,36.))/84.);};
        g.setColour(Colour(0xff0e141b));
        g.fillRect(r);
        for (int d=36;d>=-48;d-=12) {
            float row=y(d);
            g.setColour(d==0?Colour(0xff596979):Colour(0xff26303a));
            g.drawLine(r.getX(),row,r.getRight(),row);
        }
        for (int i=0;i<=8;++i) {
            const float x=r.getX()+r.getWidth()*i/8;
            g.setColour(edge);
            g.drawLine(x,r.getY(),x,r.getBottom(),.65f);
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
        if (f.cutoff!=base.filter.cutoff) {
            const float start=r.getX()+r.getWidth()*base.filter.cutoff/255.f;
            g.setColour(soft.withAlpha(.65f));
            g.drawLine(start,r.getY(),start,r.getBottom(),1.f);
        }
        auto footer=h.removeFromBottom(21);
        label(g,footer.removeFromLeft(footer.getWidth()*2/3),"Cut "+number(f.cutoff)+"    Res "+number(f.resonance),13,textColour,true);
        label(g,footer,"BW "+String(roundToInt(span*100./steps))+"%",12,mint,true,Justification::centredRight);
    }
    void drawEnv(Graphics& g,int index) const {
        auto b=smallBox(false,index);
        card(g,b);
        const auto& e=motion.visual.envelopes[index];
        auto r=b.reduced(8,2);
        auto title=r.removeFromTop(23);
        label(g,title,index?"MOD ENV "+String(index):String("AMP ENV"),13,purple,true);
        if (e.loop==1) label(g,title,str("↻"),14,orange,true,Justification::centredRight);
        auto footer=r.removeFromBottom(21);
        auto chart=r.reduced(1,2).toFloat();
        grid(g,chart,5);
        if (!e.ready()) {label(g,footer,str("—"),12,soft);return;}
        const int w=footer.getWidth()/4;
        for (const auto v:{e.attack,e.decay,e.sustain,e.release})
            label(g,footer.removeFromLeft(w),number(v),w<23?10.5f:12.f,soft,true,Justification::centred);
        using Voice=curves::Motion::Voice;
        const double delay=.007*std::max(0,e.delay),hold=.007*std::max(0,e.hold);
        const double a=Voice::duration(e.attack),d=Voice::duration(e.decay),rel=Voice::duration(e.release);
        const auto end=delay+a+hold+d+.5;
        const auto x=[&](double t){return chart.getX()+chart.getWidth()*float(t/(end+rel));};
        const auto y=[&](double v){return chart.getBottom()-chart.getHeight()*float(v);};
        const double sustain=e.sustain/127.;
        Path curve;
        curve.startNewSubPath(x(0),y(0));
        curve.lineTo(x(delay),y(0));
        curve.quadraticTo(x(delay+a*.5),y(1),x(delay+a),y(1));
        curve.lineTo(x(delay+a+hold),y(1));
        curve.quadraticTo(x(end-.5-d*.5),y(sustain),x(end-.5),y(sustain));
        curve.lineTo(x(end),y(sustain));
        curve.quadraticTo(x(end+rel*.5),y(0),chart.getRight(),y(0));
        trace(g,curve,chart,purple,1.6f);
        const auto& voice=motion.voices[index];
        if (voice.active) marker(g,x(voice.position),y(voice.level),purple);
    }
    void drawLfo(Graphics& g,int i) const {
        auto b=smallBox(true,i);
        card(g,b);
        const auto& l=motion.visual.lfos[i];
        auto r=b.reduced(8,2);
        auto title=r.removeFromTop(23);
        label(g,title.removeFromLeft(40),"LFO "+String(i+1),13,orange,true);
        if (l.wave>=0 && l.wave<4) label(g,title,StringArray{"Tri","Saw","Sqr","S&H"}[l.wave],12,textColour,true,Justification::centredRight);
        auto footer=r.removeFromBottom(21);
        auto mode=l.mode<0 ? "Rate" : l.mode==2 ? "Sync" : i>=2 ? "Free" : l.mode?"High":"Low";
        label(g,footer,String(mode)+" "+number(l.rate),12,soft,true,Justification::centred);
        auto chart=r.reduced(1,2).toFloat();
        grid(g,chart,4);
        if (l.wave<0 || l.wave>3) return;
        const double cycles=curves::Motion::cycles(i,l);
        const auto offset=std::floor(motion.phase[i]/cycles)*cycles;
        Path p;
        for (int n=0;n<=400;++n) {
            const float x=chart.getX()+chart.getWidth()*n/400;
            const float y=chart.getCentreY()-.46f*chart.getHeight()*float(curves::lfo(l.wave,offset+cycles*n/400.));
            if (n==0) p.startNewSubPath(x,y); else p.lineTo(x,y);
        }
        trace(g,p,chart,orange,1.6f);
        if (l.rate>=0) marker(g,chart.getX()+chart.getWidth()*float((motion.phase[i]-offset)/cycles),
            chart.getCentreY()-.46f*chart.getHeight()*float(curves::lfo(l.wave,motion.phase[i])),orange);
    }
    bool dragging=false;
public:
    std::function<void(int,int)> onEdit;
    Shapes() { setTooltip("Drag horizontally in the filter plot for cutoff. Hold Shift and drag vertically for resonance. The moving graphs estimate modulation from the current settings. Envelope values show attack, decay, sustain and release."); }
    void update(const Session& session,Part part) {
        if (context!=session.contextId || target!=part) {
            motion={};
            context=session.contextId;
            target=part;
            last=0;
        }
        lights=session.indicators(part);
        routes=session.routes(part);
        held=session.keys(part);
        auto value=[&](const std::string& key){return session.displayValue(part,key).value_or(-1);};
        base.filter={lights.shape,lights.slope,value("filter_frequency"),value("filter_resonance"),
                     value("filter_dual_shape"),session.displayValue(part,"filter_separation").value_or(64)-64};
        ampDepth=value("filter_ampenv_filter");
        modDepth=value("filter_modenv1_filter");
        lfoDepth=value("filter_lfo1_filter");
        tracking=value("filter_key_tracking");
        for (int i=0;i<3;++i) {
            auto key=prefix(i);
            base.envelopes[i]={value(key+"attack"),value(key+"decay"),value(key+"sustain"),value(key+"release"),
                value(key+"delay"),value(key+"hold"),lights.loop[i],value(key+"repeats")};
        }
        for (int i=0;i<4;++i) {
            auto& l=base.lfos[i];
            l.wave=lights.lfoType[i];
            l.mode=lights.lfoSync[i];
            if (i>=2 && l.mode==1) l.mode=2;
            l.rate=value("lfo_"+std::to_string(i+1)+(l.mode==2?"_sync_rate":"_rate"));
        }
        advance();
    }
    void advance(double testStep=-1) {
        const double now=Time::getMillisecondCounterHiRes()*.001;
        const auto dt=testStep>=0 ? testStep : last>0 ? jlimit(0.,.1,now-last) : 0.;
        last=now;
        motion.step(base,lights,routes,held,ampDepth,modDepth,lfoDepth,tracking,dt);
        repaint();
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
        else onEdit(findParameter("filter_frequency"),jlimit(0,255,roundToInt(255*(e.position.x-r.getX())/r.getWidth())));
    }
    void mouseUp(const MouseEvent&) override { dragging=false; }
    void paint(Graphics& g) override {
        drawFilter(g);
        for (int i=0;i<3;++i) drawEnv(g,i);
        for (int i=0;i<4;++i) drawLfo(g,i);
    }
};
} // namespace summit
