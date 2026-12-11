#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Build the unity build's main-loop code for size (fm1-base's tools/build.py runs it: app/fm1.toml ir_pass): the
functions defined in SIZE_FILES (the UI, the pages, the drawing, the stores, the update, the backup, the screen
reader) get LLVM's `minsize` (about -Oz) while the rest of fm1-base's device/unity.c (the audio and timer
interrupts, the engine glue, USB, MIDI, libc) keeps -Os. The idea is Melodee's (github.com/keremimo/melodee,
tools/size_fns.py): the JieLi clang has no `#pragma clang attribute`, so the build compiles unity.c to LLVM IR
without the optimiser, this script adds `minsize` to those definitions, and the IR is then compiled at -Os
(without the edit the round trip is byte-identical to compiling unity.c directly).

Safety net: nothing an interrupt can reach is marked. The roots are the C bodies of the ISRs
(hal/fm1_isr.S: *_irq), the crash handlers and the second core's code; from them every function and
global they name is followed (a function pointer in a table counts as a call), and whatever is reached
keeps -Os, whichever file it is in. Functions placed in a section (.ram_text, .c1_text) are left alone.
SIZE_FILES are relative to the repository (the app's, and fm1-base's in base/).

The DSP units (build.py O2_UNITS, built at -O2) name theirs in COLD: what runs once a note, a hit, a step
or a setting change (and the UI's text), never once a sample or a block. The same IR round trip.

Code built for size computes the same samples: the FPU is single precision only and no fused multiply-add
or reassociation is allowed at any level (-ffp-contract=off); only its speed differs.

The effects' and the master's per-sample code (RAM_DSP, of dsp/fx.c) runs from RAM: in section .c1_text.dsp, which
fm1-base's app.ld keeps in .ram_text's RAM (RAMTEXT, 24 KB; .c1_text*: the second core's RAM code, copied at boot,
inside the PC guard's window, and left out of the check that RAM code calls nothing in the flash: it runs only from the
audio interrupt and the second core's job, never while the flash is off). Out of the XIP cache's way, it leaves the
cache to the synth, the drums and the sequencer (on the FM-1, 2026-10-18: the master as fast either way, the rest
~10 % faster). A direct call does not reach from the XIP window to that RAM (R_PI32V2_LONG_JUMP_23M2: 4 MB) or back,
so the set is closed (RAM_INLINE: what both sides call is inlined into each) and engine.c calls in through a pointer
(DSP_FAR); the linker refuses any call that was missed.

    size_fns.py IN.ll OUT.ll [UNIT]        (XY_SIZE=0: copy unchanged; UNIT: an o2 unit, relative to app/)"""
import os
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
SIZE_FILES = ["app/ui.c", "app/pages.c", "app/project.c", "app/lz.c", "app/samples.c", "app/gfx_soundplant.c", "app/garden.c", "app/app.c",
              "app/plat_soundplant.c", "base/device/panel.c", "base/device/main_fm1.c", "base/device/gfx.c",
              "base/device/storage.c", "base/bsp/chip/ota.c", "base/device/announce.c", "base/device/backup.c",
              "app/engine.c", "app/cuts.c"]   # (engine.c 2026-11-27: its main-loop side; the render and what the audio reaches stay)
# (voice_chunk and voice_subblock left it 2026-11-14: a voice's set-up every 64 / 16 samples, 16 % and 7 % of its time
# on the FM-1; at -O2 the voices -4 % (pop's both cores 47.1 -> 45.3 %), 2.35 KB of flash)
# (seq.c's and pattern.c's per-step and per-note code joined 2026-11-14: the six demo songs on the FM-1 the same within
# noise, mean and slowest block, the sequencer's share of the slowest block too; 3.3 KB of flash)
# (drumline.c's control joined 2026-11-26: a voice's gains once a 64-sample chunk, as eng_prep)
COLD = {
    "dsp/drumline.c": ["start", "control", "knob", "drumline_filter", "drumline_hit", "reso_set", "drumline_init",
                       "x_glide", "x_layer", "dm_knob_name",
                       # (the x models' and sophie's set-up at a hit, a choke: once a hit)
                       "x_start", "sophie_start", "drumline_choke",
                       "drumline_release", "drumline_amute", "drumline_sounding", "drumline_voices", "dec_k", "slot_leave"],
    "dsp/fx.c": ["fx_derive", "eq_coefs", "fx_filter", "master_set", "master_init", "comp_coefs",
                 "fx_set", "fx_init", "fx_delay_halves", "slot_set", "master_room", "biq_shelf",
                 "fx_clear", "master_clear", "coef_ms", "master_pump_ms", "fx_pick_slot",
                 "master_memory", "fx_lags", "master_filter_hz", "master_filter_db", "polish_coefs",
                 "fx_need", "fx_fading", "fx_delay_ask", "fx_effect", "fx_room", "fx_has", "fx_regrow",
                 "fx_memory", "fx_tempo", "fx_other", "fx_awake", "master_max", "master_effect",
                 "master_regrow", "master_need", "slot_mode", "master_tempo", "master_gr_db",
                 "master_pump_db", "master_clip_depth", "master_key", "master_group_on",
                 "master_filters_block", "mf_plan", "mf_coefs", "mf_tan",
                 "bus_coefs", "master_set_bus", "biq_peak", "biq_shelf1"],
    "dsp/sample.c": ["smp_user_scan", "fact_init", "smp_bank_crc", "smp_name",
                     "smp_entry", "smp_user_bytes", "smp_user_attach", "cuts_ok",
                     "cuts_edit"],   # (the samples page's, the boot's)
    "dsp/digisophie.c": ["ds_voice_init"],
    "dsp/d909.c": ["d909_start", "d9_biquad_set", "d9_shape_prep", "d9_env_exp", "d909_res_ok", "pot_exp", "drive_of"],
    "dsp/bench.c": [],
    "dsp/synth.c": ["tp_text_i", "tp_text_par", "tp_info_par", "tp_text", "slot_picture", "slot_info", "tp_slot_of",
                    "synth_note_off", "synth_duck_trigger", "synth_all_off",
                    "sound_default", "synth_init",
                    "hz_text", "ms_text", "ratio_text", "synth_cut", "put_s", "put_i", "put_f1", "wt_res_ok",
                    "flora_prep", "flora_init", "flora_retrigger", "flora_chord_voices",
                    "bus_prepare", "ins_alloc", "synth_slots_mark", "synth_slot_wait",
                    "wt_value", "tp_info", "preset_sound_at", "preset_first",
                    "preset_count", "preset_name_of", "preset_engine_of", "preset_role_of",
                    "synth_kit_slots", "synth_split_ready", "synth_slice_now",
                    "synth_conductor", "synth_sound_new", "synth_load_hint", "synth_bend", "synth_perf",
                    "synth_lock", "synth_lock_value", "synth_tempo", "synth_limit",
                    "synth_voice_cost", "synth_glfo_restart", "synth_glfo_now", "synth_order", "synth_idle",
                    "synth_slot_nb", "synth_split", "synth_kit_scratch", "synth_slots_ring",
                    "synth_bus_reset", "synth_sounding", "synth_voices_used", "synth_slice_at", "slc_newest",
                    # (the mod envelopes' set-up, once a block a track, and their targets' questions)
                    "me_coef", "menv_target_ok", "menv_target_par", "menv_targets", "menv_def",
                    "menv_defaults",
                    # (once a block: MOD VIEW's values; the chord studio's intervals, once a note)
                    "mod_publish", "tt_iv"],
    # (the effects' coefficients, when a knob moves; the pages' pictures and texts)
    "dsp/efx.c": ["efx_char_coefs", "efx_char_picture", "efx_char_hz", "efx_knob_name", "efx_list_name", "ch_lp_hz",
                  "ch_pivot_hz", "ch_alpha", "ch_tape_hz", "ch_smp_hz", "ch_smp_rate", "efx_send_nums", "efx_nums",
                  "efx_delay_secs", "fx_delay_fb", "efx_knob_word", "efx_rv_ring",
                  # (a slot's block, its decisions: what moves, the coefficients when they change; the
                  # effects' loops are their own functions)
                  "slot_moving", "efx_slot_run",
                  # (and the memory's and the lines' bookkeeping, a block's or a change's at most)
                  "rv_reset", "efx_rumble_secs", "efx_meets", "efx_send_reset", "efx_delay_width", "efx_mark", "efx_need",
                  "spu_top", "efx_send_awake", "efx_big_awake",
                  "efx_lfo_hz", "efx_fit", "efx_clear_step", "efx_delay_len", "efx_delay_blocks",
                  "dl_reset", "efx_send_run", "efx_op_coef", "efx_insert", "efx_slot_want", "rv_clear",
                  "spu_derive", "ins_nums", "big_run"],
    "seq/pattern.c": ["pattern_init", "patterns_init", "lane_alloc", "lane_clear", "lane_count", "lane_pool_set",
                      "lane_pool_free", "step_clear_locks", "pattern_clear_locks", "step_set_notes",
                      "step_toggle_note", "kit_set", "kit_toggle", "kit_add", "pattern_woven", "weave_step",
                      "notes_cross", "step_hit",
                      "step_has_lock", "step_vel", "kit_first", "lane_pool_get", "lane_find",
                      "modpats_init", "mod_lanes", "mod_lane_find", "mod_lane_add",
                      "mod_lane_retarget", "step_tune", "step_tune_own", "cond_ab", "euclid",
                      # (the step pages: taken, freed, copied, counted; a write, never a read)
                      "pat_stw", "pat_page_new", "pat_free", "pat_copy", "pat_pages_free", "pages_used"],   # (the UI's edits, a recording's lanes, a step's weave; the pages', a pool's)
    "seq/seq.c": ["fire_notes", "key_in", "seq_init", "bar_end", "do_start", "emit_drum", "rec_key_off",
                  "rec_key_on", "restart", "track_reset", "seq_rec_pos", "deg_to_note", "seq_cue_pattern",
                  "arp_stop", "keys_all_off", "seq_bar_go", "scene_read", "jump_set", "arp_fire", "kit_group",
                  "apply_locks", "kit_emit", "step_note", "brain_note", "next_pos", "roll_fire", "step_roll_fire",
                  "kit_lanes", "chord_at", "groove_vel", "fill_hit", "rand_wrap", "midi_on", "fill_collect",
                  "brain_chord_of_root", "fire_off", "add_off", "sounding_off", "grid_index", "loop_release",
                  "brain_set_near_notes", "lane_masks_make", "kit_rec_fresh", "tracks_go", "brain_shift", "arp_off",
                  "bar_len_update", "chord_word", "brain_set_chord", "brain_set_root_notes",
                  # (the LEDs', the pages', PLAY's, the recording's)
                  "punch_of_key", "seq_brain_root", "seq_start_at", "seq_cue_left", "seq_rec",
                  # (a step's, a sixteenth's, a ratchet's, a stop's, an external clock's tick: inlined into
                  # seq_advance they were its 13 KB)
                  "fire_step", "six_tick", "fire_sub", "step_arp_end", "stop_now", "ext_ticks",
                  "kit_step", "rand_notes", "fire_fills",
                  # (and seq_advance's bookkeeping once a block, most of it a look and out: the keys' queue, the
                  # throws, the players' and FOLLOW's settings, a track's grid, its bend, the locks' ramps)
                  "keys_play", "punch_update", "players_follow_par", "brain_follow_par", "resync", "bend_tick",
                  "locks_tick",
                  # (the MOD track's, a sixteenth's at most: its steps, a scene's lanes, a knob let go)
                  "mod_tick", "mod_step", "mod_read", "mod_let_go", "mod_hands", "mod_now", "mod_under", "mod_active",
                  "seq_mod_hand",
                  # (UI/control/event-rate entry points and helpers)
                  "punch_key_of", "scale_step", "scale_mask", "note_to_deg", "scale_snap", "seq_tempo",
                  "seq_step_q8", "seq_bar_step", "punch_group_of", "seq_punch_mask", "seq_mod_value",
                  "seq_keys_live", "seq_start", "seq_stop", "seq_continue", "seq_ext_clock", "seq_cue_scene",
                  "seq_set_scene", "seq_morph_target", "seq_morph", "seq_key", "key_queue", "seq_key_midi",
                  "seq_key_all_off", "seq_midi_notes_off", "seq_brain_key", "seq_punch_key",
                  "seq_maestro_record", "seq_rec_knob", "seq_step_rec", "seq_step_add_notes", "mod_plan",
                  # (flash for the mod envelopes: a step's, a note's, a key's, a stop's, as the rest)
                  "rand_pool", "step_strum", "strum_learn", "maestro_play", "brain_key_in", "rec_count_in", "do_stop",
                  "ext_tempo", "fill_slices", "resolve_set", "tonal", "weave_at", "step_off",
                  # (the generators' and the glitch lab's button-press work, and the Perform Desk's picture of the next
                  # bar: the UI's calls, never the audio's)
                  "seq_chord_gen_prog", "seq_gen_style_seed", "seq_gen_reroll_track", "gen_config_track", "seq_gen_bake_pat", "seq_glitch_bake", "seq_gen_preview",
                  "seq_gen_grow_song", "seq_gen_chord_name", "seq_gen_hist_push", "seq_gen_hist_step",
                  "seq_gen_hist_restore"],
}
# the two FX slots' and the master's per-sample code, closed under calls (~18 KB; the 24 KB RAMTEXT region holds
# .ram_text's ~3 KB and the second core's loop besides)
# the master's per-sample code (in RAM since 2026-10-18; the effects joined it then and left it 2026-10-23: they run on the
# second core at the block's start, beside the first core's sequencer, where its time hides; their 14 KB went to the
# kit's voices below, the first core's)
RAM_DSP = ["master_process", "soft_knee"]
RAM_INLINE = ["fx_states", "zero16"]
# and a synth note's start (a drum hit's, with every model's set-up inlined, came to ~15 KB: left out): the code a chord change runs once, cold in the XIP cache when
# it does (on the FM-1, 2026-10-19: the blocks where notes start took twice the others). RAMTEXT is 32 KB for them
# (and some of the kit's voices, until 2026-10-23)
# Hot per-sample DSP loops in zero-wait-state SRAM (.c1_text.dsp, LZMA-packed in flash by boot_pack):
# keeps both cores off XIP flash cache during voice & master rendering and saves ~3-4 KB of flash.
# Tuple: (o2_ram_fns, inline_fns, minsize_ram_fns)
RAM_SETS = {
    "dsp/fx.c": (RAM_DSP, RAM_INLINE, []),
    "dsp/synth.c": (
        ["osc_add", "fl_analog_run", "fl_chord_run", "fl_fm_run", "fl_wt_run",
         "flt_channel", "out_mono", "out_stereo", "hb_up", "low_cut"],
        [],
        ["synth_note_on"],
    ),
}
RAM_UNITS = list(RAM_SETS)
RAM_SECTION = ".c1_text.dsp"
ROOTS = re.compile(r"^(?:\w+_irq|fm1_fault_c|fm1_fatal_common|core2_job)$")
DEF = re.compile(r"^(?:static\s+|inline\s+|const\s+|unsigned\s+|signed\s+|struct\s+\w+\s+|__attribute__\s*\(\(.*?\)\)\s*)*"
                 r"(?:void|int|char|float|uint\d+_t|int\d+_t|size_t|\w+_t)\s*\**\s*([A-Za-z_]\w*)\s*\(", re.M)
IR_DEF = re.compile(r"^define [^\n]*?@\"?([\w.]+)\"?\(", re.M)


ATTRS = re.compile(r"(?:__attribute__\s*\(\(.*?\)\)\s*)+")


def _past_parens(text, at):
    """the index just past the ')' matching the '(' at text[at]"""
    depth = 0
    for j in range(at, len(text)):
        if text[j] == "(":
            depth += 1
        elif text[j] == ")":
            depth -= 1
            if depth == 0:
                return j + 1
    return len(text)


def definitions(text):
    """the names of the functions a C file defines: a signature at column 0 (DEF) whose parameter list is followed,
    past any attributes, by a body ('{'), not by ';' (a declaration)"""
    code = re.sub(r"/\*.*?\*/|//[^\n]*", " ", text, flags=re.S)   # (comments out: a '(' in one would count)
    found = []
    for m in DEF.finditer(code):
        tail = code[_past_parens(code, m.end() - 1):][:200].lstrip()
        attrs = ATTRS.match(tail)
        if attrs:
            tail = tail[attrs.end():]
        if tail.startswith("{"):
            found.append(m.group(1))
    return found


def ir_bodies(ir):
    """name -> (header line, body text) of every function defined in the IR; name -> initialiser of every global"""
    funcs, glob = {}, {}
    for m in re.finditer(r"^(define [^\n]*\{)\n(.*?)^\}", ir, re.M | re.S):
        n = IR_DEF.match(m.group(1))
        funcs[n.group(1)] = (m.group(1), m.group(2))
    for m in re.finditer(r"^@\"?([\w.]+)\"? = ([^\n]*)$", ir, re.M):
        glob[m.group(1)] = m.group(2)
    return funcs, glob


def reachable(funcs, glob):
    """everything the interrupt roots name, transitively (functions and globals)"""
    refs = {n: set(re.findall(r"@\"?([\w.]+)", b)) for n, (_, b) in funcs.items()}
    refs.update({n: set(re.findall(r"@\"?([\w.]+)", v)) for n, v in glob.items()})
    todo = [n for n in funcs if ROOTS.match(n)]
    seen = set(todo)
    while todo:
        for r in refs.get(todo.pop(), ()):
            if r not in seen:
                seen.add(r)
                todo.append(r)
    return seen


# what only COLD functions call but runs once a sample, kept -O2 (cold_helpers would take it along): a moving slot's
# ramp, the tape's wow, the console reverb's tick (and its loads and stores, inlined into it), the pair test of rat
# and tape, rat's loop
HOT = {"char_ramp", "wow_run", "spu_tick", "spu_ld", "spu_st", "pair_same", "rat_side"}


def cold_helpers(funcs, glob, cold):
    """the unit's static functions that only its COLD ones call (and those that only they call, and so on), cold
    too: optimised at -O2 before being inlined into their cold caller, they came to it unrolled and expanded (a drum
    hit's set-up 17.6 KB, 3.8 KB without its models' at -O2). One a table or a hot function names is left alone"""
    refs = {n: set(re.findall(r"@\"?([\w.]+)", b)) for n, (_, b) in funcs.items()}
    named = {r for v in glob.values() for r in re.findall(r"@\"?([\w.]+)", v)}
    static = {n for n, (h, _) in funcs.items() if " internal " in h and n not in named}
    cold, more = set(cold), set()
    while True:
        add = {n for n in static - cold - HOT
               if (by := {c for c, r in refs.items() if n in r and c != n}) and by <= cold}
        if not add:
            return more
        cold |= add
        more |= add


def share_math(ir, cold):
    """fastmath.h's functions (fm_*) an o2 unit keeps out of line: one copy for all the units, as the linker keeps one
    linkonce_odr definition of a name (the same source, so the same code); a cold copy (built for size) and an -O2
    one apart (the unit's name + .cold or .o2)"""
    for n in set(re.findall(r"^define internal [^@\n]*@(fm_\w+)\(", ir, re.M)):
        new = f'@"{n}.{"cold" if n in cold else "o2"}"'
        ir = re.sub(rf"^define internal ([^@\n]*)@{n}\(", rf"define linkonce_odr hidden \1{new}(", ir, flags=re.M)
        ir = re.sub(rf"@{n}\b(?![.\w])", new, ir)
    return ir


def ram_place(ir, names, inl, groups, made, size_names=()):
    """place the named definitions and their RAM-only callees into section .c1_text.dsp; callees that are ALSO called
    from XIP (or explicitly in inl) are marked alwaysinline so RAM code never calls across the 4 MB gap into XIP,
    without duplicating RAM-only helpers into every call site. Functions in size_names (e.g. synth_note_on: once per
    note, never per sample) get minsize+optsize; hot per-sample loops in names keep -O2 in zero-wait-state SRAM."""
    extra, size_extra = {}, {}
    all_roots = list(names) + list(size_names)
    size_root_set = set(size_names)
    funcs, glob = ir_bodies(ir)
    refs = {n: set(re.findall(r"call [^@\n]*@\"?([\w.]+)\"?\(", b)) & set(funcs) for n, (_, b) in funcs.items()}
    named_in_glob = {r for v in glob.values() for r in re.findall(r"@\"?([\w.]+)", v)}
    closure = set(n for n in all_roots if n in funcs)
    todo = list(closure)
    while todo:
        for c in refs.get(todo.pop(), ()):
            if c not in closure and not c.startswith("llvm."):
                closure.add(c)
                todo.append(c)
    # Any callee transitively reachable from outside closure (XIP) or referenced by a global table must stay in XIP
    # and be inlined into RAM; everything strictly RAM-only lives out-of-line in .c1_text.dsp (no code duplication).
    xip_reach = set(funcs) - closure
    xtodo = list(xip_reach | (named_in_glob & set(funcs)))
    xip_reach |= set(xtodo)
    while xtodo:
        for c in refs.get(xtodo.pop(), ()):
            if c not in xip_reach and c not in all_roots:
                xip_reach.add(c)
                xtodo.append(c)
    inl = (set(inl) | (closure & xip_reach) - set(all_roots)) & set(funcs)
    place_in_ram = (closure - inl) & set(funcs)
    # Only size_names (and callees reached solely from size_names, not from hot -O2 names) get minsize
    hot_closure = set(n for n in names if n in funcs)
    htodo = list(hot_closure)
    while htodo:
        for c in refs.get(htodo.pop(), ()):
            if c not in hot_closure and not c.startswith("llvm."):
                hot_closure.add(c)
                htodo.append(c)
    size_only = (place_in_ram - hot_closure) if size_root_set else set()

    def nxt_id():
        return 1 + max([int(x) for x in groups] + list(made.values()) + list(extra.values()) + list(size_extra.values()))

    def place(m):
        line = m.group(0)
        n = IR_DEF.match(line).group(1)
        if n in inl:
            g = re.search(r" #(\d+) ", line).group(1)
            if g not in extra:
                extra[g] = nxt_id()
            line = line.replace(f" #{g} ", f" #{extra[g]} ", 1)
        elif n in place_in_ram:
            if n in size_only:
                g = re.search(r" #(\d+) ", line).group(1)
                if g not in size_extra:
                    size_extra[g] = nxt_id()
                line = line.replace(f" #{g} ", f" #{size_extra[g]} ", 1)
            if " section " not in line:
                line = line[:-1].rstrip() + ' section "' + RAM_SECTION + '" {'
        return line
    ir = re.sub(r"^define [^\n]* #\d+ [^\n]*\{$", place, ir, flags=re.M)
    back = {str(v): k for k, v in made.items()}  # (a cold helper's new group: its attributes come later; its old ones)
    for g, new in extra.items():
        src = groups[back.get(g, g)]
        src = " ".join(a for a in src.split() if a not in ("noinline", "minsize", "optnone", "inlinehint"))
        ir += f"\nattributes #{new} = {{ alwaysinline {src} }}\n"
    for g, new in size_extra.items():
        src = groups[back.get(g, g)]
        src = " ".join(a for a in src.split() if a not in ("alwaysinline", "optnone", "inlinehint", "optsize", "minsize"))
        ir += f"\nattributes #{new} = {{ minsize optsize {src} }}\n"
    return ir


def main(src, dst, unit=None):
    ir = Path(src).read_text()
    if os.environ.get("XY_SIZE") == "0":
        Path(dst).write_text(ir)
        return 0
    funcs, glob = ir_bodies(ir)
    if unit:
        names, hot = set(COLD[unit]), set()
        missing = names - set(funcs)
        if missing:                   # renamed or gone: the list is out of date
            raise SystemExit(f"size_fns: {unit} defines no {sorted(missing)}")
        names |= cold_helpers(funcs, glob, names)
    else:
        hot = reachable(funcs, glob)
        names = {fn for rel in SIZE_FILES for fn in definitions((SRC / rel).read_text())}
    pick = {n for n in names & set(funcs) if n not in hot and " section " not in funcs[n][0]}

    # each picked definition gets its own attribute group: the old one plus minsize
    groups = dict(re.findall(r"^attributes #(\d+) = \{ (.*) \}$", ir, re.M))
    nxt = max(map(int, groups)) + 1 if groups else 0
    made = {}

    def mark(m):
        nonlocal nxt
        n = IR_DEF.match(m.group(0)).group(1)
        if n not in pick:
            return m.group(0)
        g = m.group(1)
        if g not in made:
            made[g] = nxt
            nxt += 1
        return m.group(0)[:m.start(1) - m.start(0)] + str(made[g]) + m.group(0)[m.end(1) - m.start(0):]
    ir = re.sub(r"^define [^\n]* #(\d+) [^\n]*\{$", mark, ir, flags=re.M)
    if unit in RAM_SETS:
        ir = ram_place(ir, RAM_SETS[unit][0], RAM_SETS[unit][1], groups, made, RAM_SETS[unit][2])
    if unit:
        ir = share_math(ir, pick)
    for g, new in made.items():
        a = groups[g] if "optsize" in groups[g].split() else "optsize " + groups[g]
        if unit and "noinline" not in a.split():
            a = "noinline " + a           # (inlined, a cold function would take its hot caller's code with it)
        ir += f"\nattributes #{new} = {{ minsize {a} }}\n"
    Path(dst).write_text(ir)
    if unit:
        print(f"size: {unit}: {len(pick)} functions built for size")
    else:
        print(f"size: {len(pick)} main-loop functions built for size; {len(names & set(funcs) & hot)} in those "
              f"files reachable from an interrupt keep -Os")
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:4]))
