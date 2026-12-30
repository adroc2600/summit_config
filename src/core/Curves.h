#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace summit::curves {
// Relative plots. No assumption about the Summit's cutoff calibration or envelope times.
struct Filter {
    int shape=-1,slope=-1,cutoff=-1,resonance=-1,dual=-1,separation=0;
    bool ready() const {
        return shape>=0 && shape<=3 && slope>=0 && cutoff>=0 && resonance>=0 &&
            (shape!=3 || (dual>=0 && dual<=8));
    }
    double response(double position) const {
        const double q=.7071*std::exp2(3.0*resonance/127.);
        auto section=[&](int mode,double centre) {
            const double ratio=std::exp2((position-centre)*10./255.);
            const double square=ratio*ratio;
            const double numerator=mode==0?1.:mode==1?ratio:square;
            return numerator/std::hypot(1.-square,ratio/q);
        };
        if (!ready()) return 0;
        double gain=section(shape,cutoff);
        if (shape==3) {
            constexpr int first[]{0,0,2,0,0,2,0,1,2}, second[]{2,1,1,2,1,1,0,1,2};
            const auto a=section(first[dual],cutoff-separation*.5);
            const auto b=section(second[dual],cutoff+separation*.5);
            gain=dual<3 ? a*b : (a+b)*.5;
        } else if (slope) gain*=gain;
        return 20*std::log10(std::max(1.e-8,gain));
    }
    bool operator==(const Filter&) const = default;
};

struct Envelope {
    int attack=-1,decay=-1,sustain=-1,release=-1,delay=-1,hold=-1,loop=-1,repeats=-1;
    bool ready() const { return std::min({attack,decay,sustain,release})>=0; }
    bool operator==(const Envelope&) const = default;
};

inline double lfo(int wave,double phase) {
    const auto t=phase-std::floor(phase);
    if (wave==0) return 1.-4.*std::abs(t-.5);
    if (wave==1) return 1.-2.*t;
    if (wave==2) return t<.5?1.:-1.;
    // A fixed example of sample and hold, independent of repaint timing.
    constexpr double steps[]{.34,-.73,.87,.08,-.28,.63,-.94,.51,.19,-.43,.8,-.37,.25};
    return steps[int(std::floor(phase))%13];
}
} // namespace summit::curves
