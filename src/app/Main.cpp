#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#if SUMMIT_CHECKS
#include "CoreMidiLoopback.h"
#endif

namespace summit {
std::unique_ptr<juce::Component> createStudio();
bool renderSmokeTest(const juce::File&);

class Window final : public juce::DocumentWindow {
public:
    Window() : DocumentWindow("Summit Studio " SUMMIT_VERSION, juce::Colour(0xff11141b), allButtons) {
        setUsingNativeTitleBar(true);
        setResizable(true, false);
        setResizeLimits(980, 660, 2600, 1600);
        setContentOwned(createStudio().release(), true);
        centreWithSize(getWidth(), getHeight());
        setVisible(true);
    }
    void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
};

class App final : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return "Summit Studio"; }
    const juce::String getApplicationVersion() override { return SUMMIT_VERSION; }
    bool moreThanOneInstanceAllowed() override {
        const auto args = getCommandLineParameterArray();
        return args.contains("--smoke-test") || args.contains("--test-midi");
    }
    void initialise(const juce::String&) override {
        const auto args = getCommandLineParameterArray();
#if SUMMIT_CHECKS
        if (args.size() == 1 && args[0] == "--test-midi") {
            loopback = std::make_unique<CoreMidiLoopback>();
            return;
        }
#endif
        if (args.size() == 2 && args[0] == "--smoke-test") {
            setApplicationReturnValue(renderSmokeTest(juce::File(args[1])) ? 0 : 1);
            quit();
            return;
        }
        window = std::make_unique<Window>();
    }
    void shutdown() override {
#if SUMMIT_CHECKS
        loopback.reset();
#endif
        window.reset();
    }
private:
    std::unique_ptr<Window> window;
#if SUMMIT_CHECKS
    std::unique_ptr<CoreMidiLoopback> loopback;
#endif
};
}
START_JUCE_APPLICATION(summit::App)
