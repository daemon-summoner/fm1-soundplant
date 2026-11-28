<p align="center">
  <img src="docs/img/readme-hero.svg" width="830" alt="SoundPlant, firmware for the M-VAVE FM-1. Eight plants in the track colours grow along a string under the name. A pluck runs along the string as a pulse, sways each plant as it passes and comes back upside down from the far end.">
</p>

<div align="center">

SoundPlant is a fork of LOOM-8 by Charles Vestal (https://github.com/charlesvestal/fm1-loom)

</div>

<p align="center">
  <a href="docs/MANUAL.md"><img src="docs/img/readme-button-manual.svg" height="52" alt="Read the manual"></a>
  <a href="https://daemon-summoner.github.io/fm1-soundplant/emu/"><img src="docs/img/readme-button-browser.svg" height="52" alt="Try it in your browser"></a>
  <a href="https://daemon-summoner.github.io/fm1-soundplant/install/"><img src="docs/img/readme-button-install.svg" height="52" alt="Install"></a>
  <a href="https://github.com/daemon-summoner/fm1-soundplant/releases"><img src="docs/img/readme-button-releases.svg" height="52" alt="Releases"></a>
</p>

SoundPlant turns the M-VAVE FM-1 into a pocket groovebox: eight instrument tracks, each in its own colour, on fourteen
engines and 169 factory presets (and 64 of your own), with a 64-step sequencer, a conductor that moves the song
through a progression, scenes and a song, and MIDI over USB, Bluetooth and the TRS jack. It is built on
[fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp),
from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments), with X0X's sequencer
discipline and Polly's menu paradigm.

## See it run

<table>
  <tr>
    <td valign="middle" width="360">
      <img src="docs/img/readme-demo.png" width="340" alt="The FM-1's screen running SoundPlant: a kick pattern plays on the Steps page, then the Character, Envelope and Engine pages go by.">
    </td>
    <td valign="middle">
      <b>The real firmware, on its own screen.</b><br>
      This clip is captured from the host build of the firmware, not mocked up. A kick pattern plays under the
      playhead on the Steps page, then the Character, Envelope and Engine pages go by.<br><br>
      No FM-1 at hand? <a href="https://daemon-summoner.github.io/fm1-soundplant/emu/">Try it in your browser</a>,
      or read the <a href="docs/MANUAL.md">manual</a>: a ten-minute quick start, every page and gesture, and
      screenshots.
    </td>
  </tr>
</table>

<p align="center">
  <img src="docs/img/readme-meters.svg" width="830" alt="Eight level meters in the eight track colours, moving to a beat. Each bar rides a spring and each peak cap falls under gravity.">
</p>

## Sound you can see

<p align="center">
  <img src="docs/img/readme-scope.svg" width="830" alt="An oscilloscope drawing eight factory samples one after another, a 909 kick, a piano, a snare and more, with each sample's spectrum as bars below the trace.">
</p>

An oscilloscope on the factory samples. A beam sweeps each waveform across the screen and the trace fades behind it
like phosphor, and under it the sample's spectrum rises as bars on a log frequency scale. Every waveform is read from a
real WAV file in `app/samples/`, starting at a rising zero crossing, which is what a scope's trigger does to hold a
steady tone still. The FM-1's own scope trace starts there too.

## What is in it

