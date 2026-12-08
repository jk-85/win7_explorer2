#!/usr/bin/env python3
"""Create Win32 RCDATA .res data for an unmodified official x64 7za.exe.

Usage: python3 make_7zip_resource.py x64/7za.exe License.txt output.res
The caller must obtain the engine and license from the same official release.
Structural PE checks are not a publisher/signature verification.
"""
import argparse
import struct
from pathlib import Path

MAX_ENGINE = 32 * 1024 * 1024

def validate_engine(data):
    if not 94 <= len(data) <= MAX_ENGINE or data[:2] != b'MZ':
        raise ValueError('Not a valid standalone Windows executable')
    off, = struct.unpack_from('<I', data, 60)
    if off < 64 or off > len(data) - 94:
        raise ValueError('Invalid PE header offset')
    machine, = struct.unpack_from('<H', data, off + 4)
    size, flags, magic = struct.unpack_from('<HHH', data, off + 20)
    subsystem, = struct.unpack_from('<H', data, off + 92)
    if (data[off:off+4] != b'PE\0\0' or machine != 0x8664 or size < 70
        or flags & 0x2002 != 2 or magic != 0x20b or subsystem != 3):
        raise ValueError('Use the official x64 console 7za.exe, not an installer or DLL')

def record(kind, ident, data):
    # Standard ordinal resource record, neutral language, 4-byte alignment.
    return (struct.pack('<IIHHHHIHHII', len(data), 32, 0xffff, kind,
                        0xffff, ident, 0, 0x0030 if kind else 0, 0, 0, 0)
            + data + b'\0' * (-len(data) % 4))

def make_resource(engine, license_text):
    validate_engine(engine)
    if not 0 < len(license_text) <= 1024 * 1024:
        raise ValueError('Missing or invalid accompanying license text')
    return record(0, 0, b'') + record(10, 7001, engine) + record(10, 7002, license_text)

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('engine', type=Path)
    p.add_argument('license', type=Path)
    p.add_argument('output', type=Path)
    args = p.parse_args()
    if args.engine.name.lower() != '7za.exe':
        p.error('Select the unmodified official x64/7za.exe from 7-Zip Extra')
    try:
        args.output.write_bytes(make_resource(args.engine.read_bytes(), args.license.read_bytes()))
    except (ValueError, OSError) as exc:
        p.error(str(exc))
