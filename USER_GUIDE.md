# Using Summit Studio 0.9.10

## Connect a Summit

1. On the Summit set **Local** to **On** and **CC/NRPN** to **Rec+Tran**. For patch selection set **Bank/Patch** to **Rec+Tran**. Turn off any DAW MIDI echo.
2. Match the patch mode and channels in **Settings**. Use Global in Single and the appropriate part channel in Multi. USB MIDI is selected on startup. The app opens one uniquely named Summit pair and enables parameter output and automatic reads by default. Check both ports. If there is no unique Summit pair, choose the ports in Settings.
3. **USB edits on** means app edits to mapped parameters are enabled. Named Summit input and output ports enable this by default when both open. With other interfaces check the destination and enable **Settings → Enable parameter output**. To stop parameter edits, click **USB edits on** or clear the setting. Incoming data, patch reads, patch switches and performance gestures have independent controls.
4. For a quick check, select **Oscillators & FM** and click **Wave** on Oscillator 1. The lamp and the larger choices below the panel should change together. Look for **OUT** in **MIDI Monitor**. Now press Wave on the instrument. Check the **IN** messages and the selected wave. A pending edit is the value requested by the app. **Read patch** refreshes available settings from the current sound.

## Front panel

The app opens on the full instrument. Choose **Panel only** to hide the editing tools. The bottom strip still identifies the simulator or connection, patch context and selected value. Click **Show tools** or press Escape to return. If a numeric editor has focus, Escape first cancels entry.

Use the **Full Summit** menu to enlarge one of seven sections or select **Large controls** to browse all 56 controls with the page arrows. This view opens on the page containing your selection. Double-click the background or a hardware-only control in a section to zoom. Double-click the background again to return. The zoomed view selects an editor within that section if available. Set reference still covers the current part.

Click the patch title or the on-screen OLED to enter a local name of up to 20 characters. Press Return to apply it. USB labels for known slots persist on this computer, keyed by Single/Multi, bank and program. A label applies across connected Summits. Clear it to return to the factory name or slot number. Labels without a known location last only for this sound. The simulator generates its own names. Editing a title never renames the hardware patch.

Drag a knob vertically. The **Value** encoder beside the OLED follows the displayed selection. Hold Shift for finer steps. Cyan numbers identify MIDI-capable knobs. Purple numbers show local settings that cannot transmit. Orange numbers show pending edits while the inspector retains the last observation. A dash means unknown. In USB mode, blue numbers come from the current Single or Multi reply or a matching backup. New MIDI observations and local edits take priority. Check your route before editing. See the [control list](PARAMETER_REFERENCE.md).

Hover to inspect a button. Click the button to advance its setting, or click a printed label or lamp to select the corresponding value directly. For mapped switches such as Wave, oscillator Range, Shape Source, LFO 1/2 Type and Voice Mode you can also use the larger choices below the panel and **Value −/+**. The screen follows received switch values on the selected part. If the message comes from another part or channel, the bottom strip tells you where it arrived.

Hold **Compare** to view the reference positions on the panel. Release it to return. This is a visual comparison. Orange lamps show choices such as Voice Mode, oscillator range, waveform, LFO type and range, filter shape, effects and envelope loops. In Multi the A and B pads choose the editor target. The source lamps follow the patch where available. Shape, FM and filter envelope depth follow Source. Rate and Delay Time follow Sync. Check the active parameter and address in the inspector. Active voice allocation is unavailable.

## Random and Undo

Start at a low listening level. Choose a Single patch or select **Part A** or **Part B** in Multi. For a sound you want to get back, let the current patch finish loading first. Check **USB edits on** and make sure patches are unlocked. You can also try the controls in the offline simulator.

Click **Random** beside **Patch +**, then play a few notes. Each click creates a variation of the current sound. The generator chooses a pluck, pad, bass or lead envelope, balances three oscillators, and varies the filter, modulation envelope, LFO, chorus and reverb. Existing routing, modulation slots, arp settings, tuning tables, Patch Level and Master Volume are preserved. These settings and the starting sound can affect the result. The individual edits take about a second to send. Wait for the button to light up again to try another variation.

