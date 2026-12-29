Summit Studio 0.6.0 | Windows 11 x64 development preview

Extract the entire ZIP to a local folder. Open Summit Studio.exe. This
portable app runs as a standard user. No installation is required.

The initial Simulator session opens no MIDI ports. Try a cyan-marked knob,
Panel only, and Escape. For a real instrument, select Settings > USB MIDI.
Turn off Auto-read before connecting for passive monitoring. See HARDWARE_TESTING.md before
sending anything. 68 mappings support MIDI. Purple knobs and patch labels are
local only. There is no patch write.

For patch changes, save unsaved work and set Bank/Patch to Rec+Tran on the
Summit. Match mode and Global channel. Select a bank and program and click
Load. Use Patch -/+ to step and Lock patches when finished. Factory names work
offline. Click the title to override a name locally.
Sent is an unconfirmed request. Check the display on the instrument.

In USB MIDI select both Summit ports. Match Single or Multi and the channels.
Auto-read requests the current sound on connection and patch changes. It
works with parameter output off. Enable it manually for other port names.
Master Volume is hardware only. If needed, click Retry read, send PCurrent
or Mcurrent from Backup to USBport with Go or use Import .syx. In Multi,
select Part A or Part B to inspect each sound.
Use Osc, Env, LFO and Mod on the panel to browse the display. Click a
supported button to edit with parameter output enabled. Mod Map shows routes for the selected part.
Click or drag on the keys for a simulator tone. In USB mode the keys play
the selected MIDI output even with parameter output off. Monitor the
Summit for patch audio. Physical notes light the keys. Settings includes
an optional Computer note tone.
Menus opens the searchable field list. See USER_GUIDE.md for slot linking.

Shapes plots the filter, three envelopes and four LFOs. Drag the filter
graph for local cutoff. Shift-drag for resonance. Wheels and Animate pads
use the selected output independently of parameter output. Use Hold for
latched Animate. Select menus on the physical Summit separately.

Optional check: Close the app and run Check.cmd in this folder. This runs
offline protocol, capture and panel checks and prints a path to temporary
snapshots. No Summit, Python or build tools are needed. If a check fails,
keep the error text and report your Windows build and display scaling.

Unsigned development build. Windows runtime and physical USB MIDI verification
are pending. The Mac cross-build uses experimental LLVM-MinGW compatibility
code. A native Visual Studio build is available from the project source.
Review JUCE-LICENSE.md and the source README before redistribution.
