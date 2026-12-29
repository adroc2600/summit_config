# Capture a Summit patch without writing to memory

Use a patch you own and can freely share. Protect any unsaved work before changing sounds. Avoid Save, Initialise, preview, bank restore, firmware updates and sending files back to the instrument. Clear **Auto-read patches on USB** in Settings before switching to USB MIDI. Keep parameter output and patch switching disabled during capture.

## Prepare one session

1. Record firmware as reported by Novation Components if available. Close Components, DAWs and MIDI forwarding utilities. Connect the Summit directly by USB.
2. On the Summit, note Global, Part A and Part B channels, Local, CC/NRPN, Bank/Patch and PatchCue. Use Local On and CC/NRPN Transmit or Rec+Tran. For patch-selection logs enable Bank/Patch Transmit. Record previous settings for restoration.
3. In Summit Studio Settings clear **Enable edits on Summit USB** and **Auto-read patches on USB** before connecting. Select the Summit input, leave patch switching locked, match the channels and select Single. Use the physical Single button to select a known saved sound. Confirm the loaded name, bank and number. If PatchCue is active, confirm the selection before recording.
4. In MIDI Monitor check for incoming events. If testing reception by moving a control, reload the test sound before collecting the unchanged reference. Record endpoint name, firmware, mode, displayed patch details and channel settings in a local notes file.

## Record one pair

1. On the instrument open **Settings** and use the page buttons to find **Backup**. Choose **Select → PCurrent** for Single or **Mcurrent** for Multi. Choose **Send To → USBport**. Recheck Select before pressing the lower-left **Go** screen button. The documented initial selection is All. [Novation Backup instructions](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail)
2. Wait for a new complete SysEx frame in the monitor. Under Capture choose **Set A**. Each button takes the most recent complete incoming frame. If a dump produces several frames, a partial transfer or dropped messages, note that fact and save the log. Do not label the last frame as a complete patch.
3. First make a control pair by repeating the dump unchanged, verifying a new event and choosing **Set B**. Use **Export pair** and rename the newly created child folder `single-repeat`. Keep both originals even if identical.
4. Repeat step 1 and Set A for a new experiment. Leave Backup, change only one parameter, for example filter resonance, and record the displayed before and after values. Keep the same sound loaded. Repeat the same Backup operation, verify a new complete frame, then Set B. Export into a new folder named for the parameter and value.
5. Repeat from the same fresh reference at low, middle and high displayed values. For paired controls include adjacent values. For bipolar controls include negative, zero and positive values. Keep a separate folder per comparison. Use **Export log** to retain timestamped MIDI traffic in TSV format before leaving the session.

## Multi, stored references and selection

- Switch instrument and app to Multi. Record Layer, Split or Dual, split point if applicable and selected part. Use Mcurrent throughout. Repeat the unchanged comparison, then the same one-control experiment separately for Part A and Part B. Reload the saved Multi between experiments. Keep Both deselected.
- For bank evidence, log deliberate changes between known sounds in A–D and adjacent slots. Write down the displayed results and order. Keep Single and Multi logs separate. Avoid switching sounds until all unsaved experiments have been exported.
- For a stored reference, close Summit Studio and use [Components](https://support.novationmusic.com/hc/en-gb/articles/360009550480-Components-Summit-Peak-Guide) to retrieve the corresponding bank from Summit. Download the matching stored patch if available. Avoid previewing or sending anything. Share only material you can redistribute. A freshly loaded current dump is useful evidence but keep it labelled separately from the stored export.
- Restore any temporary MIDI settings. Preserve original filenames and bytes. Never send recorded SysEx back for comparison.

## What to provide

Send the experiment folders containing `A.syx`, `B.syx`, `diff.tsv` and `metadata.txt`, the monitor TSV, optional matching Components export and notes. For every pair identify firmware, mode, patch location and name, selected part, channels, exact control and displayed values, and any warnings. Mark unavailable details unknown. A repeatable byte difference remains a candidate until independently checked.
