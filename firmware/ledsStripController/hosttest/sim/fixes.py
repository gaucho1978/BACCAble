#!/usr/bin/env python3
"""ECM watch behind a slow ECU, flash writes with the engine stopped, Cold Alarm and the deferred write,
a critical warning inside the setup menus, the idle page and the 80-120 page."""
import sys, os, struct
from car import Sim
out, n = sys.argv[1], int(sys.argv[2])
fails = 0
def check(ok, text):
    global fails
    if not ok: fails += 1
    print('%s %s' % ('ok  ' if ok else 'FAIL', text))
def boot(slots=None, delay=15):
    s = Sim(out, line_len=n, quiet=True, slots=slots or {16: 0}, ecu_delay=delay); s.run(6000); s.press(0x90, 2400); s.run(800); return s
def nxt(s): s.press(0x18, 120); s.run(350); return s.line()
def enter(s): s.press(0x90, 120); s.run(350); return s.line()
def goto(s, word):
    for k in range(90):
        if word in s.line(): return True
        nxt(s)
    return False
def slot(s, k):
    img = open(os.path.join(s.flash_dir, 'C1.flash'), 'rb').read(); return struct.unpack_from('<H', img, 0x1F800 + (k - 1) * 4)[0]
# 1. the watch still asks the fault count when the ECU is slow
for delay in (15, 45, 60, 90, 120):
    s = boot({16: 0, 38: 1}, delay); goto(s, 'Show Param'); enter(s); s.run(1500)
    u = len(s.uds); s.run(60000); r = s.uds[u:]
    dtc = sum(1 for _, e, q in r if q.startswith('031901')); temp = sum(1 for _, e, q in r if q in ('03221003', '03221935'))
    last = {}; over = 0
    for t, e, q in r:
        if e in last and t - last[e] < delay: over += 1
        last[e] = t
    check(dtc >= 4 and temp >= 20 and over == 0, 'ECU reply %3d ms, 60 s: %d fault count requests, %d temperature requests, %d sent before the previous reply' % (delay, dtc, temp, over))
    s.close()
# 2. engine stopped: several presses, one write
s = boot(); goto(s, 'Auto Scroll'); s.rpm = 0; s.run(1500); w0 = s.flash_writes['C1']
for k in range(8): enter(s)
s.run(7000)
check(s.flash_writes['C1'] - w0 == 1, 'engine stopped, 8 presses on Auto Scroll: %d flash write' % (s.flash_writes['C1'] - w0))
s.close()
# 3. Cold Alarm changed in setup is not written by the deferred write
s = boot(); goto(s, 'Auto Scroll'); enter(s); goto(s, 'Main Setup'); enter(s); goto(s, 'Cold Alarm'); enter(s)
s.rpm = 0; s.run(8000)
check(slot(s, 37) == 1 and slot(s, 39) in (0, 0xFFFF), 'deferred write stored Auto Scroll (slot 37 = %d) and left Cold Alarm alone (slot 39 = 0x%04X)' % (slot(s, 37), slot(s, 39)))
s.close()
# 4. critical warning inside the setup menus
s = boot({16: 0, 40: 1}); s.oil = (30, 130); s.run(3000)
goto(s, 'Main Setup'); enter(s); nxt(s); s.oil = (0, 130); i = len(s.lines); s.run(9000)
check(any('OIL PRESSURE LOW' in x for _, x in s.lines[i:]), 'oil pressure 0 while in Main Setup Menu: OIL PRESSURE LOW is shown')
s.oil = (30, 130); s.run(4000); s.close()
s = boot({16: 0, 40: 1}); s.oil = (30, 130); s.run(3000)
goto(s, 'Params Setup'); enter(s); nxt(s); s.oil = (0, 130); i = len(s.lines); s.run(9000)
check(any('OIL PRESSURE LOW' in x for _, x in s.lines[i:]), 'the same in Params Setup Menu')
s.close()
# 5. new pages
s = boot(); goto(s, 'Show Param'); enter(s); s.run(1200)
ok = goto(s, 'IDLE 800'); s.run(3000); a = s.line()
check(ok and 'IDLE 800' in a and '+-0' in a.replace(' ', ''), 'idle page with a steady 800 rpm: [%s]' % a)
s.rpm = 780; s.run(700); s.rpm = 820; s.run(700); s.rpm = 780; s.run(700); s.rpm = 800; s.run(1500); b = s.line()
check('+-2' in b.replace(' ', ''), 'rpm between 780 and 820: [%s]' % b)
ok = goto(s, '80-120Km/h'); a = s.line()
s.speed = 70
for k in range(90): s.speed += 0.7; s.run(100)    # 7 km/h per second up to 133: 40 / 7 = 5.7 s
s.run(1500); b = s.line()
check(ok and ('5.7' in b or '5.6' in b or '5.8' in b), '80-120 page after 7 km/h per second: [%s] (before: [%s])' % (b, a))
s.close()
print('fails', fails); sys.exit(1 if fails else 0)
