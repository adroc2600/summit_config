Summit Studio 0.8.0 | Windows 11 x64 development preview

Extract the entire ZIP to a local folder. Open Summit Studio.exe. This
portable app runs as a standard user. No installation is required.

The initial Simulator session opens no MIDI ports. Try a cyan-marked knob,
Panel only, and Escape. Set Local On and CC/NRPN Rec+Tran on the Summit.
Match the mode and channels in Settings, click Connect USB and check both
ports. USB edits start enabled for a named Summit pair and stay enabled
through patch changes. Click USB edits on to stop parameter output.
For passive monitoring clear Enable edits on Summit USB and Auto-read
before connecting. Avoid performance gestures and patch changes.
See HARDWARE_TESTING.md. 170 mappings support MIDI. Purple knobs and patch labels are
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
switch to cycle, or select the printed choice or its lamp directly.
Select a row and use Value -/+ to edit, or Page to browse. Mod Map shows
routes for the selected part. FM Source, Loop and the global LFO controls
need a hardware check. Save your work before switching Single or Multi.
Mode changes require Summit firmware 2.2 or later. Layer, Split and Dual
route the app keys only. Save can export the last received .syx file.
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
