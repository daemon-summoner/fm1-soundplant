/* SPDX-License-Identifier: MPL-2.0 */
/* SoundPlant on fm1-base: the app's unity build (compiled into fm1-base's device/unity.c after the platform, and into its
 * simulator host/plat_host.c) and the glue between fm1-base's contract (app.h) and SoundPlant's parts: its drawing
 * (gfx_soundplant.c), the engine (engine.c, cuts.c; the DSP and the sequencer in dsp/ and seq/, their own -O2 units), the project
 * (project.c), the pages (pages.c), the input (ui.c), the user sample bank over USB (samples.c), and on the FM-1 its
 * platform extras (plat_soundplant.c: the second core, the profiler's clock, the supplies). */
#include "res.c"                                    /* the resource region's sections (fm1-base plat_res) */
#include "gfx_soundplant.c"
#include "engine.c"
#include "cuts.c"
#include "project.c"
#include "vec.c"
#include "meter.h"
#include "pages.c"
#include "garden.c"
#include "ui.c"
#include "midicc.c"
#include "samples.c"
#ifdef PLAT_WEB
#include "render.c"                                   /* the WAV export page's render (the browser build only) */
#endif
#ifndef PLAT_HOST
#include "plat_soundplant.c"
#else
static uint32_t render_t0(void);
static uint32_t render_pct(uint32_t t0, uint32_t n);
static void frame_begin(void);                  /* "cost": the UI frame's instructions (host.c) */
static void frame_end(void);
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static void work_begin(void);
static int work_end(uint32_t n);
#endif
static int load_force = -1;             /* the script's "load N": the guard sees N %, -1 measured (host.c) */
static uint32_t xrun_host;              /* the script's "xrun": blocks missed on top of plat_xruns, which the host leaves at 0 (host.c) */
#endif

_Static_assert(OBJ_NOBJ == 26 && OBJ_PROJ0 == 2, "the store map lists every object (APP_STORE_MAP)");
_Static_assert(SMP_REG0 >= APP_RES_BASE + APP_RES_SECTORS * 0x1000u && SMP_REG0 + SMP_REG0_SIZE <= 0xDC000u &&
               SMP_REG0 >= PLAT_DATA_LO,
               "the user sample bank's first window between the resource region and the panel calibration");
_Static_assert(SMP_REG1 == PLAT_XDATA1_LO && SMP_REG1 + SMP_REG1_SIZE == PLAT_XDATA1_HI,
               "the user sample bank's other window: fm1-base's extra window XDATA1, whole (plat.h)");
_Static_assert(PLAT_XDATA0_LO == PLAT_XDATA0_HI, "no XDATA0: the app area reaches 0x97000 (fm1.toml app_end)");
_Static_assert(SMP_HDR_USED <= SMP_BANK_HDR, "the bank's entries fit its header");

/* no store object (the calibration, the presets, the projects: APP_STORE_MAP, two sectors each) in a window of the
 * sample bank: nothing else writes there (checked at every start; the store's own checks are fm1-base's) */
static int store_clear_of_bank(void)
{
    static const uint32_t map[OBJ_NOBJ] = APP_STORE_MAP;
    for (int o = 0; o < OBJ_NOBJ; o++)
        for (int r = 0; r < SMP_NREG; r++)
            if (map[o] + 0x2000u > smp_reg_off(r) && map[o] < smp_reg_off(r) + smp_reg_size(r))
                return 0;
    return 1;
}

/* the lights: SoundPlant's (the unlit buttons glowing, keys dim, PLAY green or red) on fm1-base's plat_lights */
void soundplant_lights(uint32_t buttons, uint32_t keys, int glow, uint32_t dim_keys, int red)
{
    uint32_t play = 1u << B_PLAY, b = buttons, dim = glow ? ((1u << NB) - 1u) & ~buttons : 0u;
    if (!red) {                                     /* PLAY's green LED, unless recording */
        b = (b & ~play) | (buttons & play ? LED_PLAY_GREEN : 0u);
        dim = (dim & ~play) | (dim & play ? LED_PLAY_GREEN : 0u);
    }
    plat_lights(b, keys, dim, dim_keys & ~keys, glow || dim_keys ? 2 : 0);
}


