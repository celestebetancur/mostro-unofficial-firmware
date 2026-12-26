#!/bin/bash
# Update the synth and web page on the MOSTRO over USB. Needs no password. Takes about 3 minutes; the sound stops for a few seconds.
set -euo pipefail
cd "$(dirname "$0")/.."; K=~/.ssh/mostro-green
O=(-i $K/id_ed25519 -o IdentitiesOnly=yes -o UserKnownHostsFile=$K/known_hosts -o StrictHostKeyChecking=yes -o BatchMode=yes -o ConnectTimeout=8 -o ServerAliveInterval=10 -o LogLevel=ERROR)
B=debian@192.168.7.2; run() { ssh "${O[@]}" $B "$@"; }
run true || { echo "The MOSTRO does not answer. Switch it on, connect USB, wait 2 minutes and try again."; exit 1; }
[ -s tables.bin ] || python3 tools/make_tables.py
bak="presets-backup/$(date +%Y%m%d-%H%M%S)"; mkdir -p "$bak"
run 'cd ~/mostro && tar c presets' | tar x -C "$bak"; echo "Saved sounds backed up in firmware/$bak: $(ls "$bak/presets" | tr '\n' ' ')"
echo "Copying and building..."
tar c src Makefile tools install-*.sh system README.md tables.bin | run 'cd ~/mostro && tar xm && mkdir -p build/src && cp src/* build/src/ && cp Makefile build/ && sync'
run 'cd ~/mostro/build && nohup make -B mostro > make.log 2>&1 < /dev/null; tail -2 make.log; test -x mostro && ! grep -q "Error" make.log'
MARK="build $(cat src/*.c src/*.h | md5sum | cut -c1-12)"      # stamped into the program by the Makefile
run "grep -q '$MARK' ~/mostro/build/mostro" || { echo "The program was not built from this source. Nothing was installed."; exit 1; }
echo "Built from this source: $MARK"
python3 tools/list_presets.py
tar c --exclude=__pycache__ web | run 'cd ~/mostro && tar xm && { pkill -TERM -f "[w]eb/server.py" || true; }'      # systemd starts the page again
run 'cd ~/mostro && sh tools/move_old_presets.sh && { [ ! -e mostro ] || cp -p mostro mostro.before-update; } && cp build/mostro mostro.new && sync && mv mostro.new mostro && sync && pkill -TERM -x mostro; for i in $(seq 20); do sleep 1; pgrep -x mostro >/dev/null && break; done; sleep 3; pgrep -x mostro >/dev/null && echo "The new MOSTRO is running." || { echo "It is not running:"; exit 1; }; ls presets; journalctl -b -u mostro --no-pager | tail -8'
