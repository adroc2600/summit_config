# Parameter reference

## Writable subset

These are part sound parameters, routed via Global in Single and directly via A or B in Multi. Each accepts incoming observation and explicit outgoing edits. None provides independent stored or physical-position readback. Numeric values are display steps, without undocumented conversions to Hz, dB or seconds.

| Section | Control | Message (decimal) | Valid display | Interpretation |
|---|---|---|---|---|
| Filter | Resonance | CC 79 | 0–127 | Emphasis around the filter frequency |
| Filter | Overdrive | CC 80 | 0–127 | Drive into the filter |
| Filter | Key tracking | CC 75 | 0–127 | Pitch influence on filter frequency |
| Filter | Amp Env depth | CC 77 | −63 to +63 | Raw 1–127 minus 64. Select the amplifier source on the panel |
| Amp Envelope | Attack | CC 86 | 0–127 | Rise toward peak |
| Amp Envelope | Decay | CC 87 | 0–127 | Fall toward sustain |
| Amp Envelope | Sustain | CC 88 | 0–127 | Held level |
| Amp Envelope | Release | CC 89 | 0–127 | Fade after release |
| FM | Osc 3 → 1 | NRPN 25:13 | 0–127 | Manual amount |
| FM | Osc 1 → 2 | NRPN 25:17 | 0–127 | Manual amount |
| FM | Osc 2 → 3 | NRPN 25:21 | 0–127 | Manual amount |
| Voice | Glide | CC 35 | Off / On | Raw 0 / 1 |
| Voice | Glide time | CC 5 | 0–127 | Separate from Glide On |
| Arp | Gate, rhythm | CC 116, NRPN 0:118 | 0–127, 0–32 | Rhythm is a numeric pattern |
| Oscillators 1, 2, 3 | Mod Env 2 to pitch | CC 9, 38, 43 | −63 to +63 | Raw 1–127 minus 64 |
| Oscillators 1, 2, 3 | Manual shape | CC 12, 39, 71 | −64 to +63 | Raw 0–127 minus 64 |
| Mixer | VCA gain | NRPN 0:42 | 0–127 | Gain |
| Filter | Osc 3 modulation | CC 76 | 0–127 | Modulation depth |
| LFO 1, 2 | Fade time | CC 82, 85 | 0–127 | Fade |
| Distortion | Level | CC 104 | 0–127 | Amount |
| Chorus | Level, rate | CC 105, 118 | 0–127 | Independent values |
| Delay | Level, time, feedback | CC 108, 109, 110 | 0–127 | Free time with Sync off |
| Reverb | Level, time | CC 112, 113 | 0–127 | Independent values |

