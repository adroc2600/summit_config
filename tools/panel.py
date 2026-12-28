"""Compile the guide inventory into physical controls, with no MIDI constants.

Centres are in the 2400-unit overhead reference frame. Captions are the short
legends printed on the panel. Empty captions have separate legends or symbols.
"""
import csv
import json
from pathlib import Path


def build_panel(root, indices, editors):
    with (root / 'research/panel.csv').open(encoding='utf-8', newline='') as f:
        rows = list(csv.DictReader(f))
    inventory = {(r['section'], r['control']): r for r in rows}
    layout = []
    bound = set()

    def add(section, name, x, y, caption=None, finish='black'):
        row = inventory.pop((section, name))
        link = row['implemented_id']
        if link:
            if link in bound or link not in editors:
                raise ValueError(link)
            bound.add(link)
        label = name if caption is None else caption
        data = [section, name, label, row['context'], row['remote_access']]
        fields = [json.dumps(s, ensure_ascii=False) for s in data] + [
            'Shape::' + row['kind'], 'Finish::' + finish, str(x), str(y), str(indices.get(link, -1))]
        layout.append('    PanelItem{' + ', '.join(fields) + '}')

    add('Master', 'Master Volume', 241, 967, '')
    for x, y, name, label, style in [
            (293, 930, 'Initialise', 'Initialise', 'black'), (330, 930, 'Compare', 'Compare', 'black'),
            (293, 972, 'Single', 'Single', 'white'), (330, 972, 'Multi', 'Multi', 'white'),
            (293, 998, 'Patch -', '', 'white'), (330, 998, 'Patch +', '', 'white')]:
        add('Master', name, x, y, label, style)
    add('Master', 'Active Voice', 281, 1050, '')
    add('Menu', 'OLED', 474, 1035, '')
    for i in range(3):
        add('Menu', f'Row {i+2}', 373, 1017+i*26, '')
    for i, name in enumerate(('Osc', 'Env', 'LFO', 'Arp/Clock', 'Save', 'Mod', 'Voice', 'FX', 'FX Mod', 'Settings')):
        add('Menu', name, [418,455,492,529,581][i % 5], 945 + i//5*26, name, 'white')
    for i, name in enumerate(('Page Previous', 'Page Next', 'Value -', 'Value +')):
        add('Menu', name, [456,493,565,602][i], 1082, '', 'white' if i < 2 else 'black')
    add('Menu', 'Value', 581, 1034, '')
    for i, name in enumerate(('A', 'B')):
        add('Multipart Control', name, 271+i*39, 1099, name, 'pad')
    for i, name in enumerate(('Layer', 'Split', 'Dual')):
        add('Multimode', name, 253+i*39, 1151, name, 'pad')
    for i, name in enumerate(('Animate 1', 'Animate 2', 'Hold')):
        add('Animate', name, 253+i*39, 1203, ['1', '2', 'Hold'][i], 'pad')
    for i, name in enumerate(('Octave -', 'Octave +')):
        add('Performance', name, 273+39*i, 1247, ['-', '+'][i], 'small')
    add('Performance', 'Pitch', 260, 1340)
    add('Performance', 'Modulation', 332, 1340)
    add('Performance', 'Keyboard', 1280, 1359, '')

    add('Voice', 'Voice Mode', 649, 971)
    add('Voice', 'Glide On', 702, 971, 'Glide On', 'white')
    add('Voice', 'Glide Time', 755, 944)
    add('Arp', 'Key Latch', 649, 1113, 'Key Latch', 'white')
    add('Arp', 'Arp On', 649, 1149, 'Arp On', 'white')
    for x, y, name in [(649,1034,'Tempo'), (702,1034,'Rhythm'), (755,1034,'Gate'),
                       (702,1124,'Octave'), (755,1124,'Type')]:
        add('Arp', name, x, y)

    for i in range(3):
        section = f'Oscillator {i+1}'
        y = 944 + 90*i
        for x, name, label in [(861,'Coarse','Coarse'), (914,'Fine','Fine'),
                               (1012,'Mod Env 2 Depth','Mod Env 2'), (1065,'LFO 2 Depth','LFO 2'),
                               (1118,'Shape Amount','Shape')]:
            add(section, name, x, y, label)
        for x, name in [(809,'Range'),(958,'Wave'),(1161,'Source')]:
            add(section, name, x, y+26)
        path = ['Osc 3 to Osc 1', 'Osc 1 to Osc 2', 'Osc 2 to Osc 3'][i]
        add('FM', path, 1213, y, path.replace(' to ', ' > '))
        add('FM', path+' Source', 1256, y+26, 'Source')
        add('Mixer', f'Osc {i+1}', 1309, y, f'Oscillator {i+1}')
        add('Mixer', ['VCA Gain', 'Ring 1*2', 'Noise'][i], 1363, y)

    for x,y,name,caption in [(1418,944,'LFO 1 Depth','LFO 1 Depth'),(1472,944,'Osc 3 Filter Mod','Osc 3 Filter Mod'),
                             (1525,944,'Key Tracking','Key Tracking'),(1418,1034,'Env Depth','Env Depth'),
                             (1472,1034,'Resonance','Resonance'),(1525,1034,'Overdrive','Overdrive'),
                             (1472,1124,'Frequency','Frequency'),(1416,1094,'Source',''),
                             (1416,1149,'Slope','Slope'),(1521,1149,'Shape','Shape')]:
        add('Filter', name, x, y, caption)
    for i, section in enumerate(('Amp Envelope','Mod Envelopes')):
        for j, name in enumerate(('Attack','Decay','Sustain','Release')):
            add(section, name, 1623+39*j, 969+130*i)
        add(section, 'Loop', 1578, 944+141*i, 'Loop', 'white')
    add('Mod Envelopes','Select',1578,1149)
    for i in range(2):
        section = f'LFO {i+1}'
        add(section, 'Type', 1792, 970+90*i)
        add(section, 'Fade Time', 1844, 944+90*i)
        add(section, 'Range', 1886, 970+90*i)
        add(section, 'Rate', 1930, 944+90*i)
    for x,name in [(1792,'Select'),(1838,'Type'),(1885,'Sync')]:
        add('LFO 3 and 4',name,x,1149,name,'white' if name=='Sync' else 'black')
    add('LFO 3 and 4','Rate',1930,1124)
    add('Distortion','Level',1982,944)
    for i, section in enumerate(('Chorus','Delay','Reverb')):
        add(section,'Rate' if not i else 'Time',2036,944+i*90)
        add(section,['Type','Sync','Size'][i],2086,970+i*90,None,'white' if i==1 else 'black')
        add(section,'Level',2136,944+i*90)
    add('Delay','Feedback',1982,1034)
    add('Effects','Bypass',1982,1124,'Bypass','white')
    if inventory or bound != set(editors) or len(layout) != len(rows):
        raise ValueError(f'Unplaced panel controls: {inventory}')
    return 'inline constexpr std::array panelItems {\n' + ',\n'.join(layout) + '\n};\n'
