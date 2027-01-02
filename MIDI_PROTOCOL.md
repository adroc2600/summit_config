# Summit MIDI contract

All channels are displayed as 1–16. Hex bytes below use channel 1. Controller numbers in the registry are decimal. The [MIDI Association CC table](https://midi.org/midi-1-0-control-change-messages) defines the standard controllers. Device addresses and ranges come from the [Summit MIDI table](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) and the [2.1 addendum, p. 15](https://fael-downloads-prod.focusrite.com/customer/prod/downloads/summit_peak_2.1_firmware_update_addendum_v1_english_en.pdf). See the [channel and local-control instructions](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail).

| Operation | Evidence | Release policy |
|---|---|---|
| Keyboard | [MIDI 1.0 channel voice messages](https://midi.org/summary-of-midi-1-0-messages) and Summit Settings, MIDI channels and Local | Play and release the pointer-owned note on Global by default, with explicit Multi part overrides. No MIDI through. |
| Single CC | Officially documented | Bn cc value, n = channel minus one. Only the editor registry subset is writable. See the [per-knob table](PARAMETER_REFERENCE.md) for the exact CCs and display ranges. Check each inclusive range. |
| Mixer VCA gain and arp rhythm | Summit appendix MIDI implementation table, firmware 2.1 reference | Send complete NRPN 0:42 or 0:118 plus seven-bit Data Entry MSB. Rhythm is limited to 0–32. |
| Manual FM amount NRPN | Officially documented | Standard 7-bit Data Entry. Require explicit 2.1+ selection for hardware output. Confirm on actual firmware. |
| Paired CC | Summit appendix addresses and provisional packing | Send the two allowlisted controllers in order. Match recent halves on a single channel. See below. |
| Panel buttons and Mod envelope sliders | [Summit appendix, MIDI parameter table](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix), firmware 2.1 reference | Use only the [listed panel addresses](PARAMETER_REFERENCE.md) and the listed ranges. Filter Shape stops at 2. Chorus Type has a separately checked provisional range. |
| Supplementary controls | [60 supplemental rows](research/MIDI_INVENTORY.md), hardware confirmation required | Separate NRPN selectors for FM Source, Loop, LFO 3/4 controls, FM amounts, sound menu parameters, matrix fields and FX Mod page selection. |
| Main and FX matrices | [Address and range evidence](docs/TRANSFER_RESEARCH.md#matrix-and-initialise) | Read and send NRPN MSB 1–16 for main or 17–20 for FX. LSB 0, 1, 2 and 3 specify source A, source B, depth and destination. Raw depth 64 is zero. |
| Sound menu | [Editor allowlist](research/editor.csv) | Value edits a linked parameter on the explicit part. Gate tuning table selection on 2.1 or later. |
| Other NRPNs and enumerations | Per inventory | Decode complete selector sequences, display numeric data and documented names. No writes or implied option order. |
| Bank and program | Officially documented events | On explicit selection send CC 0 = 0, CC 32 = 1–4 for A–D, then Cn pp for 0–127 on Global per [Novation](https://support.novationmusic.com/hc/en-gb/articles/360013245540-Automating-Bank-and-Patch-Changes-to-the-Peak-Summit-in-Logic-Pro-X). A relevant PC invalidates the sound context. Single and Multi share the selection UI. Loading a program leaves the mode unchanged. No part-specific program is sent. |
| Single/Multi channel assignment | Officially documented | Use Global in Single. Multi requires explicit part channels for panel selection and a return to Single. A shared channel still supports whole programs, Global notes and reads. |
| Absolute physical position or instantaneous modulation | Unsupported or unavailable | A CC is a parameter observation only. |
| Backup menu to USB | Officially documented | Preserve all frames. Apply only supported Single and current Multi layouts to the read-only snapshot layer. |
| Current Single or Multi request | Two independent Summit references. Hardware check pending | Fixed current reads on connection, selection, explicit retry and eligible idle checks. See below. |
| MIDI channel query | Summit Exchange and stock 2.2 emulation | Read only Global, Part A and Part B. |
| Single Initialise | Components file and stock 2.2 emulation | One immutable temporary sound after explicit confirmation. |
| Panel menus | Stock 2.2 emulation | NRPN 62/0, values 2–10. Physical checks pending. |
| Identity, firmware/mode detection, stored requests and Multi banks | Hardware verification required | Endpoint names are hints. No discovery commands. |
| Unknown dump fields, category codes, checksums and other layouts | Hardware verification required | Preserve bytes including F0 and F7. A valid MIDI frame is insufficient evidence of a Summit patch. |
| Global configuration writes, wavetable transfers, stored patch/bank writes, all other SysEx transmission | Unsupported or unavailable in this release | No send path. Use the instrument or Components separately. |

## Panel switches and readback

For the 2.1 firmware reference see the [Summit appendix, MIDI parameters list](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) and [Summit in detail, Settings menu, MIDI Control data](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail). Use Local On and CC/NRPN Rec+Tran. Oscillator 1 Wave uses NRPN 0/14, Range uses CC 3 and Shape Source uses NRPN 0/16. LFO 1 Wave uses NRPN 0/69. See [the switch list](PARAMETER_REFERENCE.md) for the remaining addresses. Chorus Type uses NRPN 0/111. The address comes from the appendix, the permitted values 0–2 from [Summit-specific field evidence](docs/TRANSFER_RESEARCH.md). Verify these three codes physically.

Selecting USB MIDI enables parameter output by default for an open Summit-named pair and a valid route. Users can opt out before opening USB. Other ports require manual activation. A normal program change retains the edit setting and clears old intents. During an explicit patch selection no edits can enter the queue. An interrupted selection or transport failure leaves editing disabled. Input does not trigger an edit or a part change.

A pending intent is visible immediately. A valid later observation on that part supersedes it. An explicit current read can replace a submitted value only when the request came after submission and the field is available. Stored files, absent fields and replies to older reads cannot confirm a send. Switching an individual control never requests a dump.

## USB channels

With Auto-read on, a named Summit USB pair gets a fixed settings request on connection or when re-enabling Auto-read. **Read channels** is the explicit retry. The complete message is `F0 00 20 29 01 11 01 33 44 00 00 00 00 00 F7`. A 527-byte valid Summit reply has command 04, zero bytes 9–13 and zero-based channel values 0–15 at absolute indices 31 (Global), 57 (A), 58 (B). Use these only for a solicited settings response within 1,800 ms. Retire stale requests across reconfiguration. A timeout leaves manual routing available. These messages never select a patch or write settings. See [evidence and reproduction](docs/TRANSFER_RESEARCH.md#stock-summit-panel-tests).

Live Settings edits arrive on the previous Global channel as NRPN 64/15 (Global), 64/41 (Part A), 64/42 (Part B). Add one to values 0–15. Invalidate queued work before changing routes. Partially overlapping Multi channels suspend output. An all-shared route supports whole programs, current reads and Global keyboard notes. Global has priority in Multi and drops panel NRPNs. Block the return to Single, outbound menu changes and part edits on that route. A physical Single selection still works. Incoming Mod and FX Mod page numbers on the shared channel remain usable for display. They never identify a part, update either part’s parameter state or trigger output. [Stock 126.778 test details](docs/TRANSFER_RESEARCH.md#stock-summit-panel-tests) cover both directions.

## Initialise

The confirmed Single action uses the [fixed Novation Init Patch](docs/TRANSFER_RESEARCH.md#matrix-and-initialise). The 527-byte frame begins with `F0 00 20 29 01 11 01 33`, has zeros at indices 8–15 and ends with F7. Command 00 addresses the temporary buffer. No bank or PC is sent. The device method has no data argument. Require both ports, Single, a valid route, explicit confirmation, patch permission, no pending selection or partial message and no file preview. Invalidate the previous sound only after submission. Do not infer a slot. A matching readback requires the name Init Patch and all 304 mapped fields. Stock 126.778 returned ArpChance 100 for the template’s 0. Accept either and display the received value.

Multi Initialise retains the confirmed Bank D selection on Global, normally CC 0 = 0, CC 32 = 4, PC 127. Accept Init Multi or the matching numbered factory name on readback. A different title excludes that slot for the next attempt on the same connection. This replaces both parts. The local simulator uses its offline Init state.

## Single and Multi buttons

The [Summit 2.2 release notes, Switching to Multi Mode via MIDI](https://keyboardchronicles.com/2023/08/13/novation-peak-and-summit-2-2-firmware-release-notes/) specify NRPN 62/0. With parameter output enabled and both ports open, enter Multi on Global with value 1. Return to Single on the selected part channel with value 0. Use Part A for a retry from Single. With Global 1, A 2, B 3, the return through Part A is `B1 63 3E`, `B1 62 00`, `B1 06 00` in hex. With all channels 1 the same sequence on B0 failed in stock firmware emulation.

A sent Single request is provisional. A matching incoming mode indication clears the pending marker. A Single buffer read stops retries but cannot prove which mode is active. On timeout the app can retry once on the original part within four seconds. Input, editing, output disarm, opt-out, connection loss or a context change cancels the retry.

On reception, accept the Single NRPN on Global or a routed part. [Summit Exchange, receive_mode_cc](https://github.com/digbys202/summit_exchange) also reports standalone CC 62 value 1 for Single. This provisional indicator only changes a Multi route and is ignored as a mode indicator when preceded by a pending LFO rate MSB on that channel. Never infer Multi from CC 62 value 0, which is a valid rate LSB. The app never sends a bare mode CC.

With parameter output enabled and both ports open, the panel and Settings request the chosen mode immediately. Save unsaved edits before switching. Pressing the current mode inside an open menu requests the home screen on the current route. With output disabled or ports unavailable, the setting is local. The separate Send button allows a retry using the same source channel rules, even if the local route has already changed. A matching incoming NRPN on the source route changes the active context without sending a mode command back. There is no general query for the starting mode. Successful submission provisionally changes the app route. Verify the mode on the display. A mode change clears old sound state and schedules the corresponding current sound read when enabled. Any partial send disables output. This operation can discard unsaved edits.

## Keyboard and panel

For firmware 2.1 the reference is the [Summit guide, Settings menu, MIDI channels and Local](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail). In USB mode a deliberate pointer press requires valid routing and open input and output. This operation is independent of parameter and patch permissions. Preview, a pending program selection and invalid notes block new notes. On channel 1 the virtual fixture checks MIDI note 60 at velocity 96 as `90 3C 60`, then `80 3C 00`. Dragging releases the original pitch before starting the next one. Release, focus loss, leaving the panel and device close attempt the matching Note Off. There is no delivery acknowledgement.

Multi notes default to Global based on the [Summit firmware 2.0/2.1 addendum, p. 15, external MIDI performance data](https://fael-downloads-prod.focusrite.com/customer/prod/downloads/summit_peak_2.1_firmware_update_addendum_v1_english_en.pdf#page=15). The instrument determines which parts sound. Global note reception still needs testing on each instrument and mode. Direct parameter edits use explicit part channels. Manual app note routing overrides Global. Layer sends the app note to A and B and releases the first note if the second send fails. Split sends notes below the chosen boundary to A and all others to B. Dual uses the selected part. The app does not change the instrument’s own keyboard layout.

Receive Note Off and velocity-zero Note On as releases. Merge active channel states for the keyboard. CC 120 and CC 123 clear received keys on their channel. Input never triggers a note transmission. Local On allows direct playing on the instrument. Computer monitoring is an independent audio option.

The [Summit appendix, MIDI implementation chart](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) identifies Voice Mode (NRPN 0/2), Filter Env Select (0/47), Mod Envelope Select (0/59), LFO 1 Wave (0/69) and Animate Hold (CC 114 and 115). Incoming Hold is a live observation. A modulation assignment is inferred separately from nonzero depths on routes using an Animate source. The 2.1 reference chart lists Hold as 0–1 and gives no separate remote command for a physical pad contact. The generic Hold editor retains these limits.

The independent [Summit patch study, wait_for_animate](https://github.com/Chris-Nicholls/summit-patches/blob/main/summit.py#L253-L256) listens for CC 114 or 115 at 127. This is evidence for a transmitted pad press. Whether the Summit accepts that value on input still requires a physical check. The dedicated performance path now defaults to this compatibility value following reports of no audible response at 1. Clear Animate press 127 to send 1. Both paths release with 0, including when a latch is cancelled. The decoder normalizes exactly 127 to logical 1 for these two controllers only, with the original bytes kept in the log. No other controller range is changed.

The [Summit hardware overview, Master section, control 7](https://userguides.novationmusic.com/hc/en-gb/articles/25003988877074-Summit-hardware-overview) describes the sixteen bicolour lamps. The [Voice menu, page 1 and Voice Mode](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail) specifies the Unison counts and mono and poly modes. For firmware 2.1 the [Voice Unison entry](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) uses NRPN 0/3. Map codes 0 through 4 to one, two, three, four and eight voices per held pitch. Count at most one pitch for mono. Clamp to 16 in Single or eight for each part in Multi. This estimates held voices without data from the hardware voice allocator. The [Single and Multi Patch Information pages](https://userguides.novationmusic.com/hc/en-gb/articles/25003970829330-Getting-started-with-the-Summit) guide row placement. All describes the local unfiltered browser. Neither an unaddressed dump nor the patch category tag establishes the selected hardware browsing filter.

The [MIDI Association voice messages](https://midi.org/summary-of-midi-1-0-messages) specify Pitch Bend as En, LSB, MSB. Send the full 14-bit range and return to 8192 on release. [CC 1](https://midi.org/midi-1-0-control-change-messages) is the modulation wheel MSB, 0–127. These gestures follow the note route immediately, including with parameter output disabled. Never coalesce away a release. Track the original channel for neutral messages on exit or reconfiguration. Device close attempts to release any still owned by that output. The simulator never calls a hardware sender.

The [Summit appendix, MIDI parameters list](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) lists 18 controller pairs in the 2.1 reference. For raw position v, send the first controller with floor(v/2), then the second with 0 for even positions or 64 for odd ones. Cutoff 155 on channel 1 sends `B0 1D 4D` and `B0 3D 40`. The [stock firmware tests](docs/TRANSFER_RESEARCH.md#stock-summit-panel-tests) checked adjacent values across all 18 pairs. The [community encoding](https://github.com/Chris-Nicholls/summit-patches/blob/main/parameters.py) uses 127 for an odd position. That value left the low bit unchanged in the tested firmware. The receiver accepts 64 or 127 for the extra bit, with 0 for clear. It requires both messages on the same channel within 100 ms. An unmatched half or unsupported low value is diagnostic only. Confirm packing on the instrument before relying on exact positions.

The Arp Type and Octave editors use numeric codes. Filter CC 78 follows the modulation source with a generic Mod Env label because the documented envelope number differs across references. Alternate oscillator shape depths use the printed raw bounds. Delay sync time follows NRPN 0/94. The [alternate targets](PARAMETER_REFERENCE.md) for FM and the LFO 3/4 free rates use the supplemental study. FM amounts require firmware 2.1 confirmation.

The Value encoder uses the selected field’s existing mapping. On the patch display the app previews a number or bank while dragging. Only release can request the destination via the existing patch selection path. A transient knob or fader value takes priority for both Value controls. The firmware 2.1 chart has no Master Volume readback. Mixer Patch Level (NRPN 0/41) is a distinct sound parameter. Neither that field nor channel volume establishes the position of the physical volume knob.

### Menu selection

Send a complete NRPN 62/0 only for explicit panel selections. Use Global in Single and the selected part channel in Multi. The hardware emits its menu selections on Global. Observe matching selections even when output is disabled. Never echo them. A second press selects home with value 0 in Single or 1 in Multi, preserving the current sound context. Repeating a menu value leaves the firmware in that section.

| Data entry (decimal) | Panel button |
|---|---|
| 2 | Osc |
| 3 | Env |
| 4 | LFO |
| 5 | Arp/Clock |
| 6 | Mod |
| 7 | Voice |
| 8 | FX |
| 9 | FX Mod |
| 10 | Settings |

The [hardware overview, Menu buttons](https://userguides.novationmusic.com/hc/en-gb/articles/25003988877074-Summit-hardware-overview) describes the buttons. The [stock firmware tests](docs/TRANSFER_RESEARCH.md#stock-summit-panel-tests) establish the selector order. Osc on Single channel 1 sends `B0 63 3E`, `B0 62 00`, `B0 06 02`. There is no general OLED stream. Save never sends this selector.

For a Page press in Mod or FX Mod, a matrix row in Menus, or a user slot selection in Mod Map, request section 6 or 9 first. Put the slot at the front of the part edit queue on that same channel with a minimum 20 ms gap after the section. The gap is an app pacing choice. Each command uses CC 99, 98 and 6. The [appendix, Modulation Matrix](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) specifies NRPN 0/125 with values 0–15. The [stock 2.2 build 2121 tests](docs/TRANSFER_RESEARCH.md#stock-summit-panel-tests) identified FX Mod NRPN 25/8 with values 0–3. For example, FX slot 4 on channel 1 uses `B0 63 19`, `B0 62 08`, `B0 06 03` after section selection. Read these slots from payload bytes 251 and 356 respectively, independently per part. Show slots starting at 1. The hardware display follows the physically selected part. Other Page and row presses stay local. Incoming selections never queue MIDI output. The first later valid slot observation or current read begun after dispatch can be compared with the last sent slot. A match confirms a value only.

### Sound menu pages

Osc, Env, LFO, Arp/Clock, Voice and FX have 9, 8, 10, 4, 5 and 9 pages respectively. Neither a page number nor a row index is sent. On stock 126.778 the alternate NRPN 62/1 also selected sections in emulation. A 7 while in Osc opened Voice. The app continues to send only the established 62/0 section selector. A real parameter edit uses its own address on the selected channel and can work on a different page from the one displayed on the Summit.

A received, routed parameter change identifies its menu row. A current patch read supplies values without selecting a new page. See [sound menu Value tests](docs/TRANSFER_RESEARCH.md#sound-menu-value-tests) for the additional 16 editor addresses, bounds and snapshot positions. The registry keeps the source table intact and applies the observed ranges only to those reviewed controls.

### Random variations

Random and Undo only queue existing CC, paired CC and NRPN editors through the active parameter route. Random chooses up to 29 keys listed in [RandomPatch.cpp](src/core/RandomPatch.cpp). They use the [Summit 2.1 MIDI parameter list](https://userguides.novationmusic.com/hc/en-gb/articles/25003993283986-Summit-appendix) under Oscillators, Mixer, Filter, Envelopes, LFOs and Effects. The ranges used to generate sounds are app choices. No program selection, section, matrix, performance, volume, settings or SysEx message is part of this action. Ordinary automatic reads may still run.

## Current buffer read

The [Summit Settings → Backup menu](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail) documents PCurrent and Mcurrent. The request bytes are community evidence from the [Electra One Summit request table, post 35](https://forum.electra.one/t/preset-novation-summit/1424/35) and [Summit Exchange](https://github.com/digbys202/summit_exchange). See the [transfer notes](docs/TRANSFER_RESEARCH.md). These sources give no firmware guarantee. Test on the 2.1 reference and record actual firmware.

The fixed Single request is `F0 00 20 29 01 11 01 33 40 00 00 00 00 00 F7`. The fixed Multi request is `F0 00 20 29 01 11 01 33 42 00 00 00 00 00 F7`. No channel, bank, patch, user bytes or captured data are substituted. Expect the matching unaddressed 527-byte Single or 1,039-byte Multi. A stored patch, request echo or malformed frame cannot satisfy the request.

Auto-read is independent of the parameter and patch switch permissions. The timer waits 180 ms after connection, a relevant program event or the sent Program Change and combines rapid changes. Only one read is active. A context change retires the old request. Its reply or the 1,800 ms timeout releases the next request of that type. Single and Multi have distinct formats, so a retired request in the other mode does not delay the active read. An unexpected current frame of the other type never changes routing. If no matching reply arrives, report the mismatch. These times are application choices. After a successful current read on a named Summit USB pair, Auto-read checks for silent hardware changes at least 1,500 ms after the previous reply and 500 ms after non-realtime MIDI activity. The app skips idle checks on the Capture tab, during preview, held notes or gestures, outstanding requests, queued edits and incomplete SysEx. Checks use the same current request, never an alternate mode or stored slot. A failed check or timeout stops the watch until a successful new request. There is no automatic retry loop. Replies have no transaction ID, so arbitrarily delayed duplicates or simultaneous dumps cannot be uniquely matched. Confirm queued changes on the hardware and use Read patch if necessary.

## Read-only Single backups

The [Summit guide, Settings → Backup](https://userguides.novationmusic.com/hc/en-gb/articles/25003971047186-Summit-in-detail) describes the transfer operation. The [evidence and scope](docs/TRANSFER_RESEARCH.md) describe the independent layout checks. Firmware 2.1 is the project's reference. The files do not independently identify the sender's firmware.

Accept a 527-byte frame starting with `F0 00 20 29 01 11 01 33` and ending with `F7`. Require 7-bit data, command 0 or 1 at byte 8 and zero reserved fields at 9–11 and 14–15. The unaddressed variant uses command 0 and zero at 12–13. For addressed frames interpret 12 as bank 1–4 and 13 as the zero-based slot. The 16 printable name bytes begin at index 16. Reject empty names and other models, lengths and commands. This describes the supported subset.

The [Single mapping](research/single_fields.csv) and [menu links](research/menu_links.csv) use payload numbering from the Summit composition reference. Add 14 for the frame offset including F0. For a mapped pair, take twice the first byte plus bit 6 of the second, accepting only 0 or 64 for the latter. Unknown encodings and out-of-range results remain unavailable. This rule applies only to patch payloads. Paired MIDI messages use the separate controller rule above. No patch payload can be sent.

## Current Multi

Require 1,039 bytes and the same eight-byte Summit header and seven-bit framing check. Accept only command 2 at byte 8 with zero bytes 9–15. Read the 16-character Multi title at absolute index 411 and the two part names at 16 and 528, using the same name validation as for Single. Read fields relative to byte 14 for Part A and byte 526 for Part B. No slot or part source address is inferred. Preserve the entire original message. Other Multi commands and banks remain unsupported.

## Whole-patch selection

The [Novation automation example, step 5](https://support.novationmusic.com/hc/en-gb/articles/360013245540-Automating-Bank-and-Patch-Changes-to-the-Peak-Summit-in-Logic-Pro-X) and [event list](https://support.novationmusic.com/hc/article_attachments/4411527532178) show C017. On channel 1 the sequence is `B0 00 00`, `B0 20 03`, then `C0 11` slightly later. The article does not specify a firmware version. See the Summit Settings section **Patch Select via MIDI** for **Bank/Patch**. Record actual firmware and verify on hardware, especially Multi and PatchCue on 2.1+.

Patch −/+ is a direct request. Load requires separate initial confirmation. Lock patches blocks both until unlocked. The browser stops queued parameter edits and sends the two bank controllers on one timer tick, then Program Change on a later tick at least 2 ms later. Requests expire after 500 ms. A different patch requested within 80 ms of a mode or program send waits for that gap before sending the bank. These are application timing choices. An interruption can leave a bank selector on the instrument. Every new request sends both bank controllers again. A program send only records an unconfirmed destination.

On reception, consume a fresh bank LSB once, on the same channel within 500 ms. Reject invalid banks and conflicting MSBs. Only a Global bank and program pair identifies a slot for name lookup. A part program clears the old sound and retains the last Global position with its original Sent or IN status. A Global program without a qualifying bank clears the position, except that an identical program without any bank bytes within 500 ms of submission preserves the unconfirmed Sent position. The retained position supports navigation only. Delivery remains unconfirmed. Neither the current mode nor the actual patch contents can be deduced from this sequence.

## Examples and boundaries

- Resonance 42 gives `B0 4F 2A`. A signed AmpEnv to filter value of −10 gives `B0 4D 36`. Raw 1, 64 and 127 correspond to −63, 0 and +63. Glide On is a 0/1 field. Do not send 127 for On.
- OSC3 to OSC1 manual FM amount 42 uses `B0 63 19`, `B0 62 0D`, `B0 06 2A`. CC 99 selects the high address, CC 98 the low address, CC 6 the data MSB. Always transmit the whole selection with each edit. Do not send a Data Entry LSB. Summit also lists CC 38 for oscillator 2 modulation. Treat CC 38 as the documented Oscillator 2 ModEnv2 to pitch value, never as an NRPN extension. Avoid external Data Entry LSB traffic on the Summit channel. A newly selected RPN cancels NRPN interpretation. Receiver tracking is per channel and expires after inactivity.
- A received command can be a looped-back message. Even a matching observation does not prove a write succeeded. Outbound edits remain distinct from observed live values. A read can supply the current buffer without confirming the selected slot, an edit or stored contents.
- MIDI realtime can be interleaved at the byte-stream layer. JUCE handles transport assembly. The core accepts complete messages, validates lengths and seven-bit data, and never reconstructs missing bytes. Log partial progress separately. Unknown manufacturer and unsupported messages are diagnostic only.

More evidence and unresolved questions are in [transfer research](docs/TRANSFER_RESEARCH.md). The [hardware protocol](HARDWARE_TESTING.md) specifies the required captures.
