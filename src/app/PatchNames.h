#pragma once
#include "Session.h"
#include <juce_core/juce_core.h>
#include <future>

namespace summit {
// A lookup for a known program location, never a device readback.
class PatchNames {
public:
    explicit PatchNames(juce::File directory);
    juce::String lookup(bool multi, PatchSlot slot) const;
    bool custom(bool multi, PatchSlot slot) const;
    bool label(bool multi, PatchSlot slot, juce::String name);
    bool hasFactory() const { return !factory[0].isEmpty(); }
    bool loading() const { return download.valid(); }
    void fetch();
    juce::String poll();
    static bool test(const juce::File& scratch);

private:
    using Names = std::array<juce::String, 1024>;
    static std::optional<Names> parse(const juce::String& json);
    static void read(const juce::File&, Names&, bool allowEmpty);
    static bool write(const juce::File&, const Names&);
    juce::File folder;
    Names labels, factory;
    std::future<std::optional<Names>> download;
};
}
