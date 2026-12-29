# Summit MIDI contract

All channels are displayed as 1–16. Hex bytes below use channel 1. Controller numbers in the registry are decimal. The [MIDI Association CC table](https://midi.org/midi-1-0-control-change-messages) defines the standard controllers. Device addresses and ranges come from the [Summit MIDI table](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) and the [2.1 addendum, p. 15](https://fael-downloads-prod.focusrite.com/customer/prod/downloads/summit_peak_2.1_firmware_update_addendum_v1_english_en.pdf). See the [channel and local-control instructions](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail).

| Operation | Evidence | Release policy |
|---|---|---|
| Single CC | Officially documented | Bn cc value, n = channel minus one. Only the editor registry subset is writable. See the [per-knob table](PARAMETER_REFERENCE.md) for the exact CCs and display ranges. Check each inclusive range. |
| Mixer VCA gain and arp rhythm | Summit appendix MIDI implementation table, firmware 2.1 reference | Send complete NRPN 0:42 or 0:118 plus seven-bit Data Entry MSB. Rhythm is limited to 0–32. |
| FM NRPN | Officially documented | Standard 7-bit Data Entry. Require explicit 2.1+ selection for hardware output. Confirm on actual firmware. |
| Paired CC | Hardware verification required for packing | Official controller associations. Show raw halves and their generic 14-bit concatenation for diagnosis only. Never scale to a Summit value or send. |
| Other NRPNs and enumerations | Per inventory | Decode complete selector sequences, display numeric data and documented names. No writes or implied option order. |
| Bank and program | Officially documented events | On explicit selection send CC 0 = 0, CC 32 = 1–4 for A–D, then Cn pp for 0–127 on Global per [Novation](https://support.novationmusic.com/hc/en-gb/articles/360013245540-Automating-Bank-and-Patch-Changes-to-the-Peak-Summit-in-Logic-Pro-X). A relevant PC invalidates the sound context. Single and Multi share the selection UI. No mode switch or part-specific program is sent. |
| Single/Multi channel assignment | Officially documented | Explicit Global in Single and either A or B in Multi. Require distinct channels in Multi. No Both or Global edits in Multi. |
| Absolute physical position or instantaneous modulation | Unsupported or unavailable | A CC is a parameter observation only. |
| Backup menu to USB | Officially documented | Preserve all frames. Apply only supported Single layouts to the read-only snapshot layer. |
| Identity, firmware/mode detection, host read requests, Multi and settings interpretation | Hardware verification required | Endpoint names are hints. No probing or automatic read requests. |
| Unknown dump fields, category codes, checksums and other layouts | Hardware verification required | Preserve bytes including F0 and F7. A valid MIDI frame is insufficient evidence of a Summit patch. |
| Global configuration writes, wavetable transfers, patch/bank writes, SysEx transmission | Unsupported or unavailable in this release | No send path. Use the instrument or Components separately. |

## Read-only Single backups

The [Summit guide, Settings → Backup](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail) describes the transfer operation. The [evidence and scope](docs/TRANSFER_RESEARCH.md) describe the independent layout checks. Firmware 2.1 is the project's reference. The files do not independently identify the sender's firmware.

Accept a 527-byte frame starting with `F0 00 20 29 01 11 01 33` and ending with `F7`. Require 7-bit data, command 0 or 1 at byte 8 and zero reserved fields at 9–11 and 14–15. The unaddressed variant uses command 0 and zero at 12–13. For addressed frames interpret 12 as bank 1–4 and 13 as the zero-based slot. The 16 printable name bytes begin at index 16. Reject empty names and other models, lengths and commands. This describes the supported subset.

The [Single mapping](research/single_fields.csv) and [menu links](research/menu_links.csv) use payload numbering from the Summit composition reference. Add 14 for the frame offset including F0. For a mapped pair, take twice the first byte plus bit 6 of the second, accepting only 0 or 64 for the latter. Unknown encodings and out-of-range results remain unavailable. This rule applies exclusively to backups. A paired MIDI CC is still diagnostic. Never transmit a SysEx message.

## Whole-patch selection

The [Novation automation example, step 5](https://support.novationmusic.com/hc/en-gb/articles/360013245540-Automating-Bank-and-Patch-Changes-to-the-Peak-Summit-in-Logic-Pro-X) and [event list](https://support.novationmusic.com/hc/article_attachments/4411527532178) show C017. On channel 1 the sequence is `B0 00 00`, `B0 20 03`, then `C0 11` slightly later. The article does not specify a firmware version. See the Summit Settings section **Patch Select via MIDI** for **Bank/Patch**. Record actual firmware and verify on hardware, especially Multi and PatchCue on 2.1+.

The browser requires a separate explicit authorization. It stops queued parameter edits and sends the two bank controllers on one timer tick, then Program Change on a later tick at least 2 ms later. Requests expire after 500 ms. These are application timing choices. An interruption can leave a bank selector on the instrument. Every new request sends both bank controllers again. A program send only records an unconfirmed destination.

On reception, consume a fresh bank LSB once, on the same channel within 500 ms. Reject invalid banks and conflicting MSBs. Only a Global bank and program pair identifies a slot for name lookup. A part or program-only event clears the old name. Neither the current mode nor the actual patch contents can be deduced from this sequence.

## Examples and boundaries

- Resonance 42 gives `B0 4F 2A`. A signed AmpEnv to filter value of −10 gives `B0 4D 36`. Raw 1, 64 and 127 correspond to −63, 0 and +63. Glide On is a 0/1 field. Do not send 127 for On.
- OSC3 to OSC1 manual FM amount 42 uses `B0 63 19`, `B0 62 0D`, `B0 06 2A`. CC 99 selects the high address, CC 98 the low address, CC 6 the data MSB. Always transmit the whole selection with each edit. Do not send a Data Entry LSB. Summit also lists CC 38 for oscillator 2 modulation. Treat CC 38 as the documented Oscillator 2 ModEnv2 to pitch value, never as an NRPN extension. Avoid external Data Entry LSB traffic on the Summit channel. A newly selected RPN cancels NRPN interpretation. Receiver tracking is per channel and expires after inactivity.
- A received command can be a looped-back message. Even a matching observation does not prove a write succeeded. Outbound edits remain distinct from observed live values. No handshake, state readback or stored-patch confirmation is claimed.
- MIDI realtime can be interleaved at the byte-stream layer. JUCE handles transport assembly. The core accepts complete messages, validates lengths and seven-bit data, and never reconstructs missing bytes. Log partial progress separately. Unknown manufacturer and unsupported messages are diagnostic only.

More evidence and unresolved questions are in [transfer research](docs/TRANSFER_RESEARCH.md). The [hardware protocol](HARDWARE_TESTING.md) specifies the required captures.
