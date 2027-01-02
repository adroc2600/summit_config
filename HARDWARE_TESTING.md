# Summit acceptance record

**Status for 0.9.10 — no physical tests run.** Automated tests cover software and virtual ports only. Keep a separate result directory for each instrument and firmware. Do not mark a test passed without a dated record, expected and observed results and the relevant log or frame files.

## USB startup and knob checks

1. Start with the Summit disconnected for a passive test. Check that USB is selected and both default preferences are on. Clear both before connecting for passive recording. Verify background factory-name refresh and offline fallback.
2. With an expendable patch and both settings enabled, check the named USB pair at launch and after reconnect. Compare all [paired knobs](PARAMETER_REFERENCE.md) in both directions. Check adjacent odd and even values, endpoints, MIDI order and current patch readback. Alternate cutoff 155, 154 and 155. Expect CC 29 at 77 followed by CC 61 at 64, 0 and 64 respectively.
3. Alternate each Shape, FM and Filter source. Test every free and sync rate and both global LFOs. Verify the other amount stays unchanged. Check the part channel in Multi.
4. Choose a patch with a known Animate or wheel assignment. Compare the direction of the moving cutoff, resonance, envelope and LFO previews with the sound and the settings. Check the MIDI Monitor for unintended outgoing edits while the graphs run.

## Shapes and performance acceptance

1. With low monitoring levels, check a Single and both Multi parts. Compare the three envelopes, LFO waveforms and free or sync codes. Turn the Summit cutoff knob slowly. Log both CC halves at minimum, adjacent steps, centre and maximum. Compare normalized positions and the next current dump. Check the moving marker, passband, slope and resonance separately. The plot is an illustrative model.
2. Inspect all new [panel mappings](PARAMETER_REFERENCE.md) on a test patch. Arm after checking the route. Compare one switch or envelope stage at a time and record the hardware value, MIDI bytes and an independent read. Repeat in both directions. On firmware 2.2 expect section NRPN 62/0 and, for matrix pages only, slot NRPN 0/125 or 25/8.
3. Select an expendable patch with a known nonzero Animate route. Test short presses and latch/release on each pad. Capture CC 114 and 115 with 127 and 0, then clear Animate press 127 and repeat with 1 and 0. Check the audible result and record the value sent by each physical pad. While holding a mouse note, press computer keys 1 and 2 and verify releases on mouse-up and focus loss. Confirm a pad has no lingering effect after the app loses focus.
4. Check pitch extremes, centre return, modulation retention and reset. Repeat on each part and ensure neutral values go to the original channel. Check no incoming performance events are echoed. Avoid the wheels, keyboard and Animate pads when passive monitoring is required.

## Check all 66 buttons

Use the [button checklist](reports/buttons.csv) as a worksheet. Record firmware, mode, channel, direction and the actual MIDI bytes for each control. Leave an unobserved direction unknown. In particular, a requested value and a confirmed change are different observations.

1. Check FM Source in all three oscillator pairs. Check Amp Loop, then Mod 1 and Mod 2 Loop independently. Switch global LFOs and verify both Type and Sync on each. Change the clock division and ensure the Sync switch does not change with it. Test the 27 supplementary mappings with a backed-up patch.
2. Test Row 2 and Row 3 on the patch display. Confirm that changing a number and bank uses the normal patch confirmation. Verify both octave directions and Compare press and release.
3. Open Osc, select Diverge and check both Value directions, the encoder and the Menus view. Change Diverge on the Summit and check the app row. Repeat using the menu entries in [the editor list](research/editor.csv). Confirm uneditable rows never send a parameter.
4. Save edits and use firmware 2.2 or later with distinct channels. Click Multi once and then Single once. Neither should show a confirmation. Check NRPN 62/0 with value 1 on Global for Multi and 0 on a part for Single. Verify the display, new read and old note releases. Repeat with Settings → Patch mode. With parameter output off, a local Settings change may schedule a read but must never emit a mode NRPN. Select A and return to Single with one click. Repeat with B. Neither return should prompt. Record the hardware Single indication and channel. Verify the app returns to Single and reads the new sound without sending the mode command back. Sweep LFO 1 rate and confirm it cannot change mode.
5. In Multi first verify one Global note and its matching release with no layout override. Check the audio in Layer, Split and Dual and verify no doubled notes. Then check explicit Layer on both part channels and Split around the first B key. Test changing the boundary and selecting Dual. Verify Note Off on every active channel. Confirm the physical layout stays unchanged.
6. Open Save on a received sound and export the frame. Compare it byte for byte with the received data. Repeat after a fresh read. Save any work and confirm that the target Bank D slot is still an Init sound before testing. Lock patches and check that Initialise is blocked. Unlock, cancel Initialise and check for no program change. Confirm Initialise and verify the named Global bank and program, then the current reply. Repeat for Init Multi with two expendable parts. No patch write should appear.

