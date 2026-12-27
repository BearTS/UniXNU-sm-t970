#!/usr/bin/env python3
"""Review a packed Data seed for one SM-T970 storage size. Never writes a device."""
import argparse
import importlib.util
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import t970_geometry as geometry

PAGE = geometry.PAGE


def check_window(size, first=None, pages=None, partition=None):
    g = geometry.layout(size)
    expected = (g['first'] + geometry.DATA_OFFSET, g['seed_gib'] * 1024**3 // PAGE, (g['first'], g['last']))
    first = expected[0] if first is None else first
    pages = expected[1] if pages is None else pages
    partition = expected[2] if partition is None else partition
    if (first, pages, partition) != expected:
        raise ValueError('unexpected geometry')
    bitmap = (pages + PAGE * 8 - 1) // (PAGE * 8)
    blocks = 1 + bitmap + pages
    end = first + blocks - 1
    limit = g['last'] - geometry.RESERVE_BLOCKS - geometry.OVERLAY_BLOCKS
    if end > limit:
        raise ValueError('outside reviewed Data extent')
    if any(first <= hi and lo <= end for lo, hi in ((g['first'] + 5505024, g['first'] + 5516616),
                                                    (g['first'] + 5516624, g['first'] + 5522924))):
        raise ValueError('overlaps root policy')
    return dict(first_lba=first, last_lba=end, blocks=blocks, bitmap_blocks=bitmap,
                logical_bytes=pages * PAGE, unused_extent_blocks=limit - end)


def seed_header(logical, packed):
    octets = ','.join('0x' + logical[i:i + 2] for i in range(0, 64, 2))
    return f'''// SPDX-License-Identifier: BSD-2-Clause-Patent
// Written by scripts/check-t970-large-data-plan.py --size 128 --write-header.
// packed-sha256: {packed}
#pragma once
#include <stdint.h>
constexpr bool kT970Seed128Ready = true;
static const uint8_t kT970Seed128[32] = {{{octets}}};
'''


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('seed', type=Path)
    p.add_argument('--size', type=int, choices=sorted(geometry.LAYOUTS), required=True, help='tablet storage in GB')
    p.add_argument('--write-header', action='store_true', help='adopt this 25 GiB seed as the 128 GB identity')
    p.add_argument('--unixnu', type=Path, default=Path(__file__).resolve().parents[2] / 'UniXNU')
    a = p.parse_args()
    if a.write_header and a.size != 128:
        p.error('the 256 GB seed identity is fixed')
    spec = importlib.util.spec_from_file_location('packed_ramdisk', a.unixnu / 'drivers/DarwinBoot/Test/packed_ramdisk.py')
    mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
    seed, first = mod.inspect(a.seed)
    window, g = check_window(a.size), geometry.layout(a.size)
    if seed.get('bytes') != window['logical_bytes']:
        raise SystemExit('seed size mismatch')
    if first[32:36] != b'NXSB' or int.from_bytes(first[36:40], 'little') != PAGE or int.from_bytes(first[40:48], 'little') != window['logical_bytes'] // PAGE:
        raise SystemExit('APFS superblock mismatch')
    if a.write_header:
        geometry.SEED128_HEADER.write_text(seed_header(seed['sha256'], seed['encoded_sha256']))
    elif (seed.get('sha256'), seed.get('encoded_sha256')) != (g['seed'], g['packed']):
        raise SystemExit('seed identity mismatch')
    print(json.dumps(dict(seed=seed, proposed_window=window,
                          note='Host geometry review only; not installed or device tested.'), indent=2))

if __name__ == '__main__':
    main()
