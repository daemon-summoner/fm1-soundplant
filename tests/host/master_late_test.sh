#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The master on the second core for every stretch of a block, the last included (engine.c mst_job, mst_wait, mk_hold),
# in the host simulator: tests/host/master_late.xy played serially (cores 0), with the second core's job run at once
# (cores 1) and held till the engine waits for it (cores 2: the first core's next calls overlap it, as on the FM-1).
# The same output and the same master meters, bit for bit; and the song does what it is for: calls held for the
# master in a block's last stretch, its hold full, the look-ahead's queue full, a MOD lane that is heard. Needs the
# host simulator (./build.sh --host).
set -eu
cd "$(dirname "$0")/../.."
H=app/build/host/soundplant_host
D=build/host/master_late
rm -rf "$D" && mkdir -p "$D/nomod"
for c in 0 1 2; do
    mkdir -p "$D/c$c"
    { echo "cores $c"; cat tests/host/master_late.xy; } > "$D/c$c/run.xy"
    SOUNDPLANT_LOAD=0 SOUNDPLANT_HASH=1 "$H" "$D/c$c/run.xy" "$D/c$c" > "$D/c$c/log.txt" 2>&1 || { tail -5 "$D/c$c/log.txt"; exit 1; }
done
{ echo "cores 0"; grep -v '^modlane\|^modval' tests/host/master_late.xy; } > "$D/nomod/run.xy"
SOUNDPLANT_LOAD=0 SOUNDPLANT_HASH=1 "$H" "$D/nomod/run.xy" "$D/nomod" > "$D/nomod/log.txt" 2>&1 || { tail -5 "$D/nomod/log.txt"; exit 1; }
bad=0
out() { grep '^hash ' "$D/$1/log.txt"; }
met() { grep '^meters ' "$D/$1/log.txt"; }
[ -n "$(out c0)" ] && [ -n "$(met c0)" ] || { echo "  FAIL the serial run printed no hash"; tail -5 "$D/c0/log.txt"; exit 1; }
for c in 1 2; do
    if [ "$(out c$c)" = "$(out c0)" ]; then echo "  ok   cores $c: the output of the serial run, $(out c0 | cut -d' ' -f2)"
    else echo "  FAIL cores $c: the output differs from the serial run ($(out c0) / $(out c$c))"; bad=1; fi
    if [ "$(met c$c)" = "$(met c0)" ]; then echo "  ok   cores $c: the master's meters of the serial run"
    else echo "  FAIL cores $c: the master's meters differ from the serial run ($(met c0) / $(met c$c))"; bad=1; fi
done
if [ -n "$(out nomod)" ] && [ "$(out nomod)" != "$(out c0)" ]; then echo "  ok   the MOD lanes are heard (without them: another output)"
else echo "  FAIL the MOD lanes change nothing: the song does not test their order"; bad=1; fi
read -r _ last full <<EOT
$(sed -n 's/^master: \([0-9]*\) calls held for the second core, \([0-9]*\) in a block.s last stretch, its hold full \([0-9]*\) times$/\1 \2 \3/p' "$D/c2/log.txt")
EOT
lost=$(sed -n 's/^look-ahead: at most [0-9]* calls a block, \([0-9]*\) found the queue full$/\1/p' "$D/c2/log.txt")
chk() { if [ "${2:-0}" -gt 0 ]; then echo "  ok   $1: $2"; else echo "  FAIL $1: ${2:-none}"; bad=1; fi; }
chk "calls held for the master in a block's last stretch" "${last:-0}"
chk "times the master's hold was full" "${full:-0}"
chk "calls the look-ahead's queue could not take" "${lost:-0}"
exit $bad
