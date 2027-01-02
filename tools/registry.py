"""Build-only CSV validation, constexpr registry and coverage. No runtime dependency."""
import argparse
import re
from panel import build_panel
from displays import generate
import csv
import io
import json
from pathlib import Path

root = Path(__file__).resolve().parent.parent
parser = argparse.ArgumentParser()
parser.add_argument('--header', type=Path)
parser.add_argument('--report', type=Path)
parser.add_argument('--tested', type=Path, help='IDs emitted by completed protocol tests')
parser.add_argument('--check', action='store_true')
args = parser.parse_args()


def read(name):
    with (root / 'research' / name).open(encoding='utf-8', newline='') as f:
        rows = list(csv.DictReader(f))
    if len(set(r['id'] for r in rows)) != len(rows):
        raise ValueError(f'Duplicate IDs in {name}')
    return rows


snapshots = {r['id']:r for r in read('single_fields.csv')}
rows = read('midi_inventory.csv')
editors = {r['id']: r for r in read('editor.csv')}
tested = set(args.tested.read_text().splitlines()) if args.tested else set()
if not tested.issubset(editors):
    raise ValueError('Unrecognized test evidence')
report = io.StringIO()
writer = csv.writer(report, lineterminator='\n')
writer.writerow(['id', 'verification', 'editor_implemented', 'unit_tested', 'simulation_tested',
                 'physically_verified', 'sysex_decoded', 'caveat'])
bindings = []
indices = {}
nrpn_addresses = set()
# NRPN MSB, LSB, Single payload byte, minimum, maximum. These are the
# specific menu rows exercised in both directions on stock Summit 126.778.
# Keep the original appendix (including its conflicting ranges) intact.
sound_rows = {
    'pan_posn':              (0, 51, 142, 0, 127),
    'lfo_1_mono_trigger':    (0, 74, 181, 0, 1),
    'lfo_1_fade_sync':       (0, 73, 180, 0, 1),
    'lfo_1_one_shot':        (0, 75, 182, 0, 127),
    'lfo_2_mono_trigger':    (0, 83, 195, 0, 1),
    'lfo_2_fade_sync':       (0, 82, 194, 0, 1),
    'lfo_2_one_shot':        (0, 84, 196, 0, 127),
    'arp_velocity_mode':     (0, 124, 248, 0, 1),
    'arp_chance':            (25, 33, 381, 10, 100),
    'effects_routing':       (0, 89, 202, 0, 6),
    'chorus_phaser_flanger': (0, 115, 236, 0, 2),
    'delay_lr_ratio':        (0, 91, 206, 0, 10),
    'lo_fi_delay_time_mode': (0, 98, 214, 0, 4),
    'delay_type':            (25, 44, 392, 0, 2),
    'delay_output':          (25, 45, 393, 0, 1),
    'reverb_pre_delay':      (0, 109, 227, 0, 127),
}
for i, row in enumerate(rows):
    key = row['id']
    indices[key] = i
    spec = editors.get(key, {})
    kind = {'CC': 'cc', 'CC pair': 'pair', 'NRPN': 'nrpn', 'NA': 'none'}[row['kind']]
    numbers = [] if kind == 'none' or not row['number'] else [
        int(s) for s in row['number'].replace(':', ',').split(',')]
    if any(n < 0 or n > 127 for n in numbers) or len(numbers) > 2:
        raise ValueError(key)
    a, b = (numbers + [-1, -1])[:2]
    low, high = int(row['raw_min'] or -1), int(row['raw_max'] or -1)
    # The chart specifies 0..2 for Filter Shape. Dual (3) stays read-only.
    chart_shape = key == 'filter_shape' and (kind, a, b, low, high) == ('nrpn', 0, 46, 0, 2)
    # The appendix gives the address but leaves the range blank. Only the three
    # Summit algorithm codes cross-checked in docs/TRANSFER_RESEARCH.md are eligible.
    chorus = key == 'chorus_type' and (kind, a, b, low, high) == ('nrpn', 0, 111, -1, -1)
    if chorus:
        low, high = 0, 2
    supplement = (row['source'] in ('summit_parameters', 'summit_hapax')
                  and row['verification'] == 'hardware_verification_required'
                  and row['caveat'] == 'community_mapping' and kind == 'nrpn' and key in snapshots)
    if key in sound_rows:
        msb, lsb, offset, low, high = sound_rows[key]
        if (kind, a, b, snapshots[key]['payload'], snapshots[key]['encoding'], spec.get('type')) != (
                'nrpn', msb, lsb, str(offset), 'byte', 'menu'):
            raise ValueError(f'Unexpected Summit sound menu binding: {key}')
        row = dict(row, source='summit_2_2_stock', caveat='firmware_emulation',
                   verification='hardware_verification_required', range=f'{low}-{high}')
        supplement = True
    # The extra page selector was checked in both directions in stock 126.778.
    if key == 'fx_mod_matrix_selection':
        if (kind, a, b, low, high, row['source'], row['caveat'], row['verification'],
            snapshots[key]['payload'], snapshots[key]['encoding'], spec.get('type')) != (
                'nrpn', 25, 8, 0, 3, 'summit_2_2_stock', 'firmware_emulation',
                'hardware_verification_required', '356', 'byte', 'panel'):
            raise ValueError('Unexpected Summit FX Mod page selector')
        supplement = True
    # Preserve the incomplete appendix rows verbatim. Resolve only the
    # cross-referenced Summit slots described in docs/TRANSFER_RESEARCH.md.
    matrix = re.fullmatch(r'(fx_)?mod_matrix_([1-9]|1[0-6])_(source1|source2|depth|destination)',key)
    if matrix:
        fx, slot, role = matrix.groups()
        msb = int(slot) + (16 if fx else 0)
        lsb = ('source1','source2','depth','destination').index(role)
        if (spec.get('type')!='matrix' or key not in snapshots or kind!='nrpn' or msb>20
                or int(snapshots[key]['payload'])!=252+4*(msb-1)+lsb
                or numbers!=([msb,lsb] if fx or msb==1 else [])
                or (fx and not supplement) or (not fx and row['source']!='appendix')):
            raise ValueError(f'Invalid Summit matrix slot {key}')
        a,b = numbers = [msb,lsb]
        low,high = 0, ((15,15,127,11) if fx else (22,22,127,36))[lsb]
        if not fx and (msb>1 or lsb!=2):
            row = dict(row, source='summit_parameters', caveat='community_mapping',
                       verification='hardware_verification_required', range=f'0-{high}')
        supplement = True
    if kind == 'nrpn' and numbers:
        if (a,b) in nrpn_addresses:
            raise ValueError(f'Duplicate NRPN for {key}')
        nrpn_addresses.add((a,b))
    # Published ranges for these mixer pairs appear only in the display column.
    if key in ('mixer_osc3','noise_level') and row['range']=='(0 to +255)':
        low, high = 0, 255
    paired = (kind == 'pair' and key in snapshots and row['source']=='appendix'
              and 'packing_unverified' in row['caveat'] and 14 <= a <= 31 and b==a+32)
    numeric = key in {'arp_clock_type','arp_clock_octave','filter_modenv1_filter',
                      'delay_sync_time','oscillator_1_lfo1_shape','oscillator_2_lfo1_shape',
                      'oscillator_3_lfo1_shape'} and key in snapshots
    if spec and not ((row['verification'] == 'officially_documented' or chart_shape or chorus or supplement or paired or numeric)
                     and 0 <= low <= high <= (255 if paired else 127)
                     and (paired or (kind == 'cc' and len(numbers) == 1)
                          or (kind == 'nrpn' and len(numbers) == 2))):
        raise ValueError(f'Unsafe editor binding {key}')
    strings = [key, row['section'], row['name'], row['range'], row['default'],
               row['verification'], row['source'], row['caveat'], spec.get('label', ''),
               spec.get('help', ''), spec.get('firmware', '')]
    fields = [json.dumps(s, ensure_ascii=False) for s in strings]
    fields += ['Kind::' + kind, 'Control::' + spec.get('type', 'none').replace('switch', 'toggle'),
               str(a), str(b), str(low), str(high), spec.get('bias', '0')]
    bindings.append('    Parameter{' + ', '.join(fields) + '}')
    passed = int(key in tested)
    writer.writerow([key, row['verification'], int(bool(spec)), passed, passed, 0, int(key in snapshots), row['caveat']])