/* ---- the contract */
void app_init(void)
{
#ifndef PLAT_HOST
    plat_soundplant_init();
    if (plat_cache_ram()->status != PLAT_CR_OK)    /* its test failed: the objects there (app.h SOUNDPLANT_CR) are not RAM.
                                                    * A crash (its record says where): two of them start safe mode */
        __builtin_trap();
#endif
    {   /* the user bank, read in place through its windows (none without the flash, or over a store object) */
        const uint8_t *reg[SMP_NREG];
        int ok = store_clear_of_bank();
        for (int r = 0; r < SMP_NREG; r++)
            reg[r] = ok ? plat_data(smp_reg_off(r)) : 0;
        smp_user_attach(reg);
#ifdef PLAT_HOST
        if (!ok) {
            printf("the sample bank's windows overlap a store object (APP_STORE_MAP)\n");
            exit(2);
        }
#endif
    }
    smp_user_scan();                                /* (an empty or torn bank: no user samples) */
    d909_res_get = res_samples;                     /* the 909 cymbals' samples: the resource region (fm1.toml) */
    wt_res_get = res_wavetables;                    /* the wavetable engine's tables, from there too */
    presets_res_get = res_presets;                  /* the factory presets, from there too */
    project_load(project_last_slot());              /* the slot used last; defaults when nothing (or another format) is saved */
    presets_load();
    engine_init(&pats, proj_par);
    project_apply();
#ifndef PLAT_HOST
    if (!DEBUG_BUILD)                               /* a release: two cores, unless the second was given up */
        proj.one_core = (uint8_t)(plat_cpu2_barred() != 0);
    else if (plat_cpu2_barred() && !proj.one_core) {     /* it crashed (or was given up) with two cores: one from now on */
        proj.one_core = 1;
        project_save(proj_slot);                    /* written now, on one core, the project as it loaded;
                                                     * Setup > 2nd core turns it back on */
    }
    if (!proj.one_core && plat_cpu2_set(1) == 0)  /* the second core: at power-on, before the audio and the timers */
        engine_set_core2(plat_cpu2_run, plat_cpu2_wait);   /* (fm1-base's: a failure of it restarts the FM-1) */
#else
    engine_set_core2(plat_cpu2_run, plat_cpu2_wait);
#endif
}

void app_render(int32_t *lr, uint32_t n, uint32_t gain_q12)
{
    uint32_t t0 = render_t0(), pct, xr = plat_xruns();
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    int wl;
    work_begin();                                   /* (the simulator's count of the block's work: host.c) */
#endif
    engine_render(lr, n, gain_q12);
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    wl = work_end(n);
#endif
    pct = render_pct(t0, n);
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    if (wl >= 0)
        pct = (uint32_t)wl;
#endif
#ifdef PLAT_HOST
#ifdef PLAT_WEB
    pct = load_force >= 0 ? (uint32_t)load_force : 0u;   /* a browser's timing is not the FM-1's */
#else
    pct = load_force >= 0 ? (uint32_t)load_force : pct;
#endif
    xr += xrun_host;
#endif
    engine_load(pct, xr);                           /* the overload guard's input */
}

void app_panic(void)
{
    engine_transport(0);
    engine_panic();
}
void app_ui_init(void) { soundplant_faces_load(); ui_init(); }               /* boot; again after an update that did not happen, a restore */
#if FM1B_USB_HOST
/* the USB MIDI host (Setup's USB PORT): what changed, said; a session's end releases the notes its keys held (off
 * since 0.19, fm1.toml usb_host: its 3.8 KB of flash for the engines) */
