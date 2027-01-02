# Physical controls and display menus

[Panel inventory](../research/panel.csv) and [display inventory](../research/menus.csv) describe the instrument. Use the [MIDI inventory](../research/MIDI_INVENTORY.md) for addresses and the [editor selection](../research/editor.csv) for supported editing. The panel and menu files do not enable transmission. No entry records a hardware acceptance result.

## Source keys

| CSV key | Official reference | How to locate an entry |
|---|---|---|
| overview | [Summit hardware overview](https://userguides.novationmusic.com/hc/en-gb/articles/25003988877074-Summit-hardware-overview) | Use the numbered text in the controls section. The figures use some different numbers. |
| product | [Summit specifications](https://novationmusic.com/products/summit) | Check the keyboard, physical totals and limitation on volume control. |
| start | [Getting started](https://userguides.novationmusic.com/hc/en-gb/articles/25003970829330-Getting-started-with-the-Summit) | See patch selection, Multi pages and saving. |
| detail | [Summit in detail](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail) | Find the group then the displayed field. The online manual gives ranges in display units. |
| addendum | [Firmware 2.0 and 2.1 addendum](https://fael-downloads-prod.focusrite.com/customer/prod/downloads/summit_peak_2.1_firmware_update_addendum_v1_english_en.pdf) | Pages 3–11 and 14–18 cover new options, Summit fixes and additional protocol data. |

The plus sign joins source keys. For the two Loop buttons under item 47 see also the separate slider banks in the [illustrated guide, p. 7](https://fael-downloads-prod.focusrite.com/customer/test/s3fs-public/downloads/Summit%20User%20Guide%201.1%20EN.pdf#page=7). The older guide helps locate physical controls. Newer firmware changes several menu choices.

## Counting and interpreting the panel

The 131 rows cover each of the 84 numbered front-panel groups and the 61-key keyboard. The composite key is section and control. Rows expand repeated oscillator, LFO and envelope groups. Only the keyboard and the 16 active-voice lamps have multiplicity greater than one. The inventory counts 50 sound knobs, one master volume, one encoder, eight sliders, two wheels, one OLED and 66 push buttons including navigation and performance. The product page quotes 55 function buttons and three Animate/Hold buttons separately. The difference of eight is unresolved. Check the physical buttons before freezing the panel layout.

Treat the part and mode backlights, octave brightness, LFO, voice-mode, oscillator, source, filter and effect selection indicators as properties of their controls. The list counts active-voice lamps separately. A per-LED census, panel coordinates, and LED or OLED telemetry remain unverified. A virtual indicator may show known parameter state only. It cannot report which voices are currently sounding.

A knob can edit several values. Oscillator shape and FM each have three independent amounts. Filter envelope depth has two. Modulation envelope sliders and LFO 3/4 controls follow the selected target. Rate and delay controls change meaning under sync. Resolve the target, active part and clock mode before editing. A parameter message alone does not establish physical position or the currently selected button. The filter documentation disagrees about the modulation envelope number, so the second source is treated as Mod Env on CC 78 and requires hardware confirmation.

The 48 [additional panel entries](../PARAMETER_REFERENCE.md) share button handlers and selectable sliders. They use the registry’s panel capability. The physical inventory keeps its original evidence classifications. Use the editor registry and coverage report for current transmit capabilities. The Mod envelope selector picks a group of four draggable sliders. Modulation and pitch wheels use the separate performance path.

The 56 populated `implemented_id` fields link the panel to 54 primary MIDI controls and two independent [local controls](../research/local_controls.csv). The Value encoder adjusts the selection. The two Master buttons marked `program_change` use the [separate patch selection path](../MIDI_PROTOCOL.md) and do not add parameter addresses. Local values have no MIDI address and never enter the output queue. `documented_mapping` means the corresponding selected parameter has protocol evidence. Hardware testing is still required. `hardware_verification_required` marks a pending hardware check. `manual` reserves a workflow for the instrument. `indicator_only` denotes a display. `unsupported_or_unavailable` indicates there is no usable CC/NRPN mapping for that function in the current sources.

## Menus in the app

The nine front-panel menu buttons use the [Summit 2.2 selector](../MIDI_PROTOCOL.md#menu-selection). The app follows section changes and the 16 Mod and four FX Mod slots. In the six sound menus, click a number beside the enlarged display and click a row to select it. Page and row selection stays local. Incoming mapped Value changes select the corresponding app page and row. There is no OLED stream. The **Menus** tab displays all 314 fields. Search by group or field and select a row to inspect its choices. The [menu links](../research/menu_links.csv) identify direct parameters and backup fields. The [editor list](../research/editor.csv) enables 106 dedicated MIDI menu parameters alongside shared controls. The lower-envelope and global LFO Select buttons choose their targets. The two Mod envelope banks send four faders each. **Save** can export the last received current frame unchanged. See the [button reference](../reports/buttons.csv) for every panel button.

## Reading the display inventory

The 314 rows expand all 122 “Displayed as” entries in the detail guide, including grouped fields, plus related displays and operations. A row is unique by menu, group and field. Groups are descriptive so that page numbering differences do not send a user to the wrong page. The patch and save rows use descriptive labels where the manual describes the screen in prose. Empty cells mean unknown or inapplicable.

| Areas | Rows | Coverage |
|---|---:|---|
| Single, Multi and Save | 26 | Patch browsing, two part selectors, levels, split, octaves and save workflow |
| Voice and Osc | 38 | Unison, stereo, filter configuration, common settings, three oscillators and user waves |
| Env and LFO | 45 | Three envelopes, two Animate envelopes and four LFOs |
| Arp/Clock and FX | 36 | Clock status, arp patterns, routing, chorus, delay and reverb |
| Mod and FX Mod | 80 | Two sources, destination and depth for each of 16 main and four FX slots |
| Settings | 89 | System, MIDI, pedals, calibration, outputs, FX inputs, backup, keyboard and 16 editable tuning tables |

The guide's initial value is a reference for an Init sound or a system setting. It never supplies the stored patch, baseline, live value or physical position. Tuning table 0 is fixed. Tables 1–16 each expose a note selector, target note and fraction. The sound settings apply separately to parts where supported. Settings are global. Saving Settings on the instrument also affects its startup sound. Leave that action and calibration to the user.

Consult [matrix options](../research/matrix.json), [clock divisions](../research/clock_divisions.json) and the [Summit appendix](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) for longer option lists. The list order does not establish MIDI values. Conflict notes flag inconsistent limits for arp chance, chorus feedback and FX depth, the pedal 2 mode list and a duplicated default MIDI channel. Check the firmware and actual settings before testing. The guide's Multi selection page can show a placeholder bank and number for embedded parts. Do not derive the source slot of a part or the contents of stored memory from that display.


## Panel rendering in 0.3.0

The [Summit overhead product view](https://novationmusic.com/products/summit) and [numbered guide](https://userguides.novationmusic.com/hc/en-gb/articles/25003988877074-Summit-hardware-overview) informed the layout. The product photo is a visual reference only. The app draws switches, markings, keys and the enclosure with JUCE.

[Panel geometry](../tools/panel.py) assigns each inventory row a location and caption. Registry generation checks for unplaced rows, duplicate placements and missing editor links. The instrument and enlarged views reuse the same controls, session and MIDI allowlist. A guide row can represent several physical elements, including the 61 keys and 16 voice indicators. The rendering does not resolve the documented button-count discrepancy. The bright FM and filter source lights indicate the fixed editor bindings. Source changes are unavailable.
