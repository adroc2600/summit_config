# Summit Studio

Native macOS and Windows 11 x64 proof of concept for controlling a Novation Summit over USB MIDI. Version 0.9.10 reads Single and Multi patches automatically, shows button settings and modulation routes, and lets you play from the on-screen keyboard. The app opens in USB MIDI. Single Initialise replaces the temporary sound only. The app cannot overwrite saved programs.

## Try the development build

**Windows 11 x64** — Close any running copy. In a Visual Studio 2026 Developer Command Prompt, run `Launch.cmd 2026` from the repository. Check for **Summit Studio 0.9.10** in the title bar. See the [Windows build notes](docs/WINDOWS.md) for prerequisites and Visual Studio 2022. Version 0.9.10 is a source update. Older portable ZIP files do not contain it.

**macOS** — Open `dist/Summit Studio.app` or double-click **Launch.command**. A clean archive is also built at `dist/Summit Studio.zip`.

Choose **Panel only** for a full-instrument view or use the **Full Summit** menu to enlarge a section. The filter, three envelopes and four LFOs are below the keyboard. For an offline tour, choose **Settings → Source → Offline simulator**. For hardware, set the Summit to **Local On** and **CC/NRPN Rec+Tran**. Match the mode and channels in **Settings**. The app connects to a unique Summit input and output. Check both ports. With an open Summit-named pair the header shows **USB edits on**. Click it to turn parameter output off. For other interfaces enable parameter output in Settings after verifying the destination. See the [user guide](USER_GUIDE.md).

**Editing the panel** — Click the button, label or lamp to set a switch. In Osc, Env, LFO, Arp/Clock, Voice and FX, click a page number beside the enlarged display, then click a row. The app follows incoming parameter changes. To move the physical display, use the Summit’s own Page buttons. The encoder shows the selected value. Use **Value −/+** or drag the encoder to change it. On the patch screen, dragging previews a patch or bank until release. Save unsaved edits before switching. The 60 [supplementary mappings](research/MIDI_INVENTORY.md) include FM Source, Loop and global LFO controls. They need hardware checks. The app follows supported MIDI changes. The top menu buttons follow the Summit 2.2 section selector.