**Undo** restores the values from immediately before the last Random on this part. It skips controls you have since changed to another value. It needs known starting values for every change. If those were missing, click **Read patch** and wait for a reply before generating another variation. Changing programs, reconnecting or disabling output clears the undo history. **Set reference** and **Compare** remain separate.

Random edits temporary sound memory. The patch name and number stay the same. To keep the variation, use **Save** on the Summit and choose the destination there. Switching patches without saving discards unsaved edits.

## Front panel graphs

Use **Front Panel** to play the keyboard while watching the filter, three envelopes and four LFOs. The graphs remain visible in section zoom. **Panel only** and **Large controls** hide them. In Multi choose A or B for the corresponding part.

- **Filter** plots relative response, cutoff, resonance and bandwidth. Drag across the graph to set the cutoff or Shift-drag vertically for resonance. With USB edits enabled these gestures change the sound. The orange marker follows estimated cutoff. A grey line marks the base value when they differ.
- **Envelopes** show attack, decay, sustain and release in that order. A moving dot follows note attack, looping, sustain and release. The loop count uses the Repeats setting when available. The graphs also respond to changes in envelope times.
- **LFOs** show the current waveform, rate or sync code and an estimated playhead. Sync divisions are visualized at relative speeds. Sample and hold uses example values.

The model combines the filter envelope depths, keyboard tracking, LFO 1 filter depth and supported matrix routes. Try an Animate pad with a route to filter frequency or resonance. Two modulation sources in a slot interact, so a second source at zero can prevent movement. Look up the assignment in **Mod Map**. The graph is a visual estimate of one voice. It cannot recover hardware phase, exact timing, external modulation or measured audio. It never sends the animation back as MIDI. Knob values continue to show the base settings.

## Animate and wheels

**Animate 1** and **Animate 2** turn cyan when a nonzero route uses the pad. Press a pad to see up to two active destinations and signed depths in the small lower-left display. Search **Mod Map** for **Animate 1** or **Animate 2** for all assignments, including FX. In Multi, select A or B to see that part’s routes. A zero depth has no effect. A second source such as the mod wheel can reduce the effect to zero.

Hold a key on your Summit and press a pad in the app. To play using just the computer, hold an on-screen key with the mouse and press **1** or **2** on your computer keyboard. Alternatively turn **Hold** on, click a pad and play a note. Click the same pad again or turn Hold off to release it. Orange marks an active command or incoming Hold value. The app sends to the selected part in Multi.

The **Animate press 127** setting uses a full-scale press by default. If the patch has a nonzero assignment and the pad has no effect, clear this setting to try Novation’s chart value of 1. Release sends 0 in either case. Both press values are accepted on input. Listen through the Summit audio outputs. The computer test tone has no patch modulation.

Drag **Pitch** up or down. It springs back to centre on release. The **Modulation** wheel retains its position. Double-click it to return to zero. Changing parts or leaving the panel releases app-owned gestures. In USB mode the wheels and pads work independently of parameter output, like the keys. Avoid touching them during passive monitoring. The optional reference tone uses a simple two-semitone bend and vibrato. Listen to the Summit to hear its actual assignments.

## Mode and patch buttons

- With firmware 2.2, both USB MIDI ports connected and parameter output enabled, save your edits and click **Multi** or **Single** once. Both switch immediately without a dialog. The app sends Multi on Global and Single on the selected part’s channel. With the patch screen open, click the mode again to retry. The app uses Part A for a Single retry. Hardware selections also update the app. A question mark means the switch is unconfirmed. Both patch buffers can answer in either mode, so check the hardware display.
- The home screen shows the sound name, **Patch**, **Bank** and **Category**. Category displays the app’s unfiltered **All** setting. The Summit’s own filter is unavailable over MIDI. A dash means an unreported number or bank. **Row 2** selects the number and **Row 3** the bank. In Multi the number and bank are on **Rows 3 and 4**. The encoder normally shows the patch number. Select the bank row to see the bank letter instead. Drag to preview a destination, then release to request one selection. Both the encoder and **Value −/+** follow Load confirmation and patch lock rules. Page through the Multi to see the selected part, levels and split, and octave pages. Unverified fields stay blank or show a dash.
- **Save** opens the Save pages. In the regular panel view, **Export received .syx** writes a new file in the folder you choose. It copies the exact last received Single or Multi. To include later edits, click **Read patch** first and wait for a successful reply. File preview, local labels and pending edits cannot change the exported bytes. Use the Summit to store a patch in memory.
- **Initialise** in Single asks before replacing the temporary sound with Novation’s Init Patch. Make sure the hardware is in Single. Save any edits you want to keep. Stored programs are untouched. The app checks the returned name and mapped values when Auto-read is on. In Multi, Initialise loads a Bank D program, normally D127, and replaces both parts. The slot can contain a custom patch. Use the Summit to reset just one part. **Lock patches** blocks both app actions.
- **Compare** shows available reference values and lamps while held.

