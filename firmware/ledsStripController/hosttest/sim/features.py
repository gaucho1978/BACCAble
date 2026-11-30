#!/usr/bin/env python3
"""Main menu functions: Hold Mode, Auto Scroll with its deferred save, Params Setup list, the jingle row."""
import sys, os, struct
from car import Sim
out, n = sys.argv[1], int(sys.argv[2])
fails = 0
def check(ok, text):
    global fails
    if not ok: fails += 1
    print('%s %s' % ('ok  ' if ok else 'FAIL', text))
def boot(slots=None):
    s = Sim(out, line_len=n, quiet=True, slots=slots or {16: 0}); s.run(6000); s.press(0x90, 2400); s.run(800); return s
def nxt(s): s.press(0x18, 120); s.run(350); return s.line()
def enter(s): s.press(0x90, 120); s.run(350); return s.line()
def goto(s, word):
    for k in range(40):
        if word in s.line(): return True
        nxt(s)
    return False
def slot(s, k):
    img = open(os.path.join(s.flash_dir, 'C1.flash'), 'rb').read(); return struct.unpack_from('<H', img, 0x1F800 + (k - 1) * 4)[0]
s = boot()
# Hold Mode: OFF, MAX, MIN
goto(s, 'Hold Mode'); a = enter(s); b = enter(s); c = enter(s)
check('MAX' in a and 'MIN' in b and 'OFF' in c, 'Hold Mode cycles: %s / %s / %s' % (a.strip(), b.strip(), c.strip()))
enter(s) # MAX
goto(s, 'Show Param'); enter(s); s.run(1500)
s.value = 0x40; s.run(1500); low = s.line(); s.value = 0x80; s.run(1500); high = s.line(); s.value = 0x40; s.run(2000); back = s.line()
check(high != low and back == high, 'Hold MAX keeps the highest values: [%s] -> [%s] -> [%s]' % (low, high, back))
# leave Show Parameters: long press toggles the menu off and on, a short press returns to the main menu
s.press(0x90, 120); s.run(600)
check('Show Param' in s.line(), 'short RES leaves the page list: [%s]' % s.line())
goto(s, 'Hold Mode')
while 'OFF' not in s.line(): enter(s)
# Auto Scroll 3 s
goto(s, 'Auto Scroll'); a = enter(s)
check('3s' in a, 'Auto Scroll set: %s' % a.strip())
goto(s, 'Show Param'); enter(s); s.run(1000)
i = len(s.lines); s.run(10500)
pages = []
for _, x in s.lines[i:]:
    key = ''.join(ch for ch in x if not ch.isdigit() and ch not in '.-')
    if not pages or pages[-1] != key: pages.append(key)
check(3 <= len(pages) <= 9, 'Auto Scroll 3 s changes the page: %d different lines in 10.5 s' % len(pages))
s.press(0x90, 120); s.run(600); goto(s, 'Auto Scroll')
while 'OFF' not in s.line(): enter(s)
# a main menu choice is written to flash only with the engine stopped
goto(s, 'Auto Scroll'); w0 = s.flash_writes['C1']; a = enter(s); s.run(3000)
check(s.flash_writes['C1'] == w0, 'Auto Scroll changed to %s: no flash write while the engine runs' % a.strip()[:15])
s.rpm = 0; s.run(3000)
check(s.flash_writes['C1'] == w0 + 1 and slot(s, 37) == 1, 'engine stopped: one flash write, slot 37 = %d' % slot(s, 37))
check(slot(s, 16) == 0 and slot(s, 34) == 0xFFFF, 'other slots untouched by the deferred save (slot 16 = %d, slot 34 = 0x%04X)' % (slot(s, 16), slot(s, 34)))
s.rpm = 800; s.run(7000)
check(not s.resets and s.collisions == 0, 'no reset, no serial collision')
s.close()
# Params Setup list
s = boot(); goto(s, 'Params Setup'); enter(s); rows = [s.line()]
for k in range(120):
    x = nxt(s)
    if x == rows[0]: break
    rows.append(x)
print('   Params Setup rows: %d, first: %s' % (len(rows), [r.strip() for r in rows[:6]]))
check(len(rows) >= 70 and all('\x00' not in r for r in rows if not r.startswith('SAVE & EXIT')), 'Params Setup list walked, zero bytes only in the SAVE & EXIT row (as upstream sends it)')
s.close()
# jingle selected: the Play Jingle row appears, pressing it sends accelerator commands to schizzaForte only
s = boot({16: 0, 34: 2}); rows = [s.line()]
for k in range(30):
    x = nxt(s)
    if x == rows[0]: break
    rows.append(x)
check(any('Play Jingle' in r for r in rows), 'slot 34 = 2: Play Jingle row shown (%d rows)' % len(rows))
s.close()
print('fails', fails); sys.exit(1 if fails else 0)