**Random** — On Front Panel, click **Random** beside **Patch +** to vary up to 29 controls in the selected sound. In Multi, only the selected part changes. **Undo** brings back the previous variation when the original readings are known. The slot and name stay the same. Use Save on the Summit to keep the result. See [Random and Undo](USER_GUIDE.md#random-and-undo).

**Changing patches** — Save any edits you want to keep. Set the Summit’s **Bank/Patch** to **Rec+Tran**, check both USB ports, and match the Single/Multi mode and Global channel. On **Front Panel** choose a bank and program, then click **Load**. **Patch −/+** on the toolbar and panel switches immediately, even after edits. The first **Load** still asks for confirmation. **Lock patches** blocks both actions until you click **Unlock**.

**Multi and Single** — On Summit firmware 2.2, set **Globl Chan 1**, **PartA Chan 2**, **PartB Chan 3** on **Settings → MIDI CHANNEL (4/33)**. Enable **CC/NRPN → Rec+Tran** on page 6. With Auto-read enabled the app reads channels from Summit USB. **Settings → Read channels** checks again. Save edits first. With parameter output enabled, click **Multi** or **Single** once to switch both the app and instrument. Both buttons act immediately. If all three channels are 1, Global takes priority and the Summit ignores the return message. Press **Single** on the instrument or separate the channels. A sound readback can come from the inactive buffer. Check the mode on the instrument.

**If Single is blocked** — Set the channels on the instrument itself. Use **Read channels** in the app and look for **Summit reported   A 2   B 3   Global 1**. The channel menus in the app only change local routing. **Settings → Copy status** copies a short report without note data or patch names.

**Menu buttons** — With USB edits enabled, the nine buttons from **Osc** through **Settings** select the corresponding Summit section. Press one again to return home. Incoming menu selections update the app. Use **Page** in **Mod** or **FX Mod**, pick a matrix field in **Menus**, or select a slot in **Mod Map** to request the slot on the Summit. In Multi, select the same part on both devices. For Osc, Env and other ordinary menus, use Page separately on each device. The app remembers the last page you browsed in each of those sections. See the [firmware tests](reports/VERIFICATION.md).

**Patch names** — All 1,024 Single and Multi titles load automatically at startup from a built-in copy of [Novation’s published patch list](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix). The app checks Novation for a newer list over HTTPS once per launch. It keeps the cached or built-in titles if offline. The toolbar and OLED show the name when a slot is known. Overwritten slots can differ. Click the title to give a slot a local label. Program Change carries no name. The simulator uses generated names.

**Populate the panel** — In **Settings**, choose **USB MIDI** and match the Summit’s **Single** or **Multi** mode. With both Summit ports open, **Auto-read patches on USB** requests the sound on connection and on each patch change. After a successful read, idle checks also catch silent changes such as a hardware reset. A valid reply can fill 55 controls and both modulation envelopes per part. In Multi, select A or B to view its settings. Master Volume shows **HW**. [Novation’s MIDI specifications](https://novationmusic.com/products/summit) exclude the volume knob. A purple **M** is available in the offline simulator only. For passive monitoring, clear **Auto-read patches on USB** and **Enable edits on Summit USB** before connecting. Avoid performance gestures and patch selection. For other port names, verify the ports and enable Auto-read explicitly. If there is no reply, click **Retry read**, send **PCurrent** or **Mcurrent** from the Summit Backup menu or use **Import .syx**. Click **Osc**, **Env**, **LFO** or **Mod** on the on-screen panel to browse the four-line display. **Menus** searches all 314 entries.

**Edit a switch** — Click Wave, Range, Shape Source or LFO 1/2 Type to cycle. Click a lamp or printed option to select it directly. Larger choices appear under the panel. The lamps and display follow incoming settings for the selected part. Patch changes clear old edits and retain the USB edits setting. Use **Read patch** to refresh the current settings if the instrument does not transmit a change.

**Initialise** — In Single, confirm to load Novation’s Init Patch into temporary memory. This discards unsaved edits without using Bank D. Auto-read checks the returned name and mapped values. In Multi the confirmed action still loads both parts from a Bank D Init program, usually D127. A user may have overwritten that slot. Use the hardware button to reset one Multi part.

**Edit modulation** in **Mod Map**. Select a slot and choose both sources, a destination and signed depth. Double-click the row to see the panel display. Matrix MIDI mappings need physical verification.

**Play notes** — Click or drag on the keyboard. Simulator plays a simple tone. USB notes use Global by default so the Summit can apply its own Multi layout. The Layer, Split and Dual buttons override note routing. Keys work even when parameter output is disabled. Use the Summit’s audio outputs to hear the patch. Active Voices accounts for Unison and Voice Mode on each part. At Unison 4, one held key lights four LEDs. **Settings → Computer note tone** adds an optional pitch reference. See the [user guide](USER_GUIDE.md).

**Front Panel** shows estimated modulation from patch settings, note gates, Animate, wheels and supported matrix routes. Drag across the filter graph for cutoff or Shift-drag vertically for resonance. These edits use MIDI when enabled. The graphs cannot measure instantaneous hardware modulation or audio. Use the instrument to open its own OLED menus.

**Performance controls** — Drag either wheel. Pitch returns to centre. Press and release an Animate pad, or click Hold first to latch it. These gestures send to the selected part even when parameter output is off. The small lower-left display shows assignments. Search for Animate in Mod Map for the full list. Hold an on-screen key and press **1** or **2** on your computer to audition the pads. If necessary, clear **Settings → Animate press 127** to send the documented Hold value of 1.

Every knob has a readout. There are 305 MIDI mappings for 49 knobs, four amp faders, Glide On, 48 other panel functions, 17 alternate knob targets, 106 menu parameters and 80 matrix fields. See [all 66 buttons](reports/buttons.csv) for the behavior and limits of each one. Master Volume is hardware-only over USB. Arp Tempo is a local marker. See the [mapping list](PARAMETER_REFERENCE.md). Check **Summit firmware 2.1 or later** in Settings for FM amounts, tuning selection, ArpChance, chorus Mode and delay TimeMode, Type and Output. The Single and Multi buttons can request mode changes on firmware 2.2 or later. Save your edits before switching. The app separates observed values from unconfirmed edits. The [MIDI protocol](MIDI_PROTOCOL.md) still needs physical verification. Capture can preserve and compare complete SysEx frames. The [hardware procedure](HARDWARE_TESTING.md) explains how to collect the evidence needed for additional layouts.

## Build on Windows 11 x64

Install Visual Studio or Build Tools with **Desktop development with C++**, the Windows SDK and Python 3.8+. Check `cmake --version` in your Developer Command Prompt.

| Visual Studio | C++ toolset | CMake | Solution folder |
|---|---|---|---|
| [2026](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2018%202026.html) | v145 | 4.2+ | `build-win11-vs2026` |
| [2022](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2017%202022.html) | v143 | 3.22+ | `build-win11` |

From the source folder, e.g. `C:\src\summit`, run these commands to build, test, package and open the app with Visual Studio 2026.

```bat
Test.cmd 2026
Launch.cmd
```

**Setup.cmd 2026** generates the solution for editing in Visual Studio. Open the SummitStudio solution in the folder above, choose **Release | x64** and set **SummitStudio** as the startup project. **Build.cmd 2026** builds and packages without running tests. The first setup downloads JUCE 8.0.12 and verifies its SHA-256. Build and Test both include setup.

Use `2022` for the previous toolchain. Omitting the year uses the active Developer Command Prompt or detects the newest compatible installed C++ tools. The VS Code tasks use automatic detection. The two versions keep separate build caches and share the packaged output in `dist/Windows-x64`. **Launch.cmd** checks the app sources before reusing the executable. It builds if the executable is missing or stale. Close an older instance first. Use **Launch.cmd 2026** to choose the compiler for a rebuild.

See the [Windows build notes](docs/WINDOWS.md) for troubleshooting and the experimental Mac cross-build.

## Build on macOS

Use a recent Apple Command Line Tools installation with a C++20 compiler, macOS SDK and Python 3.8+ for CSV generation. The deployment target is macOS 12. The desktop code is C++20 and JUCE. There is no Python runtime, audio driver, web view or server in the application. Full Xcode, Homebrew and Ninja are unnecessary.

1. If `xcrun --find clang++` fails, run `xcode-select --install` and complete Apple's installer.
2. Review the licensing information below. From this directory run the scripts or double-click them in Finder. The first setup requires access to GitHub for two pinned archives. It verifies SHA-256 values, extracts CMake's command-line tools and JUCE into ignored `.deps/` and leaves system installations untouched.
3. Use **Build.command** after changes. **Launch.command** reuses the last local bundle, building if missing. **Test.command** rebuilds before running CTest. Quit a running development instance before desktop tests.

```sh
./Setup.command
./Build.command
./Test.command
./Launch.command
```

The default Release build targets `arm64;x86_64`. For faster native iteration use `SUMMIT_ARCHS="$(uname -m)" ./Test.command`. Set `SUMMIT_JOBS=2` on a memory-constrained Mac. The app is locally ad hoc signed, without Developer ID or notarization. Build products and captures are excluded from source control.

In VS Code, open the project folder and run the tasks **Summit: Build**, **Summit: Test** or **Summit: Launch**. Point your language service to `build/compile_commands.json`. CMake also accepts `-DJUCE_DIR=/path/to/JUCE` for an existing JUCE 8.0.12 checkout.

### Testing without hardware

See the [development verification record](reports/VERIFICATION.md) for the tested scope. The desktop tests render snapshots into `build/snapshots/` and exchange messages over a pair of temporary virtual CoreMIDI ports in a logged-in Mac session. No physical device is needed. For a portable core-only build with an existing CMake 3.22+ and Python 3, run the following.

```sh
cmake -S . -B build-core -DSUMMIT_DESKTOP=OFF
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

The core tests emit tested IDs only after wire fixtures and simulation pass. To regenerate the checked-in coverage file after a successful change, run `python3 tools/registry.py --tested build/tested.txt --report reports/coverage.csv` and rerun the tests. The exporter always leaves physical and patch decoding verification at zero in this release.

## Dependencies and licensing

- [JUCE 8.0.12 license](https://github.com/juce-framework/JUCE/blob/8.0.12/LICENSE.md) offers AGPLv3 and a [JUCE commercial license](https://juce.com/legal/juce-8-licence/). Choose a compliant route before using or distributing a combined build. Review source-distribution obligations under AGPLv3 or obtain suitable JUCE licensing for a proprietary build. Review the bundled dependency notices in `.deps/JUCE-8.0.12/LICENSE.md` as well.
- [CMake 3.31.8](https://cmake.org/licensing/) is a BSD-3-Clause build tool. Apple supplies Clang, CoreMIDI and the system frameworks. Python is used only at build and test time with its standard library.
- No distribution license for the original project source was selected. The native panel uses original vector drawings and lettering. No Novation photographs, firmware, presets or community editor code are bundled. This is an independent project.

## Documentation

| Reference | Contents |
|---|---|
| [Research](RESEARCH.md) · [protocol](MIDI_PROTOCOL.md) | Evidence, limitations, official and community sources |
| [Architecture and roadmap](ARCHITECTURE.md) | Component boundaries and phase gates |
| [Parameter reference](PARAMETER_REFERENCE.md) · [coverage](reports/coverage.csv) | Registry, front-panel and menu inventory, writable subset |
| [User guide](USER_GUIDE.md) · [hardware testing](HARDWARE_TESTING.md) | Operation, acceptance checks and exact capture instructions |
| [Limitations](KNOWN_LIMITATIONS.md) · [changelog](CHANGELOG.md) | Status of subsequent phases |
| [Development rules](AGENTS.md) | How to extend the app safely |
