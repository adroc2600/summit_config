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
    std::atomic<int> initFrames{0};
    bool sentChannels=false;
    std::atomic<int> panelStage{0}, patchBytes{0}, noteStage{0}, performanceStage{0};
    bool switching = false, sentFixture = false, panelQueued=false, returned=false;
    std::unique_ptr<juce::MidiInput> receiver;
    std::unique_ptr<juce::MidiOutput> sender;
    Devices devices;
    Session session;
    int attempts = 0;
    bool started = false, backToSingle=false, shared=false, initialising=false;
    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& msg) override {
        if (msg.isController() && msg.getChannel() == 1 && msg.getControllerNumber() == 79
            && msg.getControllerValue() == 42) { arrived = true; return; }
        if (msg.isPitchWheel() || (msg.isController() && (msg.getControllerNumber()==1 ||
            msg.getControllerNumber()==114 || msg.getControllerNumber()==115))) {
            constexpr Byte gestures[][3]{{0xe0,127,127},{0xb0,1,99},{0xb0,114,127},{0xb0,115,127},
                                        {0xe0,0,64},{0xb0,1,0},{0xb0,114,0},{0xb0,115,0},
                                        {0xb1,114,127},{0xb1,114,0},{0xb2,115,127},{0xb2,115,0}};
            const int i=performanceStage.load();
            if (i<0 || i>=int(std::size(gestures)) || msg.getRawDataSize()!=3 ||
                !std::equal(msg.getRawData(),msg.getRawData()+3,gestures[i])) performanceStage=-1;
            else performanceStage=i+1;
            return;
        }
        if (msg.isNoteOnOrOff()) {
            static constexpr Byte notes[][3]{{0x90,60,96},{0x80,60,0},{0x90,67,102},{0x80,67,0}};
            const int stage=noteStage.load();
            if (stage<0 || stage>=int(std::size(notes)) || msg.getRawDataSize()!=3 ||
                !std::equal(msg.getRawData(),msg.getRawData()+3,notes[stage])) noteStage=-1;
            else noteStage=stage+1;
            return;
        }
        if (msg.isController() && msg.getControllerNumber()!=0 && msg.getControllerNumber()!=32) {
            static constexpr Byte buttons[][3]{
                {0xb0,99,0},{0xb0,98,14},{0xb0,6,2}, {0xb0,3,65},
                {0xb0,99,0},{0xb0,98,16},{0xb0,6,1},
                {0xb0,99,0},{0xb0,98,69},{0xb0,6,3},
                {0xb0,99,0},{0xb0,98,111},{0xb0,6,2},
                {0xb0,99,25},{0xb0,98,12},{0xb0,6,2},
                {0xb0,99,25},{0xb0,98,16},{0xb0,6,1},
                {0xb0,99,25},{0xb0,98,20},{0xb0,6,2},
                {0xb0,99,25},{0xb0,98,27},{0xb0,6,1},
                {0xb0,99,25},{0xb0,98,28},{0xb0,6,1},
                {0xb0,99,25},{0xb0,98,29},{0xb0,6,1},
                {0xb0,99,25},{0xb0,98,24},{0xb0,6,1},
                {0xb0,99,25},{0xb0,98,0},{0xb0,6,2},
                {0xb0,99,25},{0xb0,98,3},{0xb0,6,3},
                {0xb0,99,25},{0xb0,98,25},{0xb0,6,1},
                {0xb0,99,25},{0xb0,98,26},{0xb0,6,1},
                {0xb0,99,0},{0xb0,98,9},{0xb0,6,82},
                {0xb0,29,77},{0xb0,61,127}, {0xb0,14,64},{0xb0,46,0},
                {0xb0,24,10},{0xb0,56,127}, {0xb0,30,99},{0xb0,62,0},
                {0xb0,99,62},{0xb0,98,0},{0xb0,6,1},
                {0xb1,99,62},{0xb1,98,0},{0xb1,6,0},
                {0xb2,99,62},{0xb2,98,0},{0xb2,6,0},
                {0xb0,99,62},{0xb0,98,0},{0xb0,6,2},
                {0xb0,99,62},{0xb0,98,0},{0xb0,6,6},
                {0xb0,99,0},{0xb0,98,125},{0xb0,6,15},
                {0xb0,99,62},{0xb0,98,0},{0xb0,6,9},
                {0xb0,99,25},{0xb0,98,8},{0xb0,6,3},
                {0xb0,99,62},{0xb0,98,0},{0xb0,6,0}
            };
            const int i=panelStage.load();
            if (i<0 || i>=int(std::size(buttons)) || msg.getRawDataSize()!=3 ||
                !std::equal(msg.getRawData(),msg.getRawData()+3,buttons[i])) panelStage=-1;
            else panelStage=i+1;
            return;
        }
        if (msg.getRawDataSize()==527 && std::equal(singleInitFrame.begin(),singleInitFrame.end(),msg.getRawData())) {
            ++initFrames;
            return;
        }
        const int count=patchBytes.load();
        static constexpr Byte expected[]{0xb0,0,0,0xb0,32,3,0xc0,17,
            0xf0,0,0x20,0x29,1,0x11,1,0x33,0x40,0,0,0,0,0,0xf7,
            0xb0,0,0,0xb0,32,2,0xc0,8,
            0xf0,0,0x20,0x29,1,0x11,1,0x33,0x42,0,0,0,0,0,0xf7,
            0xf0,0,0x20,0x29,1,0x11,1,0x33,0x40,0,0,0,0,0,0xf7,
            0xf0,0,0x20,0x29,1,0x11,1,0x33,0x44,0,0,0,0,0,0xf7,
            0xf0,0,0x20,0x29,1,0x11,1,0x33,0x40,0,0,0,0,0,0xf7,
            0xf0,0,0x20,0x29,1,0x11,1,0x33,0x40,0,0,0,0,0,0xf7};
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
        if (++attempts > 140) return finish(false, started ? "Loopback data timeout" : "Virtual port discovery timeout");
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
        if (panelStage<0) return finish(false,"Unexpected panel output or inbound echo");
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
        if (shared && multi) {
            if (!sentChannels && patchBytes==76) {
                Bytes settings(527);
                constexpr Byte prefix[]{0xf0,0,0x20,0x29,1,0x11,1,0x33,4};
                std::copy(std::begin(prefix),std::end(prefix),settings.begin());
                settings[57]=1;
                settings[58]=2;
                settings.back()=0xf7;
                sender->sendMessageNow(juce::MidiMessage(settings.data(),int(settings.size())));
                sentChannels=true;
            }
            if (session.channelStatus()==ChannelRead::received &&
                !session.switchMode(Part::b,false,now,[this](CC cc){return devices.send(cc);}))
                return finish(false,"Could not request Single after matching channels");
            return;
        }
        if (!sentFixture && ((patchBytes==23 && session.sentSlot==PatchSlot{3,17}) ||
                             (backToSingle && !shared && !multi && panelStage==63 && patchBytes==61) ||
                             (shared && !multi && panelStage==(initialising?84:66) && patchBytes==(initialising?106:91)) ||
                             (multi && panelStage==60 && patchBytes==46 && session.sentSlot==PatchSlot{2,8}))) {
            // Synthetic reply from the virtual instrument. Never route a capture to MIDI.
            Bytes response(multi ? 1039 : 527);
            constexpr Byte header[]{0xf0,0,0x20,0x29,1,0x11,1,0x33};
            std::copy(std::begin(header),std::end(header),response.begin());
            const std::string_view name=initialising ? "Init Patch      " : "Virtual sound   ";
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
            if (initialising) {
                response.assign(singleInitFrame.begin(),singleInitFrame.end());
                response[395]=100;
            }
            sender->sendMessageNow(juce::MidiMessage(response.data(),int(response.size())));
            sentFixture=true;
        }
        if (!sentFixture || !session.hasCurrent()) return;
        const int attack=findParameter("amp_envelope_attack");
        if (!multi) {
            if (!session.activeSingle() || session.activeSingle()->name!=(initialising ? "Init Patch" : "Virtual sound") ||
                (!initialising && (session.get(Part::single,findParameter("filter_resonance")).value()!=82 ||
                session.get(Part::single,attack).value()!=61)))
                return finish(false,"Invalid Single readback");
            if (backToSingle) {
                if (!initialising && session.singleCheck()!=SingleCheck::bufferOnly)
                    return finish(false,"Inactive buffers must not confirm the hardware mode");
                if (!shared) {
                    shared=true;
                    session.configure({true,1,1,1},false,true,true,now);
                    session.enable(true);
                    session.enableAutoRead(true,now);
                    auto send=[this](CC cc){return devices.send(cc);};
                    if (session.switchMode(Part::b,false,now,send) || !session.routing.multi)
                        return finish(false,"Global cannot address a Multi part");
                    if (!session.requestChannels()) return finish(false,"Failed to request channels");
                    sentFixture=false;
                    return;
                }
                if (!initialising) {
                    auto send=[this](CC cc){return devices.send(cc);};
                    if (panelStage==66) {
                        if (!session.selectScreen(Part::single,"Osc",now,send) ||
                            !session.selectMatrixPage(Part::single,findParameter("mod_matrix_selection"),15,now,send))
                            return finish(false,"Main matrix page failed");
                        return;
                    }
                    if (panelStage==75) {
                        if (!session.selectMatrixPage(Part::single,findParameter("fx_mod_matrix_selection"),3,now,send))
                            return finish(false,"FX matrix page failed");
                        return;
                    }
                    if (panelStage!=81) return;
                    initialising=true;
                    if (!session.selectScreen(Part::single,"Single",now,send))
                        return finish(false,"Menu selection failed");
                    session.enablePatches(true);
                    if (!session.initialiseSingle(now,[this]{return devices.initialiseSingle();}))
                        return finish(false,"Could not submit Single Init");
                    sentFixture=false;
                    return;
                }
                finish(noteStage==4 && performanceStage==12 && panelStage==84 && patchBytes==106 && initFrames==1 &&
                       session.initCheck()==InitCheck::matched,
                       "CoreMIDI loopback checked Single C017, Multi B008, Global Multi notes, both part Animate pads, pitch, modulation, panel and paired knobs, both current replies, channel detection, separate-channel Single return, shared-channel guard, Mod and FX Mod pages, menus and temporary Single Init readback");
                return;
            }
            if (!panelQueued) {
                for (auto [key,raw]:{std::pair{"oscillator_1_wave",2},{"oscillator_1_range",65},
                                     {"oscillator_1_shape_source",1},{"lfo_1_wave",3},{"chorus_type",2},
                                     {"fm_osc3_1_source",2},{"fm_osc1_2_source",1},{"fm_osc2_3_source",2},
                                     {"amp_envelope_loop",1},{"mod_envelope_1_loop",1},{"mod_envelope_2_loop",1},
                                     {"lfo_3_4_select",1},{"lfo_3_wave",2},{"lfo_4_wave",3},
                                     {"lfo_3_sync",1},{"lfo_4_sync",1},{"osc_common_diverge",82},
                                     {"filter_frequency",155},{"oscillator_1_coarse",128},
                                     {"mixer_osc2",21},{"lfo_1_rate",198}})
                    if (!session.edit(Part::single,findParameter(key),raw,now))
                        return finish(false,"Panel edits blocked after patch change");
                panelQueued=true;
                return;
            }
            if (panelStage!=57) return;
            if (!returned) {
                // The virtual instrument picks *different* settings. Check that input
                // supersedes the unconfirmed edit, with no feedback to the port.
                for (auto cc:{CC{0xb0,99,0},{0xb0,98,14},{0xb0,6,3},{0xb0,3,64},
                              {0xb0,99,0},{0xb0,98,16},{0xb0,6,2},
                              {0xb0,99,0},{0xb0,98,69},{0xb0,6,1},
                              {0xb0,99,0},{0xb0,98,111},{0xb0,6,0},
                              {0xb0,99,25},{0xb0,98,12},{0xb0,6,1},
                              {0xb0,99,25},{0xb0,98,16},{0xb0,6,2},
                              {0xb0,99,25},{0xb0,98,20},{0xb0,6,1},
                              {0xb0,99,25},{0xb0,98,27},{0xb0,6,0},
                              {0xb0,99,25},{0xb0,98,28},{0xb0,6,0},
                              {0xb0,99,25},{0xb0,98,29},{0xb0,6,0},
                              {0xb0,99,25},{0xb0,98,24},{0xb0,6,0},
                              {0xb0,99,25},{0xb0,98,0},{0xb0,6,3},
                              {0xb0,99,25},{0xb0,98,3},{0xb0,6,2},
                              {0xb0,99,25},{0xb0,98,25},{0xb0,6,0},
                              {0xb0,99,25},{0xb0,98,26},{0xb0,6,0},
                              {0xb0,99,0},{0xb0,98,9},{0xb0,6,53},
                              {0xb0,29,42},{0xb0,61,64}, {0xb0,14,62},{0xb0,46,127},
                              {0xb0,24,51},{0xb0,56,0}, {0xb0,30,23},{0xb0,62,64}})
                    sender->sendMessageNow(juce::MidiMessage(cc.data(),int(cc.size())));
                returned=true;
                return;
            }
            const auto panel=session.indicators(Part::single);
            if (panel.pending || panel.wave[0]!=3 || panel.range[0]!=64 || panel.shapeSource[0]!=2 ||
                panel.lfoType[0]!=1 || panel.chorus!=0 || panel.fmSource!=std::array{1,2,1} ||
                panel.loop!=std::array{0,0,0} || session.showingLfo4(Part::single) ||
                panel.lfoType[2]!=3 || panel.lfoType[3]!=2 || panel.lfoSync[2] || panel.lfoSync[3] ||
                session.get(Part::single,findParameter("osc_common_diverge")).live!=53 ||
                session.get(Part::single,findParameter("filter_frequency")).live!=85 ||
                session.get(Part::single,findParameter("oscillator_1_coarse")).live!=125 ||
                session.get(Part::single,findParameter("mixer_osc2")).live!=102 ||
                session.get(Part::single,findParameter("lfo_1_rate")).live!=47) return;
            if (!session.switchMode(Part::single,true,now,[this](auto cc){return devices.send(cc);}))
                return finish(false,"Could not switch to Multi");
            session.enablePatches(true);
            if (!session.requestPatch({2,8},now)) return finish(false,"Could not queue Multi B008");
            sentFixture=false;
        } else {
            if (!session.activeMulti() || session.get(Part::a,attack).value()!=61 ||
                session.get(Part::b,attack).value()!=33)
                return finish(false,"Invalid Multi readback");
            auto play=[this](Note n){return devices.sendNote(n);};
            if (!session.playKey(Part::b,67,102,now,play) ||
                session.voiceActivity(Part::b)!=std::array{1,1}) return finish(false,"Multi note failed");
            session.releaseKey(now,play);
            auto pad=[this](Performance p){return devices.perform(p);};
            for (auto side:{Part::a,Part::b}) {
                const auto gesture=side==Part::a ? Gesture::animate1 : Gesture::animate2;
                if (!session.perform(side,gesture,1,now,pad) || !session.perform(side,gesture,0,now,pad))
                    return finish(false,"Multi Animate failed");
            }
            if (!session.switchMode(Part::a,false,now,[this](CC cc){return devices.send(cc);}))
                return finish(false,"Could not return to Single on part A");
            backToSingle=true;
            sentFixture=false;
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
