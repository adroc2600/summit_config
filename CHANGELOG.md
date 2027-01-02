# Changelog

## 0.9.10 · Sound menu pages

- Jump to any of the 45 pages in Osc, Env, LFO, Arp/Clock, Voice and FX. Select a row on the enlarged display and use Value −/+ to edit it. The Summit still needs its own Page buttons to move the hardware display.
- Remember the last page identified by a routed MIDI edit. Keep the selected row when its section and value arrive together. Make both User Waves rows accessible for reference.
- Add 16 MIDI editors for LFO, Arp, Voice and FX settings checked in stock firmware emulation. Include Delay Type and Output in patch readings. Physical verification remains open.

## 0.9.9 · Random patches and menu navigation

- Add Random and one-step Undo beside Patch +. Vary up to 29 sound parameters in Single or on the selected Multi part. Preserve saved slots, routes and the existing reference.
- Send section and slot requests from Menus and Mod Map. Separate the two messages by at least 20 ms. Stop Page at each end, matching the offline Summit display. Show the manual page number for menus without a MIDI page command.
- Send the extra bit on all 18 paired knobs as 64. Firmware 126.778 in emulation returned all requested values for two generated variations.
- Source update for Windows. No Windows executable was built for this version.

## 0.9.8 · Shared channels and Windows launch

- Distinguish channels reported by the Summit from app defaults and failed reads. Show the hardware channel steps and a Read channels shortcut when routing overlaps. Replace the local 1/2/3 shortcut with Copy status. Manual routing remains available.
- Let incoming Mod and FX Mod pages update the display on a shared Multi channel without assigning a change to either part. Compare the last sent slot with a later observation.
- Show the running version in the title bar and Settings. Check the Windows source checkout for stale build output on launch.
- Tested with stock 126.778 offline, synthetic settings and MIDI events, native macOS and a Windows x64 cross-build. No physical Summit or Windows runtime verification.

## 0.9.7 · Mode buttons and modulation pages

- Click Single or Multi once to request a switch. Save edits first. Set Global 1, Part A 2 and Part B 3 on Summit Settings 4/33 for switching in both directions. A shared Global channel blocks the return to Single.
- Follow all 16 Mod slots and four FX Mod slots on each part. Page and explicit Panel jumps from Mod Map request the section and slot. Incoming selectors update the display without echo.
- Remember locally browsed pages in ordinary USB menus. Show when Page requires a separate press on the instrument. Explain the hardware-only Master Volume control on selection.
- Added offline tests with stock firmware 2.2 build 2121 (126.778), synthetic Single and Multi frames, desktop clicks and virtual CoreMIDI. Physical Summit and Windows runtime checks remain open.

## 0.9.6 · Summit 126.778 channel routing, menus and Single Init

- Read the three channel assignments from Summit USB on connection and follow live settings edits. Guard the unsupported return to Single on a shared Global channel. Provide manual channel matching and a read retry.
- Send and follow the nine main menu selections. Match firmware page totals and headings. Keep Save, page navigation and row selection local except for supported parameter changes.
- Replace Single Bank D recall with a confirmed, fixed temporary Init Patch. Verify the 527 bytes at build time and the mapped values after readback. Preserve the Multi Bank D action and patch lock.
- Remove the manual Master Volume marker in USB mode. Retain the offline marker and separate Patch Level.
- Checked against offline stock 2.2 firmware reporting 126.778, virtual MIDI and native macOS tests. Windows x64 cross-built. Physical USB and Windows runtime checks remain open.

## 0.9.5 · Shared MIDI channel and Init checks

- Start USB MIDI on Global 1, Part A 1, Part B 1. Remember valid channel changes locally. Keep the simulator on separate channels.
- Allow mode requests, whole-patch changes, current reads and Global notes on a shared channel. Keep Multi parts separate in the editor by using their patch data. Independent live part edits require distinct channels.
- Mark a Single request as pending and retry once on its original part channel after a failed read if the connection stays idle. Report when a Single response is missing.
- Prefer known Init slots. Check the returned sound name and skip mismatches on the next confirmed Initialise. Keep the factory name out of the current title while waiting for a reply.

## 0.9.4 · Unison and the Value encoder

