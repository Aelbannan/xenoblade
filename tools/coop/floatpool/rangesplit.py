"""Aggregate retail data-section reference ranges for text sub-ranges of one unit.
usage: rangesplit.py <unit> <cut1> [<cut2> ...]   (cuts = unit-relative text offsets, hex)"""
import sys; sys.path.insert(0, '/tmp/xb/floatpool')
from census import Obj
unit = sys.argv[1]; cuts = [0] + [int(x, 16) for x in sys.argv[2:]] + [1 << 30]
T = Obj(f'build/us/obj/{unit}.o')
import collections
for lo, hi in zip(cuts, cuts[1:]):
    agg = collections.defaultdict(set)
    for r in T.rel:
        if lo <= r[0] < hi and r[3] and r[3] != '.text': agg[r[3]].add(r[4] + r[5])
    for s in ('extab', 'extabindex'):
        pass
    print(f'text +{lo:#x}..{hi if hi < 1<<30 else "end"}: ' + '  '.join(f'{k}[{min(v):#x}..{max(v):#x}]' for k, v in sorted(agg.items())))
