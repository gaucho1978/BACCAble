#!/usr/bin/env python3
"""One line per build: line period, longest gap and the time from a value change in the ECU to the finished line."""
import sys, statistics
from car import Sim
def measure(out, n, slots=None, pages=12, delay=15):
    s = Sim(out, line_len=n, ecu_delay=delay, quiet=True, slots=slots)
    s.run(6000); s.press(0x90, 2400); s.run(600); s.press(0x18, 120); s.press(0x90, 120); s.run(1200)
    per = []; lat = []; rate = []
    for k in range(pages):
        s.value = 0x40; s.run(1200); i = len(s.lines); u = len(s.uds); s.run(3000)
        ls = s.lines[i:]; per += [b[0] - a[0] for a, b in zip(ls, ls[1:])]; rate.append((len(s.uds) - u) / 3.0)
        for ph in range(8):
            s.run(23 + 37 * ph); s.value ^= 0xC0; ts = s.t; i0 = len(s.lines); s.run(1600)
            ch = [t for (t, x), (_, y) in zip(s.lines[i0:], s.lines[i0 - 1:]) if x != y]
            if ch: lat.append(ch[-1] - ts)
        s.press(0x18, 120)
    st = [m for m in s.uart if m[2] != 'C1']
    r = (statistics.median(per), max(per), statistics.mean(lat), max(lat), max(rate), s.collisions, len(st), s.t)
    s.close(); return r
rows = [('upstream V.3.10.5, 18 characters', sys.argv[1] + '/out_up18', 18, None),
        ('branch, 18 characters, 250 ms', sys.argv[1] + '/out18', 18, {16: 0}),
        ('branch, 24 characters, 250 ms', sys.argv[1] + '/out24', 24, {16: 0}),
        ('branch, 24 characters, 200 ms', sys.argv[1] + '/out24', 24, {16: 0, 41: 1}),
        ('branch, 24 characters, 500 ms', sys.argv[1] + '/out24', 24, {16: 0, 41: 3}),
        ('branch, 24 characters, 250 ms, BH pause 30 ms', sys.argv[1] + '/out24_30', 24, {16: 0})]
print('%-46s %7s %7s %8s %8s %6s %5s %7s' % ('build', 'period', 'maxgap', 'lat avg', 'lat max', 'req/s', 'coll', 'replies'))
for name, out, n, slots in rows:
    r = measure(out, n, slots)
    print('%-46s %7.0f %7d %8.0f %8d %6.1f %5d %7d' % (name, r[0], r[1], r[2], r[3], r[4], r[5], r[6]))