- Active Voices estimates each part’s voice use from Unison and Voice Mode. A held key at Unison 4 lights four lamps.
- Value follows the selected row, switch, patch or bank. Dragging on the patch screen previews the destination and requests one selection on release.
- Show the matching menu row for incoming parameters. A knob or slider can temporarily show its current and saved values before returning to the previous page.
- Mark Master Volume as hardware only. Show any manual marker separately from the sound’s Patch Level. Menu navigation on the instrument remains independent.

## 0.9.3 · Matrix editing and patch synchronisation

- Edit both sources, destination and signed depth in all 16 main slots and four FX slots. Incoming messages update the panel, Menus, Mod Map and Animate indicators.
- Check the current sound on idle Summit USB connections after a successful auto-read. Detect silent changes including hardware Initialise. The app offers a confirmed Bank D Init load and simulated Init settings.
- Return to Single with one click using the selected part channel. Follow Global and part Single messages. Keep the compact Animate display and remove the assignment strip.

## 0.9.2 · Multi performance and patch display

- Play Multi notes over Global by default. Keep Layer, Split and Dual as explicit note-routing overrides. Drive Active Voices from held MIDI notes.
- Offer a hardware switch from the Settings mode menu. Return to Single via Part A or retry via Part B.
- Restore the four-line Single and Multi patch pages, with a local All category filter. Follow incoming mapped menu values in the panel and Menus list.
- Show each Animate assignment under the keyboard. Jump to its Mod Map slots or use computer keys 1 and 2 while holding an app note.
- Accept Animate presses with values 1 and 127. The pads default to 127 with the chart value available in Settings. Physical behavior needs a Summit check.

## 0.9.1 · Patch navigation and Multi mode

- Switch patches with Patch −/+ on the toolbar or panel without a confirmation. Lock patches blocks stepping and Load until you click Unlock. Load and hardware mode changes keep their own confirmations.
- Keep the last Global Multi position when part programs arrive, and keep Single backup titles out of the Multi list. Keep the destination marked Sent if a matching program arrives without bank bytes within 500 ms of submission.
- Read the new mode without waiting for a retired reply in the other format. Report mismatched replies, and allow a confirmed mode request in Settings even when the app already shows that mode.
- Show distinct part names in the selector. Show MIDI channels there when both names match.
- Exercise the change from Single C017 to Multi B008 through virtual MIDI, including both parts of the reply.

## 0.9.0 · Live front panel

- Place the filter response, envelope stages and LFO traces beneath the keyboard. Animate estimated modulation from supported routes, notes, wheels and Animate controls.
- Default to USB MIDI, parameter edits and automatic patch reads for a unique Summit pair. Refresh the factory name index in the background on launch.
- Connect 21 formerly local controls to MIDI. Add 17 alternate targets so shared knobs follow source, LFO selection and sync. Keep Master Volume and Arp Tempo local.
- Check 208 parameter mappings in software. Verify representative paired controls on virtual MIDI ports. Physical Summit and native Windows checks remain pending.

## 0.8.0 · Panel and menu control

- Add two-way FM source, envelope Loop, LFO 3 and 4 selection, waveform and sync. Mark 27 additional Summit mappings for physical verification.
- Edit 90 additional sound parameters from the panel and Menus. Follow incoming parameters on the display. Use the row buttons for patch selection and the octave choices for direct selection.
- Request Single or Multi on firmware 2.2 or later after confirmation. Add Layer, Split and Dual routing for app notes and track releases on both channels.
- Show reference lamps during Compare. Export the exact received current patch from Save. Keep memory writes and initialisation on the instrument.
- Check all 66 panel button targets and extend the virtual MIDI round trip. See [button coverage](reports/buttons.csv) for the remaining limits.

## 0.7.0 · Two-way panel switches

- Add Connect USB and a visible parameter output switch. Enable edits by default for a connected Summit pair. Keep the user's edit setting across patch changes while discarding work for the previous sound.
- Make printed switch choices and lamps clickable. Show larger choices for mapped switches below the panel. Follow received MIDI settings, report channel mismatches and handle consecutive Glide presses.
- Add Chorus Type to the 69 MIDI mappings with a provisional range. Preserve newer input and unsent edits on current patch reads. Clarify which previews and display operations stay local.
- Check panel clicks, patch changes and inbound and outbound switch bytes using native desktop tests and isolated virtual MIDI ports. Physical Summit and native Windows checks remain pending.

