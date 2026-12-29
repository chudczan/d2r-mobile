#!/usr/bin/env python3
"""Check renderer offsets against the player's 1.0.35 NSO; no game bytes stored.
Usage: python test_renderer_scale_layout.py /path/to/ExeFS/main
"""
import re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
if len(sys.argv) != 2:
    print('SKIP: supply a local 1.0.35 main NSO'); sys.exit(0)
import port_map, port_addr
from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM
image, _, _, build = port_map.load(sys.argv[1])
assert port_addr.game_rev(build) == 35, 'This regression check requires revision 35'
start = port_addr.translator(build)(0x1627ef0)
ops = [(i.mnemonic, i.op_str) for i in Cs(CS_ARCH_ARM64, CS_MODE_ARM).disasm(image[start:start+0x80], start)]
# Independent evidence: the routine reads its scale, computes target dimensions,
# and stores the original output dimensions 16 bytes after the target pair.
assert ('ldr', 's0, [x0, x8]') in ops
assert ('add', 'x23, x0, x10') in ops
assert ('stp', 'w1, w2, [x23, #0x10]') in ops
scale = int(next(args.split('#')[1] for op, args in ops if op == 'mov' and args.startswith('w8, #')), 16)
target = int(next(args.split('#')[1] for op, args in ops if op == 'mov' and args.startswith('w10, #')), 16)
header = (Path(__file__).resolve().parents[2] / 'host/dm_port.h').read_text(encoding='utf-8')
match = re.search(r'if \(rev == 35\).*?\{(0x[0-9a-f]+), (0x[0-9a-f]+), (0x[0-9a-f]+)\}', header)
assert match, 'Missing revision-specific layout'
actual = tuple(int(v, 16) for v in match.groups())
assert actual == (scale, target, target + 16), (actual, scale, target)
print('PASS: revision 35 renderer scale/target/output offsets match original resize instructions')
