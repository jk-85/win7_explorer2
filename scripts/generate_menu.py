#!/usr/bin/env python3
"""Extract original German menu labels and combine the frame and shell fragments.
Usage: python3 scripts/generate_menu.py /path/to/explorerframe.dll.mui /path/to/shell32.dll.mui
No DLL code is loaded or executed. Outputs a standalone C header.
"""
import pathlib,struct,sys,copy,hashlib
from read_resources import resources,menu,lines
frame,shell=map(pathlib.Path,sys.argv[1:])
f=dict(resources(frame));s=dict(resources(shell));base=menu(f[(4,266,1031)]);ext=menu(s[(4,216,1031)]);toolbar=menu(f[(4,264,1031)])[0]
def string(rs,num):
 b=rs[(6,num//16+1,1031)];p=0
 for i in range(num%16+1):
  n=struct.unpack_from('<H',b,p)[0];p+=2;t=b[p:p+2*n].decode('utf-16le');p+=2*n
 return t

def item(id,text,children=None,flags=0,type=0):return dict(id=id,text=text,children=children,flags=flags,type=type)
def sep():return item(0,'',type=0x800)
# The native frame uses placeholder slots and merges view-specific entries.
# Original order is preserved within each fragment. Runtime placeholders are
# replaced by native context-menu submenus when the current folder offers them.
file,edit,view,tools,help=base
file['children']=[item(204,string(s,8496)),sep(),item(0x7200,string(s,30315),[item(203,string(s,30317))]),sep()]+ext[0]['children']+file['children']
edit['children']=ext[1]['children']
# Explorer2 v6: omit Internetoptionen (original command 41329).
tools['children']=[n for n in tools['children'] if n['id']!=41329]
view['children'][0]=toolbar
# Remove internal literal "Placeholder" and "none" labels. A disabled
# popup retains the original heading when the host cannot provide contents.
view['children'][2]['children']=[sep()]
for x in ext[2]['children']:
 if x['children'] is not None:x['children']=[sep()]
view['children']=view['children'][:4]+ext[2]['children']+[sep()]+view['children'][4:]
# v14: permanently unsupported frame toolbars / Explorer bar removed.
view['children']=[n for n in view['children'] if n['id'] not in (41473,41520)]
# v40: remove the obsolete Windows authenticity check from Help.
help['children']=[n for n in help['children'] if n['id'] not in (28817,41220)]
# Separators with native IDs are never commands. Disable unsupported shell
# entries initially; runtime refresh enables only actual implemented commands.
static_enabled={40993,41474,41089,41090,41096,41251,41218}
for x in base:
 def normalize(nodes):
  for n in nodes:
   if n['type']&0x800:n['id']=0;n['flags']=0;n['children']=None
   elif n['children'] is not None:
    if n['id'] not in (32768,32832,32896,32960,33024):n['flags']=3 if n['id']!=33104 else 0
    normalize(n['children'])
   else:n['flags']=0 if n['id'] in static_enabled else 3
 normalize([x])
# MENUEX format. Popups retain their original IDs.
def serialize(nodes):
 b=bytearray(struct.pack('<HHI',1,4,0))
 def level(items):
  for k,n in enumerate(items):
   assert len(b)%4==0
   pop=n['children'] is not None
   b.extend(struct.pack('<IIIH',n['type'],n['flags'],n['id'],(1 if pop else 0)|(0x80 if k==len(items)-1 else 0)))
   b.extend(n['text'].encode('utf-16le')+b'\0\0');b.extend(b'\0'*(-len(b)%4))
   if pop:b.extend(b'\0'*4);level(n['children'])
 level(nodes);return bytes(b)
b=serialize(base)
assert menu(b)==base
header='/* Generated from the supplied de-DE menu resources; see generate_menu.py. */\n'
for path in (frame,shell):header+=f'/* {path.name} SHA256 {hashlib.sha256(path.read_bytes()).hexdigest()} */\n'
header+='__declspec(align(4)) static const unsigned char original_menu_template[] = {\n'
for i in range(0,len(b),16):header+='    '+', '.join(f'0x{x:02x}' for x in b[i:i+16])+',\n'
header+='};\n'
(pathlib.Path(__file__).resolve().parents[1] / 'include/original_menu.h').write_text(header)
(pathlib.Path(__file__).resolve().parents[1] / 'docs/merged_menu.txt').write_text('\n'.join(lines(base))+'\n',encoding='utf-8')
print(f'Generated {len(b)} byte MENUEX template; roundtrip verified.')