**Verification** — Check [the button list](reports/buttons.csv) for individual controls. FM Source, Amp and Mod Loop and global LFO Select, Type and Sync use provisional Summit mappings. Check their response on your firmware. Chorus Type also uses provisional codes. Choose Dual filter shape on the instrument.

### MIDI channels and returning to Single

On Summit Settings page **4/33**, set **PartA Chan** to **2**, **PartB Chan** to **3** and **Globl Chan** to **1**. On page **6/33**, choose **Rec+Tran** for **CC/NRPN** and **Bank/Patch**. To keep the changes after power-off, press **Save** with Settings open only if you also want the current patch as the startup sound. [Novation’s Settings guide](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail) explains this behavior. The app follows transmitted channel edits. In app **Settings**, click **Read channels** to check all three. Look for **Summit reported   A 2   B 3   Global 1** in the same order as the Summit. **App only** means the numbers are local or cached. **No reply** means the read failed. You can still select matching channels manually. The app never writes the hardware settings.

With all three channels on 1 the Summit accepts the command to enter Multi, then ignores Single and menu requests sent to Global. Press **Single** on the hardware to return. The app can still receive the selection, play Global notes, select programs and read either sound. The app follows incoming Mod and FX Mod page numbers on a shared channel, but it cannot identify which part sent them. The fields shown belong to the part selected in the app. Separate channels enable per-part edits, wheels, Animate and app keyboard overrides. Avoid partially overlapping assignments.

When an overlap is detected, **Read channels** also appears on the full front panel. Try it after setting the two part channels on the instrument. With separate channels, save edits, then click **Multi** once and **Single** once. If either fails, click **Settings → Copy status**. The clipboard report includes the app version, platform, open ports, channel source, patch read status and recent selector activity. It excludes names, notes and raw SysEx. Nothing is sent externally.

## Play the keyboard

Click any of the 61 keys in **Full Summit**. Click lower on a key for more velocity. Drag to another note or release to stop. Simulator plays a sine tone through the default computer output. It opens no MIDI ports.

In **USB MIDI**, check both selected ports and the channels before playing. By default a click sends one note to Global in Single and Multi. The Summit applies its own Multi layout to Global performance data. This is independent of **Enable parameter output** and **Lock patches**. File preview disables keyboard transmission. For passive observation avoid clicking the keys.

In Multi, **Layer** plays app notes on A and B together. **Split** sends lower notes to A and MIDI 60 and above to B by default. Shift-click a key to select the first B note. **Dual** plays the selected part. Click the outlined layout again to return to Global. The blue outline shows the app routing. The orange lamp shows the layout in the last received Multi. Set the physical keyboard layout separately on the Summit.

**Active Voices** estimates voice use from held notes, **Voice Mode** and **Unison**. With a polyphonic sound and Unison 4, one key lights four lamps and two keys light eight. Mono modes count one stack while any key is held. Single has 16 orange lamps. In Multi the top eight are blue for A and the bottom eight orange for B. A Global Layer note uses both parts’ settings independently. When the split or hardware Dual selection is unavailable, the app uses the selected part for Global note lights. Until Unison is known it counts one voice per pitch. The Summit’s release tails and voice stealing decisions are unavailable.

Use **Local On** on the Summit to hear its physical keys through the synth. Monitor the Summit’s audio outputs for the sound of the patch. Notes received on the configured channels light the corresponding keys together without being sent back. **Settings → Computer note tone** adds a simple pitch reference on your speakers for both incoming and clicked notes. It starts off in USB mode. It does not stream the Summit’s audio.