## 0.6.0 · Shapes and performance controls

- Add a Shapes view with the instrument above a draggable filter graph, all three envelopes and all four LFOs. Display normalized positions for compatible incoming cutoff and rate pairs.
- Support both wheels, momentary and latched Animate pads, eight Mod envelope stages, main matrix slot selection and additional switches. Expand the allowlist to 68 MIDI mappings. The performance gestures operate independently of parameter output.
- Add local previews for unsupported switches and a visual Compare function. Keep memory operations on the instrument. The app’s four-line display uses known readings. Remote OLED menu switching is unavailable.
- Add curve, panel gesture and virtual port tests. Physical hardware and Windows runtime acceptance remain pending.

## 0.5.0 · Panel display, keyboard and modulation

- Show button selections and source lamps from Single and Multi data. Inspect Voice Mode, LFO types, Animate assignments, envelope loops, filter and effects settings on the panel.
- Browse four-line menu pages in place. Add a searchable Mod Map for 16 main and four FX slots per part with signed depth bars and a link back to each slot.
- Play the Summit from the on-screen keys and highlight incoming notes without MIDI echo. Add a simulator tone and optional computer pitch reference in USB mode.
- Extend the software and virtual MIDI tests. Physical Summit and Windows runtime checks remain open.

## 0.4.0 · Automatic patch values

- Read the current Single or Multi on USB connection, on routed Program Change and after Load or Patch −/+. The read uses a fixed SysEx request for the selected mode and leaves parameter output and patch switching locked unless enabled separately.
- Update the title, knobs, faders and linked menu rows from a valid reply. Keep a reference for the sound and preserve newer MIDI observations. Mark Master Volume as HW.
- Add Auto-read in Settings, a Read patch button and a timeout with a retry. Move Refresh names to Settings. Support read-only Mcurrent files with independent A and B controls. Leave Multi banks and unsupported layouts capture-only.

## 0.3.1 · Automatic patch names

- Show names in the program list from startup, including generated names in the simulator. USB mode uses the built-in factory list offline. Refresh names is optional.
- Ignore damaged cache entries and verify all eight banks on a clean start.

## 0.3.0 · Single backups and menu browser

- Include the 1,024 factory titles for offline lookup. Recognize Summit Single backups and remember addressed slots in the session. Support a local link for exports without an address.
- Show backup positions for 55 of 56 editors where values are valid, including the shared LFO 3/4 rate. Add readouts to the eight envelope sliders and a local Mod 1/2 selector.
- Open all 314 menu entries from the Menus tab. Connect the instrument menu buttons and search across sections. Show values with their source and keep guide defaults separate.
- Keep patch files intact and the MIDI output allowlist unchanged.

## 0.2.3 · Patch selection and names

- Load a Single or Multi slot from the current instrument mode using Bank Select and Program Change. The toolbar and panel Patch buttons share the same confirmation and output lock.
- Show the slot and the source of its name on the front panel. Download Novation’s factory list on request and keep local label overrides for each mode and slot.
- Separate sent requests from incoming program events and clear old parameter edits on a change.
- Add a literal C017 wire test, virtual MIDI coverage and checks for selection, label persistence and panel clicks.

## Windows build tools

- Support Visual Studio 2026 with CMake 4.2+ alongside Visual Studio 2022. Setup, Build and Test accept a year or detect the toolchain. Each generator has a separate build directory.

## 0.2.2 · Patch labels and knob values

- Show the current label in the toolbar and OLED. Simulator patches get generated names. Click either display to label the current session locally.
- Show every knob value and connect the Value encoder to the selection. All 56 editors are available across five large-control pages.
- Expand MIDI coverage from 12 to 33 controls with explicit wire fixtures. Keep 23 local-only knobs outside the MIDI queue. No new SysEx or patch write path.
- Sign macOS builds in a temporary staging folder to avoid Finder metadata changes during packaging.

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
