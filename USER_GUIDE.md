# Using Summit Studio 0.3

## Front panel

The app opens on the full instrument. Choose **Panel only** to hide the editing tools. The bottom strip still identifies the simulator or connection, patch context and selected value. Click **Show tools** or press Escape to return. If a numeric editor has focus, Escape first cancels entry.

Use the **Full Summit** menu to enlarge one of seven sections or select **Large controls** to browse all 56 controls with the page arrows. This view opens on the page containing your selection. Double-click the background or a hardware-only control in a section to zoom. Double-click the background again to return. The zoomed view selects an editor within that section if available. Set reference still covers the current part.

Click the patch title or the on-screen OLED to enter a local name of up to 20 characters. Press Return to apply it. USB labels for known slots persist on this computer, keyed by Single/Multi, bank and program. A label applies across connected Summits. Clear it to return to the factory name or slot number. Labels without a known location last only for this sound. The simulator generates its own names. Editing a title never renames the hardware patch.

Drag any knob vertically, or drag the Value encoder beside the OLED to adjust the selection. Cyan numbers identify MIDI-capable knobs. Purple numbers show local settings that cannot transmit. Orange numbers show pending edits while the inspector retains the last observation. A dash means unknown. In USB mode, a Single backup fills the supported controls. Blue numbers come from the backup. New MIDI observations and local edits take priority. Enable output only after checking your route. See the [control list](PARAMETER_REFERENCE.md).

Hover over other controls or click them for their current limitations. The keyboard and wheels are visual references. They send no MIDI. In Multi the A and B pads choose the editor target. The mode lights, FM Manual and filter Amp Env lights show the editor's assignments. They do not report hardware LED states. The on-screen OLED shows the selected Studio parameter and comparison values.

## First minute

On Windows 11 x64, extract the ZIP and open **Summit Studio.exe**. On macOS, open **Launch.command**. The initial **Simulator** label means that no MIDI endpoints are open. The test sound contains generated numbers for all 56 controls. These are examples, with no claim about any factory sound.

1. On **Front Panel**, select Resonance and press **Move control** to simulate a physical movement. The purple reference stays in place while the main pointer follows the observation. The inspector shows the simulated physical position.
2. Drag vertically to edit. Hold Shift for finer control. Double-click a continuous control to type its displayed value, then press Return. Escape cancels. The bipolar field accepts negative values. Click Glide to toggle it.
3. Press Tab to move focus, use arrows for four steps or Shift plus arrows for one. Return opens numeric editing. Backspace, a secondary click or **Restore selected** recalls one captured reference using the normal edit path.
4. **Set reference** replaces the selected part's references with observed and local values, skipping unknown and pending fields. **Patch +** loads a different simulated test patch. Changing the simulator's mode in Settings starts a new session. Select **Multi** and switch parts on Front Panel to try independent edits.
5. To practice captures, choose **Capture → Test frame → Set A**. Press **Test frame** again, then **Set B**. The byte comparison is synthetic. **Partial frame** exercises the timeout. Try disconnect and reconnect in Settings.

## Read the indicators

| Indicator | Meaning |
|---|---|
| Main pointer, handle or switch | Last observed MIDI value, local setting or an explicit unknown. It can differ from both the requested value and the physical position. |
| Purple marker and Ref | Reference for the current sound context. The simulator starts with a saved reference. Real hardware requires an explicit snapshot of known values. |
| Δ, orange or blue arc | Observed value minus reference. Orange arcs mark increases, blue arcs mark decreases. A restored value appears green. |
| Arrow and orange value | Queued or dispatched edit. The inspector footer distinguishes the two. Sending cannot establish an observed hardware value. |
| Physical | A separate marker is available for simulated movement. Hardware CC and NRPN reports do not prove absolute pot position. |
| Stored and Init | Stored can come from a simulator patch or a matching Single bank entry. Init remains unknown until separately verified. A dash means unknown, including when disconnected. |

## Connect the instrument

Keep playback levels low and use an expendable test sound. Protect any existing edits. Close Components, DAWs and external MIDI echo routes. Connect directly by USB. On the Summit confirm the actual **Global**, **Part A** and **Part B** channels. For two-way testing set **Local On**, **CC/NRPN Rec+Tran** and **Bank/Patch Rec+Tran**. See the [Summit settings guide](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail). Record your old settings before changing them.

1. In **Settings**, change Source to **USB MIDI**. Check both endpoint names and identifiers. A single pair matching Summit is selected automatically. Use the port menus if needed. A name match is only a suggestion. Keep output disabled during initial observation.
2. Select the mode that is active on the instrument. Match Global in Single. Multi requires three distinct channel numbers and uses **Part A** or **Part B** directly. The app never switches the instrument's mode or hardware part selection. Changes of endpoint, mode or channel reset the session. Export captures first.
3. Observe a supported control on **MIDI Monitor**. If nothing appears, check ports, cable, Local and CC/NRPN. If a message appears without a control update, check channel, supported mapping and range. A firmware 2.1+ confirmation is required for hardware FM output. Use Components separately to check the version.
4. Capture any comparison references you need. For a transmission test, verify the destination once more and check **Enable parameter output**. Start with a small change to a known parameter. The monitor records OUT on submission and IN only on reception. Check the instrument independently. A looped-back message cannot verify synchronization.
5. Uncheck **Enable parameter output** when finished. A relevant Program Change disarms parameter output. Loss of input data or a device change disarms both output types. If the hardware changes patch silently, disable output and start a fresh session by switching sources and back. Recheck mode and channels. Automatic state retrieval is unavailable.

