#include "Devices.h"
#include "Capture.h"
#include "Patch.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <utility>

namespace summit {
namespace {
using Endpoints = juce::Array<juce::MidiDeviceInfo>;

juce::String uniqueSummit(const Endpoints& devices) {
    juce::String result;
    for (const auto& info : devices) {
        if (!info.name.containsWholeWordIgnoreCase("Summit"))
            continue;
        if (result.isNotEmpty())
            return {};
        result = info.identifier;
    }
    return result;
}

bool available(const Endpoints& devices, const juce::String& id) {
    return id.isNotEmpty() && std::any_of(devices.begin(), devices.end(),
        [&](const auto& info) { return info.identifier == id; });
}
} // namespace

// One active JUCE input serialises its callbacks. Publish the bytes before their
// descriptor and consume them in the same order. No callback allocates or waits.
struct Devices::Queue {
    struct Entry {
        int size, partial;
        std::int64_t time;
    };
    static constexpr int maxBytes = static_cast<int>(Capture::maxFrameBytes);
    // AbstractFifo reserves one element to distinguish full and empty.
    static constexpr int slots = 2048 + 1;
    static constexpr int capacity = 4 * maxBytes + 1;
    juce::AbstractFifo events{slots}, payload{capacity};
    std::array<Entry, slots> entries{};
    std::array<std::uint8_t, capacity> storage{};
    std::atomic<unsigned> dropped{0};

    void push(const std::uint8_t* data, int size, int partial) noexcept {
        using namespace std::chrono;
        const auto time = duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
        if (size < 0 || size > maxBytes || partial > maxBytes || (size == 0 && partial <= 0)
            || events.getFreeSpace() == 0 || payload.getFreeSpace() < size) {
            ++dropped;
            return;
        }
        if (size > 0) {
            const auto block = payload.write(size);
            std::memcpy(storage.data() + block.startIndex1, data, block.blockSize1);
            if (block.blockSize2)
                std::memcpy(storage.data() + block.startIndex2, data + block.blockSize1, block.blockSize2);
        }
        const auto event = events.write(1);
        entries[event.startIndex1] = {size, partial, time};
    }

    std::optional<Packet> pop() {
        const auto event = events.read(1);
        if (!event.blockSize1)
            return {};
        const auto& entry = entries[event.startIndex1];
        Packet packet{{}, entry.partial, entry.time};
        if (entry.size > 0) {
            packet.bytes.resize(static_cast<std::size_t>(entry.size));
            const auto block = payload.read(entry.size);
            std::memcpy(packet.bytes.data(), storage.data() + block.startIndex1, block.blockSize1);
            if (block.blockSize2)
                std::memcpy(packet.bytes.data() + block.blockSize1, storage.data() + block.startIndex2,
                            block.blockSize2);
        }
        return packet;
    }

