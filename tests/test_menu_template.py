"""Check the retained resource-derived menu and pruning/restore policy."""
import itertools,re
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from read_resources import menu,lines
h=(Path(__file__).resolve().parents[1] / 'include/original_menu.h').read_text().split('original_menu_template[] = {')[1]
b=bytes(int(x,16) for x in re.findall(r'0x([0-9a-f]{2})\b',h))
base=menu(b)
assert (Path(__file__).resolve().parents[1] / 'docs/merged_menu.txt').read_text()=='\n'.join(lines(base))+'\n'
help_menu=next(x for x in base if x['id']==33024)['children']
assert [item['id'] for item in help_menu]==[41218]
assert '41220' not in (Path(__file__).resolve().parents[1] / 'docs/merged_menu.txt').read_text()
view=next(x for x in base if x['id']==32896)['children']
ids=[x['id'] for x in view]
assert 41473 not in ids and 41520 not in ids
assert all(i in ids for i in [28723,28722,28749,28751,28750,28752,28753,28747,28748,28754,28673,28676,41504])
optional=[28727,28785,28788,28755,28756,28678]
for states in itertools.product([False,True],repeat=len(optional)):
    disabled={i for i,en in zip(optional,states) if not en}
    active=view.copy();hidden=[]
    for i in range(len(active)-1,-1,-1):
        if active[i]['id'] in disabled:hidden.append((i,active.pop(i)))
    next_separator=True
    for i in range(len(active)-1,-1,-1):
        sep=bool(active[i]['type']&0x800)
        if sep and (next_separator or i==0):hidden.append((i,active.pop(i)))
        else:next_separator=sep
    assert not active[0]['type']&0x800 and not active[-1]['type']&0x800
    assert not any(a['type']&0x800 and c['type']&0x800 for a,c in zip(active,active[1:]))
    assert {28723,28722}.issubset({i['id'] for i in active})
    assert not disabled.intersection({i['id'] for i in active})
    for i,item in reversed(hidden):active.insert(i,item)
    assert active==view
print('Menu resource verified; 64 optional-command combinations retain both required commands and restore exact menu positions.')