## First minute

On Windows 11 x64, extract the ZIP and open **Summit Studio.exe**. On macOS, open **Launch.command**. For this offline walkthrough, select **Settings → Source → Offline simulator**. The **Simulator** label means no MIDI endpoints are open. The test sound contains generated numbers for all 56 controls. These are examples, with no claim about any factory sound.

1. On **Front Panel**, select Resonance and press **Move control** to simulate a physical movement. The purple reference stays in place while the main pointer follows the observation. The inspector shows the simulated physical position.
2. Drag vertically to edit. Hold Shift for finer control. Double-click a continuous control to type its displayed value, then press Return. Escape cancels. The bipolar field accepts negative values. Click Glide to toggle it.
3. Press Tab to move focus, use arrows for four steps or Shift plus arrows for one. Return opens numeric editing. Backspace, a secondary click or **Restore selected** recalls one captured reference using the normal edit path.
4. **Set reference** replaces the selected part's references with observed and local values, skipping unknown and pending fields. **Patch +** loads a different simulated test patch. Changing the simulator's mode in Settings starts a new session. Select **Multi** and switch parts on Front Panel to try independent edits.
5. To practice captures, choose **Capture → Test frame → Set A**. Press **Test frame** again, then **Set B**. The byte comparison is synthetic. **Partial frame** exercises the timeout. Try disconnect and reconnect in Settings.

## Read the indicators

| Indicator | Meaning |
|---|---|
| Main pointer, handle or switch | Current patch value, MIDI observation, local setting or an explicit unknown. It can differ from both the requested value and the physical position. |
| Purple marker and Ref | Reference for the current sound context. The simulator starts with a saved reference. The first current patch reply supplies a reference for each available value. Set reference lets you replace it. |
| Δ, orange or blue arc | Observed value minus reference. Orange arcs mark increases, blue arcs mark decreases. A restored value appears green. |
| Arrow and orange value | Queued or dispatched edit. The inspector footer distinguishes the two. Sending cannot establish an observed hardware value. |
| Physical | A separate marker is available for simulated movement. Hardware CC and NRPN reports do not prove absolute pot position. |
| Stored and Init | Stored can come from a simulator patch or a matching Single bank entry. Init remains unknown until separately verified. A dash means unknown, including when disconnected. |

## Connect the instrument

Keep playback levels low and use an expendable test sound. Protect any existing edits. Close Components, DAWs and external MIDI echo routes. Connect directly by USB. On the Summit confirm the actual **Global**, **Part A** and **Part B** channels. For two-way testing set **Local On**, **CC/NRPN Rec+Tran** and **Bank/Patch Rec+Tran**. See the [Summit settings guide](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail). Record your old settings before changing them.

1. In **Settings**, choose the matching patch mode. For passive monitoring, clear **Auto-read patches on USB** and **Enable edits on Summit USB** before connecting. Avoid the keys, wheels, pads, explicit reads and patch switches. Change Source to **USB MIDI**. Check both endpoint names and identifiers. A single pair matching Summit is selected automatically. Use the port menus if needed. A name match is only a suggestion. Keep output disabled during initial observation.
2. On connection Auto-read checks the channels on named Summit USB ports. Check the three numbers against the instrument. The app remembers a valid set as a fallback. Use **Read channels** after changing settings. Verify that the app says **Summit reported**.
3. Observe a supported control on **MIDI Monitor**. If nothing appears, check ports, cable, Local and CC/NRPN. If a message appears without a control update, check channel, supported mapping and range. Check **Summit firmware 2.1 or later** for hardware FM output, tuning table selection, ArpChance, chorus Mode and delay TimeMode, Type and Output. Use Components separately to check the version.
4. Capture any comparison references you need. For a transmission test, verify the destination once more and check **Enable parameter output**. Start with a small change to a known parameter. The monitor records OUT on submission and IN only on reception. Check the instrument independently. A looped-back message cannot verify synchronization.
5. Uncheck **Enable parameter output** when finished. Your choice stays in effect across patch changes. Input loss disables output. A device change resets the session and checks the USB defaults for the new ports. If the hardware changes patch silently, disable output and check the Global channel and Bank/Patch transmission. Switch sources and back to start a fresh session without the old location or references.

