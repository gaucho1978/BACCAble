#!/usr/bin/env python3
"""Runs the three simulated boards in step, one millisecond at a time, and plays the car:
rpm frames, steering wheel buttons, ECU replies. Records every dashboard line BH writes (frames 0x090)."""
import subprocess, sys, os, collections

class Board:
    def __init__(self, exe, flash=None):
        self.p = subprocess.Popen([exe] + ([flash] if flash else []), stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)
        self.r = self.p.stdout; self.w = self.p.stdin; self.buf = b''
    def read_step(self):
        out = []
        while True:
            while b'\n' not in self.buf:
                d = os.read(self.r.fileno(), 65536)
                if not d: raise EOFError
                self.buf += d
            line, self.buf = self.buf.split(b'\n', 1)
            if line == b'.': return out
            out.append(line.decode())
    def go(self, events):
        self.w.write(('\n'.join(events + ['g']) + '\n').encode())
    def quit(self):
        try: self.w.write(b'q\n'); self.p.wait(timeout=2)
        except Exception: self.p.kill()

class Sim:
    def __init__(self, out_dir, line_len=18, ecu_delay=15, flash_dir=None, quiet=False, slots=None, fresh=True):
        # slots: C1 settings written before the start, {slot number: value}. Slot 16 = 0 selects the petrol table.
        if flash_dir is None:
            import tempfile; flash_dir = tempfile.mkdtemp(prefix='baccable-sim-')
        self.flash_dir = flash_dir
        f = os.path.join(flash_dir, 'C1.flash')
        if fresh or not os.path.exists(f):
            img = bytearray(b'\xff' * 0x20000)
            for k, v in ({16: 0} if slots is None else slots).items():
                img[0x1F800 + (k - 1) * 4:0x1F800 + (k - 1) * 4 + 2] = v.to_bytes(2, 'little')
            open(f, 'wb').write(img)
        self.t = 0; self.line_len = line_len; self.ecu_delay = ecu_delay; self.quiet = quiet
        self.b = {n: Board(os.path.join(out_dir, n), os.path.join(flash_dir, n + '.flash') if flash_dir else None) for n in ('C1', 'C2', 'BH')}
        self.inq = {n: collections.defaultdict(list) for n in self.b}   # time -> events
        self.button = 0x10; self.rpm = 800; self.speed = 0; self.oil = None; self.value = 0x40
        self.lines = []            # (time, text) for every line BH finished writing
        self.frames = []           # (time, index) of 0x090 frames
        self.cur = {}
        self.uds = []              # (time, ecu, request hex)
        self.uart = []             # (start, end, board, hex)
        self.collisions = 0; self.flash_writes = collections.Counter(); self.resets = []
        self.c1tx = collections.Counter()
        self.hooks = []            # callables(sim) run every millisecond
        self.silent_ecus = set()
    def can_to(self, board, cid, data, ext=0, at=None):
        self.inq[board][at if at is not None else self.t + 1].append('c %x %d %d %s' % (cid, ext, len(data), bytes(data).hex()))
    def car(self):
        t = self.t
        if t % 10 == 0:   # rpm
            v = self.rpm * 4
            self.can_to('C1', 0xFC, [(v >> 8) & 0xFF, v & 0xFC, 0, 0, 0, 0, 0, 0])
        if t % 10 == 3:   # vehicle speed, 1/16 km/h in 13 bits
            v = int(self.speed * 16) & 0x1FFF
            self.can_to('C1', 0x101, [(v >> 11) & 0x03, (v >> 3) & 0xFF, (v << 5) & 0xE0])
        if t % 100 == 7 and self.oil is not None:   # oil pressure (0.1 bar) and temperature (C + 40)
            pr, tr = self.oil
            self.can_to('C1', 0x4B2, [(pr >> 7) & 1, (pr << 1) & 0xFE, (tr >> 2) & 0x3F, (tr << 6) & 0xC0])
        if t % 40 == 5:   # steering wheel buttons
            self.can_to('C1', 0x2FA, [self.button, 0, 0])
    def on_c1_can(self, cid, ext, data):
        self.c1tx[(cid, ext)] += 1
        if ext and (cid & 0xFFFF00FF) == 0x18DA00F1 and data:
            ecu = (cid >> 8) & 0xFF
            self.uds.append((self.t, ecu, data.hex()))
            if ecu in self.silent_ecus: return
            n = data[0] & 0x0F
            body = [data[1] + 0x40] + list(data[2:1 + n])
            rep = [7] + body + [self.value] * 8
            self.can_to('C1', 0x18DAF100 | ecu, rep[:8], ext=1, at=self.t + self.ecu_delay)
    def on_bh_can(self, cid, ext, data):
        if cid != 0x090 or ext: return
        idx = ((data[0] & 7) << 2) | (data[1] >> 6)
        self.frames.append((self.t, idx))
        if idx == 0: self.cur = {}
        self.cur[idx] = bytes([data[3], data[5], data[7]])
        n = self.line_len // 3
        if idx == n - 1 and len(self.cur) == n:
            txt = b''.join(self.cur[i] for i in range(n)).decode('latin1')
            self.lines.append((self.t, txt))
            if not self.quiet and (len(self.lines) < 2 or self.lines[-2][1] != txt): print('%7d ms  [%s]' % (self.t, txt))
    def on_uart(self, board, port, hexs):
        if port != 2: return
        n = len(hexs) // 2; end = self.t + (n * 10000 + 38399) // 38400
        for s, e, b, _ in self.uart[-4:]:
            if b != board and s < end and self.t < e: self.collisions += 1
        self.uart.append((self.t, end, board, hexs))
        for i in range(n):
            at = self.t + ((i + 1) * 10000 + 38399) // 38400
            for other in self.b:
                if other != board: self.inq[other][at].append('u 2 ' + hexs[2 * i:2 * i + 2])
    def step(self):
        for name, b in self.b.items():
            for line in b.read_step():
                k = line.split()
                if k[0] == 'C':
                    data = bytes.fromhex(k[4]) if len(k) > 4 else b''
                    (self.on_c1_can if name == 'C1' else self.on_bh_can if name == 'BH' else (lambda *a: None))(int(k[1], 16), int(k[2]), data)
                elif k[0] == 'U': self.on_uart(name, int(k[1]), k[2])
                elif k[0] == 'F': self.flash_writes[name] += 1
                elif k[0] == 'R': self.resets.append((self.t, name))
        self.car()
        for h in self.hooks: h(self)
        self.t += 1
        for name, b in self.b.items():
            b.go(self.inq[name].pop(self.t, []))
    def run(self, ms):
        end = self.t + ms
        while self.t < end: self.step()
    def press(self, code, ms):
        self.button = code; self.run(ms); self.button = 0x10; self.run(200)
    def line(self): return self.lines[-1][1] if self.lines else ''
    def close(self):
        for b in self.b.values(): b.quit()

if __name__ == '__main__':
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'out')
    s = Sim(out, line_len=int(sys.argv[1]) if len(sys.argv) > 1 else 18)
    s.run(6000); s.press(0x90, 2400); s.run(1000); s.press(0x18, 120); s.press(0x90, 120); s.run(8000)
    print('lines', len(s.lines), 'uds', len(s.uds), 'uart msgs', len(s.uart), 'collisions', s.collisions)
    s.close()
