# Changelog

## 0.2.1 · Windows 11 x64 preview

- Added portable Windows packaging, Visual Studio build scripts, shared VS Code tasks and offline checks. Added a separate experimental LLVM-MinGW cross-build.
- Preserve Unicode capture paths and test non-ASCII export folders. The 12 MIDI bindings, simulator defaults and hardware verification status are unchanged.

## 0.2.1 · Summit front panel

- Added a scalable instrument view based on the official overhead layout, seven section views, Panel only mode and the large-control alternative.
- Bound the same 12 parameters to their instrument positions. Added editor part selection on the A and B pads. MIDI permissions and physical verification counts are unchanged.
- Added panel inventory checks, desktop hit tests and render checks across layouts.
- Preserve duplicate JUCE cache files from synced folders and unpack a clean source tree for builds.

## 0.2.0 · Research and transport preview

- Added the Summit evidence inventory, protocol decisions, testable coverage and roadmap.
- Built a native JUCE app with explicit USB endpoint and part selection, nine CC controls, three FM NRPNs and an isolated simulator.
- Separated pending edits from observed values and explicit references. Added bounded monitoring, raw SysEx comparisons and lossless fixture export.
- Added CMake and Finder scripts, VS Code tasks, protocol and simulator tests, desktop snapshots and a virtual CoreMIDI round trip.
- Held patch interpretation and hardware writes pending independent Summit validation.
