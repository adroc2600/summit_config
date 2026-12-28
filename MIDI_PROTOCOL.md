# Summit MIDI contract

All channels are displayed as 1–16. Hex bytes below use channel 1. Controller numbers in the registry are decimal. The [MIDI Association CC table](https://midi.org/midi-1-0-control-change-messages) defines the standard controllers. Device addresses and ranges come from the [Summit MIDI table](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) and the [2.1 addendum, p. 15](https://fael-downloads-prod.focusrite.com/customer/prod/downloads/summit_peak_2.1_firmware_update_addendum_v1_english_en.pdf). See the [channel and local-control instructions](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail).

| Operation | Evidence | Release policy |
|---|---|---|
| Single CC | Officially documented | Bn cc value, n = channel minus one. Only the editor registry subset is writable. See the [per-knob table](PARAMETER_REFERENCE.md) for the exact CCs and display ranges. Check each inclusive range. |
| Mixer VCA gain and arp rhythm | Summit appendix MIDI implementation table, firmware 2.1 reference | Send complete NRPN 0:42 or 0:118 plus seven-bit Data Entry MSB. Rhythm is limited to 0–32. |
| FM NRPN | Officially documented | Standard 7-bit Data Entry. Require explicit 2.1+ selection for hardware output. Confirm on actual firmware. |
| Paired CC | Hardware verification required for packing | Official controller associations. Show raw halves and their generic 14-bit concatenation for diagnosis only. Never scale to a Summit value or send. |
| Other NRPNs and enumerations | Per inventory | Decode complete selector sequences, display numeric data and documented names. No writes or implied option order. |
| Bank and program | Officially documented events | Observe CC 0, CC 32 and Cn pp separately. Annotate LSB 1–4 as selections A–D per [Novation](https://support.novationmusic.com/hc/en-gb/articles/360013245540-Automating-Bank-and-Patch-Changes-to-the-Peak-Summit-in-Logic-Pro-X). No inferred active bank or mode, no outbound selection. A relevant PC invalidates the sound context. |
| Single/Multi channel assignment | Officially documented | Explicit Global in Single and either A or B in Multi. Require distinct channels in Multi. No Both or Global edits in Multi. |
| Absolute physical position or instantaneous modulation | Unsupported or unavailable | A CC is a parameter observation only. |
| Backup menu to USB | Officially documented | Accept complete framed data. Opaque capture only. |
| Identity, firmware/mode detection, read current, read stored, unsolicited dump interpretation | Hardware verification required | Endpoint names are hints. No probing or automatic read requests. |
| Names, categories in dumps, offsets, sizes, checksums, payload packing | Hardware verification required | Preserve bytes including F0 and F7. A valid MIDI frame is insufficient evidence of a Summit patch. |
| Global configuration writes, wavetable transfers, patch/bank writes, SysEx transmission | Unsupported or unavailable in this release | No send path. Use the instrument or Components separately. |

## Examples and boundaries

- Resonance 42 gives `B0 4F 2A`. A signed AmpEnv to filter value of −10 gives `B0 4D 36`. Raw 1, 64 and 127 correspond to −63, 0 and +63. Glide On is a 0/1 field. Do not send 127 for On.
- OSC3 to OSC1 manual FM amount 42 uses `B0 63 19`, `B0 62 0D`, `B0 06 2A`. CC 99 selects the high address, CC 98 the low address, CC 6 the data MSB. Always transmit the whole selection with each edit. Do not send a Data Entry LSB. Summit also lists CC 38 for oscillator 2 modulation. Treat CC 38 as the documented Oscillator 2 ModEnv2 to pitch value, never as an NRPN extension. Avoid external Data Entry LSB traffic on the Summit channel. A newly selected RPN cancels NRPN interpretation. Receiver tracking is per channel and expires after inactivity.
- A received command can be a looped-back message. Even a matching observation does not prove a write succeeded. Outbound edits remain distinct from observed live values. No handshake, state readback or stored-patch confirmation is claimed.
- MIDI realtime can be interleaved at the byte-stream layer. JUCE handles transport assembly. The core accepts complete messages, validates lengths and seven-bit data, and never reconstructs missing bytes. Log partial progress separately. Unknown manufacturer and unsupported messages are diagnostic only.

More evidence and unresolved questions are in [transfer research](docs/TRANSFER_RESEARCH.md). The [hardware protocol](HARDWARE_TESTING.md) specifies the required captures.
