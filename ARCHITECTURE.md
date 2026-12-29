# Architecture and implementation roadmap

## Boundaries

C++20 core code has no JUCE, device or window dependency. A standard-library build tool compiles the evidence inventory and an explicit editor allowlist keyed by ID into one immutable SummitParameterRegistry. No view owns a MIDI address. Keep unaddressed rows visible in research and coverage. A lookup is weaker than authorization to send.

JUCE owns the desktop window and MIDI endpoints through CoreMIDI on macOS and WinMM on Windows. The input callback only submits bounded complete messages or partial-transfer notices. The UI thread drains a bounded budget, decodes CC, paired CC, bank, PC, NRPN and framed SysEx, then routes to the synchronization engine and diagnostics. Decoder selectors and control pairs are channel-local and expire. Loss, reconfiguration and program changes invalidate context. No inbound handler calls send. Outbound intents coalesce per control and part and pass a separate paced allowlist. Endpoint changes clear the queue and disarm transmission. Hardware and simulation are mutually exclusive.

Session queues an explicitly authorized patch switch separately from parameter edits. One timer tick sends bank controllers and another sends the two-byte program on Global. A successful submission clears the previous sound context and records a requested slot. Only a received program can set an observed program. A new context also cancels stale confirmation callbacks.

The timer handles a separate read-only current patch request. A connection, program event or submitted selection schedules a read when enabled. The device adapter exposes a fixed operation with no arbitrary message argument. A context change cancels queued reads and retains only the deadline of an outstanding request to drain an obsolete reply. The first current buffer supplies missing references. MIDI observations from the request time onward survive the merge. A current response cannot prove a slot or physical position.

PatchNames builds an offline index from the public factory titles and indexes Single and Multi separately. On request, a background HTTPS client retrieves the public Novation guide. The parser requires four named bank pairs and 128 numbered rows per pair before accepting the list. The editor stores only the name arrays in `summit-factory-v1.json` and `summit-labels-v1.json` in the Summit Studio user application data folder. A local label takes precedence. The optional download and cache are independent of MIDI transport.

MultiPatch keeps the original current Multi and reads the selected part from its own payload. Part A and B have separate controls, LFO rates, reference values and observed MIDI. No source slots are inferred. SinglePatch validates the Summit frame before exposing its name or read-only fields. Session indexes addressed Single backups in memory per connection. It retains the original bytes. A program event looks up only a known bank and slot. An unaddressed file enters an isolated read-only preview and can be linked to a slot without altering the original. A hardware current dump belongs to the active session until the next program or routing change. A capture file is never replayed.

The display generator joins the 314 menu rows to explicit field mappings. MenuBrowser can inspect the selected part without gaining send privileges. A live MIDI value or local edit takes priority over a backup. Current buffers and backup snapshots use the blue readout and retain their source labels. A user reference remains independent. Hardware position stays unknown.

State is scoped by Single, A or B and parameter ID. A reference is an explicit snapshot of available values. Keep stored, reference, observed live, physical, pending intent and Init independent. Pending software values must be identifiable even after dispatch. Unknown is a first-class state. A stale context cannot be a restore target. Logs and fixture files are local, initiated by the user and never replayed on a device.

## Delivery gates

| Phase | Work and exit evidence |
|---|---|
| 1 · Research | Reconcile Summit documentation with release notes, inventory controls and menus, classify gaps, generate coverage, define send rules and fixtures. Verify no implicit Peak mappings. |
| 2 · Transport proof | Open one input and output by persistent ID, observe and send a limited CC and 7-bit NRPN subset, test simulated routing and bounded queues, export raw logs and byte comparisons. Exit hardware gate only after an actual Summit round-trip record. |
| 3 · Patch codec | Collect same-state repeats, one-parameter deltas, saved versus current and A versus B. Establish type, framing, address, packing, integrity rules, revision and transfer completeness separately. Require withheld Summit fixtures and byte-exact lossless re-encoding for each format. Limit host requests to the fixed current reads in the MIDI contract. Use guided Backup for other formats. |
| 4 · Patch state | Promote verified dump fields into independent stored and live snapshots. Add generation-aware merge during transfers, timestamped origin history, undo/redo for software edits, section and part restore. Test delayed observations and atomic baseline replacement. |
| 5 · Panel | Bind every inventoried control to registry capabilities, provide scalable sections and alignment markers. Verify layout against hardware and test keyboard, zoom, focus, unknown and stale states. |
| 6 · Menus and routing | Cross-link menu paths, unit and enum conversions. Validate each of 16 main and four FX slots independently, then implement table, destination, routing, inspector and local templates. |
| 7 · Multi and library | Validate Layer, Split, Dual and explicit Both. Implement separate patch repositories, read-only import, byte-preserving export, backups, metadata, history and comparison. Require dry run, explicit destination confirmation and post-write readback before enabling any destructive flow. |
| 8 · Learning and polish | State-derived diagrams and explanations, accessibility, responsiveness under bank transfer and patch comparison tests. No synthetic modulation measurements. |
| 9 · Acceptance | Execute the recorded hardware matrix by firmware, test both CPU architectures, audit licenses, sign and notarize with the distributor's identity. Publish evidence with the package. |

The 0.3.0 front-panel preview applies the requested hardware appearance to the transport proof. It does not advance the patch or MIDI gates. The generated Panel.inc joins the physical inventory to the parameter registry. The 250 MIDI entries retain their indices. The generator appends separate local settings with no addresses. These use State.local and bypass the MIDI send queue. Invalidation clears any temporary patch label. Persistent labels are selected again only for a known slot. The same ParameterView instances handle input in the full, zoomed and large-control layouts. Inactive elements provide local information only. See [rendering notes](docs/CONTROLS.md).

A development bundle in phase 2 allows hardware validation on macOS and Windows 11 x64. Packaging a development build does not advance any hardware gate.
