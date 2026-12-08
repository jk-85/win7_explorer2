#!/usr/bin/env python3
"""Static check of the actual final release; does not execute Windows binaries."""
from pathlib import Path
from hashlib import sha256
import struct
from read_resources import resources
from make_7zip_resource import validate_engine
root = Path(__file__).resolve().parent.parent
exe = root / 'bin/Explorer2.exe'
base = root / 'third_party/7zip-26.06'
original = dict(resources(root / 'bin/Explorer2-unbundled-template.exe'))
actual = dict(resources(exe))
for ident, path in [(7001, base / 'x64/7za.exe'), (7002, base / 'License.txt')]:
    embedded = actual.pop((10, ident, 0))
    assert embedded == path.read_bytes(), f'Resource {ident} does not match the original file'
    if ident == 7001:
        validate_engine(embedded)
    print(f'RCDATA {ident}: {len(embedded)} bytes, SHA-256 {sha256(embedded).hexdigest()}')
assert original == actual, 'Original Explorer2 resources were changed'
print(f'All {len(original)} original Explorer2 resources preserved')
b = exe.read_bytes()
off, = struct.unpack_from('<I', b, 60)
assert b[off:off+4] == b'PE\0\0'
assert struct.unpack_from('<H', b, off+4)[0] == 0x8664
opt = off+24
assert struct.unpack_from('<H', b, opt)[0] == 0x20b
assert struct.unpack_from('<HH', b, opt+40) == (6, 1)
assert struct.unpack_from('<HH', b, opt+48) == (6, 1)
assert struct.unpack_from('<H', b, opt+68)[0] == 2
print(f'Windows 7-targeted x64 GUI executable: {len(b)} bytes, SHA-256 {sha256(b).hexdigest()}')
