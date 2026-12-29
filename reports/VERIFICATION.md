# Development verification · 0.2.3

Run on 2026-12-28 on Apple Silicon, macOS 27.0, Apple Clang 21.0.0, Command Line Tools, CMake 3.31.8 and JUCE 8.0.12. The build targeted macOS 12.0. The universal Release binary contains arm64 and x86_64 slices. Only the arm64 runtime was exercised.

| Test | Result | Scope |
|---|---|---|
| windows_generator | Passed | Explicit and automatic Visual Studio selection, separate build directories, CMake version requirements and invalid year handling |
| inventory | Passed | 250 MIDI rows, matrix and clock label sets, address and range checks |
| research | Passed | 84 numbered control groups, 131 panel records, 314 menu entries, editor links, local documentation links |
| core | Passed | Independent wire fixtures, 33 MIDI ranges, signed conversions, 23 local ranges and no-send checks, delayed simulation, routing, invalid input, expiry, pending observations, references and restoration, bank bounds and all 16 Global channels, C017 ordering, interruption and stale selection tests |
| captures | Passed | Framing, exact preservation, positional comparisons, fresh frames and exclusive export |
| coverage | Passed | Generated per-ID test evidence matches the [coverage report](coverage.csv) |
| desktop | Passed | Control callbacks, simulated capture and mode changes, disconnect/reconnect and native views at 980 × 660, 1160 × 750 and 1560 × 794, full panel, seven sections, all five large-control pages, slot navigation and panel clicks, a simulated USB view, per-mode label persistence and cache priority, hit tests, panel-only mode and Escape |
| coremidi | Passed | CC output, NRPN reception and exact C017 bank and program bytes through temporary JUCE virtual ports |

The full Test.command run passed 8 of 8. A separate Debug core-only build passed 6 of 6. The simulator UI test includes changes to all 56 controls. Interactive hardware acceptance remains outstanding. An extracted copy of the ZIP passed strict ad hoc signature verification for both architectures and Info.plist validation.

### Patch selection and names

These are transport and display checks. The per-parameter coverage table remains at 33 MIDI editors. A separate macOS check exercised the JUCE HTTPS client and reloaded all 1,024 names from a temporary local cache. Single and Multi C017 were checked against the published list. The desktop test also accepted the local copy of the public response supplied via `SUMMIT_TEST_APPENDIX` and rejected truncated data. Normal desktop tests use synthetic data and do not contact the network. No physical program selection, hardware name readback or knob refresh was verified.

## Windows 11 x64 development preview

A Release cross-build on the same Mac with LLVM-MinGW 20261215 UCRT produced an unsigned x64 GUI executable and two x64 console tests. The [build notes](../docs/WINDOWS.md) document the experimental JUCE adaptations. The initial toolchain build emitted two array bounds warnings in the bundled HarfBuzz source. The host inventory and research checks passed in the cross-build directory. The macOS regression run includes Unicode capture-folder export.

The selection checks passed with CMake 3.31.8 and 4.2.3. A dry run with simulated discovery and a command recorder exercised both generator names and the setup, build and test command sequences. CMake 4.2.3 also cross-compiled the Windows x64 executable with LLVM-MinGW and passed all three host-side checks. Native Visual Studio 2026 and 2022 builds remain unverified.

The Windows ZIP passed archive integrity checks. LLVM inspection showed AMD64 PE32+ files, Windows GUI subsystem for the editor, version and manifest resources, WinMM MIDI input/output imports and no separate compiler-runtime DLL imports. This is static verification only. No Windows executable, batch script, MSVC build or Windows MIDI session was run on this Mac. Use Check.cmd in the extracted package for offline runtime checks.

## Hardware gate

No physical Summit acceptance test was performed. Zero of 250 rows have physical evidence. Zero patch fields are decoded. The MIDI and simulator results establish software behavior only. See [the hardware checklist](../HARDWARE_TESTING.md) for all twelve outstanding acceptance checks and the requested evidence.
