Summit Studio 0.9.5 | Windows 11 x64 development preview

Extract the entire ZIP to a local folder. Open Summit Studio.exe. This
portable app runs as a standard user. No installation is required.

USB MIDI is selected at startup. Parameter edits and automatic patch reads
default on for a unique Summit input and output. Factory names refresh in
the background. For offline use select Offline simulator in Settings.
Set Local On and CC/NRPN Rec+Tran on the Summit. Match the mode and channels
in Settings. Click USB edits on to stop parameter output.
For passive monitoring start disconnected and turn off edits and Auto-read
before connecting. Avoid performance gestures and patch changes.
See HARDWARE_TESTING.md. 288 mappings support MIDI. Purple knobs and patch labels are
local only. There is no patch write.

For patch changes, save unsaved work and set Bank/Patch to Rec+Tran on the
Summit. Match mode and Global channel. Select a bank and program and click
Load. Patch -/+ switches immediately without confirmation, even after edits.
Lock patches blocks Load and stepping until you click Unlock.
Factory names work offline. Click the title to override a name locally.
Sent is an unconfirmed request. Check the display on the instrument.

In USB MIDI select both Summit ports. Match Single or Multi and the channels.
Auto-read requests the current sound on connection and patch changes. It
works with parameter output off. Enable it manually for other port names.
Master Volume shows HW. M indicates a manual estimate only.
If needed, click Retry read, send PCurrent
or Mcurrent from Backup to USBport with Go or use Import .syx. In Multi,
select Part A or Part B to inspect each sound. USB starts at 1/1/1.
Match the three channels to the Summit. One shared channel supports mode
changes, whole patches, reads and Global notes. Use three distinct channels
on both devices for live Multi part edits, wheels and Animate.
If the app shows Multi and the Summit is still in Single, use Settings >
Send Multi with parameter output enabled on Summit firmware 2.2 or later.
Save edits first. Click Single to request a return via the selected part.
The app can retry once if Auto-read gets no reply and the route stays idle.
On Summit USB, automatic reads also check for changes while idle.
Initialise requests a confirmed Bank D slot, normally D127. Auto-read
checks the returned name. A mismatch lets you choose another slot on the
next attempt. Both parts change in Multi. No patch is saved.
Use Osc, Env, LFO and Mod on the panel to browse the display. Click a
switch to cycle, or select the printed choice or its lamp directly.
Select a row and use Value -/+ to edit, or Page to browse. In Mod Map
select a slot to edit both sources, destination and depth. FM Source, Loop and the global LFO controls
need a hardware check. Save your work before switching Single or Multi.
Mode changes require Summit firmware 2.2 or later. Layer, Split and Dual
route the app keys only. Save can export the last received .syx file.
Click or drag on the keys for a simulator tone. In USB mode the keys play
the selected MIDI output even with parameter output off. Monitor the
Summit for patch audio. Multi notes use Global unless you select an app
layout override. Active Voices estimates held voices using Unison and
Voice Mode for each part. Settings includes an optional Computer note tone.

Value shows the active row or temporary control. Dragging Value on the
patch page previews a selection until release. Save edits before switching.
Incoming MIDI changes can select a row. Open the same menu on each device
to compare screens. The physical display has separate navigation.
Menus opens the searchable field list. See USER_GUIDE.md for slot linking.

Front Panel graphs estimate filter, envelope and LFO movement from the
patch and performance. Drag the filter graph for cutoff. Shift-drag for resonance. Wheels and Animate pads
use the selected output independently of parameter output. Use Hold for
latched Animate or hold an on-screen note and press 1 or 2 on your keyboard.
See the small panel display or search for Animate in Mod Map.
Animate presses use 127 by default. Clear Animate press 127 to send 1.
Incoming mapped edits select app menu rows. Open hardware menus separately.

Optional check: Close the app and run Check.cmd in this folder. This runs
offline protocol, capture and panel checks and prints a path to temporary
snapshots. No Summit, Python or build tools are needed. If a check fails,
keep the error text and report your Windows build and display scaling.

Unsigned development build. Windows runtime and physical USB MIDI verification
are pending. The Mac cross-build uses experimental LLVM-MinGW compatibility
code. A native Visual Studio build is available from the project source.
Review JUCE-LICENSE.md and the source README before redistribution.
