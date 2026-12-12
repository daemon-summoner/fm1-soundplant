#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# SoundPlant's tests: the units' own (the synth, the Braids engines, the drumline, the FX, the sequencer, the effects' knobs
# turned while they play: tests/host/*_test.sh; the DSP's
# fingerprints when a reference was saved: tests/host/dsp_hash.sh save), the user sample bank's tool, the update path
# against SoundPlant's package (./build.sh first), the whole app in fm1-base's simulator (tests/scenarios/*.xy: UI,
# patterns, persistence, backup and restore; screenshots and audio in app/build/scenarios/, the layout audit), and
# the browser build. Silent: the audio is written to WAV files, never played. fm1-base's own tests (the platform,
# storage, backup and restore, the installer): base/tests/run_tests.sh.
#   tests/run_tests.sh
set -u
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
PY="${PYTHON:-python3}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"   # the package's SDK files, as ./build.sh
B=app/build
OUT=$B/tests
FAIL=0
mkdir -p "$OUT" $B/scenarios build/gen
run() {
    name="$1"; shift
    if "$@" > "$OUT/$name.log" 2>&1; then
        echo "  ok   $name"
    else
        echo "  FAIL $name (see $OUT/$name.log)"
        grep -E '^(LAYOUT [A-Z]|FAIL )' "$OUT/$name.log" | head -10 | sed 's/^/       /'   # (the findings themselves: CI keeps no logs)
        tail -15 "$OUT/$name.log" | sed 's/^/       /'
        FAIL=1
    fi
}
# node 26 can deadlock in process.exit when a Maglev compile job is mid-flight (the main thread joins the worker, the
# worker waits for the main thread to collect garbage): the node tests run without Maglev where node knows the flag
NODE=node; node --no-maglev -e 0 >/dev/null 2>&1 && NODE="node --no-maglev"
# the factory samples as WAVs, and a user bank from two of them (one at 16 kHz), as tools/soundplant_samples.py would
# upload it: its image (tests/scenarios/samples.xy and slice.xy load it) and its SysEx frames (upload.xy plays them
# through samples.c); the bank tool's own tests (layout over the windows, rates, bounds)
"$PY" tools/gen_samples.py build/gen/samples.h build/gen/wav >/dev/null
# the break pack (the four breaks, out of the image since 0.7): the DSP tests' user bank (tests/host/breaks.h)
"$PY" tools/soundplant_samples.py build --no-factory build/gen/breaks.bin breaks >/dev/null
run sample-bank sh -c "'$PY' tools/soundplant_samples.py build build/gen/user_bank.bin 'piano two=build/gen/wav/piano.wav:60%16k' \
    'sweep two=build/gen/wav/sweep.wav:57' && '$PY' tools/soundplant_samples.py syx build/gen/user_bank.syx \
    'piano two=build/gen/wav/piano.wav:60%16k' 'sweep two=build/gen/wav/sweep.wav:57'"
