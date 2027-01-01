#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include "Midi.h"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace summit {

enum class BufferMode;

struct Packet {
    std::vector<std::uint8_t> bytes;
    int partial = 0;
    std::int64_t time = 0;
};

// Public methods run on the message thread. MIDI callbacks only enqueue data.
class Devices final : private juce::MidiInputCallback {
public:
    Devices();
    ~Devices() override;

    juce::Array<juce::MidiDeviceInfo> inputs, outputs;
    juce::String inputId, outputId;

    bool scan();
    void select(juce::String inputIdentifier, juce::String outputIdentifier);
    void close();
    bool inputOpen() const { return input != nullptr; }
    bool outputOpen() const { return output != nullptr; }
    bool summitPair() const;
    bool readCurrent(BufferMode);
    bool initialiseSingle();
    bool sendNote(Note);
    bool perform(Performance);
    bool sendProgram(const std::array<std::uint8_t, 2>&);
    bool send(const std::array<std::uint8_t, 3>& cc);

    std::optional<Packet> pop();
    unsigned takeDropped();
    void discardQueued();

private:
    struct Queue;
    std::unique_ptr<Queue> queue;
    std::unique_ptr<juce::MidiInput> input;
    std::unique_ptr<juce::MidiOutput> output;
    std::optional<juce::MidiDeviceListConnection> notifications;
    bool portsChanged = false;
    bool selected = false;
    std::array<std::optional<Note>,16> playing{};
    std::array<std::optional<Performance>,4> gestures{};

    void updateConnections();
    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage&) override;
    void handlePartialSysexMessage(juce::MidiInput*, const juce::uint8*, int, double) override;
};
} // namespace summit