## If a knob changes only on screen

Check **USB edits on**, the input and output, Single or Multi routing, the selected part and **CC/NRPN → Rec+Tran**. Check **Summit firmware 2.1 or later** only after verifying that version for FM amounts and tuning selection. Ensure the chosen patch actually uses the source you are adjusting. For example, turn off Delay Sync to change the free delay time.

**MIDI Monitor** should show two outgoing controllers for each cutoff, oscillator tuning, mixer input, filter LFO depth or free LFO 1/2 rate change. Orange is an unconfirmed edit. Use **Read patch** to check the resulting value. Master Volume and Arp Tempo cannot send a parameter change.

## Select a patch and display its name

1. Save any edits you need on the instrument first. Loading a patch replaces the current sound. Match the Summit mode and Global channel in **Settings**. Check both ports. The separate **Bank/Patch** setting on the Summit must permit reception for app changes and transmission for hardware changes.
2. The app automatically loads all 1,024 names from its built-in copy of the [Summit factory list](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) from Novation. The program menu shows names even before you connect. Single A008 displays Little Grey Bass on a clean installation. A current patch reply can supply the title even without a known slot. The app refreshes the index over HTTPS in the background on startup. Use **Settings → Refresh names** to retry. It sends no MIDI data, labels or captures. An imported Single name supersedes the factory entry. A saved local label overrides both until you clear it.
3. Choose bank **A–D** and program **000–127** on **Front Panel**. The menus set a destination. Click **Load** to request it. Confirm the first **Load** after checking the output and Global channel. **Patch −/+** on the toolbar or app panel switches immediately without asking, including the first press and after edits. Unsaved changes can be lost. Stepping wraps across banks. With no known slot the buttons step from the destination shown in the menus.
4. Check the Summit display. **Sent** means the app submitted a request. **IN** means the app saw an incoming selection, which could be a MIDI echo. **Factory** is a published name and **Local** is your override. A custom bank can differ from the list. Click the title to correct it. MIDI Program Change supplies no patch text or knob values.
5. Use **Lock patches** to block Load and stepping until you click **Unlock**. Each patch change clears previous values and pending edits, retains the parameter output setting and looks up the new slot in any loaded Single backup. Check the new sound before editing. In Multi, patch requests use Global for the whole sound. A program on Part A or B refreshes both sounds while preserving the last Global position. A part program alone cannot establish which Multi is selected.

If the title says **Choose a patch**, the app has no current program. Select one on the Summit or use **Load**. A program number alone means the bank is missing. A part number alone cannot identify the overall Multi. Look for Bank Select and Program Change on Global in **MIDI Monitor**. If the synth stays on the previous sound, check **Bank/Patch**, the output port, Global channel, mode and any queued selection on the Summit.

## Fill the controls without turning each knob

Choose **USB MIDI** in **Settings**. Match the Summit’s **Single** or **Multi** mode. Select the Summit input and output and match the Global channel. **Auto-read patches on USB** is on by default for Summit-named ports. For a different interface, verify both ports and turn it on explicitly. You can read with **Enable parameter output** off. The app requests the current sound once on connection, after an incoming Program Change on a routed channel and after selecting a patch in the app.

After a valid reply on Summit USB, the app checks the current sound about every 1.5 seconds while idle. This catches **Initialise** and edits that produce no MIDI message. Release held notes and gestures and leave Capture to allow a check. Checks stop on timeout, disconnection or disabling Auto-read. Use **Retry read** to resume.

When **Reading...** finishes, check the title and blue values. A supported reply can supply 55 controls plus both modulation envelopes for each part. In Multi mode, click the **A** or **B** pad on the panel or choose **Part A** or **Part B** on the toolbar. The selector shows the two part names. When both names match, it shows the part channels instead. Hover over it to see the shared name. The Multi title stays above the bank list. Switching the view leaves both sets of values intact. The first reply sets missing references for this sound. Later reads preserve references, edits in progress and local overrides. The read does not select a program, change parameters or save anything. A Summit reply supplies current values even if **Sent** still marks an unconfirmed slot.