# Local positions have their own IDs. Never inherit an address or claim MIDI coverage.
local = read('local_controls.csv')
for row in local:
    key, label = row['id'], row['label']
    low, high, bias = (int(row[field]) for field in ('low', 'high', 'bias'))
    if not key.startswith('local_') or key in indices or low >= high:
        raise ValueError(key)
    indices[key] = len(bindings)
    strings = [key, row['section'], label, f'{low-bias} to {high-bias}', '',
               'local_only', 'panel', '', label, row['help'], '']
    values = [json.dumps(s, ensure_ascii=False) for s in strings]
    values += ['Kind::none', 'Control::knob', '-1', '-1', str(low), str(high), str(bias)]
    bindings.append('    Parameter{' + ', '.join(values) + '}')
controls = [k for k in editors if editors[k]["type"] not in ("panel", "menu", "alternate", "matrix")] + [r['id'] for r in local]
slots = ', '.join(str(indices[k]) for k in editors)
all_slots = ', '.join(str(indices[k]) for k in controls)
header = ('// Generated from research/midi_inventory.csv and editor.csv.\n'
          'inline constexpr std::array registry {\n' + ',\n'.join(bindings) + '\n};\n'
          f'inline constexpr std::array<int, {len(editors)}> editorIds {{{slots}}};\n'
          f'inline constexpr std::array<int, {len(controls)}> controlIds {{{all_slots}}};\n')
if args.header:
    panel = build_panel(root, indices, controls)
    args.header.parent.mkdir(parents=True, exist_ok=True)
    generate(root, indices, args.header.with_name("Displays.inc"), snapshots)
    args.header.with_name("Panel.inc").write_text(panel, encoding="utf-8")
for path, content in [(args.header, header), (args.report, report.getvalue())]:
    if path:
        if args.check:
            if path.read_text(encoding='utf-8') != content:
                raise SystemExit(f'Stale file {path}')
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(content, encoding='utf-8')
