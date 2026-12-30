# Development verification · 0.9.5

Run on 2026-12-30 on Apple Silicon, macOS 27.0, Apple Clang 21.0.0, Command Line Tools, CMake 3.31.8 and JUCE 8.0.12. The build targeted macOS 12.0. The universal Release binary contains arm64 and x86_64 slices. Only the arm64 runtime was exercised.

| Test | Result | Scope |
|---|---|---|
| windows_generator | Passed | Explicit and automatic Visual Studio selection, separate build directories, CMake version requirements and invalid year handling |
| inventory | Passed | 301 MIDI rows, matrix and clock label sets, address and range checks |
| research | Passed | 84 numbered control groups, 131 panel records, 314 menu entries, editor links, local documentation links |
| core | Passed | Independent wire fixtures, 288 MIDI ranges, signed conversions, two local ranges and no-send checks, delayed simulation, routing, invalid input, expiry, pending observations, references and restoration, bank bounds and all 16 Global channels, C017 ordering, interruption and stale selection tests |
| captures | Passed | Framing, exact preservation, positional comparisons, fresh frames and exclusive export |
| coverage | Passed | Generated per-ID test evidence matches the [coverage report](coverage.csv) |
| desktop | Passed | Control callbacks, simulated capture and mode changes, disconnect/reconnect and native views at 980 × 660, 1160 × 750 and 1560 × 794, full panel, seven sections, all five large-control pages, slot navigation and panel clicks, a simulated USB view, per-mode label persistence and cache priority, hit tests, panel-only mode and Escape |
| coremidi | Passed | Note On and Off, inbound note without echo, CC output, NRPN reception, exact Single C017 bytes, the Global mode NRPN, Multi B008 bank and program bytes, one Global Multi note, Animate on A and B, return to Single via A, both fixed reads and synthetic 527-byte and 1,039-byte replies through temporary JUCE virtual ports |

The full Test.command run passed 8 of 8. A separate Debug core-only build passed 6 of 6. The simulator UI test includes changes to all 56 controls. Interactive hardware acceptance remains outstanding. An extracted copy of the ZIP passed strict ad hoc signature verification for both architectures and Info.plist validation.

### Shared channels and Initialise

The CoreMIDI loopback repeated the Multi to Single transition with all three channel settings at 1. The receiving virtual port checked the three mode controllers on channel 1, a Single read, the Bank D and D127 selection bytes and a second Single read. The synthetic instrument returned an Init Patch name. The desktop check covered USB startup at 1/1/1, selecting distinct and shared channels, simulator separation and the D127 choice in both modes.

Core tests covered the sixteen shared-channel numbers, both part payloads, ambiguous input and edit rejection, a single Global note, mode indications on Global and part channels, a bounded retry and cancellation, program echo, mismatched Init readback, another explicit slot and an independent Multi Init. These checks leave hardware acceptance open.

### Unison, display and Value

The core tested five Unison settings from MIDI, Single and Multi patch fixtures, all five voice modes, pending edits, note release, duplicate pitches and separate Multi voice limits. It also tested patch and bank wraparound in both directions. The desktop simulator held one key at Unison 4 and checked four active lamps and the Value readout before releasing it.

The desktop test dragged Value on the patch and Voice pages. It checked the bank letter, matrix source names, destination, signed depth and mapped menu fields. Injected input selected Unison 8 and then Resonance 61. Dragging Value adjusted Resonance and the timeout returned to Unison. Oscillator 2 More selected page 5. The test also checked the HW and manual Master Volume labels. These tests exercise the app display. Hardware menu navigation, volume and voice allocation have no physical test result.

### Two-way switches

The desktop test checks USB startup defaults without network or hardware I/O, then selects the simulator. The graph strip shares Front Panel with the keyboard and supports direct cutoff editing. Motion tests cover key gates and release, LFO movement, Animate and wheel control, product and depth of a slot, independent base values and unknown cutoff. Routing tests cover sync and source selection. Hardware phase and exact modulation timing remain unmeasured.