<table>
  <tr>
    <td valign="top" width="33%">
      <img src="docs/img/readme-card-tracks.svg" width="240" alt="Eight tracks"><br>
      Eight instrument tracks, each in its own colour, with 169 factory presets to start from and 64 places for your own.
    </td>
    <td valign="top" width="33%">
      <img src="docs/img/readme-card-engines.svg" width="240" alt="Fourteen engines"><br>
      Nine synths (knit, rayon, jacquard, bellows, cane, voile, lace, tartan and acid, a TB-303), a sample player, a
      break slicer, a grain cloud, a drum kit, and MIDI out to drive another synth.
    </td>
    <td valign="top" width="33%">
      <img src="docs/img/readme-card-sequencer.svg" width="240" alt="64-step sequencer"><br>
      Up to 64 steps, with step tricks and parameter locks.
    </td>
  </tr>
  <tr>
    <td valign="top">
      <img src="docs/img/readme-card-players.svg" width="240" alt="Players"><br>
      Arp, strum and hold.
    </td>
    <td valign="top">
      <img src="docs/img/readme-card-weave.svg" width="240" alt="Weave"><br>
      Crosses two patterns: bar by bar, step by step, or one's rhythm with the other's notes.
    </td>
    <td valign="top">
      <img src="docs/img/readme-card-throws.svg" width="240" alt="Throws"><br>
      Momentary effects, thrown in while the pattern plays.
    </td>
  </tr>
  <tr>
    <td valign="top">
      <img src="docs/img/readme-card-conductor.svg" width="240" alt="Conductor"><br>
      A track that moves the song through a progression.
    </td>
    <td valign="top">
      <img src="docs/img/readme-card-effects.svg" width="240" alt="Effects and mixer"><br>
      Two send-effect tracks (the reverb has lush, lush S and the PlayStation's reverbs among its modes), a mixer with EQ, and a
      compressor on the master.
    </td>
    <td valign="top">
      <img src="docs/img/readme-card-song.svg" width="240" alt="Scenes and song"><br>
      Scenes, and a song to put them in order.
    </td>
  </tr>
  <tr>
    <td valign="top">
      <img src="docs/img/readme-card-midi.svg" width="240" alt="MIDI"><br>
      MIDI over USB, Bluetooth and the TRS jack.
    </td>
    <td valign="top">
      <img src="docs/img/readme-card-backup.svg" width="240" alt="Backup and presets"><br>
      Your projects and presets can be backed up to a computer and put back (the site's
      <a href="https://daemon-summoner.github.io/fm1-soundplant/backup/">Backup page</a>), and edited there
      (the <a href="https://daemon-summoner.github.io/fm1-soundplant/project/">Project page</a>). Preset packs, and
      Juno-106 or Prophet-5 banks of your own turned into knit sounds, go onto the FM-1 from the
      <a href="https://daemon-summoner.github.io/fm1-soundplant/presets/">Presets page</a>.
    </td>
    <td valign="top">
      <img src="docs/img/readme-card-samples.svg" width="240" alt="Your samples"><br>
      Your own samples and wavetables (Serum or Vital WAVs, for jacquard) load on the
      <a href="https://daemon-summoner.github.io/fm1-soundplant/samples/">Samples page</a>, or with
      <code>tools/soundplant_samples.py</code> (see the manual).
    </td>
  </tr>
</table>

## The physics inside

The sounds on the FM-1 are made of a few old ideas from physics. These four pictures show them, each in slow motion
and each drawn from its equations.

<table>
  <tr>
    <td valign="top" width="50%">
      <img src="docs/img/readme-physics-string.svg" width="410" alt="A plucked string fixed at both ends, and below it its first four standing waves, each with a different frequency and speed of decay.">
      <br>
      <b>A plucked string.</b> It is four standing waves added up. Each one swings at a whole multiple of the lowest
      pitch, holds still at its nodes, and fades n squared times faster than the lowest, so the high ones go first.
    </td>
    <td valign="top" width="50%">
      <img src="docs/img/readme-physics-resonance.svg" width="410" alt="A resonant low-pass filter with a sweeping cutoff: the frequencies it passes as a moving hump, and below it the ringing it makes after one tap.">
      <br>
      <b>A filter that rings.</b> A resonant low-pass lets the low frequencies through and lifts a hump at the cutoff.
      After one tap it rings at that frequency and dies away, and a higher cutoff rings faster. The acid's cutoff and
      reso knobs do this.
    </td>
  </tr>
  <tr>
    <td valign="top">
      <img src="docs/img/readme-physics-springs.svg" width="410" alt="Two masses on springs of the same stiffness: one critically damped that slides to its target, one under-damped that overshoots and rings, each with a trace of its height.">
      <br>
      <b>Two springs.</b> The same pull, two amounts of damping. The critically damped one slides to its target and
      never crosses it, as every glide on the screen does. The under-damped one overshoots and rings, like the strings
      beside a knob.
    </td>
    <td valign="top">
      <img src="docs/img/readme-physics-fm.svg" width="410" alt="Frequency modulation drawn as wheels riding one another, with the sidebands as bars beside them as the modulation index sweeps.">
      <br>
      <b>Circle on a circle.</b> In frequency modulation each sideband is a wheel that rides the last one, turning at a
      whole multiple of the modulator's rate. The tip always lands on the carrier's circle, and the size of each wheel is
      the strength of that sideband.
    </td>
  </tr>
</table>

## Screens

Real screens from the manual, one per kind of page.

<table>
  <tr>
    <td align="center" valign="top" width="25%">
      <img src="docs/img/screen-beat-playing.png" width="190" alt="The Steps page with a pattern playing"><br>
      <sub>Steps, playing</sub>
    </td>
    <td align="center" valign="top" width="25%">
      <img src="docs/img/screen-engine.png" width="190" alt="The Engine page showing the knit synth"><br>
      <sub>Engine: knit</sub>
    </td>
    <td align="center" valign="top" width="25%">
      <img src="docs/img/screen-fx1.png" width="190" alt="The FX I page showing the delay"><br>
      <sub>FX I: delay</sub>
    </td>
    <td align="center" valign="top" width="25%">
      <img src="docs/img/screen-arrange.png" width="190" alt="The Arrange page showing scene 2"><br>
      <sub>Arrange: scene 2</sub>
    </td>
  </tr>
</table>

## The garden

Both the FM-1 and the browser emulator can draw a song as a night garden: a plant for each of the eight tracks, in the
track's colour. A hit rings its plant, a mute wilts it, and the patterns seed the garden, so every song grows its own.
It only draws and listens. It never changes the sound.

**On the FM-1,** press HOME, then turn SELECT twice. Knob 1 sets how often the picture glitches and knob 2 plants
another garden. These nine moments are the host build of the firmware playing the three songs built into it, which
LOAD PROJECT, on GLO's SEL list, lists as Demo: Deep house, Demo: Synthwave and Demo: Afterglow. Each is the Garden page's picture and
nothing else.

<table>
  <tr>
    <td align="center" valign="top" width="33%">
      <img src="docs/img/screen-garden-house.png" width="270" alt="The Garden page during Deep house: a night sky with a crescent moon over a row of plants in the eight track colours"><br>
      <sub>Deep house, a minute in</sub>
    </td>
    <td align="center" valign="top" width="33%">
      <img src="docs/img/screen-garden-synth.png" width="270" alt="The Garden page during Synthwave, under a full moon, with a large green bloom in the middle"><br>
      <sub>Synthwave, a minute and three quarters in</sub>
    </td>
    <td align="center" valign="top" width="33%">
      <img src="docs/img/screen-garden-after.png" width="270" alt="The Garden page two minutes into Afterglow, with the plants in bloom and glowing"><br>
      <sub>Afterglow, two minutes in</sub>
    </td>
  </tr>
  <tr>
    <td align="center" valign="top" width="33%">
      <img src="docs/img/screen-garden-waking.png" width="270" alt="The Garden page in the first bars of Afterglow, most plants small and closed"><br>
      <sub>Afterglow, first bars: most of the garden asleep</sub>
    </td>
    <td align="center" valign="top" width="33%">
      <img src="docs/img/screen-garden-seed.png" width="270" alt="The Garden page in Afterglow with the seed at 37, a different arrangement of the same eight plants"><br>
      <sub>Afterglow again, seed 37: another garden</sub>
    </td>
    <td align="center" valign="top" width="33%">
      <img src="docs/img/screen-garden-muted.png" width="270" alt="The Garden page with four of the eight tracks muted: their plants are grey and drooping, the other four stand"><br>
      <sub>Deep house, four tracks muted</sub>
    </td>
  </tr>
  <tr>
    <td align="center" valign="top" width="33%">
      <img src="docs/img/screen-garden-tear.png" width="270" alt="The Garden page during a tear glitch: bands of the picture slide sideways with red, green and blue edges"><br>
      <sub>Glitch: a tear</sub>
    </td>
    <td align="center" valign="top" width="33%">
      <img src="docs/img/screen-garden-blocky.png" width="270" alt="The Garden page during a blocky-blur glitch: the whole picture shown as coarse squares"><br>
      <sub>Glitch: a blocky blur</sub>
    </td>
    <td align="center" valign="top" width="33%">
      <img src="docs/img/screen-garden-fold.png" width="270" alt="The Garden page during a fold glitch: the picture is mirrored about its middle, with two moons"><br>
      <sub>Glitch: a fold</sub>
    </td>
  </tr>
</table>

**In the browser,** switch the [emulator](https://daemon-summoner.github.io/fm1-soundplant/emu/) on and press the Garden button under its panel. The garden fills the window and the FM-1 docks in
the corner, still playable. Calm, Trippy and Wild set how far the camera moves and how often it glitches, and the sky and
the ground move through five night looks as the song goes on.

<table>
  <tr>
    <td align="center" valign="top" width="50%">
      <img src="docs/img/garden-web-trippy.jpg" width="410" alt="The browser's Night Garden during Deep house: glowing flowers on tall stems over a grassy pond, with curtains of light behind them and the FM-1 docked in the corner"><br>
      <sub>Trippy, the default: the FM-1 stays docked in the corner and playable</sub>
    </td>
    <td align="center" valign="top" width="50%">
      <img src="docs/img/garden-web-calm.jpg" width="410" alt="The Night Garden in its Calm look: a few flowers over a green field under a teal sky"><br>
      <sub>Calm: the camera barely moves</sub>
    </td>
  </tr>
  <tr>
    <td align="center" valign="top" width="50%">
      <img src="docs/img/garden-web-later.jpg" width="410" alt="The Night Garden later in the same song: big rings of light and glowing flowers in a blue-violet night"><br>
      <sub>The same song, later: the sky and the ground have changed</sub>
    </td>
    <td align="center" valign="top" width="50%">
      <img src="docs/img/garden-web-wild.jpg" width="410" alt="The Night Garden in its Wild look: the camera in among glowing flowers"><br>
      <sub>Wild: the camera moves most and glitches most</sub>
    </td>
  </tr>
  <tr>
    <td align="center" valign="top" width="50%">
      <img src="docs/img/garden-web-toolbar.jpg" width="410" alt="The Night Garden in Wild with its toolbar showing: Calm, Trippy and Wild, Regrow, Panel, Screen and Full screen, and Close"><br>
      <sub>The toolbar: intensity, Regrow, the panel and the screen, full screen</sub>
    </td>
    <td align="center" valign="top" width="50%">
      <img src="docs/img/garden-web-screen.jpg" width="410" alt="The Night Garden during Afterglow with the FM-1's own screen popped out above the panel, showing the firmware's Garden page"><br>
      <sub>Afterglow, with Screen: large: the FM-1's own Garden beside the browser's</sub>
    </td>
  </tr>
</table>

<p align="center">
  <img src="docs/img/readme-rule.svg" width="830" alt="">
</p>

## Install

- **Install it** (Chrome or Edge, with the FM-1 plugged in): <https://daemon-summoner.github.io/fm1-soundplant/install/>
- **Download the firmware file**: [releases](https://github.com/daemon-summoner/fm1-soundplant/releases)
- **Try it in your browser** (no FM-1 needed): <https://daemon-summoner.github.io/fm1-soundplant/emu/>
- **Read the manual**: [docs/MANUAL.md](docs/MANUAL.md), with a ten-minute quick start, every page and gesture, and screenshots

Installing is at your own risk, though it's hard to get stuck: the web installer can put M-VAVE's
firmware back, and an FM-1 that keeps crashing starts in a safe mode.

The design is in `docs/superpowers/specs/2026-10-15-xy1-design.md`.

## Building and testing

SoundPlant is an app (`app/`) on fm1-base, a git submodule (`base/`): clone with `--recursive`. See `BUILDING.md`.
`tests/run_tests.sh` runs everything on the host, silently (the audio goes to WAV files). `LICENSING.md` says
where the code comes from. SoundPlant is GPL-3.0-only as a whole (`COPYING`), for its acid engine and 909 models; most of its files are
MPL-2.0 (`LICENSE`), each on its own.

## Credits

<details>
<summary>Who made what SoundPlant is built on</summary>

<br>

The platform: fm1-base and felucca-bsp (MPL-2.0), from Felucca by Leo Kuroshita (Hügelton Instruments), with his
permission (felucca-bsp#4). cane and voile: Mutable Instruments Braids by Emilie Gillet (MIT). acid: X0X's 303, from Open303 by Robin Schmidt (MIT), with jc303's Devilfish ranges by midilab (GPL-3.0) and dm-Rat's RAT drive by Dave Mollen (GPL-3.0). The reverb's PlayStation modes: PSXVerb (MIT); lush and lush S after Jon Dattorro's plate (the same design as Mutable Instruments' Clouds and Rings reverbs); shimmer after Chordism. The x drums: after MACHINEDRUM by Omodaka9375 (MIT); sophie: Sophie by Matt Estela (MIT); clang: digisophie (MIT). The factory breaks: free loops by u/FCTRYBEATS,
with their permission; the plate reverb and the 909 kick, snare and clap: 9W9 by athousanddetails, under MPL-2.0 with his permission; the 909 kit models: 9W9's circuits by athousanddetails (GPL-3.0); the acid engine's and the 909 sampler's speed-ups: Optimist (GPL-3.0); the 909 hat: ER-99's sample by Matthew Cieplak, through 9W9 (GPL-3.0, in the sound bank only); the 909 cymbals (hat, open hat, ride, crash): ER-99's samples by Matthew Cieplak, through 9W9, played by 9W9's sampler (GPL-3.0, in the resource region beside the firmware); the singing bowl (tulle's texture): hollandm on Freesound (CC0); the recorded instruments: Versilian Studios Chamber
Orchestra 2 Community Edition (CC0). The fonts: Barlow and Terminus (SIL OFL 1.1). The second core's lessons: Melodee (keremimo) and Jangada (zednaked).
Bluetooth MIDI and Bluetooth audio: Optimist's own stack by Henri David (MPL-2.0, in fm1-base), with Android's SBC
encoder (Apache-2.0) and micro-ecc by Kenneth MacKay (BSD-2-Clause); the radio's start-up tables and calibration
after JieLi's AC79 SDK (Apache-2.0).
The idea of a browser emulator: Groove OS.

</details>

SoundPlant's way of working owes a great deal to teenage engineering's OP-XY; SoundPlant is not affiliated with
teenage engineering.

<details>
<summary>How this page is made</summary>

<br>

The art on this page is generated, not drawn. `tools/make_readme_art.py` (Python standard library, plus Pillow for the
demo clip) writes `docs/img/readme-*`, and every motion in it comes from a small physics simulation that the script
samples into SVG animation keyframes. The plants are cantilever beams with two bending modes, standing on a string
that is plucked: the pluck is a pulse that runs along it, sways each plant as it passes and comes back upside down from
the fixed end, because a pulse and its mirror image add to zero there; the letters drop under gravity and squash on each
impact; the meters ride damped springs, their peak caps falling under gravity; the knobs and buttons use the same
critically damped spring as the firmware's screen. The rule above the install section is a string drawn as its first
eight standing waves.

The scope reads the factory WAV files with Python's `wave` module and draws them from a rising zero crossing, with their
spectra from a Hann-windowed discrete Fourier transform written in the script. The four physics pictures are closed
forms: a string's standing waves and their sum, a resonant low-pass's response and its ring, a critically damped and an
under-damped spring, and frequency modulation as wheels whose sizes are Bessel functions. The text is outlined glyph
paths from the Barlow fonts in `base/assets/fonts/`, so nothing is loaded from outside, and there is no script in any
of it.

Regenerate with `python3 tools/make_readme_art.py`. The demo clip is built from the frames of a host-simulator run
(`python3 tools/make_readme_art.py --demo FRAMES_DIR`, 184 PNGs named `f000.png` on). `tests/host/readme_test.py`
checks that the committed art is what the script writes, and that the links and the one credit to the name SoundPlant
was forked from are in order.

</details>
