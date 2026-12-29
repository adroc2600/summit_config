#pragma once
#include "Devices.h"
#include "Session.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>

namespace summit {
// Two ephemeral JUCE virtual ports, named uniquely for this process. Never fall
// back to a user endpoint, even if a physical Summit happens to be connected.
class CoreMidiLoopback final : private juce::Timer, private juce::MidiInputCallback {
    const juce::String tag = "SSCheck" + juce::Uuid().toString().substring(0,10);
    std::atomic<bool> arrived{false};
    std::atomic<int> patchBytes{0}, noteStage{0}, performanceStage{0};
    bool switching = false, sentFixture = false;
    std::unique_ptr<juce::MidiInput> receiver;
    std::unique_ptr<juce::MidiOutput> sender;
    Devices devices;
    Session session;
    int attempts = 0;
    bool started = false;
    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& msg) override {
        if (msg.isController() && msg.getChannel() == 1 && msg.getControllerNumber() == 79
            && msg.getControllerValue() == 42) { arrived = true; return; }
        if (msg.isPitchWheel() || (msg.isController() && (msg.getControllerNumber()==1 ||
            msg.getControllerNumber()==114 || msg.getControllerNumber()==115))) {
            constexpr Byte gestures[][3]{{0xe0,127,127},{0xb0,1,99},{0xb0,114,1},{0xb0,115,1},
                                        {0xe0,0,64},{0xb0,1,0},{0xb0,114,0},{0xb0,115,0}};
            const int i=performanceStage.load();
            if (i<0 || i>=8 || msg.getRawDataSize()!=3 ||
                !std::equal(msg.getRawData(),msg.getRawData()+3,gestures[i])) performanceStage=-1;
            else performanceStage=i+1;
            return;
        }
        if (msg.isNoteOnOrOff()) {
            static constexpr Byte notes[][3]{{0x90,60,96},{0x80,60,0}};
            const int stage=noteStage.load();
            if (stage<0 || stage>=2 || msg.getRawDataSize()!=3 ||
                !std::equal(msg.getRawData(),msg.getRawData()+3,notes[stage])) noteStage=-1;
            else noteStage=stage+1;
            return;
        }
        const int count=patchBytes.load();
        static constexpr Byte expected[]{0xb0,0,0,0xb0,32,3,0xc0,17,
            0xf0,0,0x20,0x29,1,0x11,1,0x33,0x40,0,0,0,0,0,0xf7,
            0xf0,0,0x20,0x29,1,0x11,1,0x33,0x42,0,0,0,0,0,0xf7};
        const auto size=msg.getRawDataSize();
        if (count<0 || count+size>int(std::size(expected)) || !std::equal(msg.getRawData(),msg.getRawData()+size,expected+count))
            patchBytes=-1;
        else patchBytes=count+size;
    }
    void finish(bool pass, const char* description) {
        stopTimer();
        std::cerr << description << std::endl;
        auto* app = juce::JUCEApplication::getInstance();
        app->setApplicationReturnValue(pass ? 0 : 1);
        app->quit();
    }
    void timerCallback() override {
        if (!sender || !receiver) return finish(false,"Could not create JUCE virtual ports");
        if (++attempts > 100) return finish(false, started ? "Loopback data timeout" : "Virtual port discovery timeout");
        if (!started) {
            juce::String in, out;
            for (const auto& endpoint : juce::MidiInput::getAvailableDevices())
                if (endpoint.name.contains(tag+"From")) in=endpoint.identifier;
            for (const auto& endpoint : juce::MidiOutput::getAvailableDevices())
                if (endpoint.name.contains(tag+"To")) out=endpoint.identifier;
            if (in.isEmpty() || out.isEmpty()) return;
            devices.select(in,out);
            devices.scan();
            if (!devices.inputOpen() || !devices.outputOpen() || devices.inputId != in || devices.outputId != out)
                return finish(false,"Virtual endpoints did not open by identifier");
            session.configure({},false,true,true,0);
            const auto play=[this](Note n){return devices.sendNote(n);};
            if (!session.playKey(Part::single,60,96,0,play)) return finish(false,"Could not play a key");
            session.releaseKey(1,play);
            sender->sendMessageNow(juce::MidiMessage::noteOn(1,67,juce::uint8(87)));
            auto perform=[this](Performance p){return devices.perform(p);};
            for (auto [kind,value]:{std::pair{Gesture::pitch,16383},{Gesture::modulation,99},
                                    {Gesture::animate1,1},{Gesture::animate2,1}})
                if (!session.perform(Part::single,kind,value,1,perform)) return finish(false,"Performance send failed");
            session.releasePerformance(2,perform);
            sender->sendMessageNow(juce::MidiMessage::pitchWheel(1,10450));
            sender->sendMessageNow(juce::MidiMessage::controllerEvent(1,1,73));
            session.enable(true);
            session.edit(Part::single,findParameter("filter_resonance"),42,1);
            session.tick(1,[this](const CC& cc) { return devices.send(cc); });
            for (auto cc : encode(findParameter("fm_osc3_1_manual_amount"),1,33))
                sender->sendMessageNow(juce::MidiMessage(cc.data(),int(cc.size())));
            started = true;
        }
        while (auto event=devices.pop()) {
            if (event->partial) session.partial(event->partial,event->time);
            else session.receive(event->bytes,event->time);
        }
        using namespace std::chrono;
        const auto now=duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
        if (noteStage<0) return finish(false,"Wrong note bytes or input echoed");
        if (performanceStage<0) return finish(false,"Wrong performance bytes or input echoed");
        const auto wheels=session.indicators(Part::single).wheels;
        if (!switching && arrived && noteStage==2 && performanceStage==8 &&
            wheels.pitch==10450 && wheels.modulation==73 && session.keys()[67]==87 &&
            session.get(Part::single,findParameter("fm_osc3_1_manual_amount")).live == 33) {
            session.enableAutoRead(true,now);
            session.enablePatches(true);
            switching=session.requestPatch({3,17},now);
            if (!switching) return finish(false,"Could not queue patch");
        }
        if (!switching) return;
        session.tick(now,[this](const CC& cc){return devices.send(cc);},
                     [this](const ProgramChange& pc){return devices.sendProgram(pc);},
                     [this](BufferMode mode){return devices.readCurrent(mode);});
        if (patchBytes<0) return finish(false,"Unexpected bank, program or read request data");
        const bool multi=session.routing.multi;
        if (!sentFixture && ((patchBytes==23 && session.sentSlot==PatchSlot{3,17}) ||
                             (multi && patchBytes==38))) {
            // Synthetic reply from the virtual instrument. Never route a capture to MIDI.
            Bytes response(multi ? 1039 : 527);
            constexpr Byte header[]{0xf0,0,0x20,0x29,1,0x11,1,0x33};
            std::copy(std::begin(header),std::end(header),response.begin());
            constexpr std::string_view name="Virtual sound   ";
            std::copy(name.begin(),name.end(),response.begin()+16);
            response[144]=82;
            response[160]=61;
            if (multi) {
                response[8]=2;
                std::copy(name.begin(),name.end(),response.begin()+411);
                std::copy(name.begin(),name.end(),response.begin()+528);
                response[672]=33;
            }
            response.back()=0xf7;
            sender->sendMessageNow(juce::MidiMessage(response.data(),int(response.size())));
            sentFixture=true;
        }
        if (!sentFixture || !session.hasCurrent()) return;
        const int attack=findParameter("amp_envelope_attack");
        if (!multi) {
            if (!session.activeSingle() || session.activeSingle()->name!="Virtual sound" ||
                session.get(Part::single,findParameter("filter_resonance")).value()!=82 ||
                session.get(Part::single,attack).value()!=61)
                return finish(false,"Invalid Single readback");
            session.configure({true,1,2,3},false,true,true,now);
            sentFixture=false;
            session.enableAutoRead(true,now);
        } else {
            finish(session.activeMulti() && session.get(Part::a,attack).value()==61 &&
                   session.get(Part::b,attack).value()==33,
                   "CoreMIDI loopback checked pitch, modulation, both Animate pads, notes, parameters, C017 and both current patch requests and responses");
        }
    }
public:
    CoreMidiLoopback() {
        receiver = juce::MidiInput::createNewDevice(tag+"To",this);
        sender = juce::MidiOutput::createNewDevice(tag+"From");
        if (receiver) receiver->start();
        startTimer(40);
    }
    ~CoreMidiLoopback() override {
        stopTimer();
        if (receiver) receiver->stop();
    }
};
}