## USB channels, menus and Initialise

1. Save work first. Record the instrument build and the firmware release shown by Components. Match Global, Part A and Part B to 1 on both sides. Use CC/NRPN and Bank/Patch Rec+Tran. Compare the two Multi parts with the current reply. Play one note and verify one Note On and one release.
2. Check the title bar for the release number and connect with Auto-read on. Expect one settings request (44 hex) and a current read. Check that **Read channels** retrieves the three values and the app sends no configuration changes. In shared Multi press Single in the app. Expect guidance and no false transition. On the Summit move to Mod slot 2 then FX Mod slot 4. Check that the displayed slot follows without attributing the message to either part. Click Copy status in Settings and verify the numbers against the MIDI monitor. No notes, file paths, patch names or SysEx payloads should be included. Press Single on the instrument to return.
3. Select Part A 2 and Part B 3 on Summit Settings page 4. Verify both app fields follow the encoders. Repeat the read and check that the three selectors agree with Summit reported A 2, B 3, Global 1. Verify the conflict warning clears. From Multi Part A expect `B1 63 3E`, `B1 62 00`, `B1 06 00` for Single. Check again via Part B on B2. Confirm the mode on the physical display. Record any discrepancies.
4. With an expendable sound in Single, check patch lock and Cancel send nothing. Confirm Initialise once. Expect only the fixed 527-byte temporary frame and an optional current read. Compare the payload with the [Novation reference](docs/TRANSFER_RESEARCH.md#matrix-and-initialise). Check Init Patch, the mapped settings and ArpChance. Reselect the original stored program to verify no overwrite.
5. In Multi, confirm the offered Bank D destination contains Init Multi. On factory D127 expect `B0 00 00`, `B0 20 04`, then `C0 7F`. Check both parts and the name. Verify no Single frame was sent.
6. Verify that a shared-channel incoming knob message cannot change either part directly. Confirm a subsequent Multi read updates the correct part. Restore separate channels on both devices and verify independent A and B editing.

## Random and Undo

1. Start quietly on an expendable Single sound. Read the current patch, click **Random**, wait for the queue to drain and read the patch again. Compare the oscillator, filter, envelope, LFO and effects controls on both devices. Check for a stable name, slot, Patch Level and modulation matrix. Confirm no bank, program, save or performance commands.
2. Adjust one generated control manually and choose **Undo**. Confirm the manual edit survives and the remaining changes revert. Repeat in Multi for A and B separately and compare the untouched part after each batch.
3. Check that Random is unavailable during file preview, while patches are locked, with output disabled and on shared Multi channels. Confirm a patch change clears Undo and pending edits.

## Page selection on Summit 2.2

1. With Global 1, A 2 and B 3, click **Mod** and step through slots 1–16. Check that the arrows stop at the endpoints. Expect section 6 on NRPN 62/0 and slot 0–15 on 0/125. For **FX Mod**, expect section 9 and slot 0–3 on 25/8. From FX slot 3 press Next. Check for `B0 63 19 B0 62 08 B0 06 03` and slot 4. Repeat via a **Menus** row and the **Mod Map** list, **Edit slot** and **Panel** controls. Expect the slot on a later tick than the section. Filter the list and check for no output. Verify the four fields remain unchanged.
2. Step on the Summit and check the app screen and Mod Map. Expect zero echoed selectors. Compare two current replies with only the FX slot changed. Check absolute offset 370. Repeat in Multi with different A and B choices. Look for independent offsets 370 and 882, and B1 and B2 controller messages. Select the same part on both displays.
3. In Osc and Env, advance to page 2 on each device separately. Leave and reopen each section. Compare the remembered page. Record any actual Page or row MIDI traffic. Verify the app does not send a placeholder control change. Repeat in the other ordinary menus and on the Multi home pages.

4. Open each of the six sound menus on Front Panel. Click every numbered page and each populated row. Check the displayed fraction, the highlighted row and the absence of outbound edits during navigation. Compare Osc 9 and Arp/Clock 1 with the hardware-only and local controls described in the [guide](USER_GUIDE.md#browse-summit-menus).
5. On the instrument select FX page 6, row Type and change Value. Check for NRPN 25/44, the matching row in the app and no echo. Close and reopen FX. Leave the instrument on page 1 and change Type with the app. Return to page 6 on the instrument and compare the choice. Repeat for the [other new editors](docs/TRANSFER_RESEARCH.md#sound-menu-value-tests), including LFO Repeats above 1 and ArpChance at 10%. In Multi check the inactive part stays unchanged.

## Two-way switch checks

1. After the passive checks, verify the selected Summit ports and make sure **USB edits on** is visible. Use a backed-up test sound. Test the button, printed choices and enlarged controls for all three oscillators, both local LFOs, filter, Voice Mode and effects. Compare the bytes to [the parameter list](PARAMETER_REFERENCE.md). Check Chorus Type codes 0, 1 and 2 separately on the installed firmware.
2. Change each setting from the instrument. Check the incoming channel, lamp and display. No edit should echo. With **USB edits off**, reception should continue. Check that a message on the wrong channel gives a routing hint and leaves the active sound unchanged.
3. Switch patches in both directions with edits on, then repeat with edits off. No old edits should be sent to the new patch. Verify the original output preference. Check the current sound after the instrument has settled with **Read patch**.

## Panel and keyboard checks

1. After setup below, load a known Single then a Multi. Compare both parts against the panel. Record voice mode, oscillator wave, range and source, FM and filter sources, LFO types and sync, envelope selection and loops, arp, chorus, delay, reverb and bypass. Photograph discrepancies with firmware and slot.
2. Press the app’s Osc, Env, LFO, Voice, Mod and FX Mod buttons. Compare the initial values, row alignment and page order with the hardware. Check the home Patch, Bank and Category labels and the four Multi pages. Verify incoming linked parameter edits select the matching row. Record any MIDI observed when opening a menu without making an edit. Check the Mod Envelopes selector. Verify passive browsing and route inspection do not send edits. With output on, check both matrix selectors as described below.
3. Compare each route on Mod Map with its hardware slot. Include both depth signs, both sources, zero depth, a route using Animate and one FX slot. Press both Animate pads. Check the compact display, search Mod Map for each pad, and compare the assignment count separately from the Hold observation. Edit each field in both directions for slots 1, 16, FX 1 and FX 4 on both parts. Verify the channel, source order, signed depth, destination, panel display and no echo. Check each remaining slot before marking its mapping verified.
4. With low monitoring levels, Local On and MIDI echo disabled, press two physical keys. Confirm the sounding notes, highlights, Active Voices count, separate releases and no outgoing notes. Compare Multi row colours and note that held notes cannot identify the hardware voice allocator. Check optional Computer note tone separately.
5. Verify the output destination first. Test a white key, drag onto a black key and release. Compare the pitch and channel in MIDI Monitor, including A and B. Check tab changes and loss of focus while a note is down. Stop if a note sticks. Check computer audio with Simulator and hardware MIDI disconnected.

## Unison, display and Value

1. Save edits first and keep the monitoring level low. In Single Poly hold one key and choose each Unison setting on Voice page 1. Compare the encoder, menu and LED count with 1, 2, 3, 4 and 8. Check another held note, all three mono modes, release and the 16-light limit. Record release tails separately.
2. In a Multi Layer test A at 2 and B at 4. One Global key should light two blue and four orange lamps. Check part-channel notes and the eight-light limit on each row. Confirm that MIDI echo does not double the count.
3. With distinct channels, compare each of the [nine menu selectors](MIDI_PROTOCOL.md#menu-selection) in both directions. Press the button again to return to the correct home screen. Verify Save, Page, row selection and received selections never emit menu requests. Test Single Global and both Multi parts. Repeat with output off and check incoming display changes. Record any page or cursor differences. Select Unison, move Resonance and check that Value edits the visible setting. Check both matrix sources, destination and signed depth.
4. Drag the patch encoder and verify no program leaves before release. Check patch lock. Verify Master Volume shows HW without a pointer or manual edit on USB. Change Patch Level and check HW is unchanged. In the simulator confirm the manual M label.

## Controlled test

1. Read [the capture procedure](docs/TRANSFER_CAPTURE.md). Record OS version and architecture, app version, Summit firmware, port names, channel assignments, PatchCue, mode, Multi type and original MIDI settings. Use a test patch you can share, back up important sounds independently, lower monitoring volume and remove DAW echo routes. Do not press Save or Initialise.
2. For passive checks clear **Auto-read patches on USB** and **Enable edits on Summit USB** before connecting. Use Local On, CC/NRPN Rec+Tran and Bank/Patch Transmit. Match routing in Settings and keep **Enable parameter output** off. Check that moving Amp Attack generates CC 86 on the correct channel. Move a second control and confirm no OUT event. Verify loss of the input on unplug and disarmed reconnect before tests that require captures.
3. In Single record Attack, Sustain, Resonance and signed Amp Env depth one at a time. Verify the active envelope source on the hardware. Record displayed and transmitted values. For Glide check both states. For FM select manual amount, verify firmware and capture the complete selector, data sequence and channel for each path.
   Repeat for the added rows in the [parameter table](PARAMETER_REFERENCE.md). Use Manual for oscillator shape and turn delay Sync off. Record the three messages for VCA gain and arp rhythm separately. Verify that CC 38 moves only oscillator 2 Mod Env 2 pitch after a prior NRPN. Confirm that purple knobs and patch labels generate no output.
4. Use **Set reference** on observed values. Change one physically. The pointer should follow the new observation while Ref remains fixed. Check numeric difference. Keep absolute physical position marked unknown. Enable output only after confirming the destination. Move one known value a small amount in the app, observe OUT and verify the result independently on the instrument or by a before/after dump. Check **Restore selected** against that original observation. Neither an OUT row nor a matching echo proves success. Disable output.
5. Record intentional patch changes, with bank/slot and displayed mode. Confirm pending edits disappear and parameter output retains its previous setting. For Multi, verify Part A and Part B separately on distinct channels. Use different initial values and confirm the other part stays unchanged during each operation. Repeat with Layer, Split and Dual. Do not select Both.
6. Collect the raw examples below. Restore the original MIDI settings when done. Do not send any capture back to the instrument.

## Automatic current sound

1. Record firmware, Global and mode. Turn off PatchCue or confirm the queued sound before comparing. Keep parameter output disabled and patch switching locked. Choose Single, enable Auto-read and connect the Summit input and output. Check the independent monitor for exactly the [fixed read request](MIDI_PROTOCOL.md) and a complete 527-byte response.
2. Verify the title and blue values against the Summit and an independent PCurrent backup. Check signed values, zero, both LFO rates, both Mod envelopes, the four Amp faders and the filter. Check Master Volume stays HW and physical positions remain unknown.
3. Repeat in Multi and verify a 1,039-byte reply. Compare both parts separately, including the shared rate and the two Mod envelopes. Change sounds on the instrument and with Load. Step quickly, then check that the final selection wins. Turn an observed knob while waiting for a reply. Compare the new value and the first reference. Inspect the read log separately from the bank and program messages.
4. Test missing replies and Retry read, mode change, disconnect, opt-out and a manual backup. Verify that idle checks occur only after a successful read, at least 1.5 seconds apart on named Summit USB ports. No checks should occur after timeout, while playing, in Capture or with Auto-read disabled. Initialise a Single on the Summit. Check the name, knobs and matrix. Repeat on one Multi part and confirm the other part stays intact. Verify no patch payload is sent. Disable Auto-read for the passive tests below.

## Patch selection check

Protect unsaved edits and keep parameter output disabled. Use an independent monitor. Record firmware, Global channel, mode and the displayed bank and program throughout.

1. With Bank/Patch on Rec+Tran, change a patch on the instrument. Check received bank and program on Global and the **IN** indicator. Verify no output. Confirm that a missing bank never displays a guessed factory title.
2. In the app select C017. Choosing the menus and cancelling the first **Load** confirmation must send nothing. Confirm **Load** and check `B0 00 00`, `B0 20 03`, then `C0 11` on channel 1, adjusting status for the actual Global channel. Verify the display independently. Record any PatchCue behavior.
3. Check **Patch −/+** on the toolbar and panel, including B127 to C000. Test a first step and stepping after a disposable edit. Neither should open a dialog. Verify **Lock patches** prevents both stepping and Load until **Unlock**. Repeat in Multi. Ensure no program message goes to Part A or B. Change one part and verify the Multi position survives. Compare the next step, Multi title and each part’s filter and attack against the hardware.
4. Compare a known factory slot against the optional list and test a local override. Changing the label must produce no MIDI. Return to the slot and check that the override persists. Clear it to restore the factory name.

## Single backup viewer

1. With parameter output off and patch switching locked, send **PCurrent** by USB. Check the name and the displayed Amp ADSR values against the instrument, then compare cutoff at adjacent steps. Confirm all physical positions remain unknown and that there are no OUT rows.
2. Send a Single bank from the instrument. Confirm that its addressed slots match independent Components exports. Switch to one slot, then an uncached bank, then the first slot again. Only the first slot should recall the matching snapshot. Check for missing or truncated messages.
3. Import an unaddressed Single, verify preview isolation and explicitly link the correct slot. Confirm changing the file selection produces no MIDI. Compare both Mod envelopes, LFO 3/4 and the Mod and FX Mod menu fields. Record discrepancies by firmware, raw bytes and before/after display.

## Acceptance matrix

| # | Check | Required evidence | Status |
|---|---|---|---|
| 1 | USB connection | Correct selected ports, receive, disconnect, disarmed recovery | Not run |
| 2 | Current sound | PCurrent and Mcurrent exports with unsaved edits | Manual and automatic hardware tests pending |
| 3 | Patch values populate controls | Independent display and decoded dump agree across sections | Single and Multi files tested. Hardware pending |
| 4 | Panel to app | Values, channels, ranges and no echo | Not run |
| 5 | App to instrument | Outgoing bytes and independent observed result | Not run |
| 6 | Reference stability | Reference remains fixed during both edit directions | Not run |
| 7 | Parameter restore | Correct address, channel and original value | Not run |
| 8 | Physical patch change | Bank/PC sequence, state invalidation, then retrieval | Software tested. Physical verification pending |
| 8a | Application patch selection | Bank and program timing, confirmation, lock, mode and independent hardware display | Not run |
| 9 | Matrices | All 16 main and four FX slots checked independently | Gated on addresses and enums |
| 10 | Part isolation | A/B before and after in all three Multi layouts | Not run |
| 11 | Save and export | Raw export byte identity, unknown regions preserved after codec changes | Raw untested. Modified export gated |
| 12 | Read safety | Monitor only the three fixed read requests. In a separate confirmed Single Init test allow exactly the fixed temporary sound. No settings or stored writes. |

## Files to provide for Phase 3

Choose **Capture → Export pair** after each experiment. It creates a timestamped directory. Label each folder after export and keep the contents intact. Use **MIDI Monitor → Export log** before changing the setup. If any transfer appears incomplete or multi-frame include the whole log and note the event count.

| Suggested folder | A | B |
|---|---|---|
| single-repeat | Freshly loaded Single, PCurrent | Same PCurrent again without any edits |
| single-attack | Same fresh starting patch | Change only Amp Attack to a recorded second value |
| single-depth | Known Amp Env depth | One different value. Repeat for negative, zero and positive |
| single-frequency | Known cutoff | Change to an adjacent value, then repeat around a coarse step boundary |
| multi-repeat | Fresh Multi, Mcurrent | Same Mcurrent again |
| multi-a and multi-b | Same freshly loaded Multi per experiment | One Amp Attack edit in only the named part |
| matrix and fx-matrix | Known route | Change one source, destination or depth per experiment, including slot numbers |

Include **A.syx**, **B.syx**, **diff.tsv**, **metadata.txt**, corresponding monitor TSVs, and an independently downloaded **stored** version of the same patch from Components if possible. Include displayed names, categories and all known before/after values. For name and category experiments use only non-destructive changes supported by the instrument. An unchanged repeat and a Single Attack pair are the most useful first delivery. No whole bank is required.
