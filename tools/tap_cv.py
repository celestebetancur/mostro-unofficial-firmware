"""Exact gate and pitch readings from the running synth, without disturbing it: python3 tap_cv.py [seconds]
Prints time, left (gate), right (pitch), both raw, the note playing or -1, and the loudest output sample since the last line (1 is full)."""
import socket, sys, time
s = socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM); s.bind("\0mostro-cv"); s.settimeout(3)
end = time.time() + float(sys.argv[1] if len(sys.argv) > 1 else 20)
try:
    while time.time() < end: print(s.recv(64).decode())
except socket.timeout: sys.exit("the synth sends nothing")
