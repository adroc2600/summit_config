#pragma once
#include "Devices.h"
#include "Session.h"
#include <algorithm>
#include <atomic>
#include <iostream>

namespace summit {
// Two ephemeral JUCE virtual ports, named uniquely for this process. Never fall
// back to a user endpoint, even if a physical Summit happens to be connected.
class CoreMidiLoopback final : private juce::Timer, private juce::MidiInputCallback {
    const juce::String tag = "SSCheck" + juce::Uuid().toString().substring(0,10);
    std::atomic<bool> arrived{false};
    std::atomic<int> patchBytes{0};
    bool switching = false;
    std::unique_ptr<juce::MidiInput> receiver;
    std::unique_ptr<juce::MidiOutput> sender;
    Devices devices;
    Session session;
    int attempts = 0;
    bool started = false;
    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& msg) override {
        if (msg.isController() && msg.getChannel() == 1 && msg.getControllerNumber() == 79
            && msg.getControllerValue() == 42) { arrived = true; return; }
        const int count=patchBytes.load();
        static constexpr Byte expected[]{0xb0,0,0,0xb0,32,3,0xc0,17};
        const auto size=msg.getRawDataSize();
        if (count<0 || count+size>8 || !std::equal(msg.getRawData(),msg.getRawData()+size,expected+count))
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
            session.enable(true);
            session.edit(Part::single,findParameter("filter_resonance"),42,1);
            session.tick(1,[this](const CC& cc) { return devices.send(cc); });
            for (auto cc : encode(findParameter("fm_osc3_1_manual_amount"),1,33))
                sender->sendMessageNow(juce::MidiMessage(cc.data(),int(cc.size())));
            started = true;
        }
        while (auto event=devices.pop()) session.receive(event->bytes,event->time);
        if (!switching && arrived && session.get(Part::single,findParameter("fm_osc3_1_manual_amount")).live == 33) {
            session.enablePatches(true);
            switching=session.requestPatch({3,17},attempts*40);
            if (!switching) return finish(false,"Could not queue patch");
        }
        if (!switching) return;
        session.tick(attempts*40,[this](const CC& cc){return devices.send(cc);},
                     [this](const ProgramChange& pc){return devices.sendProgram(pc);});
        if (patchBytes<0) return finish(false,"Unexpected bank or program data");
        if (patchBytes==8 && session.sentSlot==PatchSlot{3,17})
            finish(true,"CoreMIDI loopback passed for parameters and patch C017 on temporary virtual ports");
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
