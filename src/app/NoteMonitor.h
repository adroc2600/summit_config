#pragma once
#include "Session.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <atomic>
#include <cmath>

namespace summit {
// Local pitch reference for the simulator or optional computer monitoring.
// No device is opened until a note is played. The audio thread owns the voices.
class NoteMonitor final : private juce::AudioIODeviceCallback {
    std::unique_ptr<juce::AudioDeviceManager> device;
    std::array<std::atomic<int>,128> levels{};
    std::atomic<int> bend{8192}, modulation{0};
    double lfoPhase=0,lfoStep=0;
    struct Voice { double phase=0,step=0; float gain=0; };
    std::array<Voice,128> voices{};
    float ramp=.005f;
    void audioDeviceAboutToStart(juce::AudioIODevice* d) override {
        prepare(d->getCurrentSampleRate());
    }
    void prepare(double rate) {
        lfoPhase=0;
        lfoStep=juce::MathConstants<double>::twoPi*5.0/rate;
        ramp=float(1.0-std::exp(-1.0/(.005*rate)));
        for (int n=0;n<128;++n)
            voices[n]={0,juce::MathConstants<double>::twoPi*440.0*std::exp2((n-69)/12.0)/rate,0};
    }
    void audioDeviceStopped() override {}
    void audioDeviceIOCallbackWithContext(const float* const*,int,float* const* out,int channels,
                                           int frames,const juce::AudioIODeviceCallbackContext&) override {
        const auto ratio=std::exp2((bend.load(std::memory_order_relaxed)-8192)/(8192.*6.));
        const auto depth=.015*modulation.load(std::memory_order_relaxed)/127.;
        for (int c=0;c<channels;++c) if (out[c]) std::fill_n(out[c],frames,0.f);
        for (int n=0;n<128;++n) {
            auto& v=voices[n];
            const auto target=levels[n].load(std::memory_order_relaxed)*(.075f/127.f);
            if (!target && v.gain<.00001f) continue;
            for (int i=0;i<frames;++i) {
                v.gain+=ramp*(target-v.gain);
                const auto sample=float(std::sin(v.phase))*v.gain;
                v.phase+=v.step*ratio*(1.+depth*std::sin(lfoPhase+i*lfoStep));
                if (v.phase>juce::MathConstants<double>::twoPi) v.phase-=juce::MathConstants<double>::twoPi;
                for (int c=0;c<channels;++c) if (out[c]) out[c][i]+=sample;
            }
        }
        lfoPhase=std::fmod(lfoPhase+frames*lfoStep,juce::MathConstants<double>::twoPi);
        for (int c=0;c<channels;++c) if (out[c])
            for (int i=0;i<frames;++i) out[c][i]=juce::jlimit(-.4f,.4f,out[c][i]);
    }
public:
    // Exercise the real callback offline without opening an audio device.
    static bool checkPitch() {
        NoteMonitor monitor;
        monitor.prepare(48000);
        std::array<float,4800> samples{};
        float* output[]{samples.data()};
        monitor.levels[69]=100;
        monitor.audioDeviceIOCallbackWithContext(nullptr,0,output,1,int(samples.size()),{});
        int cycles=0;
        for (size_t i=1;i<samples.size();++i)
            if (samples[i-1]<=0 && samples[i]>0) ++cycles;
        if (cycles!=44 || *std::max_element(samples.begin(),samples.end())<.05f) return false;
        monitor.levels[69]=0;
        monitor.audioDeviceIOCallbackWithContext(nullptr,0,output,1,int(samples.size()),{});
        return std::all_of(samples.end()-480,samples.end(),[](float v){return std::abs(v)<.00001f;});
    }
    ~NoteMonitor() override { close(); }
    void close() {
        if (device) device->removeAudioCallback(this);
        device.reset();
        for (auto& level:levels) level=0;
    }
    juce::String update(const Session::Keys& notes,PerformanceState wheels) {
        bend.store(wheels.pitch,std::memory_order_relaxed);
        modulation.store(wheels.modulation,std::memory_order_relaxed);
        if (!device) {
            if (std::none_of(notes.begin(),notes.end(),[](Byte b){return b!=0;})) return {};
            device=std::make_unique<juce::AudioDeviceManager>();
            auto error=device->initialiseWithDefaultDevices(0,2);
            if (error.isNotEmpty()) return error;
            device->addAudioCallback(this);
        }
        for (int i=0;i<128;++i) levels[i].store(notes[i],std::memory_order_relaxed);
        return {};
    }
};
} // namespace summit
