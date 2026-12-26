"""Live MOSTRO overlay on http://192.168.7.2:8080. Standard library only.
The synth sends its state as datagrams to the abstract socket "mostro-web"; browsers follow it as server-sent events.
The only thing the page can change is the preset: POST /preset goes to the synth's socket "mostro-cmd".  python3 server.py [port]"""
import http.server, json, os, socket, struct, sys, threading
HERE = os.path.dirname(os.path.abspath(__file__)); PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
FILES = {"/": ("index.html", "text/html; charset=utf-8"), "/labels.json": ("labels.json", "application/json")}
new = threading.Condition(); state = (0, b""); clients = threading.BoundedSemaphore(12)

def listen():
    global state
    s = socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM); s.bind("\0mostro-web"); s.settimeout(3)
    while True:
        try: m = s.recv(2048)
        except socket.timeout: m = b""                 # the synth sends at least once a second
        if m != state[1]:
            with new: state = (state[0] + 1, m); new.notify_all()

BUILT = json.load(open(os.path.join(HERE, "presets.json"))); AT = BUILT["at"]
def presets():
    """Every sound as [slot, engine, second engine or -1, name]: the built-in ones and what is saved in ../presets now."""
    mine = []
    for i in range(200, 300):
        try:
            with open(os.path.join(HERE, "..", "presets", f"{i}.bin"), "rb") as f: b = f.read(4096)
        except OSError: continue
        if len(b) < 20 or b[:4] != b"MSTR": continue
        num = lambda o: struct.unpack_from("<i", b, o)[0]; v = num(4)
        name = b[AT["name"]:AT["name"] + 24].split(b"\0")[0].decode("utf-8", "replace") if v >= 4 and len(b) >= AT["name"] + 24 else "saved sound"
        mine.append([i, num(AT["engine"]) if v >= 3 and len(b) >= AT["engine"] + 4 else 0, num(AT["under"]) if v >= 5 and len(b) >= AT["under"] + 4 and num(AT["layer"]) else -1, name])
    return json.dumps(BUILT["sounds"] + mine).encode()

class Page(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"; timeout = 30
    def log_message(self, *a): pass
    def do_GET(self):
        path = self.path.split("?")[0]
        if path == "/events": return self.events()
        if path == "/presets.json": body, kind = presets(), "application/json"
        elif path in FILES:
            name, kind = FILES[path]
            with open(os.path.join(HERE, name), "rb") as f: body = f.read()
        else: return self.send_error(404)
        self.send_response(200); self.send_header("Content-Type", kind); self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-cache"); self.end_headers(); self.wfile.write(body)
    def do_POST(self):
        size = self.headers.get("Content-Length", ""); body = self.rfile.read(int(size)) if size.isdigit() and int(size) <= 16 else b""
        # Another web site cannot add this header without asking first, and nothing here says yes.
        if self.path != "/preset" or self.headers.get("X-Mostro") != "1" or not (body.isdigit() and int(body) < 400): self.close_connection = True; return self.send_error(400)
        try:
            with socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM) as s: s.setblocking(False); s.sendto(b"P" + body, "\0mostro-cmd")
        except OSError: return self.send_error(503, "The synth is not running")
        self.send_response(204); self.end_headers()
    def events(self):
        if not clients.acquire(blocking=False): return self.send_error(503, "Too many screens")
        try:
            self.close_connection = True; self.send_response(200); self.send_header("Content-Type", "text/event-stream"); self.send_header("Cache-Control", "no-store")
            self.send_header("Connection", "close"); self.end_headers(); seen = -1
            self.wfile.write(f"event: page\ndata: {os.stat(os.path.join(HERE, 'index.html')).st_mtime_ns}\n\n".encode())
            while True:
                with new:
                    fresh = new.wait_for(lambda: state[0] != seen, 10); seen, m = state
                self.wfile.write(b"data: " + (m or b"null") + b"\n\n" if fresh else b": still here\n\n"); self.wfile.flush()
        except OSError: pass
        finally: clients.release()

class Server(http.server.ThreadingHTTPServer): daemon_threads = True; allow_reuse_address = True
threading.Thread(target=listen, daemon=True).start()
Server(("", PORT), Page).serve_forever()