**Read patch** requests a fresh copy. Use it after confirming a queued patch on the Summit. If **Retry read** appears, check the ports, the current patch mode and other apps using MIDI. If only the opposite type of patch arrived, check the hardware display. Match **Patch mode** to it or use **Send Multi** or **Send Single** to request the selected mode again. In MIDI Monitor look for an OUT row labelled **Read current Summit Single** or **Read current Summit Multi**, then the matching IN row marked **current buffer**. A missing or incomplete reply leaves unknown fields blank. A matching imported backup may still be visible.

Other ways to load values are available from Front Panel.

- **Manual current sound transfer.** On the Summit go to **Settings → Backup**, select **PCurrent** for Single or **Mcurrent** for Multi, choose **USBport** and press **Go**. The app listens for a complete dump in the selected mode. Use this if automatic reads are off or the instrument does not respond. See [Novation’s Backup instructions](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail).
- **Multi file.** In Multi mode, open one **Mcurrent** export with **Import .syx**. The preview shows the Multi title and each part’s controls. Use the A/B selector to switch views. Change patches to resume normal operation. Multi banks and slot linking for Multis are unavailable.
- **Several patches.** Click **Import .syx** and open a Single bank exported from Components, or send a Single bank from the instrument's Backup page. Select a patch in that bank. The app recalls the matching backup as you switch between slots. The index lasts until the connection, routing or mode changes, or the app closes. Each entry reflects the file or backup at the time it was loaded. Reload it after saving new sounds.
- **One file without a slot.** Click **Import .syx** and open the file. **File preview** displays the name and controls with edits disabled. To associate it with a location, choose the bank and program in the menus, then click **Link A000** or the corresponding slot. Linking stays local for the session. It sends nothing and leaves the file intact. Select the linked slot on the Summit or click **Load** to exit preview. Loading a sound can discard unsaved hardware edits.

**HW** on Master Volume means the Summit provides no supported reading of that knob. Set the listening level on the instrument. The USB control has no pointer or editable estimate. In the simulator **M42** means a manual estimate of 42%. The separate **Patch Level** value belongs to the sound. You can edit it on **Voice** page 3. Arp Tempo is also local. The global LFO **Select** button switches the Rate knob between LFO 3 and 4. Each LFO has separate free and sync settings. The Mod Envelopes **Select** button switches the lower four sliders between envelopes 1 and 2. With USB edits on, both Select buttons send their selection. With output off, the global LFO selector can still change the editor view. The displayed positions reflect patch settings or later observations. The app cannot read the physical position of a stationary knob or slider.

## Browse Summit menus

With USB edits enabled on firmware 2.2, press **Osc**, **Env**, **LFO**, **Arp/Clock**, **Mod**, **Voice**, **FX**, **FX Mod** or **Settings** on the app panel to select that menu on the Summit. Press the same button again to return both displays to the current patch page. Hardware selections travel back with **CC/NRPN** set to **Rec+Tran**. In Multi, use separate channels. With output off, you can still browse locally.

The page arrows stop at the first and last page. The two displays can follow **Page** presses in **Mod** (slots 1–16) and **FX Mod** (slots 1–4). In Multi, select the same part on both sides. Each part has its own slots and the Summit shows the part selected on the instrument. Changing the slot leaves the sources, destination and depth untouched. When a new MIDI selection or fresh patch read supplies the slot number, the footer compares it with the most recent request. This checks the slot value. It cannot verify which screen is visible on the synth.

For **Osc**, **Env**, **LFO**, **Arp/Clock**, **Voice** and **FX**, open **Front Panel** with the tools visible. Click a number beside the enlarged display, click a row, then use **Value −/+**. For example, choose **FX → 6 → Type** to switch between Original, CrossFed and Dual. The edit targets that setting even if the Summit is displaying another page.

To move the physical display, press **Page** on the Summit. Page and row presses in these six menus sent no navigation message in stock firmware tests. Turning Value on the Summit for a mapped setting brings the app to its page and row. The app remembers that page the next time you open that section during the connection. If the displays differ, check the page number on each before using either encoder.

