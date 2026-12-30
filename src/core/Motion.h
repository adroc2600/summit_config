#pragma once
#include "Curves.h"
#include "Session.h"

namespace summit::curves {
struct Lfo {
    int wave=-1,rate=-1,mode=-1;
    bool operator==(const Lfo&) const = default;
};
struct Readings {
    Filter filter;
    std::array<Envelope,3> envelopes{};
    std::array<Lfo,4> lfos{};
    bool operator==(const Readings&) const = default;
};

// Illustrative motion on a relative time scale. Only the graph consumes these
// estimates. Never put them into Session parameter state or into the send queue.
struct Motion {
    struct Voice {
        double position=0, level=0, released=0;
        double releaseTime=-1;
        int cycles=1;
        bool active=false;
        static double duration(int raw) {return .025+.001*std::max(0,raw)+.000095*raw*raw;}
        void step(const Envelope& e,bool gate,bool trigger,double dt) {
            if (!e.ready()) { *this={}; return; }
            if (trigger || (gate && !active)) { position=0; active=true; cycles=1; releaseTime=-1; }
            if (!active) return;
            const auto a=duration(e.attack),d=duration(e.decay);
            const double delay=.007*std::max(0,e.delay),hold=.007*std::max(0,e.hold);
            const double end=delay+a+hold+d;
            if (!gate) {
                if (releaseTime<0) { released=level; releaseTime=0; }
                releaseTime+=dt;
                position=end+.5+releaseTime;
                const auto left=std::clamp(1.-releaseTime/duration(e.release),0.,1.);
                level=released*left*left;
                if (left<=0) active=false;
                return;
            }
            position+=dt;
            // Only the attack, hold and decay repeat. Delay occurs once.
            while (position>=end && e.loop==1 && (e.repeats==127 || cycles<e.repeats)) {
                position-=a+hold+d;
                ++cycles;
            }
            position=std::min(position,end);
            const auto rising=std::clamp((position-delay)/a,0.,1.);
            const auto falling=std::clamp((end-position)/d,0.,1.);
            level=(2.-rising)*rising*(e.sustain/127.+(1.-e.sustain/127.)*falling*falling);
        }
    };
    Readings visual;
    std::array<Voice,3> voices{};
    std::array<double,4> phase{};
    std::array<double,2> pads{};
    Session::Keys held{};
    int key=60, velocity=0;
    static double cycles(int i,const Lfo& l) {
        const auto rate=std::max(0,l.rate)/double(l.mode==2?34:i<2?255:127);
        return (l.wave==3?3.:1.)+rate*(l.wave==3?8.:3.);
    }
    void step(const Readings& base,const PanelReadings& lights,const Routes& routes,
              const Session::Keys& notes,int ampAmount,int modAmount,int lfoAmount,int track,double dt) {
        const auto previous=visual.lfos;
        visual=base;
        bool trigger=false,gate=false;
        for (int n=0;n<128;++n) if (notes[n]) {
            gate=true;
            if (!held[n] || !notes[key]) {key=n; velocity=notes[n]; trigger=true;}
        }
        held=notes;
        for (int i=0;i<2;++i) {
            const bool pressed=lights.animate[i]>0;
            const auto distance=dt/Voice::duration(pressed?lights.attack[i]:lights.release[i]);
            pads[i]=std::clamp(pads[i]+(pressed?distance:-distance),0.,1.);
        }
        for (int i=0;i<4;++i) {
            auto& l=base.lfos[i];
            if (l.wave<0 || l.rate<0) continue;
            const auto speed=(l.mode==1 ? 2. : .42)*cycles(i,previous[i].mode==l.mode && previous[i].rate>=0 ? previous[i]:l);
            phase[i]=std::fmod(phase[i]+dt*speed,1300.);
        }
        auto source=[&](std::string_view name) -> double {
            if (name=="Direct") return 1.;
            if (name=="Animate1" || name=="Animate2") return pads[name.back()-'1'];
            if (name=="ModWheel") return lights.wheels.modulation/127.;
            if (name=="BndWhl+") return std::max(0.,(lights.wheels.pitch-8192)/8192.);
            if (name=="BndWhl-") return std::max(0.,(8192-lights.wheels.pitch)/8192.);
            if (name=="Keyboard") return (key-60)/64.;
            if (name=="Velocity") return velocity/127.;
            if (name=="AmpEnv") return voices[0].level;
            if (name=="ModEnv1" || name=="ModEnv2") return voices[name.back()-'0'].level;
            if (name.starts_with("LFO") && name.size()>3 && name[3]>='1' && name[3]<='4') {
                const int i=name[3]-'1';
                auto& l=base.lfos[i];
                if (l.wave<0 || l.rate<0) return 0.;
                const auto wave=lfo(l.wave,phase[i]);
                return name.ends_with("+/-") ? wave : (wave+1.)*.5;
            }
            return 0.;
        };
        auto delta=[&](std::string_view name) {
            double amount=0;
            for (const auto& route:routes) if (route.active() && route.destination==name)
                amount+=source(route.a)*source(route.b)*(*route.depth/64.);
            return amount;
        };
        auto move=[](int& value,double amount,int max=127) {
            if (value>=0) value=std::clamp(value+int(std::lround(amount*max)),0,max);
        };
        // A one-frame delay on envelope feedback avoids a recursive route.
        static constexpr const char* destinations[][3]{
            {"AmpEnv A","AmpEnv D","AmpEnv R"},{"ModEnv1A","ModEnv1D","ModEnv1R"},{"ModEnv2A","ModEnv2D","ModEnv2R"}};
        for (int i=0;i<3;++i) {
            auto& e=visual.envelopes[i];
            move(e.attack,delta(destinations[i][0]));
            move(e.decay,delta(destinations[i][1]));
            move(e.release,delta(destinations[i][2]));
        }
        for (int i=0;i<3;++i) voices[i].step(visual.envelopes[i],gate,trigger,dt);
        for (int i=0;i<2;++i) {
            auto& l=visual.lfos[i];
            move(l.rate,delta(i?"LFO2Rate":"LFO1Rate"),l.mode==2?34:255);
        }
        double cutoff=delta("FiltFreq");
        if (lfoAmount>=0) cutoff+=(lfoAmount-128)/128.*source("LFO1+/-");
        if (track>=0 && (gate || voices[0].active)) cutoff+=track/127.*(key-60)/120.;
        if (ampAmount>=0) cutoff+=(ampAmount-64)/64.*voices[0].level;
        if (modAmount>=0) cutoff+=(modAmount-64)/64.*voices[1].level;
        move(visual.filter.cutoff,cutoff,255);
        move(visual.filter.resonance,delta("Filt Res"));
        visual.filter.separation=std::clamp(base.filter.separation+int(std::lround(delta("FfreqSep")*64)),-64,63);
    }
};
} // namespace summit::curves
