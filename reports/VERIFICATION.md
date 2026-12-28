# Development verification · 0.2.2

Run on 2026-12-28 on Apple Silicon, macOS 27.0, Apple Clang 21.0.0, Command Line Tools, CMake 3.31.8 and JUCE 8.0.12. The build targeted macOS 12.0. The universal Release binary contains arm64 and x86_64 slices. Only the arm64 runtime was exercised.

| Test | Result | Scope |
|---|---|---|
| inventory | Passed | 250 MIDI rows, matrix and clock label sets, address and range checks |
| research | Passed | 84 numbered control groups, 131 panel records, 314 menu entries, editor links, local documentation links |
| core | Passed | Independent wire fixtures, 33 MIDI ranges, signed conversions, 23 local ranges and no-send checks, delayed simulation, routing, invalid input, expiry, pending observations, references and restoration |
| captures | Passed | Framing, exact preservation, positional comparisons, fresh frames and exclusive export |
| coverage | Passed | Generated per-ID test evidence matches the [coverage report](coverage.csv) |
| desktop | Passed | Control callbacks, simulated capture and mode changes, disconnect/reconnect and native views at 980 × 660, 1160 × 750 and 1560 × 794, full panel, seven sections, all five large-control pages, patch labels, hit tests, panel-only mode and Escape |
| coremidi | Passed | CC output and NRPN reception through temporary JUCE virtual ports |

The full Test.command run passed 7 of 7. A separate Debug core-only build passed 5 of 5. The simulator UI test includes changes to all 56 controls. Interactive hardware acceptance remains outstanding. An extracted copy of the ZIP passed strict ad hoc signature verification for both architectures and Info.plist validation.

## Windows 11 x64 development preview

A Release cross-build on the same Mac with LLVM-MinGW 20261215 UCRT produced an unsigned x64 GUI executable and two x64 console tests. The [build notes](../docs/WINDOWS.md) document the experimental JUCE adaptations. The initial toolchain build emitted two array bounds warnings in the bundled HarfBuzz source. The host inventory and research checks passed in the cross-build directory. The final macOS regression run passed all seven tests including Unicode capture-folder export.

The Windows ZIP passed archive integrity checks. LLVM inspection showed AMD64 PE32+ files, Windows GUI subsystem for the editor, version and manifest resources, WinMM MIDI input/output imports and no separate compiler-runtime DLL imports. This is static verification only. No Windows executable, batch script, MSVC build or Windows MIDI session was run on this Mac. Use Check.cmd in the extracted package for offline runtime checks.

## Hardware gate

No physical Summit acceptance test was performed. Zero of 250 rows have physical evidence. Zero patch fields are decoded. The MIDI and simulator results establish software behavior only. See [the hardware checklist](../HARDWARE_TESTING.md) for all twelve outstanding acceptance checks and the requested evidence.
