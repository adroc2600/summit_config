Summit Studio 0.9.10 | Windows 11 x64 development preview

Close older copies first. Extract the ZIP to a new folder. The title bar
should show Summit Studio 0.9.10. Open Summit Studio.exe. This
portable app runs as a standard user. No installation is required.

USB MIDI is selected at startup. Parameter edits and automatic patch reads
default on for a unique Summit input and output. Factory names refresh in
the background. For offline use select Offline simulator in Settings.
Set Local On and CC/NRPN Rec+Tran on the Summit. Match the mode and channels
in Settings. Click USB edits on to stop parameter output.
For passive monitoring start disconnected and turn off edits and Auto-read
before connecting. Avoid performance gestures and patch changes.
See HARDWARE_TESTING.md. 305 mappings support MIDI. Purple knobs and patch labels are
local only. There is no patch write.

Random beside Patch + varies the selected sound without saving a slot.
Read the patch first to enable Undo. Mod Map and Menus request the chosen
Mod or FX Mod slot. In Osc, Env, LFO, Arp/Clock, Voice and FX, click a page
number and a row beside the panel, then use Value -/+. Use the Page buttons
on the Summit to change its display.

For patch changes, save unsaved work and set Bank/Patch to Rec+Tran on the
Summit. Match mode and Global channel. Select a bank and program and click
Load. Patch -/+ switches immediately without confirmation, even after edits.
Lock patches blocks Load and stepping until you click Unlock.
Factory names work offline. Click the title to override a name locally.
Sent is an unconfirmed request. Check the display on the instrument.

In USB MIDI select both Summit ports. Match Single or Multi and the channels.
Auto-read requests the current sound on connection and patch changes. It
works with parameter output off. Enable it manually for other port names.
Master Volume shows HW. The manual marker is only in the simulator.
If needed, click Retry read, send PCurrent
or Mcurrent from Backup to USBport with Go or use Import .syx. In Multi,
select Part A or Part B to inspect each sound. Auto-read checks channels.
Set Summit Settings page 4 to Global 1, Part A 2 and Part B 3. Use
Read channels in app Settings. Verify Summit reported A 2 B 3 Global 1.
The app drop-downs only change local routing. Settings > Copy status
copies version, port and channel status and recent selector activity
without patch names or notes. With all channels on 1, Multi
ignores the Single and menu requests. Press Single on the Summit to exit.
If the app shows Multi and the Summit is still in Single, use Settings >
Send Multi with parameter output enabled on Summit firmware 2.2 or later.
Save edits first. Click Multi or Single once to switch without a dialog.
Single uses the selected part channel. Multi uses Global.
The app can retry once if Auto-read gets no reply and the route stays idle.
On Summit USB, automatic reads also check for changes while idle.
Confirm Single Initialise to replace unsaved edits with the temporary
Novation Init Patch. Auto-read checks its name and mapped values. Multi
Initialise loads both parts from a Bank D slot, normally D127.
Use Osc, Env, LFO and Mod on the panel to browse the display. Click a
switch to cycle, or select the printed choice or its lamp directly.
Select a row and use Value -/+ to edit. Page selects slots in Mod and
FX Mod in both directions. Select the same part on both devices. For other
menus use Page separately on each device. In Mod Map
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
The nine menu buttons above the display select Summit 2.2 sections both
ways. Page numbers, cursor positions and temporary messages can differ.
Menus opens the searchable field list. See USER_GUIDE.md for slot linking.

Front Panel graphs estimate filter, envelope and LFO movement from the
patch and performance. Drag the filter graph for cutoff. Shift-drag for resonance. Wheels and Animate pads
use the selected output independently of parameter output. Use Hold for
latched Animate or hold an on-screen note and press 1 or 2 on your keyboard.
See the small panel display or search for Animate in Mod Map.
Animate presses use 127 by default. Clear Animate press 127 to send 1.
Incoming mapped edits can select the corresponding app menu row.

Optional check: Close the app and run Check.cmd in this folder. This runs
offline protocol, capture and panel checks and prints a path to temporary
snapshots. No Summit, Python or build tools are needed. If a check fails,
keep the error text and report your Windows build and display scaling.

Unsigned development build. Windows runtime and physical USB MIDI verification
are pending. The Mac cross-build uses experimental LLVM-MinGW compatibility
code. A native Visual Studio build is available from the project source.
Review JUCE-LICENSE.md and the source README before redistribution.
