# Development verification · 0.9.10

Run on 2027-01-01 on Apple Silicon, macOS 27.0, Apple Clang 21.0.0, Command Line Tools, CMake 3.31.8 and JUCE 8.0.12. The build targeted macOS 12.0. The universal Release binary contains arm64 and x86_64 slices. Only the arm64 runtime was exercised.

| Test | Result | Scope |
|---|---|---|
| windows_generator | Passed | Explicit and automatic Visual Studio selection, separate build directories, CMake version requirements and invalid year handling |
| inventory | Passed | 310 MIDI rows, matrix and clock label sets, address and range checks |
| research | Passed | 84 numbered control groups, 131 panel records, 314 menu entries, editor links, local documentation links |
| core | Passed | Independent wire fixtures, 305 MIDI ranges, signed conversions, two local ranges and no-send checks, delayed simulation, routing, invalid input, expiry, pending observations, references and restoration, bank bounds and all 16 Global channels, C017 ordering, interruption and stale selection tests |
| captures | Passed | Framing, exact preservation, positional comparisons, fresh frames and exclusive export |
| coverage | Passed | Generated per-ID test evidence matches the [coverage report](coverage.csv) |
| desktop | Passed | Control callbacks, simulated capture and mode changes, disconnect/reconnect and native views at 980 × 660, 1160 × 750 and 1560 × 794, full panel, seven sections, all five large-control pages, slot navigation and panel clicks, a simulated USB view, per-mode label persistence and cache priority, hit tests, panel-only mode and Escape |
| coremidi | Passed | Virtual JUCE endpoints checked notes, performance, panel traffic, selector messages, Single C017 and Multi B008, distinct part channels, all three read requests, the exact temporary Init and synthetic replies. |

The full Test.command run passed 8 of 8. A separate Debug core-only build passed 6 of 6. The simulator UI test includes changes to all 56 controls. Interactive hardware acceptance remains outstanding. An extracted copy of the ZIP passed strict ad hoc signature verification for both architectures and Info.plist validation.

### Sound menu pages