Osc page 9 lists the two User Waves actions for reference. Use the Summit for these. On Arp/Clock page 1, ClockRate is a local tempo marker. Source and clock status require the instrument. Settings and Multi home page navigation also stay local. **Esc** closes the app display. **Save** opens the local export view.

Use **Value −/+** or drag the encoder to change the selected editable row. The readout shows the selected value, including signed depths and named choices. A tilde marks an unconfirmed edit. Read the current patch first if a value is missing. On **Mod** and **FX Mod**, **Page** browses slots and **Value** edits the selected field.

When adjusting a panel knob or slider, the app can show its value for about 1.5 seconds. **Saved** stays blank or shows a dash when the saved value is unknown. During this time Value adjusts the visible parameter. Click the display or wait to return to the previous menu. The Summit’s own **Msg Time** setting is independent.

For the full list click the **Menus** tab. Search across all 314 entries by menu, group or field, for example **Oscillator 2 BendRange**. Click a row to see its full range, choices and notes. The app selects the matching panel page and row when available. With USB edits on, clicking a row or pressing Return requests the menu section and, for Mod or FX Mod, the exact slot. On ordinary menus the details show which page to select on the Summit. Browsing Save or patch information never stores or switches a patch. Press Escape in the search box to return to the selected menu.

The **Value** and **Source** columns distinguish simulator data, current Summit values, backed-up values, live MIDI, local edits and app routing. **Guide Init** is a manual reference. A dash means no observation is available. Matrix labels appear next to their numeric codes where the association is supported. Other choice fields can show a raw code. The lists do not define the order of those codes. To inspect the other Multi part, select it on **Front Panel** and return to **Menus**. The **Value −/+** buttons in Menus edit supported rows. Global settings and memory operations stay read-only.

## Find modulation routes

Open **Mod Map**. Click a row, press Return on a highlighted row or use **Edit slot** to request that slot on the Summit. Browsing search results and receiving MIDI do not send a slot request. The first 16 slots are the main matrix and the last four are FX. In Multi, use **Show part A** or **Show part B** to choose which sound to edit.

1. Pick **Source A**, **Source B** and **Destination**. Use **Direct** for an unused second source.
2. Drag **Depth** or type a value from −64 to +63. If the current depth is unknown, type a value in the empty field and press Return. Double-click the slider to return to zero. Positive amounts extend right in cyan and negative amounts extend left in orange. Zero disables the route.
3. Turn on **Active only** for nonzero depths. Search for a source or destination such as **Mod wheel** or **Filter cutoff**. Double-click a row or click **Panel** to open its slot on the app display and request the same slot on the Summit with USB edits enabled. Single-clicking a row only selects it in Mod Map.
4. On the panel, **Page** moves between slots. The second row selects a source. Press it again to switch A/B. Rows three and four select destination and depth. Use **Value −/+** or drag the encoder.

Incoming matrix messages update the selected part’s display and routing. If the synth sends no message, the next successful idle read can still update the values. A pending edit awaits a reply. Some live matrix mappings come from community research and still need hardware confirmation. The main filter separation destination is display-only.

## Monitor and capture

**MIDI Monitor** displays monotonic milliseconds, direction, channel, raw hexadecimal data and interpretation. SIM tags denote synthetic events. Select a row for a longer preview. **Pause view** freezes the visible list while recording continues. **Export log** saves the retained live log, including all bytes, to a newly named TSV in the selected folder. The log holds up to 4,096 entries and 4 MiB of message data. Export promptly during long captures. **Clear** removes history. It does not send MIDI.

**Capture** works on one complete incoming SysEx frame at a time. Turn off Auto-read before connecting for manual captures. Requested replies stay out of the comparison workflow. Pin a new A and a later B. Record your firmware, patch, channel, parameter and before/after values in the notes field. **Export pair** creates a new timestamped child folder in the folder you choose. The original bytes including framing, full positional TSV and notes are kept locally. Pinned frames are temporary and a new A clears B. Several frames might form a single dump. Always export the log too.

Follow [the capture procedure](docs/TRANSFER_CAPTURE.md) for PCurrent and Mcurrent. Never replay the files as a test. Captures may contain private patches and hardware identifiers. Review before sharing.
