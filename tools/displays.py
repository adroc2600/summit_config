"""Generate display data and the one verified, immutable temporary Single Init."""
import csv
import hashlib
import json


def generate(root, indices, output, bindings):
    directory = root / 'research'
    catalog = json.loads((directory / 'factory_names.json').read_text(encoding='utf-8'))
    if len(catalog) != 1024 or not all(isinstance(v, str) and 0 < len(v.strip()) and len(v) <= 64 for v in catalog):
        raise ValueError("Incomplete Summit factory title index")
    quote = lambda s: json.dumps(s, ensure_ascii=False)
    output.with_name('Factory.inc').write_text(',\n'.join(map(quote, catalog)) + '\n', encoding='utf-8')
    data = ['inline constexpr SnapshotField snapshotFields[] {']
    # Fixed default values from the two independent Init templates in
    # docs/TRANSFER_RESEARCH.md. Never accept a patch, bank or slot as input.
    payload = bytearray(512)
    payload[2:18] = payload[397:413] = b'Init Patch      '
    payload[334] = payload[338] = payload[342] = payload[346] = 64
    payload[413:417] = bytes((64, 127, 0, 60))
    for key, row in bindings.items():
        offset = int(row['payload'])
        if not 0 <= offset < 512 or row['encoding'] not in ('byte', 'pair'):
            raise ValueError(key)
        pair = 'true' if row['encoding']=='pair' else 'false'
        initial = int(row["sim_init"])
        if not 0 <= initial <= (255 if pair=='true' else 127):
            raise ValueError(key)
        if pair == 'true':
            payload[offset:offset+2] = bytes((initial >> 1, (initial & 1) << 6))
        else:
            payload[offset] = initial
        data.append(f'    {{{indices[key]}, {offset}, {pair}, {initial}}},')
    data.append('};')
    frame = bytes.fromhex('f0 00 20 29 01 11 01 33 00 00 00 00 00 00') + payload + bytes([0xf7])
    if hashlib.sha256(frame).hexdigest() != 'ea5e41d655f1c250cfe051bcbf16860c3da3884f44a60af41cf789ac317ad2e4':
        raise ValueError('Temporary Init must match the verified Novation Components Single byte for byte')
    data.append('inline constexpr std::array<Byte,527> singleInitFrame{')
    for start in range(0, len(frame), 16):
        data.append('    ' + ','.join(map(str, frame[start:start+16])) + ',')
    data.append('};')
    with (directory / 'menus.csv').open(encoding='utf-8', newline='') as f:
        rows = list(csv.DictReader(f))
    with (directory / 'menu_links.csv').open(encoding='utf-8', newline='') as f:
        links = {(r['menu'],r['group'],r['field']):r for r in csv.DictReader(f)}
    matrix = json.loads((directory / 'matrix.json').read_text(encoding='utf-8'))
    clocks = json.loads((directory / 'clock_divisions.json').read_text(encoding='utf-8'))
    data.append('inline constexpr MenuField menuFields[] {')
    for row in rows:
        menu, group, field = key = row['menu'], row['group'], row['field']
        link = links.pop(key, {})
        parameter = indices[link['id']] if link.get('id') else -1
        offset = int(link.get('payload') or -1)
        if offset >= 512 or (offset >= 0 and parameter != -1):
            raise ValueError(key)
        bias = int(link.get('bias') or 0)
        options = row['display_range']
        # Show the usable Value range on the two rows where the guide
        # and stock 126.778 disagree. Preserve the guide text in menus.csv.
        if link.get('id') == 'arp_chance':
            options = '10 to 100%'
        elif link.get('id') == 'reverb_pre_delay':
            options = '0 to 127'
        if menu in ('Mod', 'FX Mod') and field != 'Depth':
            values = matrix['main' if menu == 'Mod' else 'fx']
            options = ', '.join(values['source_labels' if field in ('sA', 'sB') else 'destination_labels'])
        for name in ['arp','delay','lfo']:
            if options.lower().startswith('appendix '+name+' clock'):
                options = ', '.join(clocks[name])
        strings = [menu, group, field, options, row['guide_initial'], row['kind'], row['notes']]
        data.append('    {' + ', '.join(map(quote,strings)) + f', {parameter}, {offset}, {bias}' + '},')
    if links or len(rows)!=314:
        raise ValueError(f'Menu inventory mismatch {links}')
    output.write_text('\n'.join(data+['};','']), encoding='utf-8')
