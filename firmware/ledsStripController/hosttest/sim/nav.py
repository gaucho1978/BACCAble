#!/usr/bin/env python3
"""Menu order and group jumps, the star at SAVE&EXIT, the second press for Reset Statistics, the 4WD note."""
import sys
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
def strong(s, down=True):   # the wheel button passes the light position first
    s.button = 0x18 if down else 0x08; s.run(90); s.button = 0x20 if down else 0x00; s.run(130); s.button = 0x10; s.run(500); s.title = s.line(); s.run(1000); return s.line()
def goto(s, word):
    for k in range(60):
        if word in s.line(): return True
        nxt(s)
    return False
name = lambda x: x[:18].strip()
s = boot()
# main menu: Show Parameters, then the screen functions, car functions, setup menus, service
nxt(s); a = [name(s.line())]
for k in range(4): a.append(name(strong(s)))
check(a[0] == 'Show Parameters' and a[1].startswith('Hold Mode') and a[2].startswith('Immobilizer') and a[3] == 'Main Setup Menu' and a[4] == 'Clear Faults', 'main menu, strong press down goes group by group: %s' % a)
check(name(s.title) == '== SERVICE ==', 'group name shown right after the jump: [%s]' % name(s.title))
check(not any('Cold Alarm' in x for _, x in s.lines), 'Cold Alarm is not a main menu row')
check(name(strong(s, False)) == 'Show Parameters', 'main menu, strong press up returns to Show Parameters')
# Reset Statistics needs a second press
goto(s, 'Reset Statistics'); w0 = sum(s.flash_writes.values()); x = name(enter(s))
check('confirm' in x and sum(s.flash_writes.values()) == w0, 'Reset Statistics, first press: [%s], nothing written' % x)
s.run(3500); check(name(s.line()).startswith('Reset Statistics') and sum(s.flash_writes.values()) == w0, 'no second press: back to the row after 3 s, nothing written')
enter(s); s.press(0x90, 120); s.run(600)
check(sum(s.flash_writes.values()) > w0, 'two presses within 3 s: statistics page written')
# setup menu groups and the star
goto(s, 'Main Setup'); enter(s); first = s.line()
g = []; t = []
for k in range(6): g.append(name(strong(s))); t.append(name(s.title))
check(g[0].startswith('Screen Rate') and 'Start&Stop' in g[1] and 'ESC/TC' in g[2] and 'Seatbelt' in g[3] and 'Clear Faults' in g[4] and g[5].startswith('SAVE&EXIT'), 'setup menu, strong press down: %s' % g)
check(t[:5] == ['== SCREEN ==', '== ENGINE ==', '== ASSIST ==', '== COMFORT ==', '== SERVICE =='], 'group names after each jump: %s' % t[:5])
goto(s, 'Cold Alarm'); v = [name(enter(s)) for k in range(4)]
check('70' in v[0] and '80' in v[1] and 'OFF' in v[2] and '75' in v[3], 'Cold Alarm in the setup menu: %s' % v)
goto(s, '4WD Note'); v = [name(enter(s)) for k in range(3)]
check(v[0].startswith('4WD Note 5s') and v[1].startswith('4WD Note once') and v[2].startswith('4WD Note 60s'), '4WD Note values: %s' % v)
enter(s) # 5s: differs from flash
home = name(strong(s, False))
check(home == 'SAVE&EXIT*', 'strong press up goes to SAVE&EXIT, star while a change is not saved: [%s]' % home)
goto(s, '4WD Note'); enter(s); enter(s); home = name(strong(s, False))
check(home == 'SAVE&EXIT', 'value back to the stored one: no star: [%s]' % home)
# EXIT NO SAVE: the stored value comes back, nothing is written
goto(s, 'Screen Rate'); enter(s); goto(s, 'EXIT NO SAVE'); w0 = s.flash_writes['C1']; x = name(enter(s)); s.run(600)
check(s.flash_writes['C1'] == w0 and 'Main Setup' in name(s.line()), 'EXIT NO SAVE leaves the menu without a flash write: [%s]' % name(s.line()))
enter(s); goto(s, 'Screen Rate'); r = name(s.line()); home = name(strong(s, False))
check('250' in r and home == 'SAVE&EXIT', 'after EXIT NO SAVE the stored 250 ms is back, no star: [%s] [%s]' % (r, home))
enter(s); s.run(800)
# parameter pages: jump between blocks
goto(s, 'Show Param'); enter(s); s.run(1200)
import re
shape = lambda x: len(re.findall(r'-?\d+\.?\d*', x))
p = [s.line()]
for k in range(9): strong(s); s.run(900); p.append(s.line())
print('   pages after each strong press down:', [x.strip() for x in p])
s.close()
# 4WD note share of time
for mode, lo, hi in ((0, 0.0, 0.07), (1, 0.15, 0.30)):
    s = boot({16: 0, 11: 1, 42: mode})
    ok = goto(s, '4WD')
    enter(s); s.run(1500); i = len(s.lines); s.run(120000)
    ls = s.lines[i:]; note = sum(1 for _, x in ls if '4WD DISABLED' in x)
    share = note / max(1, len(ls))
    check(note > 0 and lo <= share <= hi, '4WD Note mode %d: note in %.1f %% of the lines over 2 minutes (%d of %d)' % (mode, 100 * share, note, len(ls)))
    s.close()
print('fails', fails); sys.exit(1 if fails else 0)