- The desktop test visits all 45 numbered pages and checks the selected field, page indicator and button hit targets. It injects first-row observations for the 43 pages with a MIDI-mapped first row. It then checks reopening the section, a same-batch section and second-row edit, the enlarged row target, locked Value controls and both Value directions. Navigation alone produces no parameter or section send.
- The core tests include literal MIDI examples, full range round trips, synthetic Single and Multi snapshot offsets, and selected-part isolation for the 16 additional controls. The private exports and exact Novation Init comparison still pass.
- In [stock firmware emulation](../docs/TRANSFER_RESEARCH.md#sound-menu-value-tests) both section selectors reopened a section. Changing a parameter on another page did not switch the display. Each of the two Multi trials changed all 16 expected readings and no other bytes.

### Random patches, precision and page selection

The core exercised 96 seeded variations and their undo in the offline simulator, validated edits on independent Single, A and B channel routes, and checked guard conditions, later manual adjustments and missing starting data. The desktop test clicked Random and Undo, checked reference restoration and hit-tested both buttons at three widths. Random uses a subset of the 305 editable MIDI rows in the [coverage report](coverage.csv).

In the [stock firmware emulator](../docs/TRANSFER_RESEARCH.md#stock-summit-panel-tests), two generated MIDI streams matched all 29 requested values in Single and Multi B after correcting the low bit. Part A remained unchanged. The same 18 controller pairs followed 155 → 154 → 155. These checks compare the returned data only. No audio was evaluated.

The offline firmware emitted no general page event across 78 Page Next presses. It stopped at both endpoints. In separate tests, 16 Mod and FX Mod selections agreed with both the display and the Multi reply on the selected part. The app tests cover all 20 slot destinations from Menus, Mod Map slot selection, app page limits, and a 20 ms minimum between sending the section and the slot.

### Shared channels and Windows startup

The desktop test used synthetic 1/1/1 settings and verified that the status, selectors and front panel agree, including when a reply repeats the current route. A shared FX Mod input updated the slot on the panel and Mod Map. A sequence of channel-dial events copied from the offline instrument moved A to 2 and B through 2 to 3. The test checked output recovery and one Single press on B after that transition. The core tested every shared Mod and FX Mod slot without writing either part, slot readback timing, a mismatch and limited status output. These tests do not check the system clipboard or an attached Summit.

A CMake fixture checks first launch, reuse and a source file newer than the Windows executable. The Windows batch file and desktop executable have not been exercised on Windows.

### Firmware 126.778, USB channels and Initialise

The [offline stock firmware tests](../docs/TRANSFER_RESEARCH.md#stock-summit-panel-tests) reproduced 126.778 on the emulated display. With all three channels on 1, Multi ignored Global NRPN 62/0 for Single and menus. Separate A and B channels returned to Single. Both current buffer replies were available in both modes. Sending the temporary Single frame left Multi active. This is emulation evidence only.

The desktop test clicked each of the nine menu targets twice, compared headings and page counts, then injected corresponding selections and verified no outbound echo. The core exercised data values 0–127, sixteen Global channels and both part routes. Synthetic settings tests check read deadlines, connection changes, malformed replies, live NRPNs and temporary channel collisions. The CoreMIDI loopback guarded the shared route, learned 1/2/3 from a synthetic settings response, switched via B and sent Osc, Mod slot 16, FX Mod slot 4 and Single home. The generated Single Init matched Novation’s 527 bytes exactly. The tests accepted the observed ArpChance normalization, rejected a fake Init name with altered settings and ignored a retired patch read.

### Page and mode controls

The offline emulator displayed all 60 combinations of slot and target with the section and slot commands sent together or 10 ms apart. The core checked every Mod and FX Mod page in Single and on parts A and B. The fixtures check literal MIDI bytes, repeat selection, rapid steps, invalid input, output failure and incoming messages without echo. Synthetic dumps hold different slot numbers in each part. The desktop test checked Next and Previous on FX Mod, an incoming FX selection on Mod Map, an explicit Panel jump, Osc page memory, one-click Multi, return through B, a Single retry on A and the shared-channel guard. The virtual CoreMIDI test included both complete section and slot requests. No captured firmware or private patches are bundled.

### Unison, display and Value

The core tested five Unison settings from MIDI, Single and Multi patch fixtures, all five voice modes, pending edits, note release, duplicate pitches and separate Multi voice limits. It also tested patch and bank wraparound in both directions. The desktop simulator held one key at Unison 4 and checked four active lamps and the Value readout before releasing it.

The desktop test dragged Value on the patch and Voice pages. It checked the bank letter, matrix source names, destination, signed depth and mapped menu fields. Injected input selected Unison 8 and then Resonance 61. Dragging Value adjusted Resonance and the timeout returned to Unison. Oscillator 2 More selected page 5. The test also checked the HW and manual Master Volume labels. These tests exercise the app display. Hardware menu navigation, volume and voice allocation have no physical test result.

### Two-way switches

The desktop test checks USB startup defaults without network or hardware I/O, then selects the simulator. The graph strip shares Front Panel with the keyboard and supports direct cutoff editing. Motion tests cover key gates and release, LFO movement, Animate and wheel control, product and depth of a slot, independent base values and unknown cutoff. Routing tests cover sync and source selection. Hardware phase and exact modulation timing remain unmeasured.

The desktop test checks all 66 [button targets](buttons.csv) at three sizes. It exercises 35 switch bindings including both banks on shared buttons, plus octave steps and consecutive Glide presses. It tests the selected row and Value buttons with each of the 106 menu parameters and 80 matrix fields. Core tests cover edit permissions, routing, mode sequences, discarded work, readback and reception with output disabled. Tests compare a received patch frame with the bytes available for export. The interactive system folder chooser still needs a manual check.

The virtual CoreMIDI test checks 57 controller messages after C017. It sends Oscillator 1 Wave, Range and Shape Source, LFO 1 Type, Chorus Type, three FM selectors, three loop flags, global LFO selection, both global waveforms and sync switches, Oscillator Diverge, cutoff, Oscillator 1 Coarse, Mixer Oscillator 2 and LFO 1 Rate. It returns different values, checks that they supersede submitted edits and rejects echoed panel messages. No physical Summit was used.

### Shapes and performance

Literal fixtures cover the 48 panel and 106 menu mappings. The core exercises all pitch values and modulation wheel values on all 16 channels, both pad messages, cleanup, simulator isolation, 256 normalized filter positions and off-grid rejection. Curve tests cover the three basic responses, dual combinations, slope, resonance, cutoff movement and four LFO families. Desktop checks include graph dragging, menu slot stepping, pitch spring return, modulation retention and reset, Animate Hold and release, Voice Mode, LFO Type and simulator layout selection. Virtual ports check the outgoing wheel and Animate bytes, resets and incoming wheels without echo. Physical controller, acoustic and OLED behavior remain unverified.

### Keyboard, indicator and modulation checks

The 0.9.10 CoreMIDI loopback goes from Single C017 to Multi B008, plays and releases a Global note, checks full-scale pad presses and releases on both parts, then sends the Part A mode request and reads a Single response. Separate core fixtures cover both mode channels, 0/1 and 0/127 pad encodings, incoming normalization, held pitches on independent channels, merged note echoes and the 16-light limit. The desktop suite checks both home layouts, the Multi page count, both compact Animate readouts, selecting FX 4 and editing its sources, destination and signed slider on Mod Map, and following incoming linked parameters. Physical synth responses need manual verification.

The core checks Layer, Split, Dual, a failed second Layer send, both releases, all 128 pitches on 16 MIDI channels, release bytes, per-channel state, overlapping input notes, preview blocking and simulator isolation. The desktop test drags from a white key to a black key and across to the last key. A callback test renders a 440 Hz tone into memory at 48 kHz and checks release decay without opening audio devices. The CoreMIDI check runs against ephemeral virtual endpoints.

The optional fixture tests compare voice mode, source selectors, LFO types, filter settings, envelope loops, chorus and reverb, and all 80 matrix fields against independently indexed bytes for Single and each Multi part. Synthetic data exercises incoming hold and LFO changes. Desktop checks open every menu key, operate page and row controls, inspect Voice Mode, LFO Type and Animate, change Mod Envelope and follow an FX route back to the panel. No physical keyboard, LCD, sound output device or synth was tested.

### Patch selection and names

The desktop checks exercise the toolbar and panel steps in the simulator. An offline USB session checks the confirmation decision before and after a pending edit and verifies Lock and Unlock. Core tests cover a prompt program echo without bank data, conflicting bank bytes, A and B events after a Global selection, mode retry, interleaved retired replies, a mode mismatch and a Single backup at the Multi destination. The CoreMIDI test sends a mode change followed by a complete Multi selection through virtual ports and checks both returned attack values.

The startup smoke check inspects all 1,024 Single and Multi program entries without a user cache, network request or MIDI input. It also checks simulator labels and fallback from a malformed cache.

These are transport and display checks. The per-parameter coverage table covers 305 MIDI mappings. A separate macOS check exercised the JUCE HTTPS client and reloaded all 1,024 names from a temporary local cache. Single and Multi C017 were checked against the published list. The desktop test also accepted the local copy of the public response supplied via `SUMMIT_TEST_APPENDIX` and rejected truncated data. Normal desktop tests use synthetic data and do not contact the network. No physical program selection, hardware name readback or knob refresh was verified.

### Initialise and matrix

The desktop checks include simulator Initialise, patch lock, source toggle on Row 2, destination and depth selection and edits through Value on matrix fields. Literal fixtures check part isolation. The core covers temporary Single Init with Auto-read on and off, failures, user patch protection, Multi D127 selection and readback. Physical patch contents and audible results are unverified.

### Automatic reads

The core tests simulated connection, Program Change with and without a bank, app selection, rapid changes, retired replies, newer CC observations, input loss, cancellation, timeout, manual retry and disabled or unsupported routes. The desktop check used a fake sender and private Single and Multi replies. Program numbers in the desktop test are synthetic. It checked titles, 55 readouts per part, the A/B selector, file preview and the retry indicator. The optional Multi check uses `SUMMIT_TEST_MULTI`. It compares both filter values, all envelope sliders and the shared LFO 3/4 positions with the corresponding file bytes. No patch write or physical hardware test was performed.

### Single backups and menus

The offline viewer read a private 527-byte export and a separate Summit Init template. Each provided 55 of the 56 editor values. Master volume stayed unknown. Both modulation envelope sets are available separately. The optional local validation uses `SUMMIT_TEST_SINGLE`. Neither file is redistributed. The desktop test opened the export as a preview, linked a slot and simulated a bank and program event to check recall. It checked A008 offline and navigation across 314 rows, search, menu button hit testing and seven views at three window sizes.

Synthetic checks cover duplicate or truncated input, other device types, malformed names, all 256 paired values, disarming preview, current and stored precedence, reference preservation, routing resets, modulation labels and read-only MIDI observations. These checks do not verify a physical instrument or bank transfer.

## Windows 11 x64

Version 0.9.10 is a source change only for Windows. No Windows executable or binary package was created for it. The generator selection tests run on the Mac. Native Windows, Visual Studio and hardware testing remain open.

### Previous 0.9.8 development preview

A Release cross-build on the same Mac with LLVM-MinGW 20261215 UCRT produced an unsigned x64 GUI executable and two x64 console tests. The [build notes](../docs/WINDOWS.md) document the experimental JUCE adaptations. The initial toolchain build emitted two array bounds warnings in the bundled HarfBuzz source. The host inventory and research checks passed in the cross-build directory. The macOS regression run includes Unicode capture-folder export.

The selection checks passed with CMake 3.31.8 and 4.2.3. A dry run with simulated discovery and a command recorder exercised both generator names and the setup, build and test command sequences. CMake 4.2.3 also cross-compiled the Windows x64 executable with LLVM-MinGW and passed all three host-side checks. Native Visual Studio 2026 and 2022 builds remain unverified.

The Windows ZIP passed archive integrity checks. LLVM inspection showed AMD64 PE32+ files, Windows GUI subsystem for the editor, version and manifest resources, WinMM MIDI input/output imports and no separate compiler-runtime DLL imports. This is static verification only. No Windows executable, batch script, MSVC build or Windows MIDI session was run on this Mac. Use Check.cmd in the extracted package for offline runtime checks.

## Hardware gate

No physical Summit acceptance test was performed. Zero of 310 rows have physical evidence. The Single and Multi readers share a mapping for 303 MIDI inventory rows and additional display fields. The MIDI and simulator results establish software behavior only. See [the hardware checklist](../HARDWARE_TESTING.md) for the outstanding acceptance checks and the requested evidence.
