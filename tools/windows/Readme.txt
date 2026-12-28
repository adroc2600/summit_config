Summit Studio 0.2.2 | Windows 11 x64 development preview

Extract the entire ZIP to a local folder. Open Summit Studio.exe. This
portable app runs as a standard user. No installation is required.

The initial Simulator session opens no MIDI ports. Try a cyan-marked knob,
Panel only, and Escape. For a real instrument, select Settings > USB MIDI.
Check input in MIDI Monitor with output off. See HARDWARE_TESTING.md before
sending anything. 33 controls support MIDI. Purple knobs and patch labels are
local only. There is no patch write.

Optional check: Close the app and run Check.cmd in this folder. This runs
offline protocol, capture and panel checks and prints a path to temporary
snapshots. No Summit, Python or build tools are needed. If a check fails,
keep the error text and report your Windows build and display scaling.

Unsigned development build. Windows runtime and physical USB MIDI verification
are pending. The Mac cross-build uses experimental LLVM-MinGW compatibility
code. A native Visual Studio build is available from the project source.
Review JUCE-LICENSE.md and the source README before redistribution.
