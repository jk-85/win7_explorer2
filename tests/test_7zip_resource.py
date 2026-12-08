"""Check resource generation and production routing. No actual 7-Zip runtime."""
from pathlib import Path
import struct
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
import make_7zip_resource as m
root=Path(__file__).resolve().parent.parent
p=bytearray(512);p[:2]=b'MZ';struct.pack_into('<I',p,60,64);p[64:68]=b'PE\0\0';struct.pack_into('<H',p,68,0x8664);struct.pack_into('<HHH',p,84,240,2,0x20b);struct.pack_into('<H',p,156,3)
license_text=b'fixture notice (not a real license)'
r=m.make_resource(bytes(p),license_text)
assert r[:32]==m.record(0,0,b'')
for at,kind,ident,data in [(32,10,7001,p),(32+32+len(p),10,7002,license_text)]:
    n,h,marker,t,marker2,i,_,_,lang,_,_=struct.unpack_from('<IIHHHHIHHII',r,at)
    assert (n,h,marker,t,marker2,i,lang)==(len(data),32,0xffff,kind,0xffff,ident,0)
    assert r[at+32:at+32+n]==data
for off,val in [(68,0x14c),(86,0x2002),(156,2),(88,0x10b),(84,20)]:
    q=bytearray(p);struct.pack_into('<H',q,off,val)
    try:m.make_resource(q,license_text)
    except ValueError:pass
    else:raise AssertionError('Accepted incompatible engine')
for q,l in [(p[:90],license_text),(p,b''),(b'',license_text)]:
    try:m.make_resource(q,l)
    except ValueError:pass
    else:raise AssertionError('Accepted missing payload')
engine=(root/'src/archive_engine.inc').read_text();pane=(root/'src/archive_pane.inc').read_text();tree=(root/'src/archive_tree.inc').read_text();embedded=(root/'src/archive_embedded_engine.inc').read_text();script=(root/'scripts/Bundle-7Zip.ps1').read_text();build=(root/'scripts/build.sh').read_text()
assert 'arc_find_engine' not in engine+pane+tree and 'Software\\\\7-Zip' not in engine
assert 'arc_prepare_engine(&engine)' in pane and 'arc_release_engine(&engine)' in pane and 'arc_prepare_engine(&engine)' in tree and 'arc_release_engine(&engine)' in tree
assert 'arc_list(engine.path' in tree and 'LPCWSTR exe=engine.path' in pane
assert 'ARC_ENGINE_ID 7001u' in embedded and 'ARC_LICENSE_ID 7002u' in embedded and 'Put(h, 7001, engine); Put(h, 7002, license)' in script and 'Verify(m,7001,engine); Verify(m,7002,license)' in script
assert '--template' in build and 'scripts/make_7zip_resource.py' in build and '"${resources[@]}"' in build
print('resource packaging: exact engine/license bytes, PE validation, both worker paths, no installed-engine fallback passed.')
