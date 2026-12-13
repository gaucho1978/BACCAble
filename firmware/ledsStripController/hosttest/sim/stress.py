#!/usr/bin/env python3
"""Checks that need a whole run: zero bytes in lines, two requests to one ECU at the same time, slow and silent ECUs,
ECM watch running next to the page requests, serial collisions."""
import sys, os, statistics, shutil, tempfile
from car import Sim
out, n = sys.argv[1], int(sys.argv[2])
real = os.path.expanduser(sys.argv[3]) if len(sys.argv) > 3 else None
fails = 0
def check(ok, text):
    global fails
    if not ok: fails += 1
    print('%s %s' % ('ok  ' if ok else 'FAIL', text))
def start(delay=15, slots=None):
    d = tempfile.mkdtemp(prefix='baccable-sim-s-')
    if real: shutil.copy(real, os.path.join(d, 'C1.flash'))
    s = Sim(out, line_len=n, ecu_delay=delay, quiet=True, flash_dir=d, fresh=not real, slots=slots)
    s.run(6000); s.press(0x90, 2400); s.run(800); s.press(0x18, 120); s.press(0x90, 120); s.run(1500); return s
def overlaps(s, delay):
    bad = 0; last = {}
    for t, ecu, req in s.uds:
        if ecu in last and t - last[ecu] < delay: bad += 1
        last[ecu] = t
    return bad
def stats(s, ms=6000):
    i = len(s.lines); u = len(s.uds); s.run(ms); ls = s.lines[i:]
    per = [b[0] - a[0] for a, b in zip(ls, ls[1:])]
    return statistics.median(per), max(per), (len(s.uds) - u) * 1000.0 / ms
for delay in (5, 15, 30, 60, 90, 120, 140):
    s = start(delay)
    med, mx, rate = stats(s)
    check((med <= 260 or delay > 60) and overlaps(s, delay) == 0 and s.collisions == 0, 'ECU reply after %2d ms: period %3.0f ms, longest gap %3d ms, %4.1f requests/s, requests sent before the previous reply: %d, page [%s]' % (delay, med, mx, rate, overlaps(s, delay), s.line()))
    s.close()
s = start(15)
for ecu, name in ((0x10, 'engine'), (0x18, 'gearbox')):
    s.silent_ecus = {ecu}; a = s.line(); med, mx, rate = stats(s, 5000)
    check(med <= 260, '%s ECU silent: period %3.0f ms, longest gap %3d ms, %4.1f requests/s, page [%s]' % (name, med, mx, rate, s.line()))
s.silent_ecus = set(); s.run(2000); check(True, 'ECUs back: page [%s]' % s.line())
check(all('\x00' not in x for _, x in s.lines), 'no zero byte in any line written so far (%d lines)' % len(s.lines))
check(s.collisions == 0 and not s.resets, 'serial collisions %d, resets %d' % (s.collisions, len(s.resets)))
s.close()
# every menu line, zero bytes
s = start(15); s.press(0x90, 120)
for k in range(16): s.press(0x18, 120); s.run(300)
check(all('\x00' not in x for _, x in s.lines), 'main menu rows without zero bytes')
s.close()
# ECM watch on (slot 38 = 1), petrol
if not real:
    s = start(15, slots={16: 0, 38: 1})
    med, mx, rate = stats(s, 20000)
    other = sorted({r for _, e, r in s.uds if not r.startswith('0322')})
    check(overlaps(s, 15) == 0, 'ECM watch on: period %3.0f ms, longest gap %3d ms, %4.1f requests/s, overlapping requests %d, watch requests %s' % (med, mx, rate, overlaps(s, 15), other))
    s.close()
print('fails', fails)
sys.exit(1 if fails else 0)
