# Summit MIDI mapping inventory

This snapshot separates Novation’s published Summit tables from additional Summit-specific community research. Only an explicit application allowlist can turn a research row into a writable control. Neither a valid address nor a listed default establishes the value of a connected instrument.

## Source and coverage

- [Summit appendix](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) supplies the first 247 records of [midi_inventory.csv](midi_inventory.csv) in the order of the MIDI parameters table, excluding section headers. It also supplies the modulation display labels and clock divisions.
- [Summit and Peak firmware addendum](https://fael-downloads-prod.focusrite.com/customer/prod/downloads/summit_peak_2.1_firmware_update_addendum_v1_english_en.pdf) covers updates 2.0 and 2.1. The three manual FM amounts from p. 15 are records 248–250. All 19 addresses, numeric ranges and leading default values on p. 18 agree with entries already in the appendix. The addendum reports a tuning table receive fix for 2.1 on p. 16. Do not assume earlier firmware receives that NRPN.
- [Summit in detail](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail) describes the controls, menu ranges and MIDI settings. Its menu values and MIDI data can have different units. The table below counts protocol evidence independently of implementation or testing.

| Kind | Officially documented | Hardware verification required | Unsupported or unavailable | Total |
| --- | ---: | ---: | ---: | ---: |
| CC | 52 | 4 | 0 | 56 |
| CC pair | 0 | 18 | 0 | 18 |
| NRPN | 99 | 136 | 0 | 235 |
| No CC/NRPN | 0 | 0 | 1 | 1 |
| Total | 151 | 158 | 1 | 310 |

No row is independently verified by this research. An official mapping may still have an ambiguous default or lack an enumeration. The counts include 250 rows from the Novation sources, 51 community NRPNs and nine selectors from stock firmware emulation. No Peak-specific messages or dump offsets have been imported.

## Supplementary Summit mappings

Rows 251–301 carry `community_mapping` and `hardware_verification_required`. The [Summit parameter study](https://github.com/Chris-Nicholls/summit-patches/blob/main/parameters.py) supplies 33 addresses and ranges, including three FM sources, the three envelope loops, global LFO selector and waveforms, envelope timing and additional menu settings. For rows 260–261 the [Summit track of the Hapax definition](https://squarp.community/t/novation-summit-and-peak-instrument-definition-comprehensive/8103) lists the two binary Sync selectors at 25/25 and 25/26. The separate clock division parameters at 25/2 and 25/5 use values 0–34. Compare the selector, division and waveform independently on each LFO. A payload offset or a label by itself is insufficient evidence for an NRPN.

Rows 278–285 add global LFO free rates and the two alternate amounts per FM knob. The same study uses 0/127 on the second controller of each published pair. The app sends 0/64 after [testing all 18 pairs in stock Summit firmware](../docs/TRANSFER_RESEARCH.md#stock-summit-panel-tests). See [the protocol](../MIDI_PROTOCOL.md) for accepted inputs. Keep the published caveats on the chart even when an editor is enabled.

No community code is embedded. These are implementation references pending hardware measurements. See [panel and menu evidence](../docs/TRANSFER_RESEARCH.md) and the [test plan](../HARDWARE_TESTING.md).

Rows 286–301 hold the four FX slots from the [Summit parameter study](https://github.com/Chris-Nicholls/summit-patches/blob/main/parameters.py#L257-L270). For the main matrix the appendix snapshot retains its missing selectors and printed ranges. The registry resolves only the 16 named main slots against [supplementary evidence](../docs/TRANSFER_RESEARCH.md#matrix-and-initialise). The coverage report uses the resolved caveats. Validate all 80 addresses and their value order on hardware.

Row 302 carries `firmware_emulation` and `hardware_verification_required`. [Stock Summit 2.2 build 2121](../docs/TRANSFER_RESEARCH.md#stock-summit-panel-tests) sent and received FX Mod slot selection on NRPN 25/8. The raw values 0–3 select slots 1–4.

Rows 303–310 record eight additional Value controls observed in [stock 126.778 sound menu tests](../docs/TRANSFER_RESEARCH.md#sound-menu-value-tests). The other eight editors in that test use addresses already in the appendix. The generator checks all 16 selectors, offsets and editor types individually. The original chart rows remain unchanged.

## Reading the data

`id` is a stable key. `section` groups records for the editor. `name`, `kind`, `number`, `range` and `default` preserve technical labels and values from the indicated source, with whitespace normalized. CC pairs occupy a single quoted CSV field. NRPN numbers use the two decimal selector bytes in source order. `raw_min` and `raw_max` parse the leading numeric interval only. Empty fields mean unknown. A program must distinguish empty fields from zero. `source_row` numbers the combined snapshot starting at one. `source` identifies the appendix, the firmware addendum, `summit_parameters`, `summit_hapax` or `summit_2_2_stock`.

`verification` classifies the address and usable range. `caveat` contains zero or more flags separated by `|`. These flags call out gaps and inconsistencies encountered during review. Always validate the encoding, units, firmware and routing before promoting a mapping. In particular, preserve distinct values for Init, stored patch, loaded reference, live value, observed physical position and any edit awaiting observation.

| Flag | Consequence |
| --- | --- |
| `no_address` | The printed source omits a number. Any supplemental selector needs independent evidence. |
| `no_cc_nrpn` | The source marks the arp clock rate unavailable through these message types. MIDI timing clock is a separate function. |
| `packing_unverified` | Both controller numbers are listed. Capture wire order, bit significance, behavior at boundaries and omitted bytes before sending. |
| `no_range`, `display_range_only` | No leading MIDI range appears. This affects Effects Routing, Chorus Type, Mixer Osc3 and Noise Level. |
| `no_default` | The FM fix lists no initial values. |
| `check_default`, `default_outside_range` | The raw and parenthesized defaults disagree under a straightforward offset conversion, or the first value lies outside the interval. The default may refer to another domain. |
| `check_osc2_default`, `menu_default` | Compare the oscillator 2 paired defaults with oscillators 1 and 3, or compare the MIDI default with the corresponding menu initial value. |
| `range_mismatch` | The LFO 1 to shape CC intervals have 127 raw values and 128 displayed values. |
| `pan_conversion` | Pan has a bipolar display while the MIDI table gives an unsigned range and default zero. Capture left, center and right. |
| `envelope_conflict` | The filter modulation explanation mentions both Mod Env 1 and Mod Env 2 for the Mod source. Confirm which is selected for CC 78. |
| `enum_unresolved` | Check Genre, Dual filter shape, chorus mode naming, Chord 2 and arp octave choices against firmware. The UI offers more filter shapes and arp types than the MIDI table can identify. |
| `menu_unresolved` | The LFO Repeats rows used the two One Shot selectors with raw counts 0–127 in emulation. Zero displays as Off. |
| `menu_range` | The guide lists 1 as the minimum. The firmware model displayed and returned 0 for PreDelay. |
| `chance_minimum` | Arp Chance starts at 1 in both MIDI tables. The addendum p. 11 describes 10%, and the online menu range starts at 0%. The firmware model stopped at 10%, so edits use 10–100. |
| `matrix_count`, `sync_count` | Published labels and MIDI value counts differ as discussed below. |

## Modulation and timing

[matrix.json](matrix.json) groups OLED labels alphabetically for lookup. The [appendix](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) gives 24 sources and 49 destinations for 16 main slots. Its NRPN ranges allow only 17 source and 37 destination values. Only slot 1 has four explicit NRPN addresses. Slots 2–16 have 60 blank address cells, also blank in the [earlier manual, pp. 48–49](https://fael-downloads-prod.focusrite.com/customer/test/s3fs-public/downloads/Summit%20User%20Guide%201.1%20EN.pdf#page=48). The separate selection parameter does not establish an addressing scheme. The [modulation menus](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail) describe two inputs per slot, main depth −64 through +63, and four FX slots. The FX table lists 17 sources and 24 destinations without CC/NRPN assignments. The FX depth interval is printed with a lower bound greater than the upper bound. Its lower bound remains unknown in the JSON.

[clock_divisions.json](clock_divisions.json) records ticks per cycle assuming 24 pulses per quarter note. The [sync tables](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) list 19 arp, 16 delay and 35 LFO divisions. The Delay Sync Time MIDI interval has 19 possibilities. Neither JSON file assigns MIDI values by list position. A capture should record the displayed selection beside each received message.

## Checking an update

Run `cmake -P research/validate_inventory.cmake` from the repository root. The offline check validates schema, key and address uniqueness, raw range extraction, missing matrix addresses, row counts and JSON label counts. It cannot validate hardware behavior. When refreshing the snapshot, compare each changed row against the linked source, preserve its stable ID, record any conflict here and review the count expectations alongside the change.
