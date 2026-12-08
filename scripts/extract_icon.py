#!/usr/bin/env python3
"""Copy the first RT_GROUP_ICON and all its RT_ICON images without conversion.
Usage: python3 scripts/extract_icon.py /path/to/original/explorer.exe
Outputs a Windows .res file and an ICO file with the original image bytes.
"""
import sys, struct, pathlib, hashlib
from read_resources import resources

def record(type_id, name_id, lang, payload):
    # Standard Win32 .res record, numeric type and resource ID.
    header=struct.pack('<IIHHHHIHHII',len(payload),32,0xffff,type_id,0xffff,name_id,0,0x1030 if type_id else 0,lang,0,0)
    return header+payload+b'\0'*(-len(payload)%4)

def extract(source):
    entries=resources(source)
    images=dict(entries)
    key,group=next((k,b) for k,b in entries if k[0]==14)
    reserved,typ,count=struct.unpack_from('<HHH',group)
    assert (reserved,typ)==(0,1) and len(group)==6+14*count
    res=record(0,0,0,b'')
    ico_header=bytearray(group[:6]);ico_images=bytearray()
    for i in range(count):
        entry=group[6+14*i:6+14*(i+1)]
        size,icon_id=struct.unpack_from('<IH',entry,8)
        data=images[(3,icon_id,key[2])]
        assert len(data)==size
        res+=record(3,icon_id,key[2],data)
        ico_header.extend(entry[:12]+struct.pack('<I',6+16*count+len(ico_images)))
        ico_images.extend(data)
    res+=record(14,1,key[2],group)
    (pathlib.Path(__file__).resolve().parents[1] / 'resources/program_icon.res').write_bytes(res)
    (pathlib.Path(__file__).resolve().parents[1] / 'resources/program_icon.ico').write_bytes(ico_header+ico_images)
    print(f'Copied {key[1]} ({count} variants), source SHA256 {hashlib.sha256(pathlib.Path(source).read_bytes()).hexdigest()}')

if __name__=='__main__':extract(sys.argv[1])