run bank-tool "$PY" tests/host/bank_test.py
run project-name "$PY" tests/host/name_test.py
# the README's art against tools/make_readme_art.py, and its links and credit
run readme "$PY" tests/host/readme_test.py
# the controls guide poster (docs/img/controls.svg) against tools/make_controls_art.py: every control on it, the key bed against
# plat.h, its place in the README and the manual, and a string that does not fit stopping the generator
run controls-art "$PY" tests/host/controls_art_test.py
# tools/fm1_drive.py (the agent's hands on a real FM-1) against a simulated screen reader: pages and rows by what the
# screen says, a destructive row refused before any SEL, a question never answered unasked, the reader kept alive
run drive-tool "$PY" tests/host/drive_test.py
# The Firmware Hub manifest (fmhub.json), app/fm1.toml and firmware.json contract
run fmhub "$PY" tests/host/fmhub_test.py
# Multi-site release pipeline (preflight, mutant.cloud OIDC publish, altstrument YAML sync, release.yml wiring)
run release-pipeline "$PY" tests/host/release_pipeline_test.py
# every loop over the lanes looked at with a track's slice points in one (pattern.h LANE_CUTS)
run lane-loops "$PY" tests/host/lane_loops_test.py
# a bank with slice points of its own (tests/scenarios/customslice.xy): "cut" (five uneven slices) and "plain" (none)
run cuts-bank "$PY" -c "import sys, math; sys.path.insert(0, 'tools'); import sampleio as s
x = [int(12000 * math.sin(i * (0.05 + 0.02 * (i // 2048)))) for i in range(16384)]
open('build/gen/cuts_bank.bin', 'wb').write(s.user_bank([('cut', x, 53, None, 1, 22050, 0, [0, 8192, 24576, 32768, 49152]),
    ('plain', x, 53, None, 1, 22050)]))"
# 32 samples (every user slot), the last with three slices of its own (trackcuts.xy: a sample number past the end)
run cuts-bank-full "$PY" -c "import sys, math; sys.path.insert(0, 'tools'); import sampleio as s
x = [int(9000 * math.sin(i * 0.2)) for i in range(1024)]
open('build/gen/cuts_full.bin', 'wb').write(s.user_bank([('n%d' % k, x, 53, None, 1, 22050) for k in range(31)] +
    [('last', x, 53, None, 1, 22050, 0, [0, 20000, 40000])]))"
# samples too short to slice (100: none; 200: two slices, but no even four; 300: START FROM 4 alone) and a long one (60 s,
# eleven slices, a long name) (slicespage.xy, slicesedge.xy, the layout sweep)
run cuts-bank-sizes "$PY" -c "import sys, math; sys.path.insert(0, 'tools'); import sampleio as s
def x(n): return [int(12000 * math.sin(i * 0.11) * (1 + (i >> 14 & 3)) / 4) for i in range(n)]
open('build/gen/cuts_sizes.bin', 'wb').write(s.user_bank([('n100', x(100), 53, None, 1, 22050), ('n200', x(200), 53, None, 1, 22050),
    ('n300', x(300), 60, None, 1, 22050), ('sea sunrises', x(240000), 60, None, 4, 4000, 0, [k * 5900 + (k & 1) * 700 for k in range(11)])]))"
# the units' own tests, written beside them (their WAVs in build/host/)
for t in cuts live synth drumline fx seq chord_glitch gen factory slew mixmute res gfx garden half meter out osc; do
    run "$t" sh "tests/host/${t}_test.sh"
done
# AddressSanitizer memory-safety check on core DSP & sequencer unit tests (catches buffer overflows/OOB writes)
if printf 'int main(void){return 0;}\n' | $CC -x c -fsanitize=address -o "$OUT/asan_probe" - >/dev/null 2>&1; then
    rm -f "$OUT/asan_probe"
    run dsp-asan sh -c "set -e
        $CC -O1 -g -fsanitize=address -ffp-contract=off -std=c99 -Wall -Wextra -Wdouble-promotion -Werror -DPLAT_HOST \
            -Iapp/dsp -Ibase/include -Ibuild/gen -o $OUT/flora_asan \
            tests/host/flora_test.c app/dsp/synth.c app/dsp/efx.c app/dsp/drumline.c app/dsp/d909.c app/dsp/digisophie.c app/dsp/sample.c -lm
        $OUT/flora_asan >/dev/null
        $CC -O1 -g -fsanitize=address -ffp-contract=off -std=c99 -Wall -Wextra -Wdouble-promotion -Werror -DPLAT_HOST \
            -DMST_HEADROOM=1.0f -Iapp/dsp -Ibase/include -o $OUT/fx_asan \
            tests/host/fx_test.c app/dsp/fx.c app/dsp/efx.c -lm
        $OUT/fx_asan >/dev/null
        $CC -O1 -g -fsanitize=address -Wall -Wextra -Werror -Wdouble-promotion -DPLAT_HOST \
            -Iapp -Iapp/seq -Iapp/dsp -Ibase/include -Ibuild/gen -o $OUT/chord_glitch_asan \
            tests/host/chord_glitch_test.c app/seq/seq.c app/seq/pattern.c -lm
        $OUT/chord_glitch_asan >/dev/null"
else
    echo "  skip dsp-asan ($CC has no -fsanitize=address)"
fi
# a track's slice points edited while two threads render them, under sanitizers
run cuts-stress sh tests/host/cuts_stress.sh
grep -q 'SKIPPED' "$OUT/cuts-stress.log" && echo "  skip cuts-stress's ThreadSanitizer half (none here: no race check, see $OUT/cuts-stress.log)"
if command -v node >/dev/null 2>&1; then           # the samples page's bank against soundplant_samples.py's
    run samples-web $NODE tests/host/samples_web.mjs "$PY"
    # its slice editor, in a headless Chrome, silent (fm1-reader's Playwright and axe-core, beside this repo; not on GitHub)
    if [ -d ../fm1-reader/tools/a11y/node_modules/playwright ] && [ -d ../fm1-reader/tools/a11y/node_modules/axe-core ]; then
        run slices-page $NODE tests/host/slices_page.mjs "$PY"
    else
        echo "  skip slices-page (no Playwright and axe-core in ../fm1-reader/tools/a11y)"
    fi
    run presets-web $NODE tests/host/presets_web.mjs "$PY"
    run convert-web $NODE tests/host/convert_web.mjs "$PY"
    # the backup page's sample section (app/web/backup/extras.js) against a simulated FM-1 and the command line
    run backup-web $NODE tests/host/backup_web.mjs "$PY"
    # the installer's steps (app/web/install_app.js: SoundPlant's sounds into the bank) against a simulated FM-1
    run install-web $NODE tests/host/install_web.mjs "$PY"
else
    echo "  skip samples-web (no node)"
fi
if [ -f build/host/dsp_hash.ref ]; then
    run dsp-hash sh tests/host/dsp_hash.sh
else
    echo "  skip dsp-hash (no reference: tests/host/dsp_hash.sh save, before a change)"
fi
# the update path, against SoundPlant's package (fm1-base's tests; ./build.sh first)
if [ -f $B/soundplant.fwsc ]; then
    run ota-entry sh -c "$CC -w -o $OUT/ota_test base/tests/ota_test.c && $OUT/ota_test $B/soundplant.fwsc"
    run update-loader sh -c "head -c 200000 $B/soundplant.bin > $OUT/old_app.bin && \
        $PY base/tools/fm1pkg_make.py $OUT/old_app.bin $B/loader/ota.bin $OUT/old.fwsc >/dev/null && \
        $CC -w -o $OUT/ldr_test base/tests/ldr_test.c && $OUT/ldr_test $OUT/old.fwsc $B/soundplant.fwsc"
else
    echo "  skip update path (no $B/soundplant.fwsc: ./build.sh)"
fi
run host-build sh build.sh --host
run lookahead sh tests/host/lookahead_test.sh    # (needs the simulator just built)
run master-late sh tests/host/master_late_test.sh    # (the master on the second core, every stretch: needs the simulator)
# the emulator page's demo songs: factory sounds alone, audible all the way, no clipping; --check refuses a user sample
run demos sh tests/host/demos_test.sh    # (needs the simulator just built)
# a bank image larger than the bank's windows is refused by the simulator's loader (as the tool and the FM-1 refuse it)
run bank-too-big sh -c "mkdir -p $OUT/big && head -c 221185 /dev/zero > $OUT/big.bin && \
    printf 'samples $OUT/big.bin\n' > $OUT/big.xy && ! $B/host/soundplant_host $OUT/big.xy $OUT/big > $OUT/big.out 2>&1 && \
    grep -q 'larger than' $OUT/big.out"
if command -v node >/dev/null 2>&1; then   # the night garden's logic (app/web/emu/garden_core.js), no browser or build needed
    run garden-core $NODE tests/host/garden_core.mjs
else
    echo "  skip garden-core (no node)"
fi
if command -v node >/dev/null 2>&1; then   # the project editor's codec (app/web/project/) against the simulator host-build made
    run project-web $NODE tests/host/project_web.mjs "$PY"
else
    echo "  skip project-web (no node)"
fi
if command -v emcc >/dev/null 2>&1 && command -v node >/dev/null 2>&1; then   # the browser build, when it can be built
    run emu sh -c "sh build.sh --web >/dev/null && $NODE tests/host/emu_test.mjs $B/emu/app.wasm"
    # fm1-base's page with SoundPlant's bits, its worklet with the part resample (in time at 48 kHz)
    run emu-page $NODE tests/host/emu_page_test.mjs $B/emu
    # the site made around it (tools/make_pages.py, before the first release): its sections, its links, its emulator
    run site "$PY" tests/host/site_test.py
else
    echo "  skip emu (no emcc or node)"
fi
for s in tests/scenarios/*.xy; do
    n=$(basename "$s" .xy)
    rm -rf "$B/scenarios/$n" && mkdir -p "$B/scenarios/$n"
    run "scenario-$n" $B/host/soundplant_host "$s" "$B/scenarios/$n"
done
# the WAV export page's render in the browser build: the fixture's backup (export_fixture.xy) restored, its song and a
# scene played to their ends
if command -v emcc >/dev/null 2>&1 && command -v node >/dev/null 2>&1; then
    run export-wasm node tests/host/export_wasm.mjs $B/emu/app.wasm $B/scenarios/export_fixture/export.bkp \
        $B/scenarios/export_len/export_len.bkp
    # the page's worker code: the song to a WAV at the host's level; a backup with build/gen/user_bank.bin as its samples
    run export-web node tests/host/export_web.mjs $B/emu/app.wasm $B/scenarios/export_fixture build/gen/user_bank.bin "$PY"
else
    echo "  skip export-wasm, export-web (no emcc or node)"
fi
# the USB audio input's ten channels as usbtracks.xy recorded them: the tracks in their own, at their level, before their pan
run usb-channels "$PY" tests/usbtracks_check.py "$B/scenarios/usbtracks"
# struck steps as hop.xy filmed them: a played cell hops and rings back, an empty cell and a still screen do not move
run hop-cells "$PY" tests/hop_check.py "$B/scenarios/hop"
run strip-tabs "$PY" tests/strip_check.py "$B/scenarios/strip"
# the Master page's scope as scope.xy filmed it: it moves while a song plays, and holds when nothing sounds or under still
run scope-plot "$PY" tests/scope_check.py "$B/scenarios/scope"
# a knob's bar as knobbar.xy filmed it: it glides to its value without a step back or a pass, holds, and lands at once under still
run knob-bar "$PY" tests/knobbar_check.py "$B/scenarios/knobbar"
# the slice engine's picture with a sample's own slice points (customslice.xy's screenshots): the cuts on the stored points
run custom-slice-picture "$PY" tests/customslice_check.py "$B/scenarios/customslice"
# the Slices page: the slice a key selects is the one heard, held keys always end; its picture, and Engine's, as the
# stored points say
run slices-keys "$PY" tests/slices_keys.py $B/host/soundplant_host "$B/scenarios/slices_keys"
run slices-picture "$PY" tests/slices_picture.py $B/host/soundplant_host "$B/scenarios/slices_picture"
# a kit's inserts follow a MOD lane, a step's lock and the shared LFO
run kit-slots "$PY" tests/kitslots.py $B/host/soundplant_host "$B/scenarios/kitslots"
# the samples page's kit maker (app/web/samples/kit.js): its data is this build's, and a kit it makes loads as made
command -v node >/dev/null && run kit-web $NODE tests/host/kit_web.mjs $B/host/soundplant_host
command -v node >/dev/null && run kit-page $NODE tests/host/kit_page.mjs "$PY"   # (its page in Chrome: skipped without Playwright)
# every page, engine and type, through the layout audit (tools/layout_sweep.py)
"$PY" tools/layout_sweep.py build/gen/layout_sweep.xy
rm -rf "$B/scenarios/layout_sweep" && mkdir -p "$B/scenarios/layout_sweep"
run layout-sweep $B/host/soundplant_host build/gen/layout_sweep.xy "$B/scenarios/layout_sweep"
# the same in large type (Setup > SEL > LARGE TYPE): the script turns it on first, and checks that it is on
in_large() {
    "$PY" -c "import sys; s = open(sys.argv[1]).read(); assert 'wait 300\\n' in s, 'no wait 300'
open(sys.argv[2], 'w').write(s.replace('wait 300\\n', 'wait 300\\nexpect large 0\\nlarge 1\\nexpect large 1\\n', 1))" "$1" "$2"
}
in_large build/gen/layout_sweep.xy build/gen/layout_sweep_large.xy
echo 'expect large 1' >> build/gen/layout_sweep_large.xy
rm -rf "$B/scenarios/layout_sweep_large" && mkdir -p "$B/scenarios/layout_sweep_large"
run layout-sweep-large $B/host/soundplant_host build/gen/layout_sweep_large.xy "$B/scenarios/layout_sweep_large"
# both again on an FM-1 whose resource region is missing (updated, not yet written): every face but S, and large type,
# are then drawn from S (15 px), in the same layout
for w in "" _large; do
    n=layout_sweep${w}_nores
    { printf 'res 0\nreboot\nexpect bigface 0\n'; cat build/gen/layout_sweep$w.xy; echo 'expect bigface 0'; } > build/gen/$n.xy
    rm -rf "$B/scenarios/$n" && mkdir -p "$B/scenarios/$n"
    run "$(echo "$n" | tr _ -)" $B/host/soundplant_host build/gen/$n.xy "$B/scenarios/$n"
done
# the weave pages with weaves set (the sweep sees them empty), in large type: ARP's Weave, the WEAVE track's own; the
# MOD track's Lanes page with lanes; SoundPlant's own pages
for sc in weavepage weavetrack modtrack garden glide scenemorph homeload euclid strip demos meters; do
    in_large tests/scenarios/$sc.xy build/gen/${sc}_large.xy
    rm -rf "$B/scenarios/${sc}_large" && mkdir -p "$B/scenarios/${sc}_large"
    run $sc-large $B/host/soundplant_host build/gen/${sc}_large.xy "$B/scenarios/${sc}_large"
done
[ $FAIL -eq 0 ] && echo "all tests passed" || echo "TESTS FAILED"
exit $FAIL
