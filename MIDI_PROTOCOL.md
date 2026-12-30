# Summit MIDI contract

All channels are displayed as 1–16. Hex bytes below use channel 1. Controller numbers in the registry are decimal. The [MIDI Association CC table](https://midi.org/midi-1-0-control-change-messages) defines the standard controllers. Device addresses and ranges come from the [Summit MIDI table](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) and the [2.1 addendum, p. 15](https://fael-downloads-prod.focusrite.com/customer/prod/downloads/summit_peak_2.1_firmware_update_addendum_v1_english_en.pdf). See the [channel and local-control instructions](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail).

| Operation | Evidence | Release policy |
|---|---|---|
| Keyboard | [MIDI 1.0 channel voice messages](https://midi.org/summary-of-midi-1-0-messages) and Summit Settings, MIDI channels and Local | Play and release the single pointer-owned note on Global in Single or the selected part in Multi. No MIDI through. |
| Single CC | Officially documented | Bn cc value, n = channel minus one. Only the editor registry subset is writable. See the [per-knob table](PARAMETER_REFERENCE.md) for the exact CCs and display ranges. Check each inclusive range. |
| Mixer VCA gain and arp rhythm | Summit appendix MIDI implementation table, firmware 2.1 reference | Send complete NRPN 0:42 or 0:118 plus seven-bit Data Entry MSB. Rhythm is limited to 0–32. |
| Manual FM amount NRPN | Officially documented | Standard 7-bit Data Entry. Require explicit 2.1+ selection for hardware output. Confirm on actual firmware. |
| Paired CC | Summit appendix addresses and provisional packing | Send the two allowlisted controllers in order. Match recent halves on a single channel. See below. |
| Panel buttons and Mod envelope sliders | [Summit appendix, MIDI parameter table](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix), firmware 2.1 reference | Use only the [listed panel addresses](PARAMETER_REFERENCE.md) and the listed ranges. Filter Shape stops at 2. Chorus Type has a separately checked provisional range. |
| Supplementary controls | [35 community mappings](research/MIDI_INVENTORY.md), hardware confirmation required | Separate NRPN selectors for FM Source, Loop, LFO 3/4 controls, FM amounts and 16 sound menu parameters. |
| Sound menu | [Editor allowlist](research/editor.csv) | Value edits a linked parameter on the explicit part. Gate tuning table selection on 2.1 or later. |
| Other NRPNs and enumerations | Per inventory | Decode complete selector sequences, display numeric data and documented names. No writes or implied option order. |
| Bank and program | Officially documented events | On explicit selection send CC 0 = 0, CC 32 = 1–4 for A–D, then Cn pp for 0–127 on Global per [Novation](https://support.novationmusic.com/hc/en-gb/articles/360013245540-Automating-Bank-and-Patch-Changes-to-the-Peak-Summit-in-Logic-Pro-X). A relevant PC invalidates the sound context. Single and Multi share the selection UI. Loading a program leaves the mode unchanged. No part-specific program is sent. |
| Single/Multi channel assignment | Officially documented | Explicit Global in Single and either A or B in Multi. Require distinct channels in Multi. No Both or Global edits in Multi. |
| Absolute physical position or instantaneous modulation | Unsupported or unavailable | A CC is a parameter observation only. |
| Backup menu to USB | Officially documented | Preserve all frames. Apply only supported Single and current Multi layouts to the read-only snapshot layer. |
| Current Single or Multi request | Two independent Summit references. Hardware check pending | One allowlisted read on connection, selection or retry. See below. |
| Identity, firmware/mode detection, stored requests, Multi banks and settings interpretation | Hardware verification required | Endpoint names are hints. No probing. |
| Unknown dump fields, category codes, checksums and other layouts | Hardware verification required | Preserve bytes including F0 and F7. A valid MIDI frame is insufficient evidence of a Summit patch. |
| Global configuration writes, wavetable transfers, patch/bank writes, all other SysEx transmission | Unsupported or unavailable in this release | No send path. Use the instrument or Components separately. |

## Panel switches and readback

For the 2.1 firmware reference see the [Summit appendix, MIDI parameters list](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) and [Summit in detail, Settings menu, MIDI Control data](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail). Use Local On and CC/NRPN Rec+Tran. Oscillator 1 Wave uses NRPN 0/14, Range uses CC 3 and Shape Source uses NRPN 0/16. LFO 1 Wave uses NRPN 0/69. See [the switch list](PARAMETER_REFERENCE.md) for the remaining addresses. Chorus Type uses NRPN 0/111. The address comes from the appendix, the permitted values 0–2 from [Summit-specific field evidence](docs/TRANSFER_RESEARCH.md). Verify these three codes physically.

Selecting USB MIDI enables parameter output by default for an open Summit-named pair and a valid route. Users can opt out before opening USB. Other ports require manual activation. A normal program change retains the edit setting and clears old intents. During an explicit patch selection no edits can enter the queue. An interrupted selection or transport failure leaves editing disabled. Input does not trigger an edit or a part change.

A pending intent is visible immediately. A valid later observation on that part supersedes it. An explicit current read can replace a submitted value only when the request came after submission and the field is available. Stored files, absent fields and replies to older reads cannot confirm a send. Switching an individual control never requests a dump.

## Single and Multi buttons

The [Summit 2.2 release notes, Switching to Multi Mode via MIDI](https://keyboardchronicles.com/2023/08/13/novation-peak-and-summit-2-2-firmware-release-notes/) describe NRPN 62/0. The [Summit Exchange](https://github.com/digbys202/summit_exchange) implementation also records this selector. On explicit confirmation with valid channels and edits enabled, send CC 99 = 62, CC 98 = 0 and CC 6 = 1 on Global to enter Multi. To return to Single, send the same selector and CC 6 = 0 on the selected A or B channel. This uses decimal bytes. A standalone CC 62 is part of the LFO rate pair and cannot select a mode.

A matching incoming NRPN on the source route changes the active context without sending a mode command back. There is no general query for the starting mode. Successful submission provisionally changes the app route. Verify the mode on the display. A mode change clears old sound state and schedules the corresponding current sound read when enabled. Any partial send disables output. This operation can discard unsaved edits.

## Keyboard and panel

For firmware 2.1 the reference is the [Summit guide, Settings menu, MIDI channels and Local](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail). In USB mode a deliberate pointer press requires valid routing and open input and output. This operation is independent of parameter and patch permissions. Preview, a pending program selection and invalid notes block new notes. On channel 1 the virtual fixture checks MIDI note 60 at velocity 96 as `90 3C 60`, then `80 3C 00`. Dragging releases the original pitch before starting the next one. Release, focus loss, leaving the panel and device close attempt the matching Note Off. There is no delivery acknowledgement.

Multi uses explicit part channels. Layer sends the app note to A and B and releases the first note if the second send fails. Split sends notes below the chosen boundary to A and all others to B. Dual uses the selected part. The app does not change the instrument’s own keyboard layout.

Receive Note Off and velocity-zero Note On as releases. Merge active channel states for the keyboard. CC 120 and CC 123 clear received keys on their channel. Input never triggers a note transmission. Local On allows direct playing on the instrument. Computer monitoring is an independent audio option.

The [Summit appendix, MIDI implementation chart](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) identifies Voice Mode (NRPN 0/2), Filter Env Select (0/47), Mod Envelope Select (0/59), LFO 1 Wave (0/69) and Animate Hold (CC 114 and 115). Incoming Hold is a live observation. A modulation assignment is inferred separately from nonzero depths on routes using an Animate source. A pointer press sends the documented value 1. Release sends 0 unless the app is latching that pad. This is a Hold operation. The chart gives no separate remote command for the physical button contact.

The [MIDI Association voice messages](https://midi.org/summary-of-midi-1-0-messages) specify Pitch Bend as En, LSB, MSB. Send the full 14-bit range and return to 8192 on release. [CC 1](https://midi.org/midi-1-0-control-change-messages) is the modulation wheel MSB, 0–127. These gestures follow the note route immediately, including with parameter output disabled. Never coalesce away a release. Track the original channel for neutral messages on exit or reconfiguration. Device close attempts to release any still owned by that output. The simulator never calls a hardware sender.

The [Summit appendix, MIDI parameters list](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) lists 18 controller pairs in the 2.1 reference. The [Summit parameter study](https://github.com/Chris-Nicholls/summit-patches/blob/main/parameters.py), class CC_Pair, supplies a provisional live encoding. For raw position v, send the first controller with floor(v/2), then the second with 0 for even positions or 127 for odd ones. Cutoff 155 on channel 1 sends `B0 1D 4D` and `B0 3D 7F`. The receiver accepts 64 or 127 for the extra bit, with 0 for clear. It requires both messages on the same channel within 100 ms. An unmatched half or unsupported low value is diagnostic only. Confirm packing on the instrument before relying on exact positions.

The Arp Type and Octave editors use numeric codes. Filter CC 78 follows the modulation source with a generic Mod Env label because the documented envelope number differs across references. Alternate oscillator shape depths use the printed raw bounds. Delay sync time follows NRPN 0/94. The [alternate targets](PARAMETER_REFERENCE.md) for FM and the LFO 3/4 free rates use the supplemental study. FM amounts require firmware 2.1 confirmation.

For page navigation, Value edits the selected eligible sound field and Page changes pages. On a matrix page both browse slots. The [Summit hardware overview, Menu buttons](https://userguides.novationmusic.com/hc/en-gb/articles/25003988877074-Summit-hardware-overview) describes local menu toggles. No reviewed MIDI chart entry opens an arbitrary OLED page or streams the LCD. Mod Matrix Selection NRPN 0/125 selects a main slot 0–15. Browsing that slot on the panel can send the selection when armed. It does not edit a modulation route or prove that the hardware has opened Mod.

## Current buffer read

The [Summit Settings → Backup menu](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail) documents PCurrent and Mcurrent. The request bytes are community evidence from the [Electra One Summit request table, post 35](https://forum.electra.one/t/preset-novation-summit/1424/35) and [Summit Exchange](https://github.com/digbys202/summit_exchange). See the [transfer notes](docs/TRANSFER_RESEARCH.md). These sources give no firmware guarantee. Test on the 2.1 reference and record actual firmware.

The fixed Single request is `F0 00 20 29 01 11 01 33 40 00 00 00 00 00 F7`. The fixed Multi request is `F0 00 20 29 01 11 01 33 42 00 00 00 00 00 F7`. No channel, bank, patch, user bytes or captured data are substituted. Expect the matching unaddressed 527-byte Single or 1,039-byte Multi. A stored patch, request echo or malformed frame cannot satisfy the request.

Auto-read is independent of the parameter and patch switch permissions. The timer waits 180 ms after connection, a relevant program event or the sent Program Change and combines rapid changes. Only one request can be outstanding. A context change retires an outstanding reply. Its arrival or the 1,800 ms timeout releases the next request. These times are application choices. There is no automatic retry loop. Replies have no transaction ID, so arbitrarily delayed duplicates or simultaneous dumps cannot be uniquely matched. Confirm queued changes on the hardware and use Read patch if necessary.

## Read-only Single backups

The [Summit guide, Settings → Backup](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail) describes the transfer operation. The [evidence and scope](docs/TRANSFER_RESEARCH.md) describe the independent layout checks. Firmware 2.1 is the project's reference. The files do not independently identify the sender's firmware.

Accept a 527-byte frame starting with `F0 00 20 29 01 11 01 33` and ending with `F7`. Require 7-bit data, command 0 or 1 at byte 8 and zero reserved fields at 9–11 and 14–15. The unaddressed variant uses command 0 and zero at 12–13. For addressed frames interpret 12 as bank 1–4 and 13 as the zero-based slot. The 16 printable name bytes begin at index 16. Reject empty names and other models, lengths and commands. This describes the supported subset.

The [Single mapping](research/single_fields.csv) and [menu links](research/menu_links.csv) use payload numbering from the Summit composition reference. Add 14 for the frame offset including F0. For a mapped pair, take twice the first byte plus bit 6 of the second, accepting only 0 or 64 for the latter. Unknown encodings and out-of-range results remain unavailable. This rule applies only to patch payloads. Paired MIDI messages use the separate controller rule above. No patch payload can be sent.

## Current Multi

Require 1,039 bytes and the same eight-byte Summit header and seven-bit framing check. Accept only command 2 at byte 8 with zero bytes 9–15. Read the 16-character Multi title at absolute index 411 and the two part names at 16 and 528, using the same name validation as for Single. Read fields relative to byte 14 for Part A and byte 526 for Part B. No slot or part source address is inferred. Preserve the entire original message. Other Multi commands and banks remain unsupported.

## Whole-patch selection

The [Novation automation example, step 5](https://support.novationmusic.com/hc/en-gb/articles/360013245540-Automating-Bank-and-Patch-Changes-to-the-Peak-Summit-in-Logic-Pro-X) and [event list](https://support.novationmusic.com/hc/article_attachments/4411527532178) show C017. On channel 1 the sequence is `B0 00 00`, `B0 20 03`, then `C0 11` slightly later. The article does not specify a firmware version. See the Summit Settings section **Patch Select via MIDI** for **Bank/Patch**. Record actual firmware and verify on hardware, especially Multi and PatchCue on 2.1+.

The browser requires a separate explicit authorization. It stops queued parameter edits and sends the two bank controllers on one timer tick, then Program Change on a later tick at least 2 ms later. Requests expire after 500 ms. These are application timing choices. An interruption can leave a bank selector on the instrument. Every new request sends both bank controllers again. A program send only records an unconfirmed destination.

On reception, consume a fresh bank LSB once, on the same channel within 500 ms. Reject invalid banks and conflicting MSBs. Only a Global bank and program pair identifies a slot for name lookup. A part or program-only event clears the old name. Neither the current mode nor the actual patch contents can be deduced from this sequence.

## Examples and boundaries

- Resonance 42 gives `B0 4F 2A`. A signed AmpEnv to filter value of −10 gives `B0 4D 36`. Raw 1, 64 and 127 correspond to −63, 0 and +63. Glide On is a 0/1 field. Do not send 127 for On.
- OSC3 to OSC1 manual FM amount 42 uses `B0 63 19`, `B0 62 0D`, `B0 06 2A`. CC 99 selects the high address, CC 98 the low address, CC 6 the data MSB. Always transmit the whole selection with each edit. Do not send a Data Entry LSB. Summit also lists CC 38 for oscillator 2 modulation. Treat CC 38 as the documented Oscillator 2 ModEnv2 to pitch value, never as an NRPN extension. Avoid external Data Entry LSB traffic on the Summit channel. A newly selected RPN cancels NRPN interpretation. Receiver tracking is per channel and expires after inactivity.
- A received command can be a looped-back message. Even a matching observation does not prove a write succeeded. Outbound edits remain distinct from observed live values. A read can supply the current buffer without confirming the selected slot, an edit or stored contents.
- MIDI realtime can be interleaved at the byte-stream layer. JUCE handles transport assembly. The core accepts complete messages, validates lengths and seven-bit data, and never reconstructs missing bytes. Log partial progress separately. Unknown manufacturer and unsupported messages are diagnostic only.

More evidence and unresolved questions are in [transfer research](docs/TRANSFER_RESEARCH.md). The [hardware protocol](HARDWARE_TESTING.md) specifies the required captures.
