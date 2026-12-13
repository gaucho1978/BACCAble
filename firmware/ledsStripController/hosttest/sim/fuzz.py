#!/usr/bin/env python3
"""Random steering wheel buttons, rpm and ECU reply times on a build with the address and undefined behaviour checkers."""
import sys, random
from car import Sim
out, n, seed, minutes = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), float(sys.argv[4])
random.seed(seed)
s = Sim(out, line_len=n, quiet=True, slots={16: 0, 38: 1, 40: 2})
s.run(6000); s.press(0x90, 2400); s.run(800)
end = s.t + int(minutes * 60000); presses = 0
try:
    while s.t < end:
        r = random.random()
        if r < 0.45: s.press(random.choice([0x18, 0x08]), random.choice([80, 120, 200]))
        elif r < 0.75: s.press(0x90, random.choice([80, 120, 400]))
        elif r < 0.80: s.press(random.choice([0x20, 0x00, 0x50, 0x12]), 120)
        elif r < 0.83: s.press(0x90, 2400)
        elif r < 0.90: s.rpm = random.choice([0, 0, 800, 2500, 6500])
        elif r < 0.95: s.ecu_delay = random.choice([3, 15, 40, 90, 160])
        else: s.silent_ecus = random.choice([set(), {0x10}, {0x18}, {0x40}, set()])
        presses += 1; s.run(random.choice([50, 200, 600, 1500]))
    bad = sum(1 for _, x in s.lines if len(x) != n)
    print('seed %d: %.0f s simulated, %d actions, %d lines, %d different texts, serial collisions %d, resets %d, lines of wrong length %d, flash writes %s' % (seed, s.t / 1000, presses, len(s.lines), len({x for _, x in s.lines}), s.collisions, len(s.resets), bad, dict(s.flash_writes)))
except EOFError:
    print('seed %d: a board stopped at %d ms after %d actions' % (seed, s.t, presses)); sys.exit(1)
s.close()
