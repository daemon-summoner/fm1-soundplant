/* SPDX-License-Identifier: MPL-2.0 */
/* The WAV export page's exports for the browser build (app/web.c includes this at its end, into emu_web.c's translation
 * unit): the page's worker (app/web/export) restores a backup, sends the sample bank as the backup page does (SoundPlant's
 * SysEx, F0 7D 46 4C: samples.c), opens a slot and plays its song or a scene to the end (render.c). */
#define WEB_EXPORT __attribute__((used, visibility("default")))

static uint8_t x_sx[1024];                       /* a SysEx frame from the page (F0 .. F7) */
WEB_EXPORT uint8_t *soundplant_x_buf(void) { return sim_img; }          /* a backup image goes straight where restore reads it */
WEB_EXPORT uint32_t soundplant_x_buf_max(void) { return sizeof sim_img; }
WEB_EXPORT int soundplant_x_restore(uint32_t n) { return n > sizeof sim_img ? 3 : sim_restore_image(n); }
WEB_EXPORT uint8_t *soundplant_x_sx_buf(void) { return x_sx; }
WEB_EXPORT int soundplant_x_sx(uint32_t n)             /* the frame in soundplant_x_sx_buf to the app, as USB hands it on */
{
    if (n < 2u || n > sizeof x_sx || x_sx[0] != 0xF0u || x_sx[n - 1u] != 0xF7u)
        return -1;
    return app_sysex(x_sx + 1, n - 2u);
}
WEB_EXPORT uint8_t *soundplant_x_out(void) { return hsx_out; }          /* the app's answers, F0 .. F7 frames */
WEB_EXPORT uint32_t soundplant_x_out_len(void) { return hsx_n; }
WEB_EXPORT void soundplant_x_out_clear(void) { hsx_n = hsx_lost = 0; }
WEB_EXPORT uint32_t soundplant_x_slot(int slot)        /* a slot's tempo_x10 | scenes << 16, 0 for an empty one */
{
    uint16_t tx;
    uint8_t ns;
    return project_slot_info(slot, &tx, &ns) ? (uint32_t)tx | (uint32_t)ns << 16 : 0u;
}
static void x_settle(void)                       /* a transport stopping or starting: let it land, then drop the
                                                  * audio made meanwhile (a render starts from its own first frame) */
{
    for (int k = 0; k < 1000 && (seq.playing || seq.req_stop || seq.req_start); k++)
        run_ms(1);
    ring_r = ring_w;
}
WEB_EXPORT int soundplant_x_open(int slot)             /* slot's song slots, -1 empty */
{
    int r = soundplant_render_open(slot);
    x_settle();
    return r;
}
WEB_EXPORT uint32_t soundplant_x_scenes(void) { return soundplant_render_scenes(); }
WEB_EXPORT int soundplant_x_start(int scene, int loops)   /* scene < 0: the song; its bars */
{
    x_settle();
    return soundplant_render_start(scene, loops);
}
WEB_EXPORT int soundplant_x_playing(void) { return soundplant_render_playing(); }
WEB_EXPORT void soundplant_x_solo(uint32_t mask) { synth_host_solo = (uint16_t)(mask ? mask : 0xFFFFu); }
WEB_EXPORT uint32_t soundplant_x_track_mask(int scene)
{
    uint32_t mask = 0u;
    for (int t = 0; t < NTRK; t++) {
        uint32_t pmask = 0u;
        if (scene >= 0 && scene < NSCENE)
            pmask |= 1u << (pats.scene[scene].pat[t] % NPATT);
        else if (pats.song.len > 0) {
            for (int k = 0; k < pats.song.len && k < NSONG; k++) {
                int sc = pats.song.slot[k].scene % NSCENE;
                pmask |= 1u << (pats.scene[sc].pat[t] % NPATT);
            }
        } else
            pmask = 0xFFu;
        for (int p = 0; p < NPATT && !(mask >> t & 1u); p++) {
            if (!(pmask >> p & 1u))
                continue;
            const tpat_t *tp = &pats.pat[t][p];
            for (int s = 0; s < tp->len && s < NSTEP; s++)
                if (!step_empty(&tp->st[s])) {
                    mask |= 1u << t;
                    break;
                }
        }
    }
    return mask ? mask : 0xFFu;
}

/* the presets page's level fit (app/web/presets/convert.js fitVolume, as tools/soundplant_presets.py level_fit): a preset as
 * saved (presets format fmt) in soundplant_x_pbuf, on track 2 (ui.c preset_apply_u), a two-octave chord at full velocity
 * (C3 E3 G3 C4 E4 G4, 1.2 s, then 0.5 s let go): the output's peak, a millionth of full scale; -1 not a preset */
static uint8_t x_pb[192];
WEB_EXPORT uint8_t *soundplant_x_pbuf(void) { return x_pb; }
static float x_drain(float pk)                   /* the ring's frames since the last look: their peak with pk */
{
    while (ring_r != ring_w) {
        const uint32_t i = (ring_r++ % RING) * 2u;
        const float l = ring[i] < 0.0f ? -ring[i] : ring[i], r = ring[i + 1] < 0.0f ? -ring[i + 1] : ring[i + 1];
        pk = l > pk ? l : pk;
        pk = r > pk ? r : pk;
    }
    return pk;
}
WEB_EXPORT int32_t soundplant_x_chord_peak(uint32_t fmt)
{
    static const uint8_t CH[6] = {48, 52, 55, 60, 64, 67};
    user_preset_t u;
    float pk = 0.0f;
    int k;
    if (user_preset_from(&u, x_pb, fmt))
        return -1;
    preset_apply_u(1, &u);
    for (k = 0; k < 300; k++) {
        run_ms(1);
        ring_r = ring_w;
    }
    for (k = 0; k < 6; k++)
        engine_key(1, CH[k], 1, 127);
    for (k = 0; k < 1200; k++) {
        run_ms(1);
        pk = x_drain(pk);
    }
    for (k = 0; k < 6; k++)
        engine_key(1, CH[k], 0, 0);
    for (k = 0; k < 500; k++) {
        run_ms(1);
        pk = x_drain(pk);
    }
    return (int32_t)(pk * 1000000.0f);
}
