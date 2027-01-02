"""Reject missing inventory groups, unresolved cross-links and false coverage."""
import csv
import re
from pathlib import Path

root = Path(__file__).resolve().parents[1]


def load(name):
    with (root / name).open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f))
        if any(None in row or None in row.values() for row in rows):
            raise ValueError(f"Malformed CSV in {name}")
        return rows


def check(condition, message):
    if not condition:
        raise ValueError(message)


panel = load("research/panel.csv")
menus = load("research/menus.csv")
editors = load("research/editor.csv")
ids = {r['id'] for r in editors}
standalone = {r['id'] for r in editors if r['type'] not in ('panel', 'menu', 'alternate', 'matrix')}
switches = {r["id"] for r in editors if r["type"] == "panel"}
menu_ids = {r["id"] for r in editors if r["type"] == "menu"}
check(len(ids)==len(editors) and len(switches)==48 and len(menu_ids)==106, "Editor coverage changed")
check(menu_ids <= {r["id"] for r in load("research/menu_links.csv")}, "Menu editor has no display row")
matrix_ids = {r['id'] for r in editors if r['type']=='matrix'}
check(len(matrix_ids)==80 and matrix_ids=={r['id'] for r in load('research/menu_links.csv')
                                          if r['menu'] in ('Mod','FX Mod')}, 'Missing matrix field')
for section, count in [('Mod',16), ('FX Mod',4)]:
    for n in range(1, count+1):
        slots = [r for r in load('research/menu_links.csv')
                 if r['menu']==section and r['group']==f'Slot {n}']
        keys = {r['field']:r['id'] for r in slots}
        prefix = ('fx_' if section=='FX Mod' else '') + f'mod_matrix_{n}_'
        check(keys == {'sA':prefix+'source1','sB':prefix+'source2','Depth':prefix+'depth',
                       ('Destin' if section=='Mod' else 'FX Destin'):prefix+'destination'},
              f'{section} slot {n} field mismatch')
local = {r['id'] for r in load('research/local_controls.csv')}
check(not ids.intersection(local), "Local and MIDI controls must be disjoint")
for item in panel:
    if item['kind'] in ('knob', 'volume'):
        check(item['implemented_id'] in ids | local, item['control'])
    check((item['remote_access'] == 'local_only') == (item['implemented_id'] in local), item['control'])
buttons = load("reports/buttons.csv")
panel_buttons = {(r["section"],r["control"]) for r in panel if r["kind"]=="button"}
check(len(buttons)==len(panel_buttons)==66 and
      {(r["section"],r["button"]) for r in buttons}==panel_buttons, "Button reference is incomplete")
button_ids = {key for r in buttons for key in r["parameter_ids"].split()}
stages = {f"mod_envelope_{i}_{name}" for i in (1,2) for name in ("attack","decay","sustain","release")}
check(button_ids == (switches-stages) | {"glide_on"}, "Button parameter list does not match the editors")
links = [r['implemented_id'] for r in panel if r['implemented_id']]
check(len(panel) == 131 and len(menus) == 314, "Inventory count changed")
check({int(r["guide_item"]) for r in panel if r["guide_item"]} == set(range(1, 85)),
      "Missing numbered panel group")
check(len(links) == len(standalone | local) and set(links) == standalone | local, "Inconsistent panel bindings")
check(len({(r['menu'],r['group'],r['field']) for r in menus}) == len(menus),
      "Repeated display field")
snapshot_ids = {r['id'] for r in load("research/single_fields.csv")}
for row in load("reports/coverage.csv"):
    check((row["editor_implemented"] == "1") == (row["id"] in ids), row["id"])
    check(row["physically_verified"] == "0" and (row["sysex_decoded"]=="1") == (row["id"] in snapshot_ids),
          "Review new hardware evidence before changing release status")
for folder in (root, root / 'docs', root / 'research', root / 'reports'):
    for doc in folder.glob('*.md'):
        for link in re.findall(r'\]\(([^)]+)\)', doc.read_text(encoding='utf-8')):
            if '://' not in link:
                check((doc.parent / link.split('#')[0]).is_file(), f"{doc.name} broken link {link}")
