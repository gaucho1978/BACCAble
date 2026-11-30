#!/usr/bin/env python3
"""Walks every parameter page and measures: line period, requests to the ECUs, time from a value change to the line."""
import sys, os, statistics
from car import Sim
out, n = sys.argv[1], int(sys.argv[2])
pages = int(sys.argv[3]) if len(sys.argv) > 3 else 200
delay = int(sys.argv[4]) if len(sys.argv) > 4 else 15
s = Sim(out, line_len=n, ecu_delay=delay, quiet=True)
s.run(6000); s.press(0x90, 2400); s.run(600); s.press(0x18, 120); s.press(0x90, 120); s.run(1200)
seen = []; rows = []
for k in range(pages):
    s.value = 0x40; s.run(1500)
    t0 = s.t; u0 = len(s.uds); l0 = len(s.lines)
    s.run(2000)
    ls = s.lines[l0:]; per = [b[0] - a[0] for a, b in zip(ls, ls[1:])]
    reqs = s.uds[u0:]; ecus = sorted({e for _, e, _ in reqs})
    before = s.line()
    # value step at a moving phase of the period
    lat = []
    for ph in range(4):
        s.run(37 + 61 * ph)
        s.value ^= 0xC0; ts = s.t; i0 = len(s.lines); s.run(1500)
        ch = [t for (t, x), (_, y) in zip(s.lines[i0:], s.lines[i0 - 1:]) if x != y]
        lat.append((ch[-1] - ts) if ch else None)
    name = before
    if seen and name == seen[0] and k > 3: break
    seen.append(name)
    latv = [x for x in lat if x is not None]
    rows.append((k, name, len(reqs) / 2.0, ecus, statistics.median(per) if per else 0, max(per) if per else 0, max(latv) if latv else None, statistics.mean(latv) if latv else None))
    s.press(0x18, 120)
print('%3s %-26s %6s %-9s %7s %7s %8s %8s' % ('#', 'line', 'req/s', 'ecus', 'period', 'maxgap', 'lat max', 'lat avg'))
for r in rows:
    print('%3d [%-24s] %6.1f %-9s %7.0f %7d %8s %8s' % (r[0], r[1], r[2], ','.join('%02X' % e for e in r[3]), r[4], r[5], r[6] if r[6] is not None else '-', '%.0f' % r[7] if r[7] is not None else '-'))
lat = [r[6] for r in rows if r[6] is not None]
print('pages', len(rows), 'worst latency', max(lat) if lat else None, 'ms, mean of page means', '%.0f' % statistics.mean([r[7] for r in rows if r[7] is not None]) if lat else '')
print('uart collisions', s.collisions, 'flash writes', dict(s.flash_writes), 'resets', s.resets)
s.close()
