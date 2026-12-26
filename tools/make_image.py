"""Build a card image to share from a private copy of the MOSTRO's card, without keys, passwords, logs or saved sounds.
   fakeroot python3 -I tools/make_image.py WORK
WORK holds card.img (an unpacked card backup) and mostro.bin (the program built on the board). Writes WORK/mostro-image.img.
Everything is copied file by file into new filesystems, so nothing deleted can be recovered from the result."""
import os, re, shutil, struct, subprocess as sp, sys, stat, random
W = os.path.abspath(sys.argv[1]); FW = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); R = W + "/root2"; MB = 1 << 20
run = lambda *a, **k: sp.run(a, check=True, stdout=sp.PIPE, stderr=sp.STDOUT, text=True, **k).stdout
assert os.geteuid() == 0, "run it under fakeroot"
P1, P2, P3 = (8192, 73728), (81920, 1048576), (1130496, 1150 * 2048)          # start, sectors; the layout the system expects
def table(img): b = open(img, "rb").read(512); return [struct.unpack_from("<II", b, 446 + 16 * i + 8) for i in range(3)]
t = table(W + "/card.img"); assert t[0] == P1 and t[1] == P2 and t[2][0] == P3[0], t
src = W + "/p3.img"
if not os.path.exists(src):
    raw = W + "/p3raw.img"; run("dd", "if=" + W + "/card.img", "of=" + raw, "bs=1M", "iflag=skip_bytes,count_bytes", f"skip={t[2][0]*512}", f"count={t[2][1]*512}", "conv=sparse"); run("e2image", "-ra", raw, src)
assert not os.path.exists(R), R + " exists: remove it first"
os.mkdir(R); run("debugfs", "-R", "rdump / " + os.path.basename(R), src, cwd=W)

# rdump loses setuid and similar bits: put back every mode and owner from the original
def listing(img):
    out = {}; todo = [""]
    while todo:
        p = sp.run(["debugfs", "-f", "-", img], input="".join(f'ls -p "{d or "/"}"\n' for d in todo), text=True, capture_output=True).stdout; nxt = []; cur = iter(todo); d = None
        for l in p.splitlines():
            if l.startswith("debugfs: ls"): d = next(cur); continue
            f = l.split("/")
            if len(f) < 7 or f[1] == "0" or f[5] in ("", ".", ".."): continue
            path = d + "/" + f[5]; out[path] = (int(f[2], 8), int(f[3]), int(f[4]))
            if stat.S_ISDIR(int(f[2], 8)): nxt.append(path)
        todo = nxt
    return out
orig = listing(src); have = {}
for d, ds, fs in os.walk(R):
    for n in ds + fs: have[os.path.join(d, n)[len(R):]] = 1
DEV = dict(console=(5, 1), full=(1, 7), null=(1, 3), ptmx=(5, 2), random=(1, 8), tty=(5, 0), urandom=(1, 9), zero=(1, 5))      # rdump skips device files
for p in sorted(set(orig) - set(have)):
    assert p.startswith("/dev/") and stat.S_ISCHR(orig[p][0]), "lost: " + p
    os.mknod(R + p, orig[p][0], os.makedev(*DEV[p[5:]])); have[p] = 1
for p, (m, u, g) in orig.items():
    os.lchown(R + p, u, g)
    if not stat.S_ISLNK(m): os.chmod(R + p, m & 0o7777)

# ---- take out everything private ----
def gone(*ps):
    for p in ps:
        q = R + p
        if os.path.islink(q) or os.path.isfile(q): os.unlink(q)
        elif os.path.isdir(q): shutil.rmtree(q)
def empty(*ps):
    for p in ps:
        for n in os.listdir(R + p): gone(p + "/" + n)
def put(p, text, mode=0o644, uid=0, gid=0):
    os.makedirs(os.path.dirname(R + p), exist_ok=True); b = text.encode() if isinstance(text, str) else text
    if os.path.lexists(R + p): os.unlink(R + p)
    with open(R + p, "wb") as f: f.write(b)
    os.chmod(R + p, mode); os.chown(R + p, uid, gid)
for n in os.listdir(R + "/etc/ssh"):
    if n.startswith("ssh_host_"): gone("/etc/ssh/" + n)
gone("/home/debian/.ssh", "/etc/ssl/private/ssl-cert-snakeoil.key", "/etc/ssl/certs/ssl-cert-snakeoil.pem", "/etc/ssl/certs/1a88e1b7.0", "/home/debian/.config", "/home/debian/.sudo_as_admin_successful", "/home/debian/.gitconfig", "/root/.ssh", "/var/lib/systemd/random-seed", "/etc/shadow-", "/etc/gshadow-", "/etc/passwd-", "/etc/group-", "/etc/subuid-", "/etc/subgid-",
     "/boot/uEnv.txt.before-mostro", "/boot/uEnv.txt.before-lock", "/boot/initrd.img-5.10.168-ti-r84.before-lock", "/var/lib/dbus/machine-id", "/etc/systemd/system/multi-user.target.wants/ssh.service", "/etc/systemd/network/SoftAp0.network")
empty("/home/debian/mostro", "/tmp", "/run", "/var/tmp", "/var/cache/apt", "/var/lib/apt/lists", "/lost+found")
for d, ds, fs in os.walk(R + "/var/log"):
    for n in fs: os.unlink(os.path.join(d, n))
os.symlink("/etc/machine-id", R + "/var/lib/dbus/machine-id"); put("/etc/machine-id", "", 0o444)          # made new at each start
sh = open(R + "/etc/shadow").read().splitlines(); st = os.stat(R + "/etc/shadow"); out = []
for l in sh:
    f = l.split(":"); f[1] = f[1] if f[1] in ("*", "!", "!*", "!!") else "*"; out.append(":".join(f))
