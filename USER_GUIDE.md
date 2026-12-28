# Using Summit Studio 0.2

## Front panel

The app opens on the full instrument. Choose **Panel only** to hide the editing tools. The bottom strip still identifies the simulator or connection, patch context and selected value. Click **Show tools** or press Escape to return. If a numeric editor has focus, Escape first cancels entry.

Use the **Full Summit** menu to enlarge one of seven sections or select **Large controls** to browse all 56 controls with the page arrows. This view opens on the page containing your selection. Double-click the background or a hardware-only control in a section to zoom. Double-click the background again to return. The zoomed view selects an editor within that section if available. Set reference still covers the current part.

Click the patch title or the on-screen OLED to enter a local name of up to 20 characters. Press Return to apply it. The name belongs to this session and clears on program or connection changes. It never renames the Summit patch. The simulator generates names. The USB program number is a separate observation and cannot supply the name.

Drag any knob vertically, or drag the Value encoder beside the OLED to adjust the selection. Cyan numbers identify MIDI-capable knobs. Purple numbers show local settings that cannot transmit. Orange numbers show pending edits while the inspector retains the last observation. A dash means unknown. In USB mode, observe a control or edit a local setting to populate it. Enable output only after checking your route. See the [control list](PARAMETER_REFERENCE.md).

Hover over other controls or click them for their current limitations. The keyboard and wheels are visual references. They send no MIDI. In Multi the A and B pads choose the editor target. The mode lights, FM Manual and filter Amp Env lights show the editor's assignments. They do not report hardware LED states. The on-screen OLED shows the selected Studio parameter and comparison values.

## First minute

On Windows 11 x64, extract the ZIP and open **Summit Studio.exe**. On macOS, open **Launch.command**. The initial **Simulator** label means that no MIDI endpoints are open. The test sound contains generated numbers for all 56 controls. These are examples, with no claim about any factory sound.

1. On **Front Panel**, select Resonance and press **Move control** to simulate a physical movement. The purple reference stays in place while the main pointer follows the observation. The inspector shows the simulated physical position.
2. Drag vertically to edit. Hold Shift for finer control. Double-click a continuous control to type its displayed value, then press Return. Escape cancels. The bipolar field accepts negative values. Click Glide to toggle it.
3. Press Tab to move focus, use arrows for four steps or Shift plus arrows for one. Return opens numeric editing. Backspace, a secondary click or **Restore selected** recalls one captured reference using the normal edit path.
4. **Set reference** replaces the selected part's references with observed and local values, skipping unknown and pending fields. **Next patch** loads a different simulated test patch. Changing the simulator's mode in Settings starts a new session. Select **Multi** and switch parts on Front Panel to try independent edits.
5. To practice captures, choose **Capture → Test frame → Set A**. Press **Test frame** again, then **Set B**. The byte comparison is synthetic. **Partial frame** exercises the timeout. Try disconnect and reconnect in Settings.

## Read the indicators

| Indicator | Meaning |
|---|---|
| Main pointer, handle or switch | Last observed MIDI value, local setting or an explicit unknown. It can differ from both the requested value and the physical position. |
| Purple marker and Ref | Reference for the current sound context. The simulator starts with a saved reference. Real hardware requires an explicit snapshot of known values. |
| Δ, orange or blue arc | Observed value minus reference. Orange arcs mark increases, blue arcs mark decreases. A restored value appears green. |
| Arrow and orange value | Queued or dispatched edit. The inspector footer distinguishes the two. Sending cannot establish an observed hardware value. |
| Physical | A separate marker is available for simulated movement. Hardware CC and NRPN reports do not prove absolute pot position. |
| Stored and Init | Stored is populated only by simulated patches. Init remains unknown until separately verified. A dash means unknown, including when disconnected. |

## Connect the instrument

Keep playback levels low and use an expendable test sound. Protect any existing edits. Close Components, DAWs and external MIDI echo routes. Connect directly by USB. On the Summit confirm the actual **Global**, **Part A** and **Part B** channels. For two-way testing set **Local On**, **CC/NRPN Rec+Tran** and **Bank/Patch Transmit**. See the [Summit settings guide](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail). Record your old settings before changing them.

1. In **Settings**, change Source to **USB MIDI**. Check both endpoint names and identifiers. A single pair matching Summit is selected automatically. Use the port menus if needed. A name match is only a suggestion. Keep output disabled during initial observation.
2. Select the mode that is active on the instrument. Match Global in Single. Multi requires three distinct channel numbers and uses **Part A** or **Part B** directly. The app never switches the instrument's mode or hardware part selection. Changes of endpoint, mode or channel reset the session. Export captures first.
3. Observe a supported control on **MIDI Monitor**. If nothing appears, check ports, cable, Local and CC/NRPN. If a message appears without a control update, check channel, supported mapping and range. A firmware 2.1+ confirmation is required for hardware FM output. Use Components separately to check the version.
4. Capture any comparison references you need. For a transmission test, verify the destination once more and check **Enable output**. Start with a small change to a known parameter. The monitor records OUT on submission and IN only on reception. Check the instrument independently. A looped-back message cannot verify synchronization.
5. Uncheck **Enable output** when finished. A relevant program change, loss of input data or device change disarms hardware output. If the hardware changes patch silently, disable output and start a fresh session by switching sources and back. Recheck mode and channels. Automatic state retrieval is unavailable.

## Monitor and capture

**MIDI Monitor** displays monotonic milliseconds, direction, channel, raw hexadecimal data and interpretation. SIM tags denote synthetic events. Select a row for a longer preview. **Pause view** freezes the visible list while recording continues. **Export log** saves the retained live log, including all bytes, to a newly named TSV in the selected folder. The log holds up to 4,096 entries and 4 MiB of message data. Export promptly during long captures. **Clear** removes history. It does not send MIDI.

**Capture** works on one complete incoming SysEx frame at a time. Pin a new A and a later B. Record your firmware, patch, channel, parameter and before/after values in the notes field. **Export pair** creates a new timestamped child folder in the folder you choose. The original bytes including framing, full positional TSV and notes are kept locally. Pinned frames are temporary and a new A clears B. Several frames might form a single dump. Always export the log too.

Follow [the capture procedure](docs/TRANSFER_CAPTURE.md) for PCurrent and Mcurrent. Never replay the files as a test. Captures may contain private patches and hardware identifiers. Review before sharing.