static void usb_host_poll(void)
{
    static const char *const MSG[][2] = {{0, 0}, {"USB MIDI HOST", "plug in a powered hub"}, {"USB", "to a computer"},
                                         {"USB MIDI", "connected"}, {"NO USB MIDI", "on that device"},
                                         {"NOT SUPPORTED", "a low-speed device"}, {"USB MIDI", "lost"}};
    int m = plat_usb_host_msg();
    if (plat_usb_lost())
        for (int t = 0; t < NTRK; t++)
            engine_keys_off(t);
    if (m > USBH_MSG_NONE && m <= USBH_MSG_LOST) {
        if (m == USBH_MSG_NOMIDI || m == USBH_MSG_LOW || m == USBH_MSG_LOST)
            say_no(MSG[m][0], MSG[m][1]);
        else
            say(MSG[m][0], MSG[m][1]);
    }
}
#endif
void app_frame(void)
{
    plat_usb_audio_full(proj.usb_full != 0);        /* Setup's USB AUDIO: follows the knob, full, or stereo (full,
                                                     * the master alone) */
    eng_usb_stereo = proj.usb_full == 2;
#if FM1B_USB_HOST
    usb_host_poll();
#endif
#ifdef PLAT_HOST
    frame_begin();
#endif
    ui_frame();
#ifdef PLAT_HOST
    frame_end();
#endif
}
void app_input_only(void) { ui_input_only(); }
void app_say(const char *a, const char *b) { ui_say(a, b); }
void app_redraw(void) { ui_redraw(); }
int app_sysex(const uint8_t *p, uint32_t n) { return smp_frame(p, n); }

/* the name over the eight tracks' inks woven as threads, in the default theme (pages.c THEME_PRISM: the splash comes
 * before the project, so before the theme picked) */
void app_splash(void)
{
    const theme_t *t = &THEMES[THEME_DEFAULT];
    static const int8_t PX[8] = {0, 13, 18, 13, 0, -13, -18, -13};
    static const int8_t PY[8] = {-18, -13, 0, 13, 18, 13, 0, -13};
    soundplant_faces_load();
    lcd_fill(0, 0, 240, 240, t->bg);
    for (pic_begin(48, 144, t->bg); pic_next(); pic_send()) {
        int32_t w;
        /* SoundPlant 8-petal Night Garden bloom emblem in the 8 track inks */
        for (int i = 0; i < 8; i++)
            cv_round(120 + PX[i] - 6, 28 + PY[i] - 6, 12, 12, 6, t->ink[i]);
        cv_round(120 - 7, 28 - 7, 14, 14, 7, t->bg);
        cv_round(120 - 4, 28 - 4, 8, 8, 4, t->text);
        w = text_w(&FONT_L, "SoundPlant");
        cv_text((240 - w) / 2, 64, &FONT_L, "SoundPlant", t->text);
        for (int i = 0; i < 8; i++)
            cv_round(60 + i * 16, 102, 8, 4, 2, t->ink[i]);
        w = text_w(&FONT_S, "a pocket groovebox");
        cv_text((240 - w) / 2, 114, &FONT_S, "a pocket groovebox", t->dim);
    }
}

/* backup and restore over USB (fm1-base's backup.c): the slots and the presets as saved (SoundPlant saves when asked:
 * what is not saved stays so); no saving while a backup streams; a restore: everything from the flash again */
int app_backup_playing(void) { return seq.playing != 0; }
void app_backup_flush(void) {}
void app_backup_hold(int on) { store_held = (uint8_t)(on != 0); }
void app_backup_restored(void)
{
    memset(stored_known, 0, sizeof stored_known);  /* (what project.c knew of the flash is stale) */
    slot_known = 0;
    if (project_load(proj_slot) != 0)
        proj_slot = 0;
    presets_load();
    after_load();
    ui.dirty = 0;
}

#ifdef PLAT_HOST
#include "host.c"                                   /* the host simulator's part: SoundPlant's checks and commands */
#endif

/* the platform's own code after this (fm1-base's main_fm1.c) draws with its own fonts again */
#undef felucca_font_t
#undef FONT_XS
#undef FONT_S
#undef FONT_B
#undef FONT_M
#undef FONT_L
#undef cv_begin
#undef cv_line
#undef cv_text
#undef text_w
#undef draw_text_box
