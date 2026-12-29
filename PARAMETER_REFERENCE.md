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

## Local controls

The 23 [local positions](research/local_controls.csv) store session edits per part. They have no MIDI addresses. Oscillator coarse, fine and LFO 2 depth, mixer input levels, filter frequency and LFO 1 depth, and LFO 1/2 rates await verified paired-CC packing. Tempo uses BPM. Arp octave and type show numeric positions only. Master volume and the shared LFO 3/4 rate use local percentages. They cannot affect audio. The menu Value encoder edits the selected control.

## Inventory and coverage

- [250 MIDI records](research/midi_inventory.csv) preserve the printed range, default, raw bounds where available, selector bytes, section, source, ambiguity flags and evidence. [Research notes](research/MIDI_INVENTORY.md) explain the evidence counts and caveats. The printed defaults do not populate live or factory Init fields.
- [Editor capabilities](research/editor.csv) supply the labels, control types, firmware gates, display bias and descriptions keyed to the MIDI inventory. The generated registry is shared by the decoder and editor. The [physical inventory](research/panel.csv) joins these IDs with the hardware guide. No control outside the capability list can be encoded.
- [314 display fields and actions](research/menus.csv), [matrix options](research/matrix.json) and [clock divisions](research/clock_divisions.json) are research data. See [control notes](docs/CONTROLS.md) for scope and numbering. The list order is unsuitable for deriving MIDI codes.
- [Coverage CSV](reports/coverage.csv) has one record per MIDI row. A one in editor_implemented means the complete send/observe editor path exists. Passive names and paired-byte diagnostics are excluded. Unit and simulation flags require execution of the per-control wire and delayed-response cases. The remaining columns distinguish physical verification and payload decoding. A one under sysex_decoded identifies an implemented read-only [Single field](research/single_fields.csv). It gives no send permission. Zero means no accepted evidence in this release.

No entry has been physically verified. The physical inventory, MIDI inventory and menu inventory have different units of counting. Summing them would double count many controls.
