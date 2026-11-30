#!/usr/bin/env python3
"""Walks the main menu and the setup menu, changes Screen Rate, saves, restarts the boards and checks the stored value."""
import sys, os, shutil, tempfile, statistics
from car import Sim
out, n = sys.argv[1], int(sys.argv[2])
real = sys.argv[3] if len(sys.argv) > 3 else None
d = tempfile.mkdtemp(prefix='baccable-sim-menu-')
if real: shutil.copy(os.path.expanduser(real), os.path.join(d, 'C1.flash'))
def boot():
    s = Sim(out, line_len=n, flash_dir=d, fresh=False if (real or os.path.exists(os.path.join(d, 'C2.flash'))) else True, quiet=True)
    s.run(6000); s.press(0x90, 2400); s.run(800); return s
def nxt(s): s.press(0x18, 120); s.run(350); return s.line()
def enter(s): s.press(0x90, 120); s.run(350); return s.line()
def period(s):
    i = len(s.lines); s.run(4000); ls = s.lines[i:]
    return statistics.median([b[0] - a[0] for a, b in zip(ls, ls[1:])])
s = boot()
print('== main menu'); rows = [s.line()]
for k in range(30):
    x = nxt(s)
    if x == rows[0]: break
    rows.append(x)
for i, r in enumerate(rows): print('  %2d [%s]' % (i, r))
print('== main menu backwards'); back = [s.line()]
for k in range(30):
    s.press(0x08, 120); s.run(350)
    if s.line() == back[0]: break
    back.append(s.line())
print('  same rows in reverse:', back[1:] == rows[1:][::-1])
while 'Main Setup' not in s.line(): nxt(s)
enter(s)
print('== setup menu'); setup = [s.line()]
for k in range(60):
    x = nxt(s)
    if x == setup[0]: break
    setup.append(x)
for i, r in enumerate(setup): print('  %2d [%s]' % (i, r))
while 'Screen Rate' not in s.line(): nxt(s)
print('== screen rate'); seen = []
for k in range(4):
    seen.append(enter(s))
print('  values after each press:', seen)
while '200' not in s.line(): enter(s)
while 'SAVE' not in s.line(): nxt(s)
w0 = s.flash_writes['C1']; enter(s); s.run(1500)
print('  flash writes by SAVE&EXIT:', s.flash_writes['C1'] - w0, ' line after save: [%s]' % s.line())
while 'Show Param' not in s.line(): nxt(s)
enter(s); s.run(1500)
print('  period with 200 selected: %.0f ms, page [%s]' % (period(s), s.line()))
s.close()
s = boot()
while 'Show Param' not in s.line(): nxt(s)
enter(s); s.run(1500)
print('== after restart: period %.0f ms, page [%s]' % (period(s), s.line()))
import struct
img = open(os.path.join(d, 'C1.flash'), 'rb').read()
print('  stored slots 34..41:', [struct.unpack_from('<H', img, 0x1F800 + (k - 1) * 4)[0] for k in range(34, 42)])
s.close()