    // Only reset while the input is stopped.
    unsigned clear() {
        const auto discarded = dropped.exchange(0) + static_cast<unsigned>(events.getNumReady());
        events.reset();
        payload.reset();
        return discarded;
    }
};

Devices::Devices() : queue(std::make_unique<Queue>()) {}
Devices::~Devices() { close(); }

bool Devices::scan() {
    const bool hadInput = inputOpen(), hadOutput = outputOpen();
    auto newInputs = juce::MidiInput::getAvailableDevices();
    auto newOutputs = juce::MidiOutput::getAvailableDevices();
    const bool changed = portsChanged || newInputs != inputs || newOutputs != outputs;
    // A disconnect/reconnect between polls may leave the same list and stale handles.
    if (changed)
        close();
    inputs = std::move(newInputs);
    outputs = std::move(newOutputs);
    if (!selected) {
        const auto in = uniqueSummit(inputs), out = uniqueSummit(outputs);
        if (in.isNotEmpty() && out.isNotEmpty()) {
            inputId = in;
            outputId = out;
        }
    }
    updateConnections();
    return changed || hadInput != inputOpen() || hadOutput != outputOpen();
}

void Devices::select(juce::String inputIdentifier, juce::String outputIdentifier) {
    close();
    selected = true; // An explicit "None" selection also suppresses name-based matching.
    inputId = std::move(inputIdentifier);
    outputId = std::move(outputIdentifier);
    updateConnections();
}

void Devices::updateConnections() {
    if (!notifications)
        notifications.emplace(juce::MidiDeviceListConnection::make([this] { portsChanged = true; }));
    if (!input && available(inputs, inputId)) {
        input = juce::MidiInput::openDevice(inputId, this);
        if (input)
            input->start();
    }
    if (!output && available(outputs, outputId))
        output = juce::MidiOutput::openDevice(outputId);
}

void Devices::close() {
    for (auto& note:playing) if (note) sendNote({note->channel,note->number,0});
    playing={};
    for (auto& item:gestures) if (item) {
        perform({item->kind,item->channel,item->neutral()});
        item.reset();
    }
    notifications.reset();
    portsChanged = false;
    if (input)
        input->stop();
    input.reset();
    output.reset();
    queue->clear();
}

bool Devices::summitPair() const {
    const auto named=[](const Endpoints& endpoints,const juce::String& id) {
        return std::any_of(endpoints.begin(),endpoints.end(),[&](const auto& port) {
            return port.identifier==id && port.name.containsWholeWordIgnoreCase("Summit");
        });
    };
    return named(inputs,inputId) && named(outputs,outputId);
}

bool Devices::readCurrent(BufferMode mode) {
    if (!input || !output || portsChanged || queue->dropped.load()) return false;
    const auto request=currentRequest(mode);
    output->sendMessageNow(juce::MidiMessage(request.data(),int(request.size()),0.0));
    return true;
}

bool Devices::initialiseSingle() {
    if (!input || !output || portsChanged || queue->dropped.load()) return false;
    output->sendMessageNow(juce::MidiMessage(singleInitFrame.data(),int(singleInitFrame.size()),0.0));
    return true;
}

bool Devices::send(const std::array<std::uint8_t, 3>& cc) {
    if (!output || portsChanged || queue->dropped.load() || (cc[0] & 0xF0) != 0xB0
        || cc[1] > 127 || cc[2] > 127)
        return false;
    output->sendMessageNow(juce::MidiMessage(cc.data(), 3, 0.0));
    return true; // JUCE submission only. No delivery acknowledgement.
}

bool Devices::perform(Performance event) {
    if (!output || !event.valid()) return false;
    auto& active=gestures[int(event.kind)];
    if (active && active->channel!=event.channel) return false;
    const bool reset=event.value==event.neutral();
    if ((!reset || !active) && (!input || portsChanged || queue->dropped.load())) return false;
    const auto data=event.bytes();
    if (data[0]<0x80) return false;
    output->sendMessageNow(juce::MidiMessage(data.data(),3,0.0));
    if (reset) active.reset();
    else active=event;
    return true;
}

bool Devices::sendNote(Note note) {
    if (!output || !note.valid()) return false;
    auto& active=playing[note.channel-1];
    if (note.velocity) {
        if (!input || portsChanged || queue->dropped.load() || active) return false;
        active=note;
    } else {
        // Always allow cleanup of the exact key we started on this output.
        if (!active || note.number!=active->number) return false;
        active.reset();
    }
    const auto bytes=note.bytes();
    output->sendMessageNow(juce::MidiMessage(bytes.data(),int(bytes.size()),0.0));
    return true;
}

bool Devices::sendProgram(const std::array<std::uint8_t, 2>& pc) {
    if (!input || !output || portsChanged || queue->dropped.load()
        || (pc[0] & 0xf0) != 0xc0 || pc[1] > 127) return false;
    output->sendMessageNow(juce::MidiMessage(pc.data(), 2, 0.0));
    return true;
}

void Devices::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message) {
    queue->push(message.getRawData(), message.getRawDataSize(), 0);
}

void Devices::handlePartialSysexMessage(juce::MidiInput*, const juce::uint8*, int count, double) {
    queue->push(nullptr, 0, count);
}

std::optional<Packet> Devices::pop() {
    if (portsChanged || queue->dropped.load())
        return {};
    return queue->pop();
}

unsigned Devices::takeDropped() {
    if (queue->dropped.load() == 0)
        return 0;
    // Selector state and queued edits are now unsafe. Discard the whole backlog.
    if (input)
        input->stop();
    const auto count = queue->clear();
    if (input)
        input->start();
    return count;
}

void Devices::discardQueued() {
    if (input)
        input->stop();
    queue->clear();
    if (input)
        input->start();
}

} // namespace summit