## Select a patch and display its name

1. Save any edits you need on the instrument first. Loading a patch replaces the current sound. Match the Summit mode and Global channel in **Settings**. Check both ports. The separate **Bank/Patch** setting on the Summit must permit reception for app changes and transmission for hardware changes.
2. USB mode includes the [Summit factory list](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) from Novation. Single A008 displays Little Grey Bass on a clean installation. **Refresh names** optionally updates the index over HTTPS. It sends no MIDI data, labels or captures. An imported Single name supersedes the factory entry. A saved local label overrides both until you clear it.
3. Choose bank **A–D** and program **000–127** on **Front Panel**. The menus set a destination. Click **Load** to request it. Confirm the first change after checking the output and Global channel. This enables patch changes independently of parameter output. **Patch −/+** on the toolbar or instrument moves one slot, wrapping across banks. With no known slot the buttons step from the destination shown in the menus.
4. Check the Summit display. **Sent** means the app submitted a request. **IN** means the app saw an incoming selection, which could be a MIDI echo. **Factory** is a published name and **Local** is your override. A custom bank can differ from the list. Click the title to correct it. MIDI Program Change supplies no patch text or knob values.
5. Use **Lock patches** when finished. Each patch change clears previous values and pending edits, switches off parameter output and looks up the new slot in any loaded Single backup. Recheck the instrument before enabling edits again. In Multi, patch requests use Global for the whole sound. The A/B selector targets parameter edits only.

If the title says **Choose a patch**, the app has no current program. Select one on the Summit or use **Load**. A program number alone means the bank is missing. A part number alone cannot identify the overall Multi. Look for Bank Select and Program Change on Global in **MIDI Monitor**. If the synth stays on the previous sound, check **Bank/Patch**, the output port, Global channel, mode and any queued selection on the Summit.

## Fill the controls without turning each knob

Choose **Settings → USB MIDI → Single** in the app. In the **Front Panel** view choose the method that matches your data.

- **Current sound, including unsaved edits.** On the Summit go to **Settings → Backup**, select **PCurrent**, choose **USBport** and press **Go**. The app listens for a complete Single dump. Repeat after changing sounds if you have no matching bank. See [Novation’s Backup instructions](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail).
- **Several patches.** Click **Import .syx** and open a Single bank exported from Components, or send a Single bank from the instrument's Backup page. Select a patch in that bank. The app recalls the matching backup as you switch between slots. The index lasts until the connection, routing or mode changes, or the app closes. Each entry reflects the file or backup at the time it was loaded. Reload it after saving new sounds.
- **One file without a slot.** Click **Import .syx** and open the file. **File preview** displays the name and controls with edits disabled. To associate it with a location, choose the bank and program in the menus, then click **Link A000** or the corresponding slot. Linking stays local for the session. It sends nothing and leaves the file intact. Select the linked slot on the Summit or click **Load** to exit preview. Loading a sound can discard unsaved hardware edits.

Master volume has no supported patch value. The global LFO **Select** button switches the free Rate display between LFO 3 and 4. The Mod Envelopes **Select** button switches the lower four read-only sliders between envelopes 1 and 2. These selections affect only the editor. The displayed positions reflect patch settings or later observations. The app cannot read the physical position of a stationary knob or slider.

## Browse Summit menus

Click **Menus** or one of the instrument’s white menu buttons. Select Voice, Osc, Env, LFO, Arp/Clock, FX, Mod, FX Mod, Single, Multi, Save or Settings. Search across all 314 entries by menu, group or field, for example **Oscillator 2 BendRange**. Click a row to see its full range, choices and notes. Press Escape in the search box to return to the selected menu.

The **Value** and **Source** columns distinguish simulator data, backed-up values, live MIDI, local edits and app routing. **Guide Init** is a manual reference. A dash means no observation is available. Matrix labels appear next to their numeric codes where the association is supported. Other choice fields can show a raw code. The lists do not define the order of those codes. To inspect the other Multi part, select it on **Front Panel** and return to **Menus**. Menus are read-only, including Save and global settings.

## Monitor and capture

**MIDI Monitor** displays monotonic milliseconds, direction, channel, raw hexadecimal data and interpretation. SIM tags denote synthetic events. Select a row for a longer preview. **Pause view** freezes the visible list while recording continues. **Export log** saves the retained live log, including all bytes, to a newly named TSV in the selected folder. The log holds up to 4,096 entries and 4 MiB of message data. Export promptly during long captures. **Clear** removes history. It does not send MIDI.

**Capture** works on one complete incoming SysEx frame at a time. Pin a new A and a later B. Record your firmware, patch, channel, parameter and before/after values in the notes field. **Export pair** creates a new timestamped child folder in the folder you choose. The original bytes including framing, full positional TSV and notes are kept locally. Pinned frames are temporary and a new A clears B. Several frames might form a single dump. Always export the log too.

Follow [the capture procedure](docs/TRANSFER_CAPTURE.md) for PCurrent and Mcurrent. Never replay the files as a test. Captures may contain private patches and hardware identifiers. Review before sharing.