The CC and non-FM NRPN ranges are from the MIDI implementation table in the [Summit appendix](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix). The [firmware addendum, p. 15](https://fael-downloads-prod.focusrite.com/customer/prod/downloads/summit_peak_2.1_firmware_update_addendum_v1_english_en.pdf) documents the FM fix. The app conservatively requires confirmation of 2.1 or later for those three sends. This threshold is a software guard. The app cannot discover the installed version.

## Additional panel mappings

The [Summit appendix MIDI table](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) is the address reference for these 36 mappings. Numbers in the address column are decimal. Each NRPN uses a fresh CC 99, 98 and 6 sequence.

| Control | Address | Raw range |
|---|---|---|
| Voice mode and keyboard octave | NRPN 0/2 and 0/6 | 0–4 and 61–67 |
| Oscillator 1, 2 and 3 range | CC 3, 37, 65 | 63–66 |
| Oscillator 1, 2 and 3 wave | NRPN 0/14, 0/23, 0/32 | 0–4 |
| Oscillator 1, 2 and 3 Shape source | NRPN 0/16, 0/25, 0/34 | 0–2 |
| Filter slope, shape and envelope | NRPN 0/45, 0/46, 0/47 | 0–1, 0–2 and 0–1. Dual stays read-only |
| Mod Envelope Select | NRPN 0/59 | 0–1 |
| Mod 1 ADSR | CC 90, 91, 92, 93 | 0–127 |
| Mod 2 ADSR | CC 94, 95, 117, 103 | 0–127 |
| LFO 1 and 2 range | NRPN 0/68 and CC 83 | 0–2 |
| LFO 1 and 2 wave | NRPN 0/69 and 0/78 | 0–3 |
| FX bypass and Delay sync | NRPN 0/88 and 0/93 | 0–1 |
| Reverb type | NRPN 0/101 | 0–2 |
| Chorus type | NRPN 0/111 | 0–2 for 2 Tap, 4 Tap, Ensemble. [Provisional range](docs/TRANSFER_RESEARCH.md) |
| Arp On and Key Latch | NRPN 0/121 and 0/122 | 0–1 |
| Mod matrix selection | NRPN 0/125 | 0–15 displayed as 1–16 |
| Animate 1 and 2 Hold | CC 114 and 115 | 0–1 |

The next 11 panel addresses come from [supplementary Summit references](research/MIDI_INVENTORY.md). Their codes require physical confirmation.

| Control | NRPN | Raw range |
|---|---|---|
| FM source 3 → 1, 1 → 2 and 2 → 3 | 25/12, 25/16, 25/20 | 0–2 |
| Amp, Mod 1 and Mod 2 Loop | 25/27, 25/28, 25/29 | 0–1 |
| LFO 3 or 4 Select | 25/24 | 0–1 |
| LFO 3 and 4 Type | 25/0, 25/3 | 0–3 |
| LFO 3 and 4 Sync switches | 25/25, 25/26 | 0–1 |

See [all 66 physical buttons](reports/buttons.csv) for the distinction between MIDI parameters, performance, patch selection, display navigation and hardware actions. Multiple switches can address a shared parameter. A shared button can also select a different parameter for each envelope or LFO.

## Menu controls

The 90 entries marked `menu` in [the editor list](research/editor.csv) are joined by ID to [the display fields](research/menu_links.csv) and [the wire addresses and bounds](research/midi_inventory.csv). They span Voice, Osc, Env, LFO, Arp/Clock and FX. Use the Value buttons after selecting a row. The global LFO sync **rates** are NRPN 25/2 and 25/5. Confirm firmware 2.1 or later for tuning table selection. Mod and FX Mod browse existing routes.

The wheel and key messages are separate [performance gestures](MIDI_PROTOCOL.md). Their ranges are independent of the 170 registered parameters.

## Local controls

The 23 [local positions](research/local_controls.csv) store session edits per part. They have no MIDI addresses. Oscillator coarse, fine and LFO 2 depth, mixer input levels, filter frequency and LFO 1 depth, and LFO 1/2 rates await verified paired-CC packing. Tempo uses BPM. Arp octave and type show numeric positions only. Master volume and the shared LFO 3/4 rate use local percentages. They cannot affect audio. The menu Value encoder edits the selected control.

## Inventory and coverage

- [277 MIDI records](research/midi_inventory.csv) preserve the printed range, default, raw bounds where available, selector bytes, section, source, ambiguity flags and evidence. [Research notes](research/MIDI_INVENTORY.md) explain the evidence counts and caveats. The printed defaults do not populate live or factory Init fields.
- [Editor capabilities](research/editor.csv) supply the labels, control types, firmware gates, display bias and descriptions keyed to the MIDI inventory. The generated registry is shared by the decoder and editor. The [physical inventory](research/panel.csv) joins these IDs with the hardware guide. No control outside the capability list can be encoded.
- [314 display fields and actions](research/menus.csv), [matrix options](research/matrix.json) and [clock divisions](research/clock_divisions.json) are research data. See [control notes](docs/CONTROLS.md) for scope and numbering. The list order is unsuitable for deriving MIDI codes.
- [Coverage CSV](reports/coverage.csv) has one record per MIDI row. A one in editor_implemented means the complete send/observe editor path exists. Passive names and paired-byte diagnostics are excluded. Unit and simulation flags require execution of the per-control wire and delayed-response cases. The remaining columns distinguish physical verification and payload decoding. A one under sysex_decoded identifies an implemented read-only [Single field](research/single_fields.csv). It gives no send permission. Zero means no accepted evidence in this release.

No entry has been physically verified. The physical inventory, MIDI inventory and menu inventory have different units of counting. Summing them would double count many controls.