put("/etc/shadow", "\n".join(out) + "\n", 0o640, 0, st.st_gid)

# ---- the MOSTRO ----
txt = "MOSTRO - firmware for the synthesizer by Outer Space Sounds\n"; put("/etc/issue.net", txt); put("/etc/motd", txt); put("/etc/issue", txt + "\\n \\l\n")
put("/etc/ssh/sshd_config.d/mostro.conf", "PasswordAuthentication no\nPermitRootLogin no\n")
put("/usr/local/sbin/mostro-access", open(FW + "/image/mostro-access", "rb").read(), 0o755)
put("/etc/systemd/system/mostro-access.service", open(FW + "/image/mostro-access.service", "rb").read())
os.symlink("/etc/systemd/system/mostro-access.service", R + "/etc/systemd/system/multi-user.target.wants/mostro-access.service")
D = W + "/data2"; assert not os.path.exists(D), D + " exists: remove it first"
os.makedirs(D + "/presets"); shutil.copyfile(W + "/mostro.bin", D + "/mostro")
skip = shutil.ignore_patterns("__pycache__", "*.img", "*.sha256")
for n in ("src", "web", "system", "tools", "devicetree"): shutil.copytree(FW + "/" + n, D + "/" + n, ignore=skip)
for n in ("Makefile", "README.md", "tables.bin", "MOSTRO-AUDIO-00A0.dtbo"): shutil.copyfile(FW + "/" + n, D + "/" + n)
mark = re.search(rb"build [0-9a-f]{12}", open(D + "/mostro", "rb").read())[0].decode()
want = "build " + run("sh", "-c", "cat src/*.c src/*.h | md5sum | cut -c1-12", cwd=FW).strip(); assert mark == want, (mark, want)
for d, ds, fs in os.walk(D):
    os.chown(d, 1000, 1000); os.chmod(d, 0o755)
    for n in fs: p = d + "/" + n; os.chown(p, 1000, 1000); os.chmod(p, 0o755 if n == "mostro" or open(p, "rb").read(2) == b"#!" else 0o644)
B = R + "/home/debian/mostro"; shutil.rmtree(B); shutil.copytree(D, B)                 # the spare copy the synth uses if the data partition fails
for d, ds, fs in os.walk(B):
    os.chown(d, 1000, 1000)
    for n in fs: os.chown(d + "/" + n, 1000, 1000)

# ---- new filesystems and the image ----
FEAT = "^orphan_file,^metadata_csum_seed,has_journal,extent,64bit,flex_bg,metadata_csum"
def ext4(name, tree, sectors, label):
    f = W + "/" + name
    if os.path.exists(f): os.unlink(f)
    run("mke2fs", "-q", "-t", "ext4", "-b", "4096", "-m", "1", "-O", FEAT, "-L", label, "-E", "hash_seed=" + run("uuidgen").strip(), "-d", tree, f, f"{sectors // 2}k"); return f
a = ext4("n3.img", R, P3[1], "rootfs"); b = ext4("n2.img", D, P2[1], "MOSTRODATA")
c = W + "/n1.img"; open(c, "wb").truncate(P1[1] * 512); run("mkfs.vfat", "-F", "16", "-n", "BOOT", c)
f = bytearray(open(c, "rb").read()); bps, spc, res, nf, nroot = struct.unpack_from("<HBHBH", f, 11); spf = struct.unpack_from("<H", f, 22)[0]
rootdir = (res + nf * spf) * bps; data0 = rootdir + nroot * 32; clu = 2; e = rootdir + 32                      # after the volume label
for n in ("README.TXT", "SSH-KEY.TXT"):
    x = open(FW + "/image/" + n, "rb").read(); k = -(-len(x) // (spc * bps)); s = data0 + (clu - 2) * spc * bps; f[s:s + len(x)] = x
    for i in range(k):
        for q in range(nf): struct.pack_into("<H", f, (res + q * spf) * bps + 2 * (clu + i), 0xFFFF if i == k - 1 else clu + i + 1)
    base, ext = n.split("."); struct.pack_into("<11sB10xHHHI", f, e, (base.ljust(8) + ext).encode(), 0x20, 0, 0x5C21, clu, len(x)); e += 32; clu += k
open(c, "wb").write(f)
O = W + "/mostro-image.img"; end = P3[0] + P3[1]; u = R + "/opt/u-boot/bb-u-boot-am335x-evm/"
with open(O, "wb") as o:
    o.truncate(end * 512); m = bytearray(512); struct.pack_into("<I", m, 440, random.SystemRandom().getrandbits(32))
    for i, ((s, n), kind, act) in enumerate(((P1, 0x0C, 0x80), (P2, 0x83, 0), (P3, 0x83, 0))): struct.pack_into("<B3sB3sII", m, 446 + 16 * i, act, b"\xfe\xff\xff", kind, b"\xfe\xff\xff", s, n)
    m[510:] = b"\x55\xaa"; o.write(m)
    for at, n in ((128 << 10, "MLO"), (384 << 10, "u-boot-dtb.img")): o.seek(at); o.write(open(u + n, "rb").read())
for f_, (s, n) in ((c, P1), (b, P2), (a, P3)): run("dd", "if=" + f_, "of=" + O, "bs=1M", "oflag=seek_bytes", f"seek={s*512}", "conv=notrunc,sparse")
print("built", O, os.path.getsize(O) // MB, "MB,", mark)
