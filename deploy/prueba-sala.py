#!/usr/bin/env python3
# Prueba de la sala sin tarjeta de sonido: arranca dos Freon (--sin-audio), una de anfitriona y otra que se une,
# y comprueba que se conectan y que un cambio hecho en una llega a la otra. Sirve en Mac, Linux y Windows.
#   python3 deploy/prueba-sala.py bin/freon-machine            (en Windows: bin/freon-machine.exe)
# Solo usa la biblioteca estándar de Python. Las dos Freon guardan su estado en una carpeta temporal.
import base64, os, socket, subprocess, sys, tempfile, time

EXE = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "bin/freon-machine")
CODE, SALA_PORT = "prueba-ci", 8091

class WS:   # cliente WebSocket mínimo (texto)
    def __init__(self, port):
        self.s = socket.create_connection(("127.0.0.1", port), timeout=5)
        key = base64.b64encode(os.urandom(16)).decode()
        self.s.sendall(("GET / HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                        "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n" % key).encode())
        self.buf = b""
        while b"\r\n\r\n" not in self.buf: self.buf += self.s.recv(4096)
        head, self.buf = self.buf.split(b"\r\n\r\n", 1)
        assert b" 101 " in head.split(b"\r\n")[0], head
    def send(self, text):
        d = text.encode(); m = os.urandom(4); n = len(d)
        h = bytes([0x81]) + (bytes([0x80 | n]) if n < 126 else bytes([0x80 | 126]) + n.to_bytes(2, "big"))
        self.s.sendall(h + m + bytes(b ^ m[i % 4] for i, b in enumerate(d)))
    def _need(self, n):
        while len(self.buf) < n:
            c = self.s.recv(65536)
            if not c: raise EOFError
            self.buf += c
    def recv(self):
        self._need(2); op, n = self.buf[0] & 15, self.buf[1] & 127; o = 2
        if n == 126: self._need(4); n = int.from_bytes(self.buf[2:4], "big"); o = 4
        elif n == 127: self._need(10); n = int.from_bytes(self.buf[2:10], "big"); o = 10
        self._need(o + n); d = self.buf[o:o + n]; self.buf = self.buf[o + n:]
        if op == 9: self.s.sendall(bytes([0x8A, 0x80]) + os.urandom(4))   # pong
        return d.decode("utf-8", "replace") if op == 1 else ""
    def wait(self, pred, secs, what):
        end = time.time() + secs; self.s.settimeout(0.5)
        while time.time() < end:
            try: m = self.recv()
            except socket.timeout: continue
            if m and pred(m): return m
        raise SystemExit("FALLO: no llega " + what)

def start(port, state):
    log = open(state + ".log", "wb")   # a un archivo: una tubería llena pararía a la Freon
    p = subprocess.Popen([EXE, "--sin-audio", "--port", str(port), "--estado", state], stdout=log, stderr=subprocess.STDOUT)
    p.logPath = state + ".log"
    end = time.time() + 30
    while time.time() < end:
        try: socket.create_connection(("127.0.0.1", port), timeout=1).close(); return p
        except OSError: time.sleep(0.3)
    p.kill(); raise SystemExit("FALLO: la Freon del puerto %d no arranca\n%s" % (port, open(p.logPath, "rb").read().decode("utf-8", "replace")))

def main():
    tmp = tempfile.mkdtemp(prefix="freon-sala-")
    a = start(8097, os.path.join(tmp, "a.json")); b = start(8098, os.path.join(tmp, "b.json")); procs = [a, b]
    try:
        wa, wb = WS(8097), WS(8098)
        for w, name in ((wa, "Anfitriona"), (wb, "Invitada")):
            w.send("sset midi.salaCode " + CODE); w.send("sset midi.salaName " + name)
        wb.send("sset midi.salaAddr 127.0.0.1:%d" % SALA_PORT)
        time.sleep(0.5)
        wa.send("sset midi.salaAddr :%d" % SALA_PORT); wa.send("sala host")
        wa.wait(lambda m: m.startswith("sala ") and '"st":"waiting"' in m, 10, "la anfitriona esperando")
        wb.send("sala join")
        wb.wait(lambda m: m.startswith("sala ") and '"st":"connected"' in m and "Anfitriona" in m, 15, "la invitada conectada")
        wa.wait(lambda m: m.startswith("sala ") and '"st":"connected"' in m and "Invitada" in m, 15, "la anfitriona conectada")
        print("Sala: conectadas")
        time.sleep(1.5)   # que llegue el estado de la anfitriona antes del cambio
        wa.send("set c0.s0 0.37")
        wb.wait(lambda m: m.startswith("set c0.s0 0.37"), 10, "el cambio de la anfitriona a la invitada")
        wb.send("set c1.s0 0.42")
        wa.wait(lambda m: m.startswith("set c1.s0 0.42"), 10, "el cambio de la invitada a la anfitriona")
        print("Sala: los cambios viajan en los dos sentidos")
        wb.send("sala off"); wa.send("sala off")
        print("BIEN: la sala funciona")
    finally:
        for p in procs: p.terminate()
        for p in procs:
            try: p.wait(10)
            except subprocess.TimeoutExpired: p.kill()
            if os.environ.get("FREON_LOG"): print("---", p.logPath); print(open(p.logPath, "rb").read().decode("utf-8", "replace"))

if __name__ == "__main__":
    main()