The desktop test checks all 66 [button targets](buttons.csv) at three sizes. It exercises 35 switch bindings including both banks on shared buttons, plus octave steps and consecutive Glide presses. It tests the selected row and Value buttons with each of the 90 menu parameters and 80 matrix fields. Core tests cover edit permissions, routing, mode sequences, discarded work, readback and reception with output disabled. Tests compare a received patch frame with the bytes available for export. The interactive system folder chooser still needs a manual check.

The virtual CoreMIDI test checks 57 controller messages after C017. It sends Oscillator 1 Wave, Range and Shape Source, LFO 1 Type, Chorus Type, three FM selectors, three loop flags, global LFO selection, both global waveforms and sync switches, Oscillator Diverge, cutoff, Oscillator 1 Coarse, Mixer Oscillator 2 and LFO 1 Rate. It returns different values, checks that they supersede submitted edits and rejects echoed panel messages. No physical Summit was used.

### Shapes and performance

Literal fixtures cover the 47 panel and 90 menu mappings. The core exercises all pitch values and modulation wheel values on all 16 channels, both pad messages, cleanup, simulator isolation, 256 normalized filter positions and off-grid rejection. Curve tests cover the three basic responses, dual combinations, slope, resonance, cutoff movement and four LFO families. Desktop checks include graph dragging, menu slot stepping, pitch spring return, modulation retention and reset, Animate Hold and release, Voice Mode, LFO Type and simulator layout selection. Virtual ports check the outgoing wheel and Animate bytes, resets and incoming wheels without echo. Physical controller, acoustic and OLED behavior remain unverified.

### Keyboard, indicator and modulation checks

The 0.9.5 CoreMIDI loopback goes from Single C017 to Multi B008, plays and releases a Global note, checks full-scale pad presses and releases on both parts, then sends the Part A mode request and reads a Single response. Separate core fixtures cover both mode channels, 0/1 and 0/127 pad encodings, incoming normalization, held pitches on independent channels, merged note echoes and the 16-light limit. The desktop suite checks both home layouts, the Multi page count, both compact Animate readouts, selecting FX 4 and editing its sources, destination and signed slider on Mod Map, and following incoming linked parameters. Interactive mode dialog choices and physical synth responses need manual verification.

The core checks Layer, Split, Dual, a failed second Layer send, both releases, all 128 pitches on 16 MIDI channels, release bytes, per-channel state, overlapping input notes, preview blocking and simulator isolation. The desktop test drags from a white key to a black key and across to the last key. A callback test renders a 440 Hz tone into memory at 48 kHz and checks release decay without opening audio devices. The CoreMIDI check runs against ephemeral virtual endpoints.

The optional fixture tests compare voice mode, source selectors, LFO types, filter settings, envelope loops, chorus and reverb, and all 80 matrix fields against independently indexed bytes for Single and each Multi part. Synthetic data exercises incoming hold and LFO changes. Desktop checks open every menu key, operate page and row controls, inspect Voice Mode, LFO Type and Animate, change Mod Envelope and follow an FX route back to the panel. No physical keyboard, LCD, sound output device or synth was tested.

### Patch selection and names

The desktop checks exercise the toolbar and panel steps in the simulator. An offline USB session checks the confirmation decision before and after a pending edit and verifies Lock and Unlock. Core tests cover a prompt program echo without bank data, conflicting bank bytes, A and B events after a Global selection, mode retry, interleaved retired replies, a mode mismatch and a Single backup at the Multi destination. The CoreMIDI test sends a mode change followed by a complete Multi selection through virtual ports and checks both returned attack values.

The startup smoke check inspects all 1,024 Single and Multi program entries without a user cache, network request or MIDI input. It also checks simulator labels and fallback from a malformed cache.

