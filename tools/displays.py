"""Generate read-only display data from the Summit research inventories."""
import csv
import json


def generate(root, indices, output, bindings):
    directory = root / 'research'
    catalog = json.loads((directory / 'factory_names.json').read_text(encoding='utf-8'))
    if len(catalog) != 1024 or not all(isinstance(v, str) and 0 < len(v.strip()) and len(v) <= 64 for v in catalog):
        raise ValueError("Incomplete Summit factory title index")
    quote = lambda s: json.dumps(s, ensure_ascii=False)
    output.with_name('Factory.inc').write_text(',\n'.join(map(quote, catalog)) + '\n', encoding='utf-8')
    data = ['inline constexpr SnapshotField snapshotFields[] {']
    for key, row in bindings.items():
        offset = int(row['payload'])
        if not 0 <= offset < 512 or row['encoding'] not in ('byte', 'pair'):
            raise ValueError(key)
        pair = 'true' if row['encoding']=='pair' else 'false'
        initial = int(row["sim_init"])
        if not 0 <= initial <= (255 if pair=='true' else 127):
            raise ValueError(key)
        data.append(f'    {{{indices[key]}, {offset}, {pair}, {initial}}},')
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