These are transport and display checks. The per-parameter coverage table covers 288 MIDI mappings. A separate macOS check exercised the JUCE HTTPS client and reloaded all 1,024 names from a temporary local cache. Single and Multi C017 were checked against the published list. The desktop test also accepted the local copy of the public response supplied via `SUMMIT_TEST_APPENDIX` and rejected truncated data. Normal desktop tests use synthetic data and do not contact the network. No physical program selection, hardware name readback or knob refresh was verified.

### Initialise and matrix

The desktop checks include the simulator Initialise button, patch lock, source toggle on Row 2, destination and depth selection, and edits through Value −/+ on every matrix field. Literal message tests use the Part B channel and check part isolation. The core suite exercised an idle Single reset, a one-part Multi reset, a newer observation during a read, a stale Multi reply after switching to Single, timeout, opt-out, note gating and simulator Init values. Core tests also checked the exact D000 bank and program sequence, the response from a simulated overwritten slot and a retained wheel setting during idle checks. The desktop test covered numeric depth entry without a previous patch read. The Bank D confirmation dialog and physical changes on an instrument remain untested.

### Automatic reads

The core tests simulated connection, Program Change with and without a bank, app selection, rapid changes, retired replies, newer CC observations, input loss, cancellation, timeout, manual retry and disabled or unsupported routes. The desktop check used a fake sender and private Single and Multi replies. Program numbers in the desktop test are synthetic. It checked titles, 55 readouts per part, the A/B selector, file preview and the retry indicator. The optional Multi check uses `SUMMIT_TEST_MULTI`. It compares both filter values, all envelope sliders and the shared LFO 3/4 positions with the corresponding file bytes. No patch write or physical hardware test was performed.

### Single backups and menus

The offline viewer read a private 527-byte export and a separate Summit Init template. Each provided 55 of the 56 editor values. Master volume stayed unknown. Both modulation envelope sets are available separately. The optional local validation uses `SUMMIT_TEST_SINGLE`. Neither file is redistributed. The desktop test opened the export as a preview, linked a slot and simulated a bank and program event to check recall. It checked A008 offline and navigation across 314 rows, search, menu button hit testing and seven views at three window sizes.

Synthetic checks cover duplicate or truncated input, other device types, malformed names, all 256 paired values, disarming preview, current and stored precedence, reference preservation, routing resets, modulation labels and read-only MIDI observations. These checks do not verify a physical instrument or bank transfer.

## Windows 11 x64 development preview

A Release cross-build on the same Mac with LLVM-MinGW 20261215 UCRT produced an unsigned x64 GUI executable and two x64 console tests. The [build notes](../docs/WINDOWS.md) document the experimental JUCE adaptations. The initial toolchain build emitted two array bounds warnings in the bundled HarfBuzz source. The host inventory and research checks passed in the cross-build directory. The macOS regression run includes Unicode capture-folder export.

The selection checks passed with CMake 3.31.8 and 4.2.3. A dry run with simulated discovery and a command recorder exercised both generator names and the setup, build and test command sequences. CMake 4.2.3 also cross-compiled the Windows x64 executable with LLVM-MinGW and passed all three host-side checks. Native Visual Studio 2026 and 2022 builds remain unverified.

The Windows ZIP passed archive integrity checks. LLVM inspection showed AMD64 PE32+ files, Windows GUI subsystem for the editor, version and manifest resources, WinMM MIDI input/output imports and no separate compiler-runtime DLL imports. This is static verification only. No Windows executable, batch script, MSVC build or Windows MIDI session was run on this Mac. Use Check.cmd in the extracted package for offline runtime checks.

## Hardware gate

No physical Summit acceptance test was performed. Zero of 301 rows have physical evidence. The Single and Multi readers share a mapping for 289 MIDI inventory rows and additional display fields. The MIDI and simulator results establish software behavior only. See [the hardware checklist](../HARDWARE_TESTING.md) for the outstanding acceptance checks and the requested evidence.
