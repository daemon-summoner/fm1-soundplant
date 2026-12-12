# SoundPlant manual

SoundPlant turns your M-VAVE FM-1 into an OP-XY-inspired generative pocket groovebox: eight tracks of sound on a 256-step grid.

SoundPlant has three engines. **Flora** is the synth on every melodic track. It has six sound sources (analog and 303, wavetable, 2-op FM, chord, modal, and sample with slice and grain), a second generator, a sub oscillator, a wavefolder and seven filter models. **Kit** is an 11-key drumline, and **MIDI** plays outside gear. Write patterns of up to 256 steps and give each step its own tricks and knob settings. Let the conductor lead the band through a chord progression, throw in effects and glitches as it plays, and weave two patterns into a third. Then mix it all and arrange your scenes into a song.

Next to the sequencer, SoundPlant 2.1 is a **9-Genre Algorithmic Beat Machine** and **6-stage Roguelike Incremental RPG**. Every track has a generator (seed, turing, euclid or contour) with a timbre motion of its own, the Chord Studio plays whole chord progressions from the keys, and the Garden combines a live Beat Machine deck (ENERGY, POCKET, CHORDS and BLOOM knobs + instant mute/roll/lock/fill/swap/break keys) with a pixel-art roguelike incremental RPG. It can load 9 genre templates (Full Template or Groove-Only), roll variations, grow a four-scene song, and keep your last eight generations so you can rewind anytime.

SoundPlant is made for instant inspiration and deep control. Generate a full evolving scene or a four-scene song in one press, perform it live from the Garden, go back to an earlier generation when lightning strikes, freeze your favorites into editable patterns, and polish them with locks, Weave, Throws, the Glitch Lab and the two send effects.

- [Quick start](#quick-start)
- [Cheat sheet](#cheat-sheet)
- [Getting around](#getting-around)
- [Steps](#steps)
- [Recording](#recording)
- [Sounds](#sounds)
- [Effects](#effects)
- [Players](#players)
- [Generators](#generators)
- [Chord Studio](#chord-studio)
- [Arrange, scenes and the song](#arrange-scenes-and-the-song)
- [The Garden Perform Desk](#the-garden-perform-desk-generative-suite)
- [The aux tracks](#the-aux-tracks)
- [Glitch Lab](#glitch-lab)
- [Mix and master](#mix-and-master)
- [Saving](#saving)
- [Export a song](#export-a-song)
- [In the browser](#in-the-browser)
- [Page by page](#page-by-page)
- [Questions](#questions)
- [Troubleshooting](#troubleshooting)
- [Screen reader](#screen-reader)

## Quick start

This quick start takes you from a blank project to a jam in ten minutes. Count the white keys 1 to 16 from the left, and the black
keys 1 to 11.

1. **A beat.** Turn **ALGORITHM** until the tag line says T1 kit, and press **SEQ**. Press black key 1 for the
   kick, then press white keys 1, 5, 9 and 13. Press black key 2 for the snare, then white keys 5 and 13. Press
   black key 3 for the hat, then every other white key. Press **PLAY**.

   <img src="img/screen-beat-playing.png" width="240" alt="Steps on T1 kit, playing: kick on 1, 5, 9 and 13, snare on 5 and 13, hats between; a tick for every sound on a step, the playhead lit" title="The beat playing">
2. **A bass line.** Turn **ALGORITHM** to T2, which plays the bass. Hold **SEQ** and play a low note. While you hold **SEQ**,
   the keys play like a keyboard, and SoundPlant remembers the note you played. Let go and press white keys 1, 4, 7
   and 11 to put it on those steps. Hold **SEQ** again, play another note, let go and press white key 14. Or tap
   **REC** and play the notes one after another, and each one lands on the next step. Press **EDIT** and turn
   **KNOB 1** while it plays to hear the shape change.

   <img src="img/screen-seq-held.png" width="240" alt="Steps on T2 with SEQ held: the keys play notes, and the line above the grid says the notes a step will write" title="SEQ held on Steps"> <img src="img/screen-step-record2.png" width="240" alt="Step record on T2: the red cursor on the next step after the notes written so far; the footer says KEYS write, OCT skip or back, REC+OCT clear, REC done" title="Step record">
3. **Tricks.** Still on T2, hold white key 7 and press **ARP**. Turn **KNOB 1** to ratchet and **KNOB 2** to 3,
   and step 7 plays three hits. Let go. Now hold white key 14, press **ARP**, turn **KNOB 1** to jump and **KNOB 2**
   to "fwd or back", and the pattern starts to wander. Last, hold white key 1, press **ARP** and turn **KNOB 1** to
   cycle step, so step 1 only plays every other time around.

   <img src="img/screen-trick.png" width="240" alt="Step 7 held with ARP: ratchet 3 on the step; the knob strip shows its two trick slots and their values" title="A trick on step 7">
4. **A chord track.** Turn **ALGORITHM** to T3. Press **EDIT** and turn **PRESETS** until you find a pad you
   like. Press **SEQ**, then hold **SEQ** and three keys together. Let go and press white key 1 to put the chord
   there. To make it last half the bar, hold white key 1 and press white key 8. A line under the cells shows how
   far it reaches. Now hold **SEQ** and three keys a little higher, let go and press white key 9. Each cell shows
   the name of its chord.

   <img src="img/screen-chords.png" width="240" alt="Steps on T3: a C chord on step 1 and a D minor on step 9, each named in its cell, with a bar under the steps they last" title="Two chords">
5. **The conductor.** Turn **ALGORITHM** to COND and press **EDIT** to open the conductor. It sets the key for
   every melodic track and starts in C major. While the pattern plays, play an F, then a G, then a C, and the
   whole band follows you, in key. The lit key is the root of the chord that's sounding now, so you can see where
   the progression is. The same note in other octaves glows dimmer.

   To write a progression, press **SEQ** and turn **KNOB 3** to 4, so each step lasts a beat. Hold **SEQ** and play a chord, then let go and press a step. Do the same for
   each chord. Four steps make one bar. To let T3's chords lead instead, press **EDIT**, turn **SELECT** to
   Follow and press black key 3.

   You can also have a track play the notes of the chord. On that track, press **SEL** and set FOLLOWS CONDUCTOR
   to **harmony**, and each note moves to the nearest note in the chord. With **degree**, each note's place in
   the scale decides which note of the chord it plays instead.

   <img src="img/screen-conductor.png" width="240" alt="The conductor&#x27;s Engine page: C major, degree 0, the tracks that follow lit; knobs key, scale, keys to, snap" title="The conductor"> <img src="img/screen-conductor-follow.png" width="240" alt="The conductor&#x27;s Follow page: chords from T3, its box in its color among the tracks that follow; T3&#x27;s notes set the chord" title="Chords from a track">
6. **Throws.** Press **FX** and turn **SELECT** all the way to the Throws page. Hold a key in the lower octave to throw
   an effect on the drums. F3 mutes them, G3 stutters them, A3 repeats, B3 echoes, C4 builds, D4 plays four on
   the floor and E4 jumbles them. The upper octave does the same to the melodic tracks. Let go and the pattern
   comes back.

   <img src="img/screen-throws.png" width="240" alt="The throws&#x27; page: the two octaves of the keyboard, drums below and melodic above, with the effect held lit" title="Throws">
7. **A scene.** Press **HOME**. White key 1 is the scene you're playing. Press white key 2 to copy it into a new
   scene. Now change something. Mute the drums with black key 1, or go to T2's Steps and turn **KNOB 1** to P2 for
   a new pattern. Press white keys 1 and 2 to switch between your scenes. While it plays, the new scene waits for
   the next bar. Press its key again to switch right away.

   <img src="img/screen-arrange.png" width="240" alt="Arrange: each track&#x27;s pattern with its playhead, scene 2 playing; knobs tempo, groove, amount, the track's pattern" title="Arrange">
8. **Save.** Press **SAVE**.

Next, hold a step to see its velocity, length, chance and pitch. Hold a step and press
**EDIT** to lock a knob on it. Press **ARP** on T2 and turn **KNOB 1** to arp. Press **GLO**, turn **SELECT** to
Master out and turn **KNOB 4** to make the mix pump while it plays. To find out what a button does, hold it for a
second.

To hear a finished song first, press **GLO**, press **SEL**, pick LOAD PROJECT and turn **ALGORITHM** past Project 3 to a
Demo. It plays from the FM-1 itself and leaves your three projects alone (see Saving).

## Cheat sheet

### The words

- A **track** (T1 to T8) is one sound and its patterns. After T8 come the aux tracks: COND for the conductor,
  THROW for the throws, WEAVE, MOD for the lanes, and FX I and FX II.
- A **pattern** (P1 to P8) holds a track's steps, up to 256 of them in 16 bars. Each track has eight patterns. All the patterns in a project share room for 320 bars of steps, so long patterns take room from the others. When the room is full, the screen says NO ROOM.
- A **step** is one cell of a pattern. It holds up to four notes, two tricks, a chance and parameter locks. On a
  drum track, it can hold any of the eleven sounds.
- A **trick** is something a step does as it plays, such as pulse, hold, ratchet, flam or jump. There are fifteen,
  and a step can have two. To give a step a trick, hold it and press **ARP**.
- A **lock** is a knob value that a step sets as it plays.
- A **lane** moves one knob over many bars on the MOD track. You give it a value on the steps you choose, and it
  moves from one value to the next along a shape (ramp, slow start, slow end or smooth), or jumps straight to it.
- A **scene** (S1 to S32) sets which pattern each track plays, the mutes and the conductor's key. The mutes
  include a kit's single sounds.
- A **song** is a chain of scenes, each played for a number of bars.
- An **engine** is the way a track makes its sound. There are three: **Flora**, the synth, which has six sources
  (analog, wavetable, fm, chord, modal and sample), the **kit** drumline, and **midi** for outside gear.
- A **preset** is a sound to load. **216** studio Flora presets come with SoundPlant, alongside **25** built-in drum kits, 64 user presets and 8 user kits.
- A **player** sets what the keys do on a track: arp, strum, hold or random.
- The **conductor** is an aux track that sets the key, scale and chords for the other tracks. It plays its own
  chords, or takes them from a track's notes.
- SoundPlant has eighteen **effects**, from drive to reverb, all in one list. Each track has two of them, in Insert 1
  and Insert 2. FX I and FX II are the send effects, and Master FX is on the whole mix.
- A **throw** is a momentary effect on the drums or the melodic tracks. To play one, hold a key on FX's Throws page.
- To **weave** is to cross one pattern with another as they play. They take turns by bars or steps, or one plays
  its rhythm with the other's notes. Set it up on the track's ARP pages, and play it on the WEAVE track.
- A **groove** is a feel for timing and velocity. Choose the type for the project, and set how much each track gets.
- **Pump** makes everything but the drums duck on each kick and swell back. Set it on Master out. A track's pump
  LFO does the same to just that track.

### How do I…

Count the white keys 1 to 16 from the left, and the black keys 1 to 11. "Hold **HOME** and press…" means keep
**HOME** down while you press the next thing.

| How do I… | Do this |
| --- | --- |
| choose a track | Turn **ALGORITHM** on any page. |
| write a beat | Press **SEQ**. On a drum track, press black key 1 for the kick, then press white keys 1, 5, 9 and 13. Black key 2 is the snare. <!-- hint: press SEQ; black 1; white 1,5,9,13 --> |
| write a note | On Steps, hold **SEQ** and play the note. Let go and press a white key to put the note on that step. <!-- hint: hold SEQ; white 3 --> |
| write a chord | On Steps, hold **SEQ** and hold the notes together. Let go and press a step. <!-- hint: hold SEQ; white 3,5,7 --> |
| choose a drum sound | On a drum track's Steps page or its **EDIT** pages, press the sound's black key. You hear it, while it plays too. To choose it without hearing it, hold **SEQ** and press the black key. <!-- hint: press SEQ; black 1 --> |
| see a step | On Steps, hold its white key. The knobs show its velocity, length, chance and pitch. <!-- hint: white 5 --> |
| make a note longer | Hold its step and press a later white key. A bar under the cells shows how far a note reaches. <!-- hint: white 1,5 --> |
| nudge a step | Hold its step and press **OCT−** or **OCT+**. <!-- hint: press OCT−, OCT+; white 5 --> |
| copy and paste | On Steps, press **SEL** and choose COPY PATTERN or COPY BAR. Go to where you want it, press **SEL** and choose PASTE. To paste just the locks, turn **ALGORITHM** to "locks only" on the PASTE row. To copy one step, hold it, press **SEL** and choose COPY STEP. Then hold another step, press **SEL** and choose PASTE STEP. |
| make a pattern twice as long | On Steps, press **SEL** and choose DOUBLE PATTERN. The pattern now holds two copies of itself, so you can vary the second half. |
| change a step's note | Hold its step and turn **KNOB 4**. On a drum step, this plays its hits higher or lower. <!-- hint: turn KNOB 4; white 5 --> |
| put a second sound on a drum step | Hold the step and press the sound's black key. <!-- hint: black 2; white 5 --> |
| take one note off a step | Hold the step, press **SEL**, choose the note and press **SEL**. <!-- hint: press SEL; white 5 --> |
| change a step's chord | Hold the step and tap **SEQ**, then play the chord. You can let go of the step. Tap **SEQ** again when you're done. <!-- hint: press SEQ; white 5 --> |
| add a trick | Hold the step and press **ARP**. Turn **KNOB 1** to choose the first trick (pulse, hold, ratchet, velocity, ramp up, ramp down, random, glide, bend, tonality, jump, cycle lock, cycle trick, cycle step, flam), and turn **KNOB 2** to set its value. Use **KNOB 3** and **KNOB 4** the same way for the second trick. Turn a trick back to "-" to remove it. <!-- hint: press ARP; turn KNOB 1, KNOB 2; white 5 --> |
| set a cycle's pattern | Keep turning its value past "random". The same cycles come around again, first set to "not on the last pass" and then to "only the first". |
| give a step a chance | Hold the step and turn **KNOB 3**. Keep turning past 99 % for the A:B cycles, then FILL, LAST and NOT FILL. <!-- hint: turn KNOB 3; white 5 --> |
| give one drum sound a chance or a trick | On a drum track, each sound on a step has its own chance and tricks. Hold the step and turn **PRESETS** until the header names the sound, then turn **KNOB 3** or press **ARP**. The step's other sounds keep theirs. <!-- hint: turn PRESETS, KNOB 3; white 5 --> |
| lock a knob on a step | Hold the step, press **EDIT**, **ENV**, **FX** or **LFO**, and turn a knob. To clear a lock, hold **SEL** and turn that knob. The step's **SEL** list also has CLEAR LOCKS. <!-- hint: press EDIT; turn KNOB 1; white 5 --> |
| open a filter over 32 bars | Turn **ALGORITHM** to MOD and press **SEQ**. Turn **KNOB 1** to P1 so the scene plays it. Press **SEL**, choose the track, page and knob (here T2, Filter, cutoff), then choose ADD LANE. Turn **KNOB 3** to 16 so each step lasts a bar, and turn **KNOB 2** to 32. Tap step 1. Then press **OCT+** to see step 29's bar, hold step 29 and turn **KNOB 4** up. For details, see [The MOD track](#the-mod-track). <!-- hint: turn ALGORITHM, KNOB 4; press SEQ, SEL; white 1 --> |
| move a knob on the MOD track by turning it | First choose a MOD pattern with **KNOB 1**. Then, on the MOD track's Lanes page, press **SEL** and choose LEARN. Turn the knob you want, on any page. It becomes a new lane, and the Lanes page comes back. |
| clear a knob's automation | Hold **SEL** and turn the knob. This clears its motion and locks in the pattern. If you hold steps first, it clears only theirs. <!-- hint: hold SEL; turn KNOB 1 --> |
| stop every sound at once | Hold **SEL** and press **PLAY**. Every note and drum sound stops within a few milliseconds, even a long sample still ringing out. The song keeps playing, and the effects' echoes fade on their own. ALL NOTES OFF on Arrange's **SEL** list does the same. <!-- hint: hold SEL; press PLAY --> |
| see the next bar | On Steps, press **OCT+**. While you hold **SEQ**, you can try notes before you write them. The keys play at the octave set by **OCT** on the sound pages, and turning **PRESETS** changes the track's sound. <!-- hint: press OCT+ --> |
| move a whole pattern an octave | On Steps, hold **SEQ** and press **OCT−** or **OCT+**. Hold **HOME** and press **REC** to undo it. <!-- hint: hold SEQ; press OCT+ --> |
| transpose a pattern, or rotate it | On Steps, press **SEL** and choose SHIFT NOTES (semitones) or ROTATE (steps). Turn **ALGORITHM** to set how far, such as +4 or L2, and press **SEL**. |
| spread hits evenly over a pattern | On Steps, press **SEL** and pick EUCLID. Turn **ALGORITHM** for how many hits, such as 5 in 16, and press **SEL**. On a kit it replaces only the sound shown. Then use ROTATE to move the rhythm along. |
| set the track scale | On Steps, turn **KNOB 3**. It makes each step 1, 2, 3, 4, 5, 6, 8 or 16 sixteenths long, and black key 9 makes it half a sixteenth. <!-- hint: turn KNOB 3 --> |
| change the pattern | On Steps, turn **KNOB 1**. While it plays, the new pattern comes in at the next bar line. Until then, the knob reads NEXT 1>2 and the tag line says "next P2". |
| weave two patterns | On the track, press **ARP** and turn **SELECT** all the way to the Weave page. Press a black key to choose the track to weave in, and a white key to choose its pattern. Turn **KNOB 3** to set the rule. From then on, the track plays woven. To bring it in by hand instead, set **KNOB 4** to "on WEAVE". Then turn **ALGORITHM** to the WEAVE track and hold that track's white key. <!-- hint: press ARP; black 2; white 1; turn KNOB 3 --> |
| change the sound | Press **EDIT** and turn **PRESETS** to step through the factory presets and then your own. A name like "BASS 3/13" tells you what the sound is for and where you are in the list. To change the source or the engine, press **SEL**. |
| change the engine | Hold **EDIT** and turn **ALGORITHM** (flora, kit or midi). The track loads the new engine's first sound. To change Flora's source, turn **KNOB 1** on the Engine page, or press **SEL** and choose a SYNTH TYPE. |
| edit a drum sound | On a drum track, press **EDIT** and press the sound's black key. The knobs set the model's own four values. Turn **SELECT** to reach the model, random, pan and volume. The play mode is on the **SEL** list. <!-- hint: press EDIT; black 1 --> |
| shape one drum | On a drum track, press **ENV** and press the drum's black key to set its own attack, hold, decay and delay. Turn **SELECT** to reach its filter. Turn **PRESETS** to choose low-pass, high-pass or band-pass, and use the knobs to set cutoff, resonance, envelope and drive. <!-- hint: press ENV; black 1 --> |
| play a sample | On a drum track, set a key's model to sample. On a Flora track, set **KNOB 1** (source) to sample, or press **SEL** and set SYNTH TYPE to sample. Turn **KNOB 2** to choose the sample. |
| load my own samples | Open <https://daemon-summoner.github.io/fm1-soundplant/samples/> in Chrome or Edge with the FM-1 connected by USB. Add, replace, rename, reorder or remove samples, then press Send. Your samples come after the factory samples, named user 1, user 2 and so on. |
| make a WAV of a song | Save a backup, then open it on <https://daemon-summoner.github.io/fm1-soundplant/export/>. Choose the project and its song or a scene, and press Export. |
| make a MIDI file of a song or a scene | Open the backup on the same page, choose the project and its song or a scene, and press Export MIDI. |
| get the breaks back (0.7 on) | On the samples page, press Add the breaks, then Send. |
| make a kit from my own samples | Open <https://daemon-summoner.github.io/fm1-soundplant/samples/> in Chrome or Edge with the FM-1 connected by USB, and press Connect. Under Make a kit, give each black key a drum model, a sample or a new file, name the kit and press Save the kit. Then, on a kit track, press **EDIT**, press **SEL** and choose the kit on the KIT row. |
| chop a break | On a Flora track, press **SEL** and set SYNTH TYPE to slice 8. Each key plays one slice of the break, starting with F3. Write them on the steps in any order. For slices of your own, set **KNOB 4** (mode) to custom and edit them on the Slices page. To load your own break, run `tools/soundplant_samples.py load "amen.wav@2"`. The @2 says the loop is 2 bars long. |
| change the filter | Press **ENV** and turn **SELECT** to Filter. Turn **PRESETS** to change the filter type. |
| put an effect on a track | Press **FX** to open Insert 1. Turn **SELECT** once for Insert 2. Turn **PRESETS** to step to the next effect, or press **SEL** and choose one from the list. Use the knobs to set its three values and the mix. For details, see [Effects](#effects). |
| use the send effects | Press **FX** and turn **SELECT** to Sends to set the track's sends. To set up the send effects themselves, press **GLO** and turn **SELECT** past Mix to FX I or FX II. You can also reach them from the Sends page's **SEL** list. On those pages, turn **PRESETS** to choose the effect and **KNOB 4** to set its return. |
| put an effect on the whole mix | Press **GLO** and turn **SELECT** to Master FX. Turn **PRESETS** to choose the effect and **KNOB 4** to set the mix. |
| play | Press **PLAY** to start every track from step 1. To start from the bar on screen, hold **SEQ** on Steps and press **PLAY**. |
| record live | Hold **REC** and press **PLAY**. Recording starts from step 1 straight away, or after the count-in if you set one. With COUNT on "first note", nothing moves until you play, and your first note lands on step 1. |
| record while playing | While it plays, tap **REC** and play. Recording stays on until you tap **REC** again. To record only for a moment, hold **REC** and play: it records for as long as you hold it. |
| record a knob's motion | While it plays, on a sound page, hold **REC** and turn the knob. The motion is recorded for as long as you hold **REC**. |
| make a knob glide to its value | Press **GLO**, go to Setup, press **SEL** and set KNOB GLIDE to 1 to 64 bars. While it plays, a knob you turn then walks to its new value over that many bars. |
| set the click, count-in, quantize | While stopped, hold **REC** and turn the knobs to set CLICK, COUNT, QUANT and MODE (auto, overdub, replace or extend). |
| record step by step | While stopped, on Steps, tap **REC**. The red cursor starts after the last note. Each note or chord you play is written there, and the cursor moves on. Press **OCT+** to skip a step and **OCT−** to go back. Hold **REC** and press **OCT+** to clear a step and move on, or **OCT−** to go back and clear one. Tap **REC** again to finish. |
| undo | Hold **HOME** and press **REC**. Hold **HOME** and press **PLAY** to redo. |
| set the tempo | Press **HOME** and turn **KNOB 1**. To set tenths, hold **HOME** and turn it. On any page, you can also hold **HOME** and turn **SELECT**. You can also set it on GLO's Setup list: press **GLO**, turn **SELECT** to Setup, press **SEL**, choose TEMPO under VERSION and turn **ALGORITHM**. |
| use a throw | Press **FX** and turn **SELECT** to Throws. Hold a key in the lower octave for the drums, or in the upper octave for the melodic tracks. To record throws into the THROW track, hold **REC** while it plays. <!-- hint: press FX; turn SELECT; white 1-16 --> |
| make a new scene | Press **HOME** and press an empty white key. It becomes a copy of the scene that is playing. Press **OCT+** to put scenes 17 to 32 on the white keys. <!-- hint: press HOME; white 2 --> |
| clear a scene | On Arrange, hold the scene's white key for about a second. SoundPlant asks first. |
| switch scenes while playing | On Arrange, press the scene's white key, and it starts at the next bar. Press it again to switch at once. To wait for the end of T1's pattern instead, set SWITCH SCENES AT in the **SEL** list to "T1 end". <!-- hint: press HOME; white 2 --> |
| mute a track | On Mix, tap its black key to turn its sound off. Its notes keep playing, so its reverb and echoes ring out. The mute stays on whichever scene plays. To take the track out of one scene's arrangement instead, press its black key on Arrange. Its notes stop in that scene. <!-- hint: press GLO; black 1 --> |
| hear only a track's reverb and echoes | On Mix, hold **SEL** and tap the track's black key. Its own sound goes off, but its sends to FX I and FX II stay on, so you hear only the wet sound. To bring it back, do it again or tap the key. <!-- hint: press GLO; black 1 --> |
| mute one drum sound | On Mix, hold the kit track's black key and press white keys 1 to 11 to turn those sounds off in every scene. To mute a sound's notes in one scene only, do the same on Arrange. <!-- hint: press GLO; black 1; white 1-11 --> |
| sweep the mix or the drums with a filter | Press **GLO** and turn **SELECT** to Master filter. Turn **KNOB 3** left for a low-pass on the whole mix, or right for a high-pass. Use **KNOB 1** the same way for the drums alone and **KNOB 2** for the synths. Each filter is off in the middle. <!-- hint: press GLO; turn SELECT, KNOB 3 --> |
| make the whole mix pump with the kick | Press **GLO**, turn **SELECT** to Master out and turn **KNOB 4** (pump). Press **SEL** to choose what drives it and how fast it swells back. <!-- hint: press GLO; turn SELECT, KNOB 4 --> |
| solo a track | On Mix, hold its black key to mute the other tracks at the mixer, and let go to bring them back. Hold several keys to solo those tracks together. To keep the solo after you let go, tap the key twice, and it stays on other pages too. To end it, tap any track's black key on Mix. <!-- hint: press GLO; black 1 --> |
| sweep a few tracks together | Press **GLO** and turn **SELECT** to LFO, which is shared by the tracks you choose. Press black keys to choose the tracks, and turn **KNOB 4** to choose what it moves. <!-- hint: press GLO; turn SELECT, KNOB 4; black 1,2,3 --> |
| play a progression | Turn **ALGORITHM** to COND and press **EDIT**. Play a chord, and every track that follows the conductor moves to it. To write it down, press **SEQ** and press a step to put the chord there. On Steps, turn **KNOB 3** to 4 so each step lasts a beat. <!-- hint: turn ALGORITHM; press EDIT; white 1,3,5 --> |
| let a track lead the chords | On COND, press **EDIT** and turn **SELECT** to Follow. Press the track's black key, and its notes set the chord for the others. A chord part or a bass line works well. Press the same key again to turn it off. <!-- hint: press EDIT; turn SELECT; black 3 --> |
| harmonize a track to the chords | First give the conductor some chords. Play them on COND's keys, or let a track lead from the Follow page. Then go to the track you want to harmonize, press **SEL** and set FOLLOWS CONDUCTOR to harmony. Each of its notes snaps to the nearest note of the conductor's chord. With **degree**, each note's place in the scale decides which chord note it plays instead. <!-- hint: press EDIT; press SEL; turn ALGORITHM --> |
| get new sounds for the band | Press **HOME**, press **SEL** and choose RANDOMIZE SOUNDS. Press **SEL** for yes, and T2 to T8 each get a random preset for their part. |
| save | SoundPlant saves by itself when it is stopped and quiet. Press **SAVE** to save at once. Hold **SAVE** and press white key 1 to 3 to save to that slot. <!-- hint: press SAVE --> |
| keep a sound | On a sound page, hold **SAVE** and press a white key. The sound becomes that user preset, U1 to U16. To save up to U64, use SAVE AS PRESET on the **SEL** list. <!-- hint: hold SAVE; white 1 --> |
| add a preset pack | Open the site's Presets page in Chrome or Edge, connect, open the pack (or a Juno-106 or Prophet-5 bank), drag presets onto slots and press Send to the FM-1. |
| load a project | Hold **HOME** and press white key 1 to 3 to load that slot. An empty slot says so, and nothing changes. If you have unsaved changes, SoundPlant asks first: press **SEL** for yes. For the list, press **GLO** and press **SEL**: it starts with your three projects, each with its tempo and scenes, then the songs built into the FM-1, as Demo: and the song's name. Turn **SELECT** to choose one and press **SEL** to load it. Choosing an empty slot starts a new project there with random sounds. <!-- hint: hold HOME; white 1-3 --> |
| listen on Bluetooth headphones | Put them in pairing mode. Press **GLO**, turn **SELECT** to Setup and press **SEL**. Turn **SELECT** to AUDIO DEVICE and press **SEL**. Turn **SELECT** to the headphones and press **SEL**. |

### The buttons

The poster below shows every control, what holding it does, what the keys do on each page and where each button goes. The table below goes through the buttons in words.

<img src="img/controls.svg" width="840" alt="SoundPlant controls guide for the FM-1: a drawing of the device with a card on a leader line for every knob, button and key, then sections for the shift layers, the keys on each page, where each button goes, recording, saving and the lights." title="The controls guide: every control on one poster (click it to open it full size)">

| Control | What it does |
| --- | --- |
| **PLAY** | Starts and stops. Every track starts from step 1. To start from the bar on screen instead, hold **SEQ** on Steps and press **PLAY**. If you change a track's scale or length, it stays in time with the others. On the Song page, it plays the song from the selected slot; hold **SEQ** and press **PLAY** there to loop the change into it. Hold **REC** and press **PLAY** to record live. |
| **REC** | While it plays, hold **REC** to record for as long as you hold it. On a sound page, the knobs you turn are recorded too. While stopped, tap it to start step recording. Hold it while stopped (or on Steps) to set up recording with the knobs: click, count-in, quantize and mode. |
| **SEL** | Opens a list of this page's settings and actions. Hold a step and press it to see the step's notes. When SoundPlant asks a question, **SEL** means yes. |
| **HOME** | Opens Arrange. On Arrange, it opens the Song page, and **SELECT** goes on to the Garden. Hold it as a shift key. With **HOME** held, **REC** undoes, **PLAY** redoes, **PRESETS** changes scenes, and turning a knob puts it back to its default. On Arrange, holding **HOME** and turning **KNOB 1** sets the tempo in tenths instead. Hold it and press white key 1 to 3 to load that project. When SoundPlant asks a question, **HOME** means no. |
| **SEQ** | Opens Steps. Turn **SELECT** for a second page of knobs. On the MOD track, it opens Lanes. Hold it on Steps to play the track on the keys and set what a step writes. While you hold it, **PRESETS** changes the track's sound, and **OCT−** / **OCT+** move the whole pattern an octave. Hold it on Steps and press **PLAY** to start from the bar on screen. On the Song page, it loops the change into the selected slot. |
| **EDIT** | Opens Engine. The pages go from the sound to how it plays. On a Flora track they are Engine, Osc 2, Mod, Mix, Play and Play 2, with a Slices page after Engine when the sample source is in custom mode. A MIDI track has Engine, Engine 2, Play and Play 2, and a kit key whose model has eight knobs has Engine 2. On a drum track, page 2 holds the key's model, random, pan and volume, and page 3 its sends. On the conductor, the pages are its key, the routing and Follow. |
| **ENV** | Opens Envelope, then Filter, then the filter's envelope, then Mod env 1 and Mod env 2. A MIDI track has none. On a drum track, the pages are the key's Envelope (attack, hold, decay, delay) and Filter, then Kit env (delay, attack, random, length) and Kit filter. |
| **FX** | Opens Insert 1, then Insert 2, which hold the track's two effects. Next come Sends, where you set the track's sends to FX I and FX II, and then Throws. The two send effects themselves are on **GLO**. |
| **LFO** | Opens LFO. Page 2 has the type's fourth and fifth knobs. |
| **ARP** | Opens Players. With the arp, pages 2 and 3 hold its other knobs. With random, page 2 has its randomization and page 3 the octaves. After those come Weave, Gen, Gen timbre, Chord and Chord Split. |
| **GLO** | Opens the GLO page you had open last, or Mix the first time. Press it on a GLO page to go to Mix. Turn **SELECT** for FX I, FX II, Master EQ, Master FX, Master filter, Master out, LFO (the shared LFO) and Setup. |
| **SAVE** | Saves. Hold it and press a white key to save to a slot, or to keep a sound. |
| **OCT−** / **OCT+** | Move the keys an octave. On Steps, they show the bar before or after. Hold **SEQ** and press them to move the pattern an octave, or hold a step and press them to nudge it. In step record, they move the cursor. On Arrange and Song, they put scenes 1 to 16 or 17 to 32 on the white keys. |
| **SELECT** | Turns to a button's next page. In a list, it moves up and down. |
| **ALGORITHM** | Chooses the track. On the MOD track's Lanes page, it chooses the lane first. In a list, it changes the row's value. |
| **PRESETS** | Steps to the next item of whatever the page shows: a preset, a drum key, an effect (it stops at the list's first and last), a pattern, a drum sound, a scene. On the MOD track's Lanes page, it steps the lane to its next shape. |
| **KNOB 1–4** | Set the four values at the bottom of the screen. Hold **HOME** and turn one to put it back to its default (see below). |

Hold any button except **HOME** for a second to see a card that explains it. The two lines at the bottom of the screen always say
what each control does on the page you're on.

To put a knob back to its default, hold **HOME** and turn it on a sound, effect or mix page. A master filter goes to off, a pan to the center, an effect's knob to that effect's own starting value, a sound's knob to the engine's, and a master value to a new project's. The screen and the screen reader say the new value ("melodic off"). The knobs on Steps, Bar, Arrange, Song, Setup, the MOD pages and the lists don't reset. There, the knob turns as usual, and on Arrange, **KNOB 1** keeps setting the tempo in tenths. With a step held, **HOME** doesn't reset its locks. To clear them, hold **SEL** and turn the knob.

When you turn a master filter, a pan or a pitch through its middle, it stops there for a couple of clicks before going on, so a sweep can rest at off. A value sent over MIDI lands exactly where it says.

## Getting around

### The screen

From top to bottom, the screen has five parts.

<img src="img/screen-beat.png" width="240" alt="The Steps page stopped: the header with the page and tempo, the line of what a step press writes and the bars, the 16 cells, the tag line, the knob strip and the two hint lines" title="The Steps page">

- **The header** shows the page's button and name, then the tempo with the battery beside it. The battery turns
  red when it is low, and it shows a bolt while a computer powers the FM-1. A red dot appears while you record,
  and "unsaved" appears when the project has changes you haven't saved. On a track's pages, the track's pill comes
  first. A small meter before it shows what the track is playing right now, so you can tell its notes from the
  other tracks'. Messages and questions cover the header for a moment.
- **The middle** is the page itself.
- **The tag line** tells you where you are. It names the track and its engine, the pattern and the scene, such as
  "T3 303 › P2 › S1". The dots on the right show which of the button's pages you're on.
- **The knob strip** shows the names and values of the four knobs, each with a bar in the track's color. The
  knob you just turned shows in the text color.
- **The two bottom lines** tell you what the encoders and the keys do here.

The screen comes in eight themes. Choose one with the THEME knob on Setup. **flora** is near-black with a vivid rainbow:
each track glows in its own color, and a thin spectrum line runs under the header. **prism** is a close cousin with its
own track colors, **biolume** is deep-sea blue with teal light, **acid lab** is black-green with acid-lime light, and
**studio** is warm charcoal with amber. **tape deck** is warm brown-black with cream text, **blueprint** is deep blue
with white lines, and **b/w** is black with white text and red. Flora, prism, biolume and acid lab glow. A new
FM-1 starts in flora.

Each instrument track has its own color in every theme. In prism, T1 is rose, T2 orange, T3 yellow, T4 green, T5
cyan, T6 blue, T7 violet and T8 magenta. In b/w, T1 is pink, T2 teal, T3 yellow, T4 blue, T5 orange, T6 green, T7
violet and T8 tan. In tape deck, T1 is mustard, T2 rust, T3 olive, T4 teal, T5 blue, T6 plum, T7 tan and T8 sage. In flora, T1 is hot pink, T2 mint, T3 pale gold, T4 cyan, T5 blue, T6 violet, T7 lime and T8 light pink.
Steps with notes show in the track's color, dimmed. Whatever is sounding right now shows in the track's color at
full brightness, such as the step playing, the scene playing or a meter. On Arrange and Mix, every track keeps its
color, so you can tell them apart at a glance. White outlines show what you are touching: the held step, the cursor,
the knob you turned. Red is used only for recording and for locks.

### Motion

Nothing on the screen jumps. A knob's bar glides to its new value, a list's highlight glides to the row you picked
and the rows slide with it, and a page fades up and rises into place when you change pages. Meters, playheads and
curves move in steps finer than a pixel: an edge halfway between two pixels lights both, so a move fades from one
spot to the next instead of hopping. Level meters rise at once and fall at a steady rate, and a peak mark stays for a
second before it drops. The cursor on Arrange, Steps, the tabs and the lists is a rounded outline that glides from one
place to the next. A step the playhead leaves keeps a short afterglow, and a step it plays hops up
a couple of pixels and settles. Turn a knob and the thin lines on either side of it are plucked like strings: they
ring for about half a second and stop. In the glow themes the lit things (knob heads, the playhead, the curves in the engine
pictures) have a soft glow, the knob tiles and cards have a glass sheen, and the spectrum line under the header
pulses on every quarter note while the sequencer plays and takes its brightness from the sound itself, a live
oscilloscope trace. The engine pictures, the effect pictures and the LFO's curve move only while there is sound, and
come to rest when it ends. When you stop and nothing is moving, the screen is still and costs nothing.

Messages drop in from above and fade up. The track's color fades into the next track's color when you change tracks.

Setup's **MOTION** row turns all of it off: **still** puts every change on the screen at once, with no gliding,
fading, afterglow, hopping, plucking or scope, and the pictures and the Garden stand still. The new colors and the glow stay. Use still if you want the screen to be as quiet as possible
or you find movement distracting. Smooth is the default.

### Messages

Short messages cover the header for a moment. An **i** is news, and a **✓** means something is done. An arrow
means an undo or a redo. A **?** on red is a question, waiting for you to press **SEL** or **HOME**. A **!** means
SoundPlant couldn't do something, and the message tells you why.

<img src="img/screen-card.png" width="240" alt="SEQ held alone for a second: a card explaining the Steps page; let go and nothing changes" title="A help card">

### The tracks

Turn **ALGORITHM** to choose a track. After T1 to T8 come COND (the conductor), THROW (the throws), WEAVE and MOD. On Mix, **ALGORITHM** steps through the mixer strips instead: T1 to T8, then the effect returns FX I and FX II. On the Engine, Play, Envelope, Filter, LFO and Players pages, the keys play the track you chose. On a drum track, the black keys are the eleven drum keys. On a kit's **EDIT** pages, the white keys are its steps (see [Kit](#kit)), and they play the drums while you hold **EDIT** or while you record. On FX I and FX II, the keys play the instrument track you chose last, so you can hear the effect.

### The lights

**PLAY** is green while it plays and red while you record. **REC** lights while you record or while recording is armed. **SAVE** lights when there is something to save, and the current page's button is lit. On Steps, the steps with notes glow and the step playing is bright. On Arrange, the scenes in use glow and the one playing is bright. On Arrange and Mix, a track's black key is lit while the track plays. It is bright for the selected track and dark while the track is muted. On Arrange, that means its notes are muted in the scene. On Mix, it means its sound is muted at the mixer or left out of a solo, and the key is dim while the track plays wet only. Use the LIGHTS knob on Setup to choose what lights up. With **on**, which a new project starts with, the keys light and the other buttons glow. With **keys**, only the keys light, and with **off**, they all stay dark.

## Steps

The Steps page is where you write a track's patterns. Press **SEQ** to open it. The main band shows one bar of the pattern as 16 cells, and the 16 white keys are those cells. The
top line shows what a key press writes. On a drum track, that's the sound shown. On a synth track, it's the
remembered notes, which are the last keys you held together on a play page. On the THROW track, it's the last
effect you played. The four squares on the right are the bars, and each is a small picture of its bar: one dot for
each of its 16 steps, in four rows of four. A bright dot is a step with a note, a dim dot is an empty step, and a
step past the pattern's end has no dot. While it plays, the step playing is the brightest dot, and a bar of colour
sits under the bar playing. A white ring marks the bar you are looking at. Press **OCT−** or **OCT+** to see the
previous or next bar. A pattern longer than four bars shows its bars four at a time. In large type the bars are
numbered squares on the tag instead.

<img src="img/screen-step-held.png" width="240" alt="Step 13 held on T1: its velocity, length, chance and pitch on the knobs; the footer offers its length, its sounds, the nudge and the lock pages" title="A step held">

- **Hold SEQ and play keys** to choose what a step writes. The keys play the track, and the keys you hold together become the remembered notes, so you can write a chord. On a drum track, the key you play becomes the sound shown. Hold **SEQ** and press **OCT−** or **OCT+** to move the whole pattern an octave. On a synth track, hold **SEQ** and turn **PRESETS** to step through the track's sounds, so you can try the notes before you write them. Letting go of **SEQ** changes nothing else.
- **Tap a white key** to put the remembered notes on that step, or to clear the step.
- **Hold a white key** to see the step. If you hold it longer than a tap, the step stays as it is. Turn **KNOB 1** to set its velocity and **KNOB 2** to set its length in steps. Turn **KNOB 3** to set its chance. It goes from always, through a percentage, to the A:B cycles, which play on the A-th of every B times around. On a drum track, each sound on a step has its own velocity, chance, tricks and pitch, and the knobs show those of the sound named in the header. Choose the sound with its black key before you hold the step, or turn **PRESETS** while you hold it to go through the step's sounds. Turn **KNOB 4** to set the step's pitch. On a synth track, its notes move by semitones, and a chord moves all together. On a drum track, it sets the pitch of the sound named in the header, up to 24 semitones from its key's pitch, so you can pitch the snare down without moving the clap on the same step. This is separate from the key's pitch knob and its locks. Press **OCT−** or **OCT+** to nudge the step earlier or later.
- **Hold a step and tap a later white key** to stretch its note to that step. The length is set when you let go
  of that key. Turn **KNOB 2** to take it further, up to the pattern's whole length. It moves in quarter steps up
  to 16 steps, then in whole steps up to 64, then in beats up to 256. A note held past the end of the pattern wraps around to the start. The bar
  under the cells shows how far the note reaches. An arrow marks where it carries on into another bar or comes in
  from one.
- **Hold several steps** to edit them all at once. Hold one, then press the others. Turn a knob, press a black
  key, or open a lock page or the tricks, and every held step changes. Each knob moves each step from its own
  value, and the knob strip shows the first step's. If you hold two steps and let go without editing anything,
  you stretch the note as above, so to edit a pair, turn a knob before you let go. A step earlier than the first,
  or a third step, is always added to the steps held.
- **Hold a step and press a black key** on a drum track to put that sound on the step, or take it off. With
  several steps held, it goes on all of them or off all of them.
- **Hold a step and press SEL** for a list of its notes. Choose one and press **SEL** to remove it. Choose CLEAR STEP to clear the step's notes and locks (with several steps held, all of them). The list opens on the action you used last, so the next time it's hold, **SEL**, **SEL**. The list also has COPY STEP. After you copy, hold another step (or several), and its list has PASTE STEP and PASTE LOCKS ONLY. PASTE STEP pastes the notes and locks. PASTE LOCKS ONLY pastes just the locks onto the notes already there.
- **Hold a step and press ARP** for its tricks (below).
- **Hold a step and tap SEQ** to play a new chord into it on a melodic track. The screen shows the keys with the step's notes lit. The keys you play together become the step's notes and replace what it held. Its length, tricks and locks stay. You can let go of the step, and it stays in this mode until you tap **SEQ** again. In this mode, press **OCT−** or **OCT+** to change the keys' octave.

### Tricks

A trick changes what a step does as it plays. To give a step tricks, hold it and press **ARP**. The knob strip shows the step's two tricks. Turn **KNOB 1** to choose the first trick and **KNOB 2** to set its value, and use **KNOB 3** and **KNOB 4** the same way for the second. Turn a trick back to "-" to remove it. If you hold several steps, each turn changes them all the same way. Let go of the steps when you are done.

On a drum track, each sound on the step has its own tricks, just as it has its own chance. The knobs show the tricks of the sound on screen. If you flam the snare, the kick on the same step still hits once, and you can ratchet the hat in fours while the snare flams. On an empty drum step, the tricks belong to the step itself, so a jump works there, and a sound you add later plays them. When you take a sound off a step, it loses its own velocity, chance, tricks and pitch there. If you put it back or record it again, it starts plain.

| # | Trick | Values: 1 to 9, then random |
| --- | --- | --- |
| 1 | pulse: plays the step again on the next steps | 1 to 9 times |
| 2 | hold: keeps the note going over the next steps | 1 to 9 steps |
| 3 | ratchet: retriggers the step | 1 to 9 hits |
| 4 | velocity | 4, 8, 16, 32, 64, 100, 112, 127, 0 |
| 5 | ramp up: the note climbs the scale each time around | 2 to 6 steps over one octave ("2 in 1 oct" .. "6 in 1 oct"), 2 to 5 over three ("2 in 3 oct" .. "5 in 3 oct"), random |
| 6 | ramp down | the same |
| 7 | random: a different note of the scale each time around | the same |
| 8 | glide: slides into the note | 10 % to 80 %, then off |
| 9 | bend | down-up, up-down, bumps, springs, fades, random 1 and 2 |
| 10 | tonality: how the step follows the conductor | ignore, transpose only, octave up, fifth up, third up, semi up, semi down, snap 33 %, 66 %, 100 % |
| 11 | jump: moves the playhead | to step 1, 5, 9, 13, forward, back, fwd or back, stay, align, random, then to step 17 .. 253 for longer patterns |
| 12 | cycle lock: the locks play every Nth time around | a cycle of 1 to 9 |
| 13 | cycle trick: the other trick plays every Nth time around | a cycle of 1 to 9 |
| 14 | cycle step: the step plays every Nth time around | a cycle of 1 to 9 |
| 15 | flam: a soft grace hit, then the step's own a moment later | 1 to 9 32nds of a step apart |

A step whose tonality is **ignore** follows nothing. Its notes stay as they are, whatever the conductor's chord, and harmony leaves them alone too. For the three cycles, the values carry on past random and run through the cycles twice more. In the second run, the cycle plays every time around except the last, and in the third, it plays only the first time around. A new trick starts at its default. Pulse and hold start at 4, ratchet at 2, velocity at 64, the ramps and random at "5 in 1 oct", glide at 40 %, bend at down-up, tonality at fifth up, jump to step 13, the cycles at 2, and flam at 4 32nds.

Pulse and hold keep time. The playhead keeps moving, the steps they cover give way to them, and the track carries
on where it would have been. On a drum track, only the sound with the trick gives way. The other sounds play
their steps as written, so a pulsed kick does not stop the hats.

On a drum track, a sound's chance and cycle step decide whether that sound plays. The other sounds on the step
play by their own. A few tricks move the whole track, so on a drum track they happen when their sound plays. A
jump moves the playhead, a bend bends the whole kit, and a cycle lock skips the step's locks. Ramp up, ramp down,
random, glide and tonality change notes, so they do nothing on a drum track. In a project saved before each sound
had its own, a drum step's chance and tricks stay shared by all its sounds until you give one of them its own.

A step's chance and its cycle step decide whether the step happens at all. When it doesn't, its tricks don't
happen either, and that includes a jump. A jump with a 25 % chance jumps about one time in four. A jump back, or
stay, starts the pattern around again, so the A:B cycles, the cycle tricks and the ramps keep counting inside the loop it
makes.

Past the A:B cycles, **KNOB 3** has three conditions for scene changes. A FILL step plays only in the bar before the
scene changes, so you can write a snare roll into the next scene. A LAST step plays only on the pattern's last time
around before the change. On a one-bar pattern, LAST and FILL are the same. On a four-bar pattern, LAST plays in all
four bars before the change. A NOT FILL step plays in every bar but the one before the change, so the kick can drop
out ahead of the drop. FILL and LAST also come at 75 %, 50 % and 25 %, so each change comes out a little different.
On a drum track, each sound can have its own, as it has its own chance.

A change is the song moving to another scene, or a scene you cue on Arrange while SoundPlant plays. In the song, a slot
with the same scene as the one before it isn't a change, and the end of a song that doesn't loop is one. When you cue
a scene for the next bar line, the rest of the bar you are in is the fill. When no change is coming, FILL and LAST
steps don't play and NOT FILL steps always do. To hear a fill again and again while you write it, loop the change on
the Song page. For details, see [Scenes and the song](#arrange-scenes-and-the-song).

A cell shows its note, two notes one above the other, or the first note and how many more there are ("+2"). A
chord shows its name with its bass note underneath. If the name is too long for the cell, it is shortened: CM7
for maj7, C+ for aug, Co for dim, and Cs2 and Cs4 for the sus chords. If it is still too long (C#M7, Ebm7), the root
goes above its quality. An effect on the throw track shows three letters (PAN) above its group (drm or mel). On a
drum track, every sound on the step has a tick, and the tick of the sound shown is bright, so you can see the
whole beat while you edit one sound. A bar along the bottom of the cells shows how far a long note reaches, and an
arrow at its end means the note carries on. The tricks' letters sit at the bottom right. A percent sign marks a
chance, F a FILL step, L a LAST step and a crossed F a NOT FILL step, and a red dot marks locks. On a drum step, the percent sign means one of its sounds has a chance. The
letters show the tricks of the sound on screen, or of another sound when that one has none.

### Locks

A lock gives a step its own value for a knob. To set one, hold a step and press **EDIT**, **ENV**, **FX** or **LFO**. The knob strip becomes that module's four knobs for
the held step. Turn **SELECT** for the module's other pages. **ENV** has the envelope, the filter and the filter
envelope, and **FX** has Insert 1, Insert 2 and the sends. A knob shows "–" when the step has no lock on it, and locked
values show in red. Turn a knob to lock its value on the step, and let go of the step to go back. A lock lasts
until the next step that plays without one, and that step plays the knob's own value again.

To clear locks, hold **SEL** and turn a knob. This clears that knob's locks on the held steps. With no step held, it clears the knob's motion and locks in the whole pattern. To clear all of a held step's locks, press **SEL** and choose CLEAR LOCKS. A drum step keeps its pitch. While you record, any knob you turn writes locks on the steps as they play. Use the SHAPE knob on Steps 2 to turn a track's locks into a line, where each lock holds until the next one and moves toward it.

<img src="img/screen-lock.png" width="240" alt="Step 1 held with ENV&#x27;s filter page: the cutoff locked at 481 Hz in red; the other knobs show a dash, unlocked" title="A lock">

### The Steps knobs

With no step held, turn **KNOB 1** to choose the pattern (P1 to P8) and **KNOB 2** to set the length in steps. It goes a step at a time up to 64, then a bar at a time up to 256. A pattern longer than four bars shows its bars four at a time: press **OCT+** past bar 4 to see bars 5 to 8. Turn **KNOB 3** to set the track scale, which is how many sixteenths a step takes, from 1/2 to 16. Turn **KNOB 4** to set the track's groove amount.

<img src="img/screen-list.png" width="240" alt="SEL on Steps: the pattern's actions (copy to empty, copy, clear, euclid, rotate, shift notes, double), then the bar's first (copy)" title="The Steps list">

Turn **SELECT** for the second page of knobs, Steps 2. The steps stay on screen and the keys work as on Steps. Turn **KNOB 1** (QUANT) to set the quantize for live recording, **KNOB 2** (GATE) to set the note length of steps that have none of their own, as a percentage of a step, **KNOB 3** (GROOVE) to set the groove amount and **KNOB 4** (SHAPE) to smooth the pattern's locks into ramps.

Press **SEL** on either page for the actions. The pattern's actions come first, then the bar's, then the two pages' knobs. A row with a ▸ is a choice. Turn **ALGORITHM** to choose it, and press **SEL** to do it.

- **COPY TO EMPTY** copies the pattern into the track's first empty pattern, with its locks and motion. The
  row shows which pattern that is, such as P3. The track switches to the copy in the scene playing, and while it
  plays, the copy comes in at the next bar. Use this to make a variation. On **HOME**, press an empty scene key, and
  the new scene plays the same patterns. Then use COPY TO EMPTY on the tracks you want to change. The scene you
  started from keeps the original. Undo puts the scene back on the original.
- **COPY PATTERN** copies the pattern, and **PASTE** (pattern, or locks only) pastes it where you want it. SoundPlant reads the copied pattern when you paste, so changes you make to it in between are pasted too. A kit's steps paste only onto a kit.
- **CLEAR** clears the notes, the locks, or both.
- **EUCLID** fills the pattern with a Euclidean rhythm: the hits you ask for, spread as evenly as the pattern's
  steps allow, with one on the first step. Turn **ALGORITHM** to set how many, from 1 to the pattern's length (it
  starts at 4), and press **SEL** to do it. On a kit it replaces only the hits of the sound shown, and the other
  sounds stay. On a synth track it clears the pattern's steps, and each hit plays the note or chord SoundPlant
  remembers from the keys (hold **SEQ** and play it); a random track keeps the first note. On THROW, play an effect
  first (on **EDIT**'s keys), or there is nothing to write and it says so. The steps' locks stay as they are, and so
  does anything past the pattern's end. Use ROTATE to move the rhythm along. Hold **HOME** and press **REC** to undo it.
- **ROTATE** moves every step, with its notes and locks, along the pattern. Turn **ALGORITHM** to set how far, from
  L16 (16 steps to the left) to R16, and press **SEL** to do it. **SHIFT NOTES** moves every note up or down, from
  -24 to +24 semitones. It isn't there on a kit or THROW. Both keep the amount you set, and the list reopens on
  the row you used, so to do it again, press **SEL** twice.
- **DOUBLE PATTERN** makes the pattern twice as long, and it plays itself twice, locks included. A 16-step pattern
  becomes 32, so you can vary its second half.
- For the bar shown, there are **COPY BAR**, **PASTE** (the bar, or locks only), **CLEAR BAR**, which clears its
  notes and locks, **DUPLICATE BAR**, which copies it into the next bar, and **DELETE BAR**, which takes the bar
  out and moves the bars after it up, with their locks, so the pattern is a bar shorter. It works on any bar. On a
  pattern of one bar, it clears the bar instead.

Every list opens on the row you used last, until you switch the FM-1 off.

### Weave

A weave crosses what a track plays with another pattern while the song plays, without writing anything. Set up a
weave on a track, and from then on that track plays woven while the other track plays as it was. Or keep the weave for
the WEAVE track and bring it in by hand.

To set up a weave, go to the track, press **ARP** and turn **SELECT** all the way to the Weave page. Press a black key to choose the track to weave in. Keys 1 to 8 are the tracks, 9 is COND and 10 is THROW. Press the same key again to set none. Then press a white key, 1 to 8, to choose its pattern. You can also turn **KNOB 1** (FROM) to choose the track and **KNOB 2** (PATTERN) to choose its pattern. Turn **KNOB 3** (RULE) to choose how the two are woven. The page spells it out in words ("T1 P1 woven into T2 P1", "by rhythm: T2 P1's rhythm, T1 P1's pitch"). Only the track you set it up on changes. In this example, T2 plays woven, and T1 plays as it was. The page draws a bar three ways: the track's own steps, the other pattern's steps, and what plays. Each step is in the color of the pattern it comes from. If a pattern is longer than a bar, press **OCT+** and **OCT−** to go through its bars ("bar 2 of 4"). The last line tells you whether the weave plays (on), or which WEAVE track key brings it in. These are the rules:

| Rule | What the track plays |
| --- | --- |
| bars | its own bars and the other pattern's in turn: its bar, the other's bar ... |
| steps | its own steps and the other's in turn |
| rhythm | its own rhythm, playing the other pattern's pitches in order, around and around |
| pitch | the other pattern's rhythm, playing this track's pitches |

Each pattern loops at its own length, and the turns count from the start, so a one-bar pattern woven by bars
plays its own bar, then the other's. A track can weave with any track. On a melodic track, a drum track's sounds
become notes on a ladder from C3: the kick is C3, the snare Eb3, the hat F3 and so on. A melody's notes become a
kit's sounds. The throw track weaves only with throws. The conductor weaves too, one progression with another.

Turn **KNOB 4** (PLAYS) on the Weave page to set when the weave plays. With **always**, the default, it plays as soon as it is set up. With **on WEAVE**, it plays only while the WEAVE track's key for that track is on, whether it's held, latched, or on its steps. While a weave set to **always** is on, the line above the knobs names it beside the pattern, as in "P1 > woven T2 P5". Look there if some of a track's steps don't play. In large type, the Steps page doesn't show this line, so press **EDIT** to see it.

To play a weave set to PLAYS on WEAVE, turn **ALGORITHM** to WEAVE. White keys 1 to 10 are T1 to T8, COND and THROW. Hold one, and that track weaves for as long as you hold it. The key lights, and so does its box on the screen. Turn **KNOB 1** (latch) to make one tap start a weave and the next tap stop it. Hold **REC** while it plays, and the weaves you play are written onto the WEAVE track. Each one starts at the step where it began and lasts as long as it lasted. The song then plays them back.

On **SEQ**, the WEAVE track's steps show the tracks they weave and, underneath, for how long. Tap a step to put the tracks you last wove on it, and tap it again to clear it. Hold a step and press black keys 1 to 10 to choose its tracks, and press a later white key to set its end. Turn **KNOB 1** to choose its pattern. Each scene keeps its own. Turn **KNOB 2** to set the pattern's length, from 16 to 64 sixteenths, or the step's length with a step held. Use the **SEL** list to clear the pattern.

To keep a weave, press **SEL** on the Weave page and choose KEEP AS PATTERN. It writes the weave into the track's first empty pattern, so you can edit it like any other. To make variations, weave a pattern with a shifted copy of itself. Copy it, use ROTATE (turn **ALGORITHM** to set how far), then weave it by steps. To make a riff, weave a drum pattern's rhythm with a melody's notes.

<img src="img/screen-weave.png" width="240" alt="ARP's Weave page on T2: T2 weaves with T1, by rhythm: T2 P1's rhythm, T1 P1's pitch; rows for T2 P1's steps, T1 P1's, and what plays; on, it plays woven" title="A weave set up"> <img src="img/screen-woven.png" width="240" alt="The WEAVE track's page: ten boxes, T1 to T8, COND and THROW; T2's lit while its key is held, its weave T1 P1, rhythm" title="Weaving">

## Recording

- To record live, hold **REC** and press **PLAY**. Every track starts from step 1, and recording starts at once,
  after the count-in if you set one. The keys write steps as you play, quantized by QUANT, and a chord lands
  together on one step. Press **PLAY** to stop. With COUNT on "first note", the header shows "Play a note" and nothing
  moves until you play. That note lands on step 1, and everything runs from there.
- To record while it plays, hold **REC** and play. It records only while you hold **REC**. To keep recording on,
  hold **REC** and press **PLAY**. Press **REC** again to turn it off.
- While you record, any knob you turn on a sound page (Engine, Envelope, Filter, Insert 1, Sends, LFO ...) writes
  its motion onto the steps as locks as they play. To punch it in, hold **REC** while it plays and turn the knob.
  It records while you hold **REC**, and the keys record too.
- To record chords on the conductor, turn **ALGORITHM** to COND and record the same way. Each chord lands on the
  nearest step and replaces the chord that was there. On Steps, turn **KNOB 3** to 4 for the conductor, so that a
  step is a beat.
- To change the record settings, hold **REC** while stopped (or on Steps) and turn the knobs. Set CLICK to off, while recording, or on. Set COUNT to a count-in of off, 1 or 2 bars, or to "first note", which waits for your first note. Use QUANT to set how far notes are pulled onto the steps. Set MODE to auto, overdub, replace or extend. Auto is where a project starts. Recording on an empty pattern, the pattern goes round at its length until you play a note. From then on, it grows by a bar each time the playhead reaches its end, up to 256 steps, so the part you play sets the pattern's length. Recording on a pattern that has notes, it adds to them, as overdub does. Overdub always adds to the pattern at its length, replace clears the steps the playhead passes as you record over them, and extend grows the pattern on every take, also from its first note. When a take that grew a pattern ends, the pattern is cut back to its last bar with notes, and never shorter than it was. While you record, Steps shows the bar the playhead is in, so you see each new bar as the pattern grows. Holding **REC** to turn them changes nothing else.
- To record step by step, tap **REC** while stopped. On Steps, the keys become a keyboard, and a red cursor marks the step they write, starting after the pattern's last note. Play a key, or several keys together, to write the step. The cursor moves on when you let go. Press **OCT+** to skip a step or **OCT−** to go back one, leaving the steps as they are. To clear steps, hold **REC** and press **OCT+** to clear the step and move on, leaving a rest, or press **OCT−** to go back and clear the step before, like backspace. On a drum track, the sound is added to the step. A MIDI keyboard (USB, Bluetooth or the jack) writes steps the same way when it plays the track on the screen, on the track's channel or on a channel no track is set to. Notes held together make a chord, and the first note's velocity becomes the step's. The notes you hold on it also become what a step tap writes next, with no need to hold **SEQ**. When you're writing a chord into a held step (hold a step and tap **SEQ**), they write that step. Tap **REC** again to stop. Step recording works on the sound pages too, with a strip of the bar along the bottom of the screen.
- Throws you hold while you record are written into the THROW track's pattern.

<img src="img/screen-step-record.png" width="240" alt="REC tapped on Steps: the red cursor waits on the step after the last note" title="Step record armed">

Hold **HOME** and press **REC** to undo the last change, and hold **HOME** and press **PLAY** to redo it. There is
one level of undo, and it covers whatever changed last. That can be a pattern with its locks (including CLEAR
LOCKS), a track's sound (or T2 to T8 after RANDOMIZE SOUNDS), the master, or the song, scenes and weaves.

## Sounds

Press **EDIT**. SoundPlant has three engines, and ENGINE on a track's **SEL** list switches between them:

- **Flora** is the synth. Every melodic track runs it. It is a whole instrument: a sound source, a second generator layered on top, a sub oscillator, a shaper, a filter, two envelopes and the track's LFO.
- **Kit** is the drumline: eleven drum keys on one track, each with its own drum model (see [Kit](#kit)).
- **MIDI** plays an outside synth and makes no sound of its own (see [MIDI](#midi)).

Turn **PRESETS** to step through the **216 factory presets** and then your 64 user presets. All 216 factory presets are Flora sounds. The message tells you what the sound is for and where you are in that role, for example "BASS 3/36". The roles are bass, lead, keys, pluck, bell, stab, brass, pad, voice, chord, fx and loop, and a user preset shows "PRESET". Press **SEL** for the sound's list:

- **CATEGORY** narrows the factory presets to all, bass, lead, chord, pluck, pad, keys or fx. Lead also holds the brass, chord holds the stabs, pluck holds the bells, pad holds the voices, and fx holds the loops and drum sounds.
- **PRESET** picks a preset by name.
- **SYNTH TYPE** puts a Flora track straight onto one of nine starting points: analog, acid 303, wtable, fm 2-op, chord, modal, sample, slice 8 or grain. It sets the source and that source's own knobs, and leaves the track's level, sends, effects, LFO and generative settings alone. Acid 303 is the analog source with the acid filter, a legato voice, some glide and a resonant filter envelope. Slice 8 stops the track following the conductor.
- **ENGINE** switches the track between flora, kit and midi. The new engine starts from its first sound.
- **SCRAMBLE** sets the sound's knobs at random.
- **SAVE AS PRESET** stores the sound in a user slot, U1 to U64. Turn **ALGORITHM** to choose the slot; the row shows the preset a slot holds or "(empty)". To save into U1 to U16 faster, hold **SAVE** and press a white key.
- **RESET SOUND** puts the sound back to its engine's plain defaults and clears the track's name. You can undo it.
- **COPY SOUND** copies the track's sound, and once you have, PASTE SOUND appears and puts it on another track. The target keeps its own level, pan, player and MIDI OUT.
- **FOLLOWS CONDUCTOR** sets whether the track follows the conductor: no, diatonic, transpose, harmony or degree (see [Following the conductor](#following-the-conductor)).

On a Flora track, the list goes on with the sound's own rows, such as SUB WAVE on the Mix page and the slice rows on the Slices page.

### Flora

The Engine page shows the track's source as a colored pill, with a picture that moves as you turn the knobs and, while the track plays, follows their motion and locks too. **KNOB 1** is the **source**, and it decides what **KNOB 2**, **KNOB 3** and **KNOB 4** do:

| Source | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- |
| analog | wave | detune | voices |
| wtable | table | scan | warp |
| fm | ratio | depth | feedbk |
| chord | chord | spread | shape |
| modal | model | bright | damp |
| sample | sample | start | mode |

<img src="img/screen-flora-303.png" width="180" alt="Flora on the analog source with the acid 303 type: the saw and its resonance peak; knobs wave, detune, voices"> <img src="img/screen-flora-wt.png" width="180" alt="Flora on the wavetable source: the table's frames drawn as overlapping curves, the scan lit"> <img src="img/screen-flora-fm.png" width="180" alt="Flora on the fm source: modulator, bridge and carrier"> <img src="img/screen-flora-chord.png" width="180" alt="Flora on the chord source: four voices over a keyboard">

Turn **SELECT** from the Engine page to reach the rest of the sound. The pages, in order, are Engine, Slices (only with the sample source in custom mode), Osc 2, Mod, Mix, Play and Play 2. After them on **ENV** come the envelopes and the filter, and on **LFO** the track's LFO (see [The synth pages](#the-synth-pages)). A track plays up to six notes at once, and the whole device has 16 synth voices to share. A new note beyond that takes over the oldest. When the device is very busy, SoundPlant thins a big analog unison to three or two voices before it drops any notes.

#### Analog and 303

The analog source is the everyday subtractive voice. Use it for basses, leads, brass, strings, stabs and pads. **wave** sweeps one oscillator from a sine through a triangle and a saw to a square and then a narrow pulse. The middle of the knob is the saw, and an LFO on **wave** gives PWM. **voices** stacks one to seven copies of the wave in unison. **detune** spreads their pitches, finely at first and widely toward the end, and **width** on the Mix page spreads them across the stereo field. With a single voice, **detune** gives a slow drift of the pitch instead.

The **acid 303** type is this same source set up for bass lines after the TB-303. Its filter is the acid filter, an 18 dB diode ladder with a high-pass in its feedback, so the bass stays solid as you turn the resonance up. The voice is legato with a little glide, so notes that overlap slide into each other, and the filter envelope is set high and resonant. Write the slides with long steps and the **glide** trick (see [Steps](#steps)).

#### Wavetable

<img src="img/screen-flora-wt.png" width="240" alt="Flora on the wavetable source: the table's frames drawn as overlapping curves, the scan lit; knobs table, scan, warp" title="Wavetable">

The wtable source plays wavetables. **table** chooses one of nine: shapes, nasal, grit, vocal, spiral, fold, octaves, glass and chirp. **scan** moves through the table's eight frames, and **warp** bends the shape of the wave. The picture draws the table's frames as overlapping curves, with the frame that scan reads bright.

You can add your own tables on the samples page, and **table** then goes on past the nine, from U1 up to U16, each shown by name ("U1 resonant"). See [Samples](#samples) for how to add them. The tables are stored beside the firmware, and until the installer has written them, choosing the wavetable source shows NO WAVETABLES and its picture says "reinstall SoundPlant".

#### FM

<img src="img/screen-flora-fm.png" width="240" alt="Flora on the fm source: the modulator, the depth between them and the carrier; knobs ratio, depth, feedbk" title="FM">

The fm source is a pair of operators in the DX style. Use it for e-pianos, bells, mallets and basses. **ratio** sets the modulator's pitch against the note, from 0.5:1 up to 16:1, with some inharmonic ratios such as 1.41:1 and 2.76:1 that make bells. **depth** sets how far the modulator moves the carrier, and harder notes are brighter. **feedbk** feeds the modulator back into itself, which turns it from a sine toward a saw.

#### Chord

<img src="img/screen-flora-chord.png" width="240" alt="Flora on the chord source: four voices over a keyboard; knobs chord, spread, shape" title="Chord">

The chord source plays a chord of four voices from every key. Use it for stabs, pads and keys from single notes. **chord** chooses the chord: octaves, fifth, minor, min7, min9, min11, major, maj7, maj9, sus4, 6/9, min6, 10th, dom7, 7b9 or half-dim. Two more follow the conductor. **in key** stacks the conductor's scale in thirds on each note you play, so in C major D plays D minor 7, G plays G7 and B plays B half-diminished. **follow** plays the conductor's chord of the moment, voiced from your note up, and until the conductor has a chord it plays as in key.

**spread** works from the middle. Turn it left of the middle to rotate the voicing, so that the chord turns into its inversions. Turn it right to push the voices wider. **shape** changes the wave of the four voices. The picture shows four voicing bars over a two-octave keyboard.

#### Modal

<img src="img/screen-flora-modal.png" width="240" alt="Flora on the modal source: the ringing body drawn as a curve; knobs model, bright, damp" title="Modal">

The modal source is a resonator, made of the ways a string, a bar, a bell or a pipe rings. Something sets it ringing, and each part dies away at its own speed. Use it for mallets, bells, plucks, glass and gongs. **model** chooses the material: string, marimba, glass, bell, pipe or drum. **bright** sets how loud the higher parts are, from dark to bright. **damp** sets how fast they die away, and the higher parts always die first.

#### Sample, slice and grain

The sample source plays a sample from the sample bank at the pitch of the note. The sample's root note plays it at its own rate, and an octave up plays it twice as fast. **sample** chooses the sample (see [Samples](#samples)), and an empty user slot plays nothing. **mode** chooses how it plays, and it also changes what the other knobs do:

| mode | What it does | KNOB 3 |
| --- | --- | --- |
| one-shot | Plays once from **start**, then the note ends. | start: where it begins, 0 to 100 % of the way in |
| loop | Plays over and over, and a sample with its own loop loops that part. | start |
| reverse | Plays once, backwards. | start |
| slice 8 | Cuts the sample into 8 even slices and plays one slice per note. | pitch |
| slice 16 | The same, in 16 slices. | pitch |
| custom | The same, cut at slice points you set (see [Custom slices](#custom-slices)). | pitch |
| grain | Plays the sample as a cloud of grains. | start: where in the sample the grains come from |

The picture shows the sample's waveform. In the slice modes it is cut at the slice lines, with the slice that is playing lit and a dot on slice 1.

In the slice modes, **pitch** tunes the sample up to 24 semitones either way. The sample's root note plays slice 1, the next note up plays slice 2, and so on, and after the last slice the notes wrap around to the first. Below the root, the notes count back from the last slice. To replay a break cut in eight over a bar, put slice 1 on step 1, slice 2 on step 3, and so on, one on every other step. A slice plays to its own end however short the note is, so slices on the steps play through just as the break did. Both ends get a short fade, so a cut never clicks. The envelopes, filter, inserts and LFO then shape it as they do any sound. A loop with a bar count follows the tempo, so each of its bars lasts one bar of the song. A sample without a bar count plays at its own speed, and the picture says "own speed". Set the Play page's mode to poly to let slices overlap, or to mono to have each new slice cut off the one before. When you choose a slice type from **SEL**, the track stops following the conductor, because its notes choose slices and a chord change would send them to other slices. You can turn FOLLOWS CONDUCTOR back on.

In grain mode, two overlapping grains play at all times, each with its own fade. **start** is where in the sample they come from, and **width** on the Mix page scatters each grain's position around it and spreads them across the stereo field. Turned up, the grains become a cloud. To move through the sample by hand or with a pattern, put an LFO or a lock on **start**. Grain mode sounds best on a long, changing sample, such as a voice, a field recording or a pad of your own.

<img src="img/screen-flora-grain.png" width="240" alt="Flora on the sample source in grain mode: the waveform with the grains' place marked; knobs sample, start, mode" title="Grain">

#### Custom slices

<img src="img/screen-slices.png" width="240" alt="The Slices page on T3: the classic break's waveform, slice 5 of 7 selected and playing; knobs slice, start, fine and zoom" title="Slices">

With **mode** on custom, the sample plays as slices that you cut yourself. They are the track's own points if you edited them on the device, and otherwise the sample's own. If there are none, you get 8 even slices. Press **EDIT** and turn **SELECT** once to open the Slices page, which is there only in custom mode, and edit the slices there:

- Press a key to play its slice and select it. To select a slice without playing it, turn **KNOB 1** or **PRESETS**.
- Turn **KNOB 2** to move the slice's start, and **KNOB 3** (fine) to move it in the smallest steps. Turn **KNOB 4** to zoom in, up to x16. Press the key again to hear the change. A slice that's playing keeps the start and end it began with.
- Hold a slice's key and press **OCT+** to split the slice in half, or **OCT-** to remove its start. The slice before it then plays on through its sound.
- Press **SEL** for a list. SPLIT SLICE and MERGE SLICE do the same for the selected slice. EVEN SLICES makes 4, 8, 16 or 32 even slices. Turn **ALGORITHM** to choose how many. USE SAMPLE'S SLICES goes back to the sample's own slices, or to 8 even slices if it has none.
- Hold **HOME** and turn **KNOB 2** or **KNOB 3** to put the start back where the sample has it. This works as long as the number of slices hasn't changed and there's room for it between its neighbors.

Hold **HOME** and press **REC** to undo an edit, or **PLAY** to redo it. Your edits belong to the track and are saved with the project. The sample and the other tracks stay as they are. Adding or removing a slice renumbers the ones after it, and your patterns don't follow, so do that first and then make the pattern. Moving a start doesn't renumber anything, so you can do it while the pattern plays. Nothing before slice 1's start plays, so move it to skip silence or a pickup. To move it, use 31 slices or fewer, because with 32, slice 1 starts at the beginning of the sample. Each slice is at least 64 samples long. Each track with slices of its own uses one of the project's 96 parameter lock lanes. The edits belong to one sample, so if you choose another, the track plays that one's points until you choose the first again.

You can also make slice points for the sample itself, which every track then starts with, on the samples page (see [Samples](#samples)). After Send, a track on custom mode plays the sample as one slice more than the points you added.

#### Osc 2

Gen 2 is a second generator that plays along with the source. **SELECT** brings you to it, on the Osc 2 page. **gen 2** chooses what it is, and it is off until you turn it on. These are the knobs:

- **gen 2** chooses off, analog, sub, noise, x-mod or chip.
- **tune** sets its pitch, up to 24 semitones above or below the note. With noise it becomes **color** instead, and sweeps from dark noise to a high-passed hiss.
- **shape** means something different for each gen 2.
- **level** sets how loud it is. On x-mod and chip it also sets how much the effect does.

| gen 2 | What it plays | shape |
| --- | --- | --- |
| analog | A second oscillator at an interval you set. Set the interval to 0 and add a little **fine** for the classic sound of two oscillators beating. | Sweeps the wave from a saw through a square to a narrow pulse. |
| sub | A second oscillator with stepped waves. | Picks one of four waves. |
| noise | A layer of noise. | Sets the burst: from a short click at each note to a decay that lasts. |
| x-mod | The source and gen 2 modulating each other. | Picks the kind of cross-modulation: in the first third, the two multiply each other (ring and amplitude style), in the middle third, a soft-clip drive that runs at osc 2's rate, and in the last third, they hard sync, with **level** sweeping the slave oscillator. |
| chip | A chip-music voice. | Moves through four zones: a 4-bit triangle, a narrow pulse, 7-bit noise, and a bit crusher whose **level** sets the bit depth and **tune** sets the sample rate. |

#### Mod

The Mod page is where the sound gets shaped before the filter:

- **shaper** is a pre-filter waveshaper. It starts as a warm drive and goes on toward a sine wavefolder.
- **env>mod** lets the filter envelope move one thing about the sound. At the middle, 64, it does nothing. Turn it right to push the target up, or left to pull it down.
- **env dst** chooses what it moves: timbre (the source's own timbre), pitch (up to two octaves either way), shape (the wave's shape and the shaper) or gen 2.
- **drift** makes each voice wander a little in envelope time and cutoff, as an old analog synth does. At 0, the sound is exact.

#### Mix

The Mix page sets the layers' levels and tone:

- **fine** tunes gen 2 by up to 50 cents either way, without the drift or spread that detune brings.
- **sub** sets how loud the sub oscillator is, which plays an octave or two below the note. Its wave is SUB WAVE on the page's **SEL** list: sine or square an octave down, or low square or low pulse two octaves down.
- **width** spreads the sound across the stereo field: the unison voices, the grains and more.
- **low cut** takes the lows out of each note before the filter. It's off at 0, then runs from 20 Hz up to 2 kHz. Use it to thin out pads, strings and stabs so they sit above the bass.

#### Play and Play 2

The Play page has the voice **mode** (poly, mono, legato or retrig), **porta** (portamento), the **bend** range (off, 1 to 7 semitones, or an octave) and the sound's **octave**, from two down to two up. Mono restarts the envelopes from where they are, so with a slow release, a new note starts partway up. Retrig is mono with both envelopes starting from zero on every note, which gives the same attack and filter sweep however the release is set. Bass presets come an octave or two down, and the octave moves every note the track plays, including the steps.

Turn **SELECT** once more for Play 2:

- **GROUP** (**KNOB 1**) puts the track with the drums or the melodic tracks. The group decides which throws reach the track, how its fills play and which master filter it goes through (the drums' or the melodic one). A slice track starts as drums and every other Flora track as melodic. Set a slice track to melodic for a sliced vocal or chord, or a synth track to drums for a synth kick. A kit is always drums.
- **pitch env** drops the pitch at the start of every note, from as much as 36 semitones above it, in under a fifth of a second. Use it for kicks and zaps.
- **vel sens** makes the filter cutoff follow how hard you play, so harder notes are brighter.
- **volume** (**KNOB 4**) sets the track's volume.

### Following the conductor

The conductor holds a key, a scale and a chord. When a track follows it, the track's notes move to match. Set how
they move with FOLLOWS CONDUCTOR on the track's **SEL** list. In these examples the conductor is in C major and plays
a D minor chord (D F A), and the track plays C E G. The keyboard in each row shows the notes you hear.

| Mode | What it does | C E G sounds as |
| --- | --- | --- |
| no | The track plays its own notes. | C E G <!-- roll: 0,4,7 --> |
| diatonic | Moves each note by the chord's degree (here 1), counted in steps of the scale. The notes stay in the scale. | D F A <!-- roll: 2,5,9 --> |
| transpose | Moves each note by the same number of semitones (here 2), whatever the scale. | D F♯ A <!-- roll: 2,6,9 --> |
| harmony | Moves each note to the nearest note in the chord. If two are equally near, it goes down. | D F F <!-- roll: 2,5,5 --> |
| degree | The note's place in the scale chooses a note of the chord. The 1st degree gets the chord's 1st note, the 2nd gets its 2nd, and so on around the chord. You hear it in the octave nearest the note. | D A F <!-- roll: 2,9,5 --> |

You can hear the difference between the modes best with a note that is not in the scale. Take C♯ in C major, with
the same chord:

| Mode | What it does with C♯ | C♯ sounds as |
| --- | --- | --- |
| diatonic | The nearest scale note to C♯ is C. Diatonic moves C up one step of the scale and keeps the note a semitone above it. | D♯ <!-- roll: 3 --> |
| diatonic, SNAP on | Moves it down to C first, then up one step of the scale. A note halfway between two scale notes goes down. | D <!-- roll: 2 --> |
| transpose | Simply moves it up two semitones, so it can land outside the scale. | D♯ <!-- roll: 3 --> |
| harmony | Moves it to the nearest note in the chord. | D <!-- roll: 2 --> |
| degree | Moves it to C, and since C is the 1st degree, it gets the chord's 1st note. | D <!-- roll: 2 --> |

With diatonic, a note outside the scale stays outside it, so when the chord's degree is 0, a C♯ plays, records and plays back as C♯. To keep every note in the scale instead, turn on SNAP with **KNOB 4** on the conductor's Engine page. It's off in a new project.

Harmony and degree need a chord. Until the conductor has played one, they behave like diatonic. A step whose
tonality is **ignore** follows nothing.

### Kit

A kit track plays drums. It has eleven keys, which you play on the black keys, and each key has its own drum model. There are simple models such as a kick, a snare and a plucked string, as well as the x models, sophie, clang and the 909 models. To choose the key the knobs edit, press a black key or turn **PRESETS**.

Only three kit tracks can play at once, because each kit takes its own share of the FM-1's memory, even with only one sound in use. If you make a fourth kit track, SoundPlant tells you which track is silent, for example "T4 SILENT, only 3 kits play", and that track's Engine page shows its pads faded behind "SILENT, only 3 kits play". It starts playing as soon as you switch one of the other kit tracks to another engine.

The knobs on the Engine page depend on the key's model:

<img src="img/screen-drum-engine.png" width="240" alt="Engine on T1 kit: the eleven keys as pads, the snare picked; its knobs pitch, length, wires, punch" title="A drum key&#x27;s knobs"> <img src="img/screen-drum-key.png" width="240" alt="The Sound page: the snare&#x27;s model, random, pan and volume" title="The Sound page"> <img src="img/screen-drum-envelope.png" width="240" alt="ENV&#x27;s Kit env page on a drum track: delay, attack, random and length for the whole kit" title="The kit&#x27;s envelope">

| Model | Knobs |
| --- | --- |
| kick | pitch, length, punch, tone |
| snare | pitch, length, wires, punch |
| hat | pitch, length, metal, focus |
| clap | tone, length, spread, tail |
| shaker | color, length, swell, return |
| tambourine | tone, length, jingle, hiss |
| string | pitch, length, bright, pluck |
| conga | pitch, length, slide, drive |
| tom | pitch, length, sweep, rate |
| fm | pitch, length, mod, feedback |
| sample | sample, pitch (24 semitones each way), start, reverse |
| x kick | pitch, length, tone, sweep · click, harm, drive |
| x snare | pitch, length, tone, snap · wire, body, drive |
| x hat | pitch, length, tone, res · noise, metal, drive |
| x clap | tone, length, drive |
| x tom | pitch, length, tone, sweep · noise, fm, drive |
| x rim | pitch, length, tone, sweep · noise, drive |
| x fm | pitch, length, ratio, mod decay · click, index, drive |
| x noise | tone, length, drive |
| sophie | pitch, length, color, metal · model, feedback, sweep, crush |
| clang | pitch, length, color, metal · model, sweep, feedback, fold |
| 909 kick | pitch, decay, attack, sweep · depth, drive, shape |
| 909 snare | pitch, decay, snappy, tone · drive, shape |
| 909 tom | pitch, decay, attack, size · drive, shape |
| 909 rim | pitch, drive, shape |
| 909 clap | tone, tail, drive, shape |
| 909 hat, 909 open | pitch, decay, drive, shape |
| 909 ride, 909 crash | pitch, decay, drive, shape |

The knobs after the dot are on a second Engine page. Turn **SELECT** to reach them.

- The **x models** are the eight drum engines from Omodaka9375's MACHINEDRUM, which is a drum machine that runs in the browser. Their pitch is a note number, where 60 is middle C. Long lengths and high pitches turn the hat into cymbals. On x fm, mod decay sets how soon the brightness falls.
- **sophie** is Matt Estela's Sophie, which makes metallic FM percussion. Turn its model knob to choose the voice: fuse, stack, split, shard, pipe, boom, or its kick. color sets the inharmonic partials, metal sets how much FM, and feedback sets how much the operator feeds itself. Turn sweep right to drop the pitch, or left to raise it. crush lowers the bit depth.
- **clang** is digisophie, which is Sophie as made for the Digitakt. It has two operators, sounds coarser and uses less of the FM-1's time than sophie, and adds a wavefolder, which you set with fold.
- The **909 models** come from athousanddetails' 9W9. They are circuit models of the TR-909's kick, snare, toms, rim shot and clap, with the 909's knobs. On the kick, attack sets the beater's click, sweep sets how long the pitch takes to fall, and depth sets how far it falls. On the snare, snappy sets the wires and tone sets how long they ring. On the tom, size chooses the low, mid or high tom, and attack sets the stick. shape chooses 9W9's distortion (diode, clip, sat, fuzz, pdist, fold, crush), and drive pushes it. Eight 909 hits can sound at once across every drum track, and a ninth takes over the oldest.
- The **909 hat, open hat, ride and crash** are 9W9's cymbals. They play the samples the TR-909 plays its cymbals from (ER-99's, as 9W9 has them), with 9W9's knobs. pitch plays the sample slower or faster, up to two octaves each way, and decay sets how long it rings. As on the 909, both hats play the same sample. To make the hat and the open hat cut each other off, give them the same choke group. The samples are stored beside the firmware, not in it, along with the factory wavetables and the largest letters. The installer writes all of them after an update, which takes a few seconds for about 105 KB. Until it has, these four models are silent, and choosing one shows NO SAMPLES. The wavetable source shows NO WAVETABLES and its picture says "reinstall SoundPlant". The largest text and large type look rougher, and LARGE TYPE says "on (reinstall)". To fix all of this, install again from the site, and the installer writes everything that is missing.

The x models and clang use up to twice as much of the FM-1's time as a voice of a built-in model, and sophie and the 909 models up to three times as much. Even with a kit made of them, the busiest demo stays well within what the FM-1 can do.

On every sound page of a drum track, press a black key to choose the key the knobs edit. On **EDIT**'s pages, the white keys then put that key on the bar's steps, just as on Steps. Tap a white key to add the key to that step, tap again to take it off, and the white keys light where it plays. That way you can shape a sound and write it without leaving the page. To lock a knob on a step, hold its white key and turn the knob, and the key goes on the step if it wasn't there already. To clear the lock, hold **SEL** and turn the knob. To play the kit on the white keys instead, hold **EDIT**, or record.
Turn **SELECT** for the Sound page, and once more for the Sends page, which has the shown key's sends to FX I and FX II. The Sound page has the model, random (a variation on every hit), pan, and volume in dB, and you set the play mode on its **SEL** list: one-shot, gated, loop, or choke group 1 to 3. When you change a key's model, the new model starts from its own knob settings. COPY DRUM copies the drum on the key shown, and PASTE DRUM puts it on another key, in this kit or another. It copies the model, knobs, envelope, filter and sends, which makes it a quick way to start two snares tuned apart. On **ENV**, the **SEL** list has the sound's filter type (SOUND FILTER) and the kit's bus filter (KIT FILTER, on or off) on all four pages.

You can load and save whole kits. On a kit track, **EDIT**'s **SEL** list has **KIT** and **SAVE KIT**. Use KIT to load a whole kit onto the track. You get its eleven keys with all their settings, plus the kit's envelope, filter, LFO and inserts, while the track's level, pan, player and MIDI OUT stay as they are. SoundPlant 2.0 comes with **25 built-in kits** (**SoundPlant** plus **24 studio & genre kits** stored in `res.bin`):

- **SoundPlant** is the default kit a new project starts with.
- **Core Genre Kits**: **Nylon** (studio all-rounder), **House 909** (deep/melodic 909), **DnB Break** (172 BPM snappy break), **Lofi Dust** (warm dusty boom-bap), **Trap 808** (dark trap chest-punch 808), **Synthwave** (80s Linn/gated stadium), **Glitch IDM** (folded Sophie/clang micro-kit), **Atmo Perc** (organic pulse & wood/rim), **Hyperpop** (overdriven synthetic punch), **8-Bit Chip** (crushed NES/Game Boy pulse & LFSR noise).
- **Expanded Studio & Sub-Genre Kits**: **Club 909**, **Electro 808**, **Deep House**, **UK Garage**, **Drill 808**, **Boom Bap**, **Acid 909**, **Industrial**, **Liquid DnB**, **Ambient Dub**, **GameBoy DMG**, **Italo Disco**, **Minimal**, and **Jazz Brush**.

SoundPlant is tuned to C: kick G1, snare G3, low tom C3, high tom G3, conga C4, string C3, fm C5. The other kits keep its layout of keys: kick, snare, closed hat, open hat, clap, low tom, high tom, a percussion hit, a shaker or noise, a cymbal, ride or pluck, and a bell, FM blip or zap, with the two hats sharing choke group 1. That way a pattern plays the same parts on every kit.

SAVE KIT stores the track's kit in one of eight user kits, K1 to K8, named after the track's sound. SoundPlant asks
before it replaces one. After that, KIT loads your kits just like the others, in any project. User kits are kept
with the user presets, and a backup includes them too.

**ENV** on a drum track has four pages. The first two belong to the key shown, and follow its model:

- **Envelope** has attack, hold, decay and delay. Attack rises from silence over up to a second, and hold keeps the key at full level for up to a second. Decay falls to silence, and at "off" the model's own length decides. Delay starts the key up to 60 ms late, for a lazy snare or a flam. The picture draws the shape, and the line above the knobs shows the key's name.
- **Filter** has cutoff (50 Hz to 20 kHz), resonance, env and drive. Env sets how far the key's envelope moves the cutoff, up or down, so with a decay set you get a sweep on every hit. Drive squares off the key while keeping its level. Turn **PRESETS** to choose the type: off, low-pass, high-pass or band-pass. The picture draws the curve, and shows faintly where the envelope takes it.

A key left at its defaults sounds like its model alone and costs nothing extra. The defaults are attack, hold and
delay at 0, decay off, no filter and no drive. The next two pages are for the whole kit:

- **Kit env** has delay, attack, random and length. Delay adds a wait before every hit, random varies every key's knobs on each hit, and length scales the length of every model.
- **Kit filter** works on the kit's bus, after the keys are mixed together, with low cut, compression, drive and high cut. Turn **PRESETS** to switch it on or off.

Each key has its own sends, and a kit has no sends besides those of its keys. Press **FX** and turn **SELECT** to Sends to see the shown key's sends to FX I and FX II, and press a black key or turn **PRESETS** to choose the key. This lets you send the clap into the reverb and keep the kick and the hats dry. In a new kit, the clap and the fm key send a little to the reverb, and the rest are dry.

You can lock a key's own settings too. Hold a step and press **ENV**, and the knobs edit the envelope of the step's key. Turn **SELECT** for its filter. If the step plays the key shown, you edit that key, and otherwise you edit the first key the step plays. The line above the knobs names it.

<img src="img/screen-drum-key-envelope.png" width="240" alt="ENV on T1 kit: the snare&#x27;s own envelope, attack 3 ms, hold 4 ms, decay 550 ms, delay 0, its shape drawn" title="A key&#x27;s envelope"> <img src="img/screen-drum-key-filter.png" width="240" alt="ENV&#x27;s Filter page on T1 kit: the snare through a low-pass at 1.2 kHz, resonance 71 %, the envelope opening it, drive 24 %" title="A key&#x27;s filter">

The **sample** model plays a sample from the bank on the key. For the bank, see [Samples](#samples). Turn sample to choose the sample, pitch to tune it up to 24 semitones either way from its own rate, start to make it begin later, and reverse to play it from the end back to the start. It plays to the end of the sample, or for as long as the key's decay allows. Four sample keys can sound at once, and a fifth takes over from the oldest.

### Samples

SoundPlant carries a bank of samples: seventeen of its own, then thirty-two slots for yours, user 1 to user 32. The sample model on a drum key and the sample source on a Flora track both play them, and the knob shows each one's name.

SoundPlant's seventeen sounds are a 909 kick, snare, hat and clap, a noise sweep, piano, upright bass, strings, brass, flute, an orchestra hit, a vinyl loop, four breaks for slicing (classic, heat, choke and ecstasy), and a singing bowl called bowl. They live in the sample bank, in the FM-1's flash, beside yours. The bank holds 162 KB of sound, about 14 seconds at 22 kHz, and the thirteen sounds other than the breaks take about 100 KB of it. The installer puts them there after your samples. (Before 0.8, they were built into the firmware.) They don't use up user slots, so user 1 to user 32 are all still yours. The sounds keep their own places on the sample knob, so kits, presets and your projects can find them.

If your samples leave no room for SoundPlant's sounds, the installer asks you first. You can make room by storing the
samples it names at a lower rate, install without the sounds, or stop. A lower rate loses everything above half
that rate, and you can't undo it on the FM-1, so keep the original files. Without the sounds, the kits and presets
that use them are silent, and the picture says "install sounds". To add them later, open
[the samples page](https://daemon-summoner.github.io/fm1-soundplant/samples/), press **Add SoundPlant's sounds**, then Send.
You can also run `tools/soundplant_samples.py factory`, and add `--make-room` to make room the same way.

Since 0.7, the four breaks aren't in the firmware either. To add them, press **Add the breaks** on the samples
page, then Send, or run `tools/soundplant_samples.py load breaks`. They take 86 KB. They keep their own places on the
sample knob, so your projects find them by name. Until you add them, the breaks are silent
and the picture says "install breaks". Together with SoundPlant's own twelve sounds they take 163 KB of
the bank, which leaves about 14 KB for samples of your own. For more room, remove the breaks, or press **Leave
out SoundPlant's sounds** (77 KB) on the samples page, then Send. Each sample, the breaks included, also has its own
Remove button there.

To build a kit from your own samples, use **Make a kit** on the samples page. Give each black key a drum model, one
of the samples in the bank or a new file, then name the kit and save it to a user kit, K1 to K8. The page sends any
new samples first. The rest of the kit, such as each key's tuning, envelope and filter, comes from the kit you start
from, so shape it on the FM-1 afterwards and save it again.

The slice modes of the sample source cut a loop into slices, and custom mode plays slices at points you set (see [Custom slices](#custom-slices)). You can make slice points for the sample itself, which every track then starts with. Open [the samples page](https://daemon-summoner.github.io/fm1-soundplant/samples/) in Chrome
or Edge, press Connect, and press Edit slices on a sample. Click the waveform to add a point, and drag a point to move
it. You can also press Start from 4, 8, 16 or 32 to begin with even slices, Add point to split the chosen slice in half,
Remove point to take one away, and Clear to remove them all. Press Play slice to hear the chosen slice in the browser.
On the keyboard, Tab reaches the points as one control. Use the up and down arrows to choose a slice and the left and
right arrows to move its point. Hold Shift and press an arrow to move it further, use Home and End to move it as far as
its neighbors allow, and press Delete or Backspace to remove it. On this page, slice 1 always starts at the beginning of the sample,
so its point does not move. Start from and Clear have no undo, but nothing on the FM-1 changes until you press Send, and
Discard changes reads the samples from the FM-1 again.

After Send, set **mode** to custom on a track with the sample source. If you add four points, the sample plays as five slices, and the notes wrap after the last one.

The samples page also adds wavetables for the Flora wavetable source ("Add wavetables"). **table** then goes on past the nine factory tables, from U1 up to U16, each shown by name ("U1 resonant"). Each one is a WAV file of one of two kinds:

- A **wavetable** has frames of 2048 samples back to back, as Serum and Vital save them. A `clm` chunk in the file can give another frame size.
- A **single cycle** is one wave that fills the whole file.

SoundPlant keeps 16 frames, spread across the table, or the number you ask for, up to 32. Each frame is 128 samples, which is 128 bytes, so a table of 16 frames takes 2 KB, and SoundPlant smooths each frame to the harmonics a 128-sample wave can hold. Wavetables live in the sample bank beside your samples, and each one takes one of the 32 places your samples use, plus room in the bank. To load one from a computer, use `tools/soundplant_samples.py load ... wt:FILE.wav`, or `wt:FILE.wav#8` to keep 8 frames.
You can add your own samples from a computer. Connect the FM-1 to it by USB with SoundPlant running, open the samples page at <https://daemon-summoner.github.io/fm1-soundplant/samples/> in Chrome or Edge, and press Connect to read the samples on the FM-1. From there you can:

- add files (WAV, AIFF, MP3 or FLAC) by dropping them on the page
- replace a sample by dropping a file on it
- rename, move up or down, or remove samples
- set each sample's root note and, for a loop, its bars
- set each sample's quality, the rate it is stored at (a sample already on the FM-1 can only go lower)
- prepare a sample (Prepare a sample, or Edit on one in the list): trim it, set its level, fade or reverse it, mix a stereo
  file down to mono, set its loop and play the result before it goes in. This works without the FM-1 too: download the
  result as a WAV
- set where the slice modes cut a sample, with Edit slices (described above)

Then press Send. The samples already on the FM-1 are kept exactly as they were, unless you lower their quality. Use Quality above the list to choose the rate new samples are stored at. On auto, the page uses the best rate at which everything fits. A sample's own Quality overrides it for that sample. Each sample shows its length, rate and size in KB. Turning the sample knob on the FM-1 skips empty slots so it only stops on samples that are present.

You can do the same from the command line, in the firmware's folder:

```sh
pip install mido python-rtmidi numpy
python3 tools/soundplant_samples.py load kick.wav snare.wav "vox=ah_A3.wav" "pad=pad.wav:57" "amen=amen.wav@1%32k"
python3 tools/soundplant_samples.py info
python3 tools/soundplant_samples.py erase
```

`load` replaces the user samples with the files you give, in that order: user 1, user 2, and so on, up to 32.
Each WAV can be any rate, mono or stereo, 8 to 32 bit. The tool converts it to mono at its own sample rate and
evens out its peak level.

- `NAME=` sets the name shown on the screen (11 characters). Without it, the tool uses the file's name.
- `:ROOT` sets the note that plays the sample at its own pitch on a synth track. Without it, the tool uses a note
  in the file's name (such as "ah_A3"), or C4.
- A loop stored in the WAV is kept.
- `@BARS` marks the file as a loop of that many bars (1 to 16), for the slice modes. The loop then follows the
  tempo, and its root (slice 1) is F3 unless `:ROOT` says otherwise. The tool prints the tempo the loop has at its
  own speed. Trim the loop to exactly its bars first, because even slices are cut from
  the whole file.

The tool keeps the slice points of samples it reads back, such as those in `bank:FILE.bin` or a backup you restore, and of the samples already on the FM-1 when `factory` adds SoundPlant's sounds. It can't make points, so use the samples page for that.

The bank holds 162 KB of sound, and how much fits depends on the rate. Each sample keeps its own rate, and a lower rate fits more:

| rate | keeps sound up to | fits in all |
|---|---|---|
| 32000 Hz (`%32k`) | 16 kHz: bright drums and loops | 9.8 seconds |
| 22050 Hz (`%22k`) | 11 kHz: most sounds | 14.2 seconds |
| 16000 Hz (`%16k`) | 8 kHz: bass, pads, voices | 19.5 seconds |
| 11025 Hz (`%11k`) | 5.5 kHz: lo-fi, sub bass | 28.3 seconds |

Put `%RATE` after a file to set its rate, or put `--rate RATE` right after `load` to set the rate for the rest. Otherwise the tool chooses the highest of 22050, 16000 and 11025 Hz at which everything fits. It prints each sample's rate, length and size, and the seconds left at each rate. A bar at 120 BPM is two seconds, so eight one-bar breaks fit at 22050 Hz. A sample plays at its own pitch whatever its rate, and a loop with `@BARS` keeps the tempo. A higher rate only costs room, plus a little more of the FM-1's time while it plays. One sample can be up to about 14 seconds long at 22050 Hz.

The sound stops while the FM-1 writes the samples, and a fuller bank takes longer. When the screen says LOADED,
the FM-1 has checked every byte. A track that was playing a sample keeps pointing at the same slot, so user 2 is
still user 2, whatever is in it now.

### MIDI

Use the **midi** engine to play an outside synth instead of one of SoundPlant's own sounds. The track makes no sound
on the FM-1. Its notes from the keys, the steps, the arp and strums go out over USB and Bluetooth on the track's
channel, set by MIDI CHANNEL on its **SEL** list. They go out whether or not the track's MIDI OUT is on.

It has eight knobs, four on the Engine page and four more on Engine 2. To reach Engine 2, press **EDIT** and turn **SELECT**. Each knob sends a CC on the track's channel whenever it moves, whether you turn it, a step's lock moves it, or recorded motion plays it back. The picture shows all eight as bars, with the current page's four bright and each one's CC number under it. To change which CC a knob sends, press **SEL** and set KNOB 1 CC to KNOB 8 CC (0 to 119). They start as 74, 71, 73 and 72, which are cutoff, resonance, attack and release on most synths. The next four are 1, 75, 91 and 93: mod wheel, decay, reverb and chorus.

A MIDI track has no envelope, filter, LFO, inserts or sends, so **ENV** and **LFO** take you to its knobs. **FX** shows only Throws. Play keeps its voice mode, porta, bend range and volume, and Play 2 its octave. SCRAMBLE sets the eight knobs at random and leaves their CC numbers alone. The Mix page's mutes turn off sound, so they leave a MIDI track's notes alone, and to mute a MIDI track, you use Arrange. CC 9 on the track's channel still mutes it, but other CCs coming in on its channel do nothing. That way, a synth that echoes CCs back can't change the CC numbers.

### The synth pages

Flora tracks share the same pages for how a sound plays, its envelopes and filter, its effects and its LFO. **EDIT**'s pages start with the sound and end with how it plays: Engine, Slices (in custom slice mode), Osc 2, Mod, Mix, Play and Play 2 (see [Flora](#flora)). A kit has Engine, Sound and Sends pages, and a midi track has Engine, Engine 2, Play and Play 2. ENV, FX and LFO work the same way on every track that makes sound, and what they hold is below.

The Play and Play 2 pages are the same on every Flora track. They are covered under [Play and Play 2](#play-and-play-2), and the volume knob on Play 2 is the track's own level before Mix's.

<img src="img/screen-envelope.png" width="240" alt="ENV: the amp envelope&#x27;s attack, decay, sustain and release, drawn" title="The Envelope page"> <img src="img/screen-filter.png" width="240" alt="ENV&#x27;s Filter page: an lp24 filter at 481 Hz, its curve drawn; PRESETS turns the type" title="The Filter page"> <img src="img/screen-lfo.png" width="240" alt="LFO: a wave LFO at 1/4 moving the filter cutoff, its shape drawn" title="The LFO page">

**ENV** opens on the amp envelope. Its attack, decay and release go from 1 ms to 10 s over most of the knob, and keep going past that up to about 40 s, for slow swells and long, sweeping releases. The filter's envelope works the same way. A MIDI CC reaches only 10 s, so set the longer times by hand. Next comes the filter, with cutoff in Hz, resonance, envelope amount and key tracking. Turn **PRESETS** to change its type: lp24, ladder, lp12, hp12, bp12, off, acid or formant. Acid is the 18 dB diode ladder of the 303 type, with a high-pass in its feedback. Formant is a vowel filter, and its **cutoff** sweeps through the vowels a, e, i, o and u, with **resonance** sharpening them. Then comes the filter's envelope, and last the two mod envelopes (see [Mod envelopes](#mod-envelopes)). **FX** has the track's two inserts (see [Effects](#effects)), then its sends to FX I and FX II, its pan and its level, and then Throws. The two send effects themselves are on **GLO**. **LFO** has the type and its first three knobs on page 1, and its fourth and fifth on page 2.
When you choose a new type, it starts from its own defaults:

| Type | Page 1 | Page 2 |
| --- | --- | --- |
| wave | rate, amount, target | control, shape |
| drift | rate, amount, target | control, envelope |
| wobble | rate, vibrato, volume | envelope, shape |
| pump | source, amount, hold | release |

The wave's shapes are square, sine, ramp, saw and random. Random holds a new value for each cycle, like the sample and hold on an SH-101. Put it on the filter's cutoff for stepped bleeps.

Turn the rate knob left for synced rates, from 2/1 to 1/64, or right to run it free in Hz. Use target to choose a module, and control to choose one of that module's knobs:

- synth: four controls named for the source (analog: wave, detune, shaper, gen 2; wtable: frame, warp, shaper, gen 2; fm: index, decay, shaper, gen 2; chord: spread, shape, shaper, gen 2; modal: bright, damp, shaper, gen 2; sample: start, width, shaper, gen 2), then up to six more of Flora's continuous knobs that those four don't already cover: osc 2's tune, the sub level, width, fine, the gen 2 shape and env>mod.
- envelope: attack, decay, sustain, release
- filter: cutoff, resonance, envelope, key tracking, low cut
- voice: volume, pitch, pan, insert 1 (Insert 1's first knob)

A target marked "free", such as "filter free", keeps running instead of restarting on each note.

The pump ducks the track each time its source plays. Turn **source** to choose a track, the conductor, the throws, the metronome or **kicks**. A kit track as the source ducks on every one of its hits, hats and snares too. **kicks** ducks only on kicks, from every kit track: black key 1, or any key with the kick model. A muted kick still counts. Give the bass, the chords and the pad each a pump on **kicks** with its own amount and release.

#### Mod envelopes

The last two pages of **ENV** are **Mod env 1** and **Mod env 2**. Each is an envelope you point at one knob of the sound, and every note runs its own from its start, as the amp envelope does. Use them for a wavetable scan on every note, a pitch blip at the start of a pluck, an FM depth that falls, or a filter that opens slowly on a pad.

The knobs are attack, decay, release and amount. Release sets how long the envelope takes to fall back once you let go of the key. It starts at the same setting as decay, so the envelope falls after the note just as it does during it. Amount is 0 at the middle, so turn it right to push the target up, or left to pull it down. At the ends it moves the target through its whole range, or 12 semitones for pitch. Press **SEL** for the rest:

- **TARGET** chooses the knob it moves: pitch, the source's own continuous knobs, gen 2's tune, level and shape, fine, sub, width, shaper, env>mod, cutoff, resonance, filter envelope, key tracking, pan or low cut. Turn **ALGORITHM** to step through the ones the track has. There are 23 places the list can point, and the sound only lists the ones that can move smoothly, so choice knobs such as the wavetable's table are left out.
- **SUSTAIN** sets the level it holds at after the decay while you hold the key. It's 0 at first, so the envelope rises, falls and is done. Set it higher for a filter that opens and stays open while you hold a note.
- **LOOP** runs the attack and decay again and again while you hold the key, for a rhythmic wobble on each note.

The envelope adds to the knob, and to a lock on the step, the way the LFO does. The LFO and both envelopes can move the
same knob together. A kit and a MIDI track have no mod envelopes.

MOD VIEW shows what the LFOs and envelopes do to the selected track's newest note while it sounds. A knob that the track's LFO or the shared LFO is moving gets a thin tick on its bar, at the value it has now, and a lock's red dot can show beside it. The Filter page draws its curve at the cutoff you hear, with the filter envelope and the LFOs added, and a faint line stays where the knob is set. On the Envelope pages, a dot travels along the curve as the note goes through its attack, decay, sustain and release. When the track is silent, you still see a free-running LFO and the shared LFO, because they keep moving the sound between notes. The envelopes and an LFO that restarts on each note wait for the next note. MOD VIEW is on to start with. To turn it off, set MOD VIEW to off in Setup's **SEL** list (**GLO**). It pauses while the sound takes more than 80 % of the processor, and comes back once that falls under 70 %.

## Effects

SoundPlant has one list of effects, and you choose from it wherever an effect goes: each track's two inserts, the two send effects FX I and FX II, and Master FX on the whole mix. An effect has the same name, the same three knobs and the same sound wherever it sits, and the fourth knob is always its mix. On an insert and on Master FX, the mix goes from dry to wet. On FX I and FX II, it sets the return level.

### The list

The effects come in four groups, and you turn **PRESETS** to step through them in this order. When you choose an effect, its knobs go to their starting values. Settings that don't fit on the knobs are in the page's **SEL** list, under the effects.

At their starting values, the effects sound about as loud as the sound without them, within about 1.5 dB on a track at an everyday level. So when you scroll through them, you compare sounds, not levels. The dirt effects keep the level, tremolo keeps it on average, and the effects with a dry and a wet sound (chorus, juno, lofi, delay, reverb) are as loud half mixed as dry. Rumble is the one effect that adds level, because its tail rings between the kicks, while the kicks stay as loud as dry.

| Group | Effect | Knob 1 | Knob 2 | Knob 3 | In SEL | Memory |
| --- | --- | --- | --- | --- | --- | --- |
| | off | | | | | |
| dirt | drive | amount: how hard it saturates; the level stays the same | tone: a low-pass after it, 400 Hz to 20 kHz | | | |
| dirt | rat | distort: after the RAT pedal, more gain and darker as it rises | filter: darker turned up | level: at its starting value (80) it's as loud as without the effect, whatever the distortion and however loud the track; turn it to trim from there | | |
| dirt | fold | amount: how far the wave folds over | bias: away from the center it folds one side more | | | |
| dirt | crush | amount: how far the bits and the sample rate drop | bits/rate: to the left it lowers the sample rate, to the right the bits, and in the middle both | | | |
| dirt | ring | depth of the ring modulation | ratio of its sine to the note, 0.25:1 to 7:1 | | | |
| dirt | tilt | pivot, 150 Hz to 6 kHz | tilt: darker to the left, brighter to the right, 6 dB each way at the ends | | | |
| color | tape | amount: worn tape, with saturation and a pitch wow that deepens as you turn it up | tone: the top-end roll-off, 1.5 to 18 kHz | | | for its wow, on FX I, FX II and Master FX |
| color | sampler | amount: an old sampler's grain, 26 kHz and 14 bits down to 11 kHz and 11 bits | tone: its output filter, 2 to 20 kHz | | | |
| color | lofi | rate | bits | smooth | width | yes |
| movement | tremolo | rate: synced divisions to the left, free rates to the right, as on the LFO | depth | pan: at 0 both sides rise and fall together; turn it up and they move apart, until it auto-pans at the top | | |
| movement | phaser | freq | depth: how far the notches sweep | rate | feedback: sharper, more ringing notches | |
| movement | univibe | rate, as on tremolo | depth | vibrato: at 0 you hear the classic chorus; turn it up for the swept sound alone, a pitch wobble | | |
| movement | chorus | rate | depth | feedback | width | yes |
| movement | juno | mode: I, II or I+II, like the Juno-60's three buttons | tone: turn it down for a darker sound, like the Juno's bucket-brigade chips | | | yes |
| movement | autowah | sense: how far your playing opens the filter | reso | decay: how slowly it closes again | | |
| space | delay | time: a note value at the tempo | repeats | tone: how bright the repeats are | fine, width, wobble, smear | yes, a lot |
| space | rumble | decay: how long it rings after each kick | tone: its low-pass, 80 to 320 Hz | | | yes |
| space | reverb | size | decay (the plate: motion) | tone | type, damp (shimmer: shimmer) | yes, by its type |

A knob that chooses from a list moves one value a click. That goes for the delay's time, juno's mode, a synced rate and, in **SEL**, the reverb's type. On a synth track, ring and tape work on each note separately: ring's sine follows each note's pitch, and tape's wow bends every note together. On a kit, on FX I and FX II, and on Master FX, ring uses a ratio of C4, and tape's wow runs through a short delay line.

The delay's **time** runs from 1/32 to 1/4D of the tempo, one value a click, with triplets and dotted values. Use **fine** in **SEL** to move it up to 25 % either way. A delay takes only the memory its time needs, so a short delay leaves room for other effects. It holds at most a second, so below 60 BPM a 1/4 plays at half its time, and below 90 BPM a 1/4D does, and the knob says "max". If you turn the time up and there's no memory for it, the delay keeps the memory it has and plays at half time, and SoundPlant tells you "CAPPED AT 1/8, REMOVE AN EFFECT". To make room, turn off an effect you don't need or choose a smaller reverb. When there is memory, the echoes fade out for a moment and start again at the new time. At 56, **repeats** gives about eight echoes, and each 14 steps up doubles them. At 127 the knob says "hold", and the echoes ring on until you turn it down. **width** sets how far apart the echoes bounce, from the center at 0 to hard left and right at 127. **wobble** makes the time drift slowly, like tape, more with each repeat, and **smear** blurs each repeat a little more than the last, until the echoes turn into a wash. Turn **repeats** up high and add a little wobble and smear, and a single pluck rings on for many bars.

The reverb has thirteen types. Choose one by name in **SEL**, and it starts at its own settings. When you choose the reverb, it starts as **lush S**, a small, wide reverb built like lush (Jon Dattorro's plate) at the scale of the reverbs in Mutable Instruments' Clouds and Rings. It needs the least memory of the smooth types. Turn **TYPE** to go through the types in this order: lush S, the PSX types, lush, shimmer, and the plate last. Nine types are the reverbs the original PlayStation's games used on its sound chip, and their names start with PSX: **PSX room**, **PSX studio S**, **PSX studio M**, **PSX studio L**, **PSX hall**, **PSX half echo**, **PSX space echo**, **PSX chaos echo** (it almost never stops) and **PSX one echo** (a single repeat). They run at the console's 22 kHz, so their top is soft and a little grainy, as the games sounded. **lush** is a smooth, wide plate based on Jon Dattorro's. **shimmer** is lush with its own sound fed back an octave up, so the tail rises in octaves, and its **shimmer** setting in **SEL** decides how much goes back in. **plate** is the reverb SoundPlant started with, after 9W9's. The bigger types need more of SoundPlant's effects memory. If two delays already hold memory, say on a track's insert and on FX I, the largest types aren't offered until one of them goes. On the console types, **size** stretches their delays, from small and metallic up to the console's own at the top. **decay** sets how long the tail lasts, with the console's own in the middle, **tone** darkens the tail below the middle and thins it above, and **damp** softens the reflections. On lush and lush S, size also lengthens the gap before the tail, and damp darkens the tail as it fades. Lush S's size goes from a small room to about half of lush's. The page shows "Reverb" with the type's name under it.

**Rumble** is for techno. It treats the kick's reverb as a bass instrument: it keeps the lowest part of the kick out, filters the tail steeply, saturates it a little, and ducks on each kick so the tail swells back between them. Its decay starts at about 1.8 s, and you can turn it up to eight seconds or down to a short thump at 0. On a kit, rumble hears only the kicks, which are the first key and any key with the kick model, so the snare and hats stay out of it.

The effects marked in the Memory column share one pool of memory with FX I, FX II and Master FX. An effect that holds memory keeps it, so a slot only offers the effects that would find room there now, counting the memory it already has. A delay you change to a reverb, for example, can use the delay's memory. When you turn **PRESETS**, it skips the effects that don't fit, and in the **SEL** list they're dimmed with "no memory" beside them. Pressing **SEL** on one says "no memory" and changes nothing. Turn another effect off or change it, and they come back. A new project's delay and lush S leave room for another delay or two, a few reverbs, or many choruses. A big reverb type takes more than a small one, and the reverb's **TYPE** skips the ones that won't fit.

An effect can still end up where there's no room, from a preset, a kit, a lock, MIDI or a project. It then passes the sound through unchanged (a send stays silent), and its page says "memory full, so it's silent" until something else gives its memory back. When a project loads, it gives out memory in a fixed order: FX I, FX II, Master FX, then the tracks in order, with Insert 1 before Insert 2. So a project that played when you saved it plays the same when you load it. When you stop, a delay's repeats and the tail of a reverb or rumble ring out.

### Insert 1 and Insert 2

Each track has two inserts, one after the other, after its filter and before its sends. Press **FX** for Insert 1, and turn **SELECT** once for Insert 2. Each takes any effect from the list. They work on the whole track, as a pedal would. A chord's notes go through them together, so a driven chord growls as one, and turning the track's level down on the Mix page doesn't change how hard it drives. On a kit, the inserts work on the whole kit, after its bus filter, and the keys' sends are taken before them.

<img src="img/screen-character.png" width="240" alt="FX&#x27;s Insert 1 page on T2: drive, a soft saturation, its curve drawn; knobs amount, tone and mix" title="Insert 1">

The page shows the effect's name, what it does and where it sits, with a picture of what it does to the sound: the curve a sample goes through (the faint line is the sound without it), the delay's repeats, the reverb's rings or the phaser's notches. Use **KNOB 1** to **3** for the effect's settings and **KNOB 4** for the mix, and at mix 0 the insert is off. Turn **PRESETS** to step to the next effect. The **SEL** list has every effect in its groups, then the effect's extras, and you press **SEL** on an effect to use it. The hint at the bottom says what the extras are, such as "SEL type, damp" on a reverb.

You can lock the knobs on a step like any knob: hold the step and press **FX**. To move Insert 1's first knob with the track's LFO, set its **control** knob on LFO page 2 to "insert 1". To move it with the shared LFO, set the shared LFO's destination to "insert 1". Each factory preset carries its inserts, so a preset is a whole sound, and COPY SOUND carries them too.

### FX I and FX II

FX I and FX II are the two send effects, and every track shares them. Set how much each track sends to them on its Sends page: press **FX** and turn **SELECT** twice. Because they're shared, their own pages are under **GLO**, right after Mix, and you can go straight there by choosing FX I or FX II in the Sends page's **SEL** list. Their pages work like an insert's page. Choose any effect from the list, use its three knobs, and turn **PRESETS** for the next effect. **KNOB 4** is the **return**, which sets how loud the effect comes back. An effect on a send returns only the sound it makes, and the track's own sound stays on the track. The keys play the track you were on.

<img src="img/screen-fx1.png" width="240" alt="GLO&#x27;s FX I page: the delay with time, repeats, tone and return" title="FX I"> <img src="img/screen-fx2-hall.png" width="240" alt="GLO&#x27;s FX II page: the reverb, hall, with size, decay, tone and return" title="FX II, the reverb">

The **SEL** list has the effects and the effect's extras, then the send's own **HIGH-PASS** and **LOW-PASS**. On FX I it also has **SEND TO FX II**, which feeds FX I into FX II. A new project starts with a delay on FX I and lush S on FX II, and their high-passes keep the lows dry, so the echoes start at about 130 Hz and the reverb at about 230 Hz. You can also reach them from Mix: turn **ALGORITHM** to FX I or FX II, or press black key 9 or 10. **EDIT** then has the same knobs, and its page 2 has the high-pass, low-pass and feed.

### Master FX

Master FX puts one effect on the whole mix, after the master EQ and before the compressor. To reach it, press **GLO** and turn **SELECT** four times, past FX I, FX II and Master EQ. It's the same page again, with the mix on **KNOB 4**, and at 0 the effect is off. A new project starts with Master FX off. An effect that needs memory shares the pool with the sends and the tracks, and when a project loads, Master FX gets its memory after FX I and FX II and before the tracks. A project from an older version keeps its master tape or sampler, which becomes the effect on Master FX with the same settings.

## Players

Press **ARP** and turn **KNOB 1** to choose the player: off, arp, strum, hold or random.

<img src="img/screen-players.png" width="240" alt="Players: the arp at 1/16, up, one octave, with C4 E4 G4 held" title="The arp">

- **arp** plays the held notes one after another. Page 1 has the rate, the pattern and the range. The rate goes from 1/4D (a dotted quarter) to 1/64, with triplets and dotted 1/8 and 1/16, and the patterns are up, down, bounce, bounce+, played and random. Page 2 has the gate, a style, glide and stereo. **gate** sets how long each note lasts, from 1 % of the time to the next note up to 100 %, where the notes touch. Turn it while the arp plays to open the notes up or tighten them, or lock it on a step. Page 3 has hold and **KEYS**. Turn **KNOB 2** to set KEYS to **chords**, and each key gives the arp a whole chord, built on that key in the conductor's key and scale. It's the chord the strum plays: a triad at first, so in C major the D key arpeggiates D minor. To use another chord, choose strum, hold the chord's keys together, and choose arp again. A step with one note plays its chord the same way.
- **strum** plays a chord from one key, built on that key in the conductor's key and scale. At first it plays a
  triad, so the white keys in C major give the chords of the key: C, Dm, Em, F, G, Am and Bdim. Hold up to eight
  keys together, and they become the chord. You hear them as you hold them. From then on, one key plays that chord
  moved along the scale. A C7 gives Dm7 on D and G7 on G, and a note outside the scale stays where it is. A key
  outside the scale plays the chord exactly as you held it, moved to that key. Use Roll to strum the chord, up to
  one note per step.
- **hold** keeps the notes you play until you play the next ones.
- **random** makes up each step's note from a pool of notes. The steps are its active slots, and you tap a step to switch it on. With no step set, every step plays, and the slots show dim. A step's note only sets the register, and a plain tap gives C4. The pool sets the pitches, and the pattern's length and scale set the grid. To choose the pool, go to Steps, hold a step and press **SEQ**, as you would for a chord. The keys then switch the current pattern's notes on and off. With no pool chosen, it uses all twelve notes, and each pattern has its own pool. A dot under a key marks a note your follow mode allows, which is the conductor's scale, or the notes of the chord for **harmony** and **chord deg**. A track that follows the conductor still harmonizes the notes it makes up. A step's own options apply to them as they do to a written note: ignore the progression, transpose only, or move by the scale. The player's settings are spread over three pages:
  - **density** is the chance a step sounds.
- **new note** is the chance the notes change when a cycle ends. At 0 % the phrase repeats exactly, and at 100 % it changes every cycle.
  - **new beat** does the same for the rhythm: which steps sound, and their timing, velocity and length.
  - **late %** is the chance a step comes late, by a random amount up to half a step. At 0 % every step is on the
    grid. At 100 % every step is late, by anything from nothing to half a step.
- **length** is the length of a cycle, in steps (1 to 64). It counts the track's steps, so it doesn't have to match the pattern. With **new note** and **new beat** at 0 %, a 16-step pattern with a length of 32 makes a phrase that goes twice around the pattern before it repeats. A 32-step pattern with a length of 16 plays the same phrase twice each time around.
  - **vel %** is the chance a step's velocity changes, to anything from half to one and a half times its own.
  - **gate %** is the chance a step's note length changes, to anything from a tenth to twice its own.
  - **oct down** and **oct up** on Players page 3 set how far a note may stray from the step's own octave. They count the octaves below it and above it, 0 to 3 each. At 0 and 0, every note stays in the step's octave. At 1 and 1, notes spread over three octaves around it. A step's own octave is its note's, shown under its **on**. To move a pattern's notes, hold **SEQ** and press **OCT-** or **OCT+**. A step with no note set uses C4.

The arp and the strum play the track's steps too. The arp plays a step's notes for as long as the step lasts, together with any keys you hold. Give the step a longer **LENGTH** for more notes. The strum plays a step with a chord in its direction and roll, and every note ends with the step. A step with one note strums the strum's chord from that note, just as a key does. When you change the player, or turn its hold off with no key down, it lets go of whatever it was holding.

### Generators

A generator writes a track's notes for you, live, as the track plays. Press **ARP** and turn **SELECT** past the player's pages and Weave to reach Gen, and turn **KNOB 1** to choose the MODE: off, seed, turing, euclid or contour. Every track from T1 to T8 has its own, a kit's too. A kit's generator plays the kit's sounds instead of notes.

While a mode is on, the track plays what the generator makes in place of its steps. Your steps aren't touched, and they play again when you set MODE back to off. The generator plays on the track's steps, so the pattern's length and scale set its pace, and its notes stay in the conductor's key and scale. Choosing another MODE puts that mode's knobs back to their defaults.

<img src="img/screen-gen-contour.png" width="210" alt="Gen in contour mode: MODE contour, SHAPE arch, DENS 58%, GRAV 80%, with the notes of the bar drawn as dots above a rising and falling curve" title="Gen">

Each mode has three knobs on Gen, and one more on Gen timbre:

- **seed** makes a groove from a seed number. ROLE says what the track plays: kick, perc, bass, chords, arp, lead or pad. DENS is how many steps sound, and PHRASE sets how the bars relate: AAAB (three alike, then a turnaround), ABAC, call (the bars answer each other) or linear (every bar is new). At first the role follows the track (T1 kick, T2 bass, T3 chords, T4 arp, T5 lead, T6 pad), with DENS at 62 % and PHRASE at AAAB. The seed number is the SEED knob on Gen timbre.
- **turing** is a loop of random notes that you can hold or let drift, like a Turing machine. LEN is the loop's length, from 2 to 32 steps (8 at first), and RANGE is how many octaves it spans, 1 to 3 (2 at first). MUTATE sits at "lock" in the middle, and the loop then repeats exactly. Above the middle, the loop changes as it plays, and the percent is how often. Below the middle it reads "mir": at the bottom of the knob, the loop plays backwards and upside down, and in between it mutates gently. GRAV on Gen timbre is how often a note snaps to a note of the chord the conductor hears (75 % at first).
- **euclid** spreads HITS over STEPS as evenly as it can, and ROT turns the rhythm. HITS go from 0 up to STEPS, STEPS go from 1 to 32 (16 at first) and ROT from 0 to one less than STEPS. HITS starts at 4 on T1, 5 on T2 and 7 on the others. DRIFT on Gen timbre turns the rhythm one more step every 2, 4 or 8 bars, so it travels (2 bars at first), and it stops when EVOLVE is 0.
- **contour** draws a melody along a shape. SHAPE is rise, fall, arch, pend, stab or call (arch at first), DENS is how many steps sound (58 %) and GRAV is how strongly notes snap to the chord (80 %). SYNCOP on Gen timbre is how many notes land off the beat (40 %).

The Garden's ENERGY thickens or thins every generator, and its EVOLVE sets how much a generator changes by itself. See [The Garden Perform Desk](#the-garden-perform-desk-generative-suite).

<img src="img/screen-gen-timbre.png" width="210" alt="Gen timbre: a line over the steps for the timbre motion, SYNCOP 40%, TIMBRE decay, DEPTH 127, ACCENT 63">

Turn **SELECT** once more for Gen timbre. Besides the mode's own knob (SEED, GRAV, DRIFT or SYNCOP), it has three knobs of its own. TIMBRE picks what the generator moves while it plays: off, cutoff, decay, timbre, shaper, pan or all (cutoff, timbre and pan together). It does nothing on a kit. DEPTH is how far it moves the knob (64 at first), and ACCENT is how much the loudness varies from step to step (56 at first). The line on the page is the timbre's path over the steps.

Turn **PRESETS** on Gen or Gen timbre to step the track's seed and hear a new version at once. In turing, euclid and contour, that is the only way to set the seed, besides RE-SEED in the **SEL** list. The **SEL** list has:

- FREEZE TO PATTERN writes what the generator plays into the track's current pattern, as real steps, with the timbre moves as locks. It turns the generator off. Hold **HOME** and press **REC** to undo it.
- RE-SEED rolls a new seed.
- ANCHOR SNAPSHOT remembers the seed and the Turing register. Once it has, SNAP BACK goes back to them.
- HISTORY steps through your saved generations, as the Garden's does.
- OCTAVE moves the generator's notes up or down, from -2 to +2.
- TIMBRE MOTION sets how often TIMBRE moves: with every note (step), as a glide (smooth), once a bar (bar), or only on loud notes (accent).

### Chord Studio

Chord Studio turns the keys into a chord player, with a melody or an arp for the other hand. Press **ARP** and turn **SELECT** to Chord Studio and then to Chord Split. These two pages belong to the project, not to the track you selected.

Chord Studio has four knobs:

- **KNOB 1** sets SPLIT: off, split mel, split arp or full chord. It starts off, and the page says "turn SPLIT on to play".
- **KNOB 2** picks the BANK, the seven chords the left keys play. There are 16: dark trap, midwest emo, neo-soul, liquid dnb, hyperpop, metal phryg, gospel lift, anime jpop, lofi jazz, synthwave, deep house, cinematic, dream pop, rnb velvet, acid modal and pop punk. They are built on the conductor's key. **PRESETS** steps through them.
- **KNOB 3** sets the VOICING: triad, 7th, 9th, open or drop-2.
- **KNOB 4** sets PERFORM, how the chord is played when you press a key: block (all at once), strum, harp up, harp dn, piano, house, emo pluck or trap roll. The last six play the chord as a rhythm for as long as you hold the key.

Chord Split has V-LEAD (root, or smooth, which picks the inversion that moves least from the last chord), L-NBR (slash bass or rhythm chop, below), CH TRK (the track that plays the chords) and MEL TRK (the track that plays the melody). At first they are T4 and T3. Both tracks should be melodic, and the chords sound with whatever sound that track has.

With SPLIT on, the keys are split in two, and the left white keys glow dim:

- On the left, the first seven white keys play the chords I to VII of the bank. The five black keys hold a change on the chord: +9 adds colour, SUS swaps the third for a suspension, INV inverts it, BOR borrows a chord from another mode, and STR strums it. Hold a chord's key and press another left white key. With L-NBR on slash bass, the chord keeps its voicing and takes a new bass note, so you can walk the bass. With rhythm chop, the chord is hit again, harder if the second key is near.
- On the right, the nine white keys play a melody (split mel) or an arp (split arp) on MEL TRK. The notes are drawn to the chord's notes by CHORD GRAVITY. The six black keys change the note you hold: TRL trills it with the next note of the scale, HRM adds a harmony note above it from the chord, 8VA lifts it an octave, 2X repeats it in a fast arp at double speed, FLP flips the arp's direction (in split mel it adds a note a fifth above) and SCP scoops its pitch down while you hold it.
- With full chord, all the white keys play chords, and the second seven play the same chords an octave higher.

The page shows the bank, the track on each side ("L:T4 R:T3"), the name of the chord you hold in big letters, the changes that are on (+9, SUS, INV, BOR, STR, TRL, HRM, 8VA, 2X, FLP, SCP) and a picture of the keys.

The **SEL** list has two groups. Under "chord studio":

- CONDUCTOR LOCK (on at first) makes the chord you play steer the conductor, so every track that follows it moves to the chord.
- CHORD LATCH keeps the chord playing after you let go of its key.
- CHORD OCTAVE moves the chords up or down, from -2 to +2.
- RIGHT ARP SPEED (1/8, 1/16, 1/16T or 1/32) and RIGHT ARP PAT (up, down, updn, conv, rand or synco) set the right-hand arp.
- CHORD GRAVITY sets how strongly the right hand is drawn to the chord, 0 to 100 % (100 at first).

Record with **REC** as you always do, and the chords you play are written onto CH TRK's steps and the melody onto MEL TRK's.

Under "chord progression gen" you can have a progression written for you:

- GENERATE PROG writes a new chord progression of 2, 4 or 8 bars into CH TRK's current pattern. With CONDUCTOR LOCK on, it writes it onto the conductor's steps in the scene too. It won't write onto a kit. Hold **HOME** and press **REC** to undo it.
- RE-TIME PROG writes the same chords again with the PROG TIMING you have set now.
- MUTATE PROG keeps the first four chords and changes the other four, so it shows most with a timing that plays two chords a bar.
- PROG TIMING is the rhythm: 1 / bar, 2 / bar, push 16th, 3-3-2, 2+1+1 turn, stab pulse, emo pluck or half swell.
- PROG STYLE picks the cadences: bank (the chords of the bank you chose), dark minor, anthem pop, neo-soul, midwest emo, phrygian, rave modal or cinematic.
- PROG BARS sets 2 bars, 4 bars or 8 bars.
- PROG SPICE (0 to 127, 56 at first) is how often it adds colour tones, suspensions, borrowed chords and slash basses.
- PROG SEED is the seed. GENERATE PROG moves it on by one each time.

## Arrange, scenes and the song

Press **HOME** to see the whole arrangement. Each row is a track, with its pattern and a playhead. A small meter at
the left of each row shows what the track plays. For COND and THROW, the meter lights while one of their steps
plays. Muted tracks are dimmed. The scene number is at the right. When you cue a scene, its number appears beside
the current one with the beats left until it starts, and its key blinks.

The 16 white keys are scenes 1 to 16. Press **OCT+** to put scenes 17 to 32 on them, and **OCT−** to go back. The dots at the right show all 32 scenes, with a mark beside the ones the keys hold now. The keys follow the scene that is playing.

- While stopped, press a scene's key to switch to it at once.
- While playing, press a scene's key and it starts at the next bar line. Press its key again to switch at once, or press the playing scene's key to cancel the cue.
- To make a key wait for the end of T1's pattern instead, set SWITCH SCENES AT in the **SEL** list to "T1 end".
  The tracks can have different lengths and drift apart, so T1's pattern sets the scene's length. On a 256-step T1,
  that's up to sixteen bars.
- Choose COPY SCENE in the **SEL** list to copy the scene that is playing. Switch to another scene and choose PASTE SCENE to make it the same. It gets the copied scene's patterns, mutes, conductor key and weave. While playing, you hear the change at the next bar.
- Turn **PRESETS** to cue the next scene for the next bar in the same way. It steps through the scenes you've
  made and skips the empty ones, so a turn never makes a new scene.
- Press an empty scene's key to turn it into a copy of the scene that is playing.
- Hold a white key for a second to clear that scene. The playing scene keeps going while SoundPlant asks you to
  confirm. Holding an empty scene's key does nothing.

The black keys mute notes in the scene that is playing. Mutes are part of the arrangement, and each scene keeps its own. Keys 1 to 8 mute the tracks, 9 mutes the conductor, 10 mutes the throws and 11 the MOD track. When you mute a track, its notes stop and what it was playing rings out. On a kit track, the black key mutes it when you let go. To mute the kit's sounds one by one in this scene, hold its black key and press white keys 1 to 11. A lit key means that sound is playing. The first four kit tracks each have their own sound mutes, and the row shows how many are off. A muted sound still drives the pump, and its key still plays when you press it. To change scenes from any page, hold **HOME** and turn **PRESETS**.

The Mix page has mutes of its own, for playing live. They mute a track's sound at the mixer, not its notes, and scenes don't change them. For details, see [Mix and master](#mix-and-master). A track can be muted both ways at once.

<img src="img/screen-song.png" width="240" alt="The Song page: S1, S1 and S2 in a row, a bar each, looping" title="The song">

The knobs on Arrange:

- **KNOB 1** sets the tempo. To set tenths, hold **HOME** and turn it.
- **KNOB 2** sets the groove type: swing, lilt, weave, stretch, drunk, jitter, accent, lazy, push pull, sway or
  swell.
- **KNOB 3** sets the groove amount of the selected track's pattern, from −99 to 99 (the same as GROOVE on Steps).
  Hold **HOME** and it becomes MORPH (below).
- **KNOB 4** sets the selected track's pattern in this scene ("T2 PAT"). **ALGORITHM** picks the track. While it
  plays, the new pattern comes in at the track's next bar line. Use it to set a scene's patterns track by track
  without leaving Arrange. With the MOD track picked, it sets the scene's MOD pattern ("MOD PAT"), or none ("-").

The last row, MD, is the MOD track. It shows the scene's MOD pattern and where it is.

To set the click, hold **REC** while stopped and turn **KNOB 1** (CLICK).

Turn **SELECT** for the Song page. Press a white key to add that scene after the selected slot. Press **OCT+** for
scenes 17 to 32. The knobs move to the new slot, which plays as many bars as the one before it. The first slot
plays four.

- Turn **KNOB 1** to choose the slot.
- Turn **KNOB 2** to change its scene.
- Turn **KNOB 3** to set how many bars it plays, from 1 to 64. A bar is always 16 sixteenths, whatever the patterns' lengths, so a 64-step pattern takes four bars. Hold **HOME** and it becomes MORPH (below).
- Turn **KNOB 4** to choose whether the song loops or stops at the end.

The MOD track follows the song's scenes too. If a slot's scene plays a different MOD pattern, that pattern starts from step 1, and if it plays the same one, the pattern carries on. So a sweep can span a 32-bar slot and go on through the next.

Press **PLAY** on the Song page to play the song from the selected slot. To play it from the top, choose PLAY SONG in the **SEL** list. As the song plays, a bar along the bottom of the playing slot fills up over its bars. In the **SEL** list you can also insert the scene that is playing (INSERT SLOT), repeat the selected slot right after itself (DUPLICATE SLOT), delete a slot or clear the song.

To work on a change, loop it. Select the slot the change goes into, hold **SEQ** and press **PLAY**. SoundPlant plays the
4 bars before that slot and its first 2 bars, then goes back and plays them again until you press **PLAY**. Every track
starts where it would be in the song, so fills, LAST steps and throws come out as they will in the song, and you
hear each edit on the next time around. Notes still held end when the loop goes back, and the effects' tails ring
on. To loop 2 or 8 bars before the change instead, set LOOP LEAD-IN in the **SEL** list. Before the first slot, the
loop takes its bars from the end of the song if the song loops; if it doesn't, the loop plays only the first 2 bars.

A slot can have a riser: noise that rises in pitch and level into the slot's first beat. Select the slot and set RISER
in the **SEL** list to 1, 2 or 4 bars. RISER TAIL sets what happens after the change: the riser stops at once (cut),
or falls away over a beat, a bar or 2 bars as its sound closes down. The riser also feeds FX II more and more as it
rises, so set FX II to a reverb for it to wash out. A slot with a riser shows a small rising mark at its left. When
two risers overlap, the one into the nearer slot plays. Risers play in the song, and in a loop of the change, so you
can hear one as often as you like while you set it.

### Morphing into the next scene

Instead of cutting to the next scene, you can fade into it. While a scene plays, hold **HOME** on Arrange or Song and
turn **KNOB 3**. The knob reads MORPH, from 0 to 100%, and the strip above the knobs shows how far along you are
("S1 > morph S2 50%").

The morph goes toward the next scene that exists after the one playing, wrapping around from the last. It works by
thinning steps, so it only touches the tracks whose mute differs between the two scenes:

- A track the next scene mutes keeps playing, but each step sounds with a chance of 100 − MORPH percent. At 50%,
  about half of its steps drop out.
- A track the next scene unmutes stays silent, but each step comes in with a chance of MORPH percent.
- A track that is muted in both scenes, or in neither, is left alone.

A thinned step is a muted step, so a kit still drives the pump through it. Which steps drop is not random: the same
morph from the same start thins the same steps every time, and a step that is in at 30% is still in at 60%. A
mute throw still mutes the track whatever MORPH says.

Only the mutes morph. Patterns, a kit's sound mutes, the conductor's key and the weave belong to the scene, and
they change when it starts.

Turn MORPH up to 100% and the scene is cued the way a white key cues it, for the next bar line (or the end of T1's
pattern, if SWITCH SCENES AT says so). Until then the tracks already sound as they will in it, and when it starts MORPH
goes back to 0. Turn the knob back down before the bar to cancel the cue. Turn it back to 0 at any other time and
the scene you were in carries on as it was.

MORPH also goes back to 0 when you stop, press a scene's key, turn **PRESETS**, leave Arrange and Song for another
page, solo a track, or when a song plays its own scenes. A project load clears it too. It is never saved. When it
can't start, the header says why: NEEDS 2 SCENES (no other scene exists yet), PLAY FIRST, NOT IN SONG or SOLO IS ON.

### The Garden Perform Desk & Generative Suite

Turn **SELECT** twice from Arrange (under **HOME**) to open the Garden. It combines a **9-Genre Algorithmic Beat Machine** with the **SoundPlant Band RPG**, a stage-by-stage pixel-art musical roguelike incremental RPG driven live by every note you play. A single track's generator lives on its own Gen pages, described under [Generators](#generators).

<img src="img/screen-garden.png" width="210" alt="The Garden: eight pixel-art track bards fighting on Coral Coast at sunset above the four knobs ENERGY, POCKET, CHORDS and BLOOM"> <img src="img/screen-garden-history.png" width="210" alt="The Garden rewound to the third of four saved generations: H3/4 at the top right">

Read the RPG battlefield like this:

- **Eight dynamic track bards.** Every unmuted track fields a bard tinted in its track colour (from the active theme) with its own XP bar along the bottom strip. Each bard's class, sprite and signature attack dynamically match that track's engine or Flora synth type: **Drum** tracks unleash seismic ground fissures, **Acid** tracks lob bubbling acid puddles that burn over time, **Wavetable** tracks fire piercing laser beams (widening with filter cutoff), **FM** tracks (and MIDI tracks) strike with forked chain lightning, **Chord** tracks cast party-buff shockwaves and floating notes, **Modal** tracks loose homing musical arrows, **Sample/Slice/Grain** tracks throw returning boomerang discs, and **Analog** tracks send piercing crescent waves. Muting a track makes its bard stride offstage; soloing brings that bard to center stage; stopping playback gathers the active party around a warm **Campfire Rest**.
- **Stage-by-stage Roguelike Run across six worlds.** In `auto` mode the adventure progresses sequentially like a roguelike run — **1-1..1-3 Boss (Deepwood)** → **2-1..2-3 Boss (Coral Coast)** → **3-1..3-3 Boss (Lantern City)** → **4-1..4-3 Boss (River Valley)** → **5-1..5-3 Boss (Magma Forge)** → **6-1..6-3 Boss (Astral Spire)** → **LOOP 2!** (`L2 1-1`, Ascension `×10` scaling). Each stage takes two brisk waves plus a unique **Stage Boss** (Ancient Ent, Reef Wyrm, Clock King, River Hydra, Magma Titan, Void Seraph), drops a boss relic chest, flashes **STAGE CLEAR!**, and transitions via a cyan/magenta **Portal Warp**. You can also lock any single world from **SEL → WORLD**.
- **Organic waves & Party REPEL.** Each wave spawns distinct enemy archetypes — hopping Slimes, darting ranged Wisps (whose shots your frontline bards **PARRY!**), steady heavy Golems, and Stage Bosses with a top HP bar. Wave HP adapts to your band's live measured DPS so every battle stays lively. If enemies press too close, your frontline unleashes a **REPEL!** shockwave that blasts encroaching foes back across the screen.
- **Relic Chests & infinite incremental scaling.** Defeated enemies and bosses drop glowing chests that trigger a choreographed **1–3× mechanical slot-machine roll** with scrolling drum reels and a magenta-to-turquoise border. Rolls grant and upgrade **7 visualized relics** (Orbit Blades, Synth Fairy, Sky Thunder, Solar Ring, Multishot +1, Crit Nova, Echo Phantom). Damage and live HUD DPS scale infinitely with 3-byte big numbers (`K`, `M`, `B`, `T`, `QA` … `E45+`), and clearing all 6 worlds increments your Loop & Ascension rank (`×10` power and upgraded metallic bard gear & crowns).

With MOTION set to still in Setup, the battlefield freezes completely in place without mutating state.

In large type the battlefield canvas is shorter (`240×82`) while the header, HUD and macro knobs scale up; every world, boss and relic roll adapts automatically.

<img src="img/screen-large-garden.png" width="210" alt="The Garden in large type: a Reef Wyrm boss battle on Coral Coast with larger page labels and knobs">

The knobs:

- **KNOB 1** sets **ENERGY**. Turn it up and the generators play more hits and the band marches faster. Turn it down and they thin out.
- **KNOB 2** sets **POCKET**. Adjusts the live rhythmic feel / groove swing across the beat machine in real time.
- **KNOB 3** sets **CHORDS**. Past "manual" it plays a loop of four chords of its own (pop, minor, dorian, neosoul, lydian, acid, ambient or jazz), in the conductor's key and scale, one chord for every CHORD RATE (2 bars at first). The tracks that follow the conductor follow the chords, and the active chord is named in the top HUD bar beside the world name. At "manual" you play the chords.
- **KNOB 4** sets **BLOOM**. Turn it up to open the cutoff of every melodic track, push their FX I and FX II sends, and widen drum/chord shockwaves. Turn it back to 0 to let go.

The live Beat Machine keyboard on Garden:

- **BLACK 1–8**: Mute or unmute Tracks 1–8 live.
- **WHITE 1–8**: **Tap** to re-roll just that track's pattern in-genre; **Hold (350 ms)** to lock or unlock that track (marked by a gold pip in the HUD) so **ROLL BEAT** keeps it untouched.
- **WHITE 9**: **FILL NOW** — triggers an immediate drum fill / transition into the next bar.
- **WHITE 10**: **SWAP SOUND** — cycles the selected track through curated in-genre sounds (4 alternate drum kits per genre on Track 1, 3 curated Flora presets per melodic role).
- **WHITE 11**: **BREAK / DROP** — toggles between a stripped-back breakdown and full drop.
- **WHITE 12**: **ROLL BEAT** — rolls fresh patterns across all unlocked tracks in the active style.

Turn **PRESETS** to go back through your generations (below). With no generations saved yet, it steps through the CHORDS instead.

The **SEL** list has four groups. Under "beat machine":

- **STYLE** picks the genre template: `any`, `house`, `dnb`, `lofi`, `trap`, `synthwave`, `idm`, `atmo`, `hyperpop`, or `chiptune`.
- **LOAD MODE** chooses between **full template** (loads the genre's curated tempo, kit, Flora presets, sends, genre-matched Auto-Silk master preset, and patterns) and **groove only** (rolls fresh genre rhythms and melodies while keeping your current kits and synth patches untouched).
- **ROLL BEAT** generates a fresh groove in the chosen style across all unlocked tracks, with new seeds every time.
- **COMMIT STEPS** rolls and immediately freezes every generator into editable steps so you can tweak them in **SEQ**.
- **GROW SONG** builds a complete 4-scene song (P1 sparse, P2 core groove, P3 peak across S1 Intro → S2 Groove → S3 Break → S4 Peak) wired straight into Song Mode. **It replaces patterns P1 to P3 of the planted tracks, scenes 1 to 4 and the whole song.** Hold **HOME** and press **REC** straight away and the song, the scenes and the weaves come back, but the patterns don't.
- **FREEZE ALL** freezes every running generator into the pattern the track plays now, steps and timbre locks both, and turns the generator off.

Under "perform", you also find **FILL NOW**, **BREAK / DROP**, and **SWAP SOUND** (matching W9–W11). Under "history":

- **HISTORY** shows where you are in your saved generations ("H3/8"), or "empty". Turn **ALGORITHM** on it to step through them. SoundPlant keeps the last 8, in memory only, saved automatically before and after every roll, grow, and freeze.
- **EVOLVE** sets how much generators mutate automatically over time (0 = freeze).
- **ANCHOR ALL** remembers where every generator is now, and **SNAP BACK ALL** returns to that anchor (and BLOOM back to 0).
- **CHORD RATE** sets how long each chord of CHORDS lasts: 1, 2, 4 or 8 bars.

Under "visuals", **WORLD** picks the RPG backdrop (`auto` roguelike run, or lock `deepwood`, `coast`, `city`, `valley`, `forge`, or `astral`), **ROLL CHEST** triggers an instant 1–3× mechanical slot-machine relic roll, **RESET QUEST** restarts the run from Stage `1-1` and clears relics, and **QUEST SEED** (0 to 99) varies the RNG seed for spawns, crits, and relic rolls. All four only affect the RPG visualizer and are session-only (not saved with the project). The last group, "other", has **RANDOMIZE SOUNDS** and **ALL NOTES OFF**.

## The aux tracks

Turn **ALGORITHM** past T8 to reach the aux tracks. Each one has its own page under **EDIT** and its own steps
under **SEQ**.

- **COND** is the conductor. Its knobs are key, scale, keys to and snap. Set **keys to** to an instrument track, and that track also plays the conductor's keys. With **snap** on, the tracks that follow move their notes diatonically in the scale, and with it off, a note outside the scale keeps its sharp or flat. Play a chord on its keys, and the tracks that follow move to it. Its steps hold the chords you played: to write one, press **SEQ** and a white key. Set the track scale to 4 so each step lasts a beat, or to 16 for a bar. Page 2 is the routing, where black keys 1 to 8 turn each track on or off. Use its **SEL** list to set how each track follows:
  - **no** doesn't follow.
  - **diatonic** moves by the chord's scale degree.
  - **transpose** moves the same distance in semitones.
  - **harmony** moves each note to the nearest note of the chord itself.
- **degree** uses each note's place in the scale to choose a note of the chord. It goes root, third, fifth and so on, around and around, and keeps the note in its own octave.

  The last two are the harmony modes. The conductor's Engine page shows the chord it hears beside the degree. Drum
  tracks never follow.

  Page 3, **Follow**, takes the chords from a track instead. Press that track's black key, or turn **KNOB 1**.
  Press the key again to turn it off. Each time the track plays, its notes set the chord. That's all the notes on
  a step, or the keys held, so a chord part sets the whole chord and a single note sets its triad. This way a chord
  part or a bass line can lead the others. The degree comes from the note's place in the scale, not its octave, and
  the other tracks move the nearer way. In C major, a G takes them down a fourth and an F takes them up a fourth.
  A single leading note is taken as the root of its diatonic triad. In C major, C gives C E G and G gives G B D.
  The leading track plays as written and follows nothing, and it still leads when muted. While a track leads, the
  conductor's own steps rest. Its keys still change the chord, until the leading track's next note. A kit has no
  notes, so it can't lead.
- **WEAVE** holds the weaves. Hold its white keys 1 to 10 to weave T1 to T8, COND and THROW. With latch on, tap once to turn a weave on and again to turn it off. Each track weaves the way its ARP's Weave page sets it. When you record with REC, your weaves are written onto the WEAVE steps. For more, see Weave, above.
- **MOD** moves knobs over many bars. See [The MOD track](#the-mod-track), below.
- **THROW** holds the throws. Use the keys to fire them: the lower octave fires throws on the drum tracks, and the upper one on the melodic tracks. Slice tracks count as drums unless you set their group to melodic on Play 2, and their fills play the pattern's own slices. The slice on the downbeat acts as the kick, the one on the backbeat as the snare, and an off-beat one as the hat, and the octave throw takes them up. A step writes the last throw you played. **KNOB 1** is latch, and with latch on, a key turns its effect on and off.

| Key of the octave | Effect |
| --- | --- |
| white 1 | mute: silences the group |
| white 2 | stutter: a fast loop from where the throw starts |
| white 3 | repeat: a slow loop |
| white 4 | echo: the loop repeats and fades |
| white 5 | build: a fill that builds |
| white 6 | floor: four on the floor (the screen calls it "fm hold") |
| white 7 | jumble: a random fill |
| black 1 | warble: high-passed drums, vibrato on melodic notes |
| black 2 | pan: the sounds move across the field |
| black 3 | octave: drums an octave up, melodic tracks an octave down |
| black 4 | chop: short notes |
| black 5 | ring: long notes |

  When you let go of a loop throw (stutter, repeat or echo), the track comes back in time. It plays the step it would have reached if it had never looped. To have it stay where the loop left it, press **GLO**, open Setup's **SEL** list and set LOOP THROWS to "drift". The track then stays out of step with the others until a scene change or the transport sets it straight.

You can also throw from any track. Press **FX** and turn **SELECT** three times for the Throws page, which has the same keys and the latch, and a MODE knob that switches the keys to the [Glitch Lab](#glitch-lab).

- **FX I** and **FX II** are the two send effects. On Mix, turn **ALGORITHM** to one of them, and **EDIT** has the effect's knobs and the return. Page 2 has its high-pass and low-pass and, on FX I, the send into FX II. For details, see [FX I and FX II](#fx-i-and-fx-ii).

### Glitch Lab

The Glitch Lab is the throws' other mode. A throw changes how a track plays its steps. A glitch takes what the track has just played and chops it up live: stutters, rolls, reversals and scatters, with pitch and volume effects stacked on top. It works on the Flora tracks, the kits and MIDI tracks, and you play it on the same keys as the throws.

To turn it on, open the Throws page (press **FX** and turn **SELECT** three times) and set MODE (**KNOB 2**) to "glitch lab". The other knobs change with it:

- LATCH (**KNOB 1**) set to on makes a key tap start a glitch and the next tap stop it. Set to off, a glitch lasts as long as you hold the key.
- TARGET (**KNOB 3**) chooses the tracks the glitch reaches: all, drums, melodic, or one of T1 to T8. Tracks whose notes are muted on Arrange are left out.
- DEPTH (**KNOB 4**) sets how hard the glitches bite, from 0 to 127. Scatter drops more, a pitch staircase doubles its step from 96 up, and a tape stop dives faster.

With MODE on "throws", the page is the throws described above, and DEPTH and TARGET are not shown.

The lower octave has the time glitches. Hold one and the tracks you aim at stop playing their steps and repeat what they last played instead. Let go, and they play on from where the pattern is. The Lab remembers the last 16 things each track played (a note, a chord or a kit hit), and the "REV" line at the bottom left of the screen counts them for the selected track. A track that hasn't played yet has nothing to repeat.

| Key of the lower octave | Glitch | What it does |
| --- | --- | --- |
| white 1 | stut 1/8 | repeats the last note or chord every eighth |
| white 2 | stut 1/16 | every sixteenth |
| white 3 | ratch 32 | every thirty-second |
| white 4 | buzz 64 | every sixty-fourth |
| white 5 | accel | starts at eighths and speeds up through sixteenths and triplets to thirty-seconds and sixty-fourths |
| white 6 | reverse | plays the last 16 things the track played, newest first |
| white 7 | stop | a dead stop: the notes still sounding are cut and the track goes quiet |
| black 1 | trip 16T | repeats on triplet sixteenths |
| black 2 | decel | starts at thirty-seconds and slows down through triplets and sixteenths to eighths |
| black 3 | gate | repeats every sixteenth, but only where a 16-step gate rhythm is open |
| black 4 | scatter | repeats random ones of the last 16 and leaves out 20 to 51 % of the repeats, more as DEPTH goes up |
| black 5 | loop 4 | loops the last four |

The upper octave has the stack mods. Hold them with a time glitch, or on their own where they can work alone.

| Key of the upper octave | Mod | What it does |
| --- | --- | --- |
| white 1 | pitch up | each repeat steps higher than the one before |
| white 2 | pitch dn | each repeat steps lower |
| white 3 | tape stop | the pitch bends down as you hold it, as far as an octave, and comes back when you let go. It works on its own too |
| white 4 | echo | each repeat is quieter |
| white 5 | swell | each repeat is louder |
| white 6 | build | the build throw, on the tracks you aim at |
| white 7 | jumble | the jumble throw |
| black 1 | oct flip | the repeats jump between an octave down and an octave up |
| black 2 | chop 25 | short repeats, a quarter of their length |
| black 3 | ring 200 | long repeats, twice their length |
| black 4 | warble | the warble throw |
| black 5 | pan | the pan throw |

Pitch up and pitch dn climb one stair at a time and start over after a while. STAIR MODE in the **SEL** list sets the stair: "scale" steps along the conductor's scale (up to seven steps), "semi" goes in semitones (up to eleven) and "fifth" goes in fifths (up to four). From 96 up, DEPTH doubles the step in "scale" and "semi". On a kit, pitch moves the pitch of the hits, by up to two octaves.

The screen shows the glitches you hold joined with "+", the target, a picture of the two octaves of keys with the held ones lit, and "latch on" or "combo hold" at the bottom right. The hint line reads "LOW time glitch, HIGH stack mods, SEL bake to bar".

To write a glitch down, record it as you would a throw. With **REC** armed while the song plays, your keys are written on the THROW track's steps, and with it armed and stopped, one step at a time. A step can hold up to four glitches at once, and they play for as long as the step lasts. They aim where TARGET aims when they play.

In the Throws page's **SEL** list, "glitch lab" has three rows:

- BAKE GLITCH TO BAR writes the glitches you hold, or accel and pitch up if you hold none, into the bar on screen of the selected track. They become steps, tricks and lengths you can edit: ratchets for ratch 32, buzz 64, trip 16T, accel and decel, a ramp or bend trick for pitch up, pitch dn and tape stop, quieter or louder steps for echo and swell, shorter or longer steps for chop and ring, the steps in the bar flipped for reverse, and the steps the gate leaves closed removed for gate. If the bar has no steps, nothing changes and the screen says "NO STEPS". Undo it with hold **HOME** and press **REC**.
- GATE PATTERN chooses the rhythm of the gate glitch, G1 to G8. They are 16 steps long: a classic sixteenth gate, an eighth chopper, a 3-3-2 pulse, a dense stutter, a quarter-note pump, an offbeat gate, a broken garage rhythm and a bar-end dropout.
- STAIR MODE is described above.

Under "perform", the same list has what you need to play a set:

- FILL NOW, when on, makes every FILL step play, as in the bar before a scene change, until you turn it off.
- AUTO-FILL, set to 4, 8 or 16 bars, makes the last bar of every 4, 8 or 16 bars a fill bar.
- CONTROL ALL, when on, turns a knob on every track at once. Turn the cutoff, resonance, filter envelope, decay, release, either send, level, pan, shaper, width, sidechain duck or tilt of a Flora track and the same knob moves by the same amount on every other Flora track. Turn a kit's cutoff, resonance, decay, drive or either send, and the same knob moves on all its other sounds. The screen says "ALL TRACKS". MIDI tracks and the aux tracks don't follow.
- RISER, DROP, MELT and BREAKDOWN are four macros, 0 to 127, turned with **ALGORITHM**. RISER opens the mix's high-pass, adds FX II to the melodic tracks and raises the Garden's ENERGY. DROP switches the master bus to club punch, raises the compressor and closes the melodic tracks' filter. MELT adds FX I, FX II and shaper to the melodic tracks. BREAKDOWN pulls the drums down, high-passes them and washes the melodic tracks in FX II. At 0, a macro puts everything back as it was.
- SNAP STATE saves those knobs on every track, the master bus, the three master filters, the compressor, the drums' level and the Garden's ENERGY, and RELOAD STATE brings them back and sets the macros to 0. A project takes this snapshot by itself when it loads or starts, and the snapshot is not saved with it. A macro you turn first takes a snapshot if there is none, and works from it.

On Mix, a Flora track's **SEL** list has the same "perform" rows (CONTROL ALL, FILL NOW, AUTO-FILL, SNAP STATE and RELOAD STATE), and above them SC DUCK and TILT EQ for the track.

SC DUCK, 0 to 127, makes the track get out of the kick's way. Every time a kit plays its kick, a track with SC DUCK above 0 drops in level and swells back in about a seventh of a second. At 127 it drops almost all the way, and a soft kick ducks it about half as deep as a hard one. It is a per-track version of the pump on Master out, and a track whose LFO is already a pump doesn't use it. TILT EQ tips the track's tone around 900 Hz, like the tilt knob on a hi-fi: below the middle the lows come up and the highs go down, above it the highs come up and the lows go down. 0 and 64 are flat and switch the stage off. Both are 0 and flat in a new project.

### The MOD track

The MOD track moves knobs while the song plays. Use it to open a filter over 32 bars, push a send for a bar, or close the master filter on the drums before a drop. It has no sound and no notes, only lanes. A lane is one knob with values on the steps you choose. Lanes live in the project, so a loop can change slowly with your hands off the knobs.

Turn **ALGORITHM** to MOD and press **SEQ** or **EDIT** to open its Lanes page. MOD has eight patterns, like any track, and each pattern has up to eight lanes, a length and a scale. Turn **KNOB 2** to set the length, from 1 to 256 steps (a step at a time up to 64, then a bar at a time), and **KNOB 3** to set the scale, from a sixteenth a step through an eighth and a beat up to a bar. At a bar a step, 256 steps last 256 bars. Turn **KNOB 1** to choose the MOD pattern the scene plays, or none ("-"). A new scene starts with none, so a lane plays only where you put it. With none, the page says so, and once you choose a pattern for the scene, its lanes appear. The page draws the chosen lane as a line over the pattern's steps, with its values as dots, and the playhead. The line is in its knob's color: a track's color, or white for the master, FX I and FX II. Under it, the grid follows the scale. At a sixteenth a step, there's a tick on each beat and a line on each bar. At a beat a step, there's a line on each bar, and at a bar a step, a tick on each bar and a line every four bars. The top right names the lane, its shape and the pattern's length ("1/2 smooth, 32 bars"). Turn **ALGORITHM** to choose the lane, and turn it past the last lane, or the first, to go on to the next track.

<img src="img/screen-mod.png" width="240" alt="The MOD track's Lanes page: T2 cutoff in T2's colour, a ramp lane from step 1 to step 9 then held, a line on each bar, the playhead at step 4, 1/1 linear, 4 bars; KNOB 1 P1, KNOB 2 16 steps, KNOB 3 4 (a beat a step), KNOB 4 STEP and a dash: no step tapped yet" title="A lane">

To add a lane, press **SEL**. Its list has three parts: "lanes", "this lane" and "new lane". "lanes" lists each lane with its knob and its shape, and you press **SEL** on one to choose it. "this lane" has the lane you chose, with its SHAPE, its target, REMOVE LANE and CLEAR LANE. Under "new lane", use **ALGORITHM** to choose the TRACK (T1 to T8, FX I, FX II or master), the PAGE and the KNOB, as you would find the knob on its own page, and then choose ADD LANE. Or choose LEARN and turn the knob you mean, on any page. It becomes the lane, and the Lanes page comes back. A lane can move any knob of a sound, a kit's keys too, and any knob of FX I and FX II. On the master, it can move the EQ, Master FX, the master filter and Master out. Knobs that choose something, such as an engine, an effect, a type or a model, can't be lanes.

To move a lane to another knob, go to "this lane" and turn **ALGORITHM** on TARGET TRACK, TARGET PAGE or TARGET KNOB. The lane moves at once to the next knob there that can be a lane and that no other lane of the pattern has. Or choose LEARN TARGET and turn the knob you mean, on any page. The lane keeps its steps and values, kept inside the new knob's range, and the knob it left goes back to its own value.

On the Lanes page, the white keys are the pattern's steps, and **OCT−** and **OCT+** show its other bars. A step's key is lit when the lane has a value there. Tap a step to put the knob's current value on it, and tap it again to take it off. Hold a step and turn **KNOB 4** to set its value, which reads in the knob's own units, as on its page. With no step held, **KNOB 4** sets the step you tapped last. That step is outlined, and the knob reads STEP and its number. Here **KNOB 4** only ever sets the lane's values. It never moves the knob itself, which you play on its own page. To take the values off steps, hold them and press **SEL**.

A lane's shape is how it goes from one value to the next. **step** jumps at each value, **ramp** moves in an even line, **slow start** goes slow and then fast, **slow end** goes fast and then slow, and **smooth** is slow at both ends, like an S. A new lane starts smooth. A lane from a project saved before shapes existed is a ramp, because it used to glide. On the Lanes page, turn **PRESETS** for the next shape (after smooth comes step again), and the curve on the screen changes to match. In the **SEL** list, turn **ALGORITHM** on the SHAPE row under "this lane" to go through them. A moving shape goes from each value to the next over the steps between. After the last value, the knob stays there until the pattern comes around. Before the first value, a step lane leaves the knob alone, and the other shapes move there from wherever the knob is. If you change a value while the lane plays, it follows at once, going from where the knob is now to the new next value in its shape.

To record a lane, hold **REC** on Lanes while it plays and turn **KNOB 4**. Your moves are written on the steps as they play.

While a lane holds a knob, the knob shows the value playing and moves with the lane wherever the knob is drawn: on its page, in the Master filter's curves, in an effect's picture and on Mix. A thin tick on its bar shows where the knob itself is set. This is part of MOD VIEW. With MOD VIEW off, the knob shows its own value, and the value playing is a red dot, as for a lock.

When a knob is moved in more than one way, the knob you turn by hand wins. Turning it takes the knob back until the lane's next value, starting from the value playing so it doesn't jump, and that becomes the knob's own value. The lane comes next, from its first value on. While a lane holds a knob, the pattern's own locks and motion on that knob wait. They aren't changed, and they play again when the MOD track lets go. The knob's own value comes last.

When a scene or a song slot starts a different MOD pattern, that pattern starts from step 1. When it has the same MOD pattern as the one playing, the pattern carries on where it is, so a sweep can run across scenes. When the MOD track lets go of a knob, the knob glides back to its own value, or to the pattern's lock on it. That happens with a scene set to none ("-"), with the mute (black key 11 on Arrange), with a pattern that has no lane on that knob, and when you remove the lane. If the next pattern has a lane on the same knob, the lane carries on from where it is instead. When the mute ends, the lanes pick up from where the pattern is. When you stop, every knob goes back to its own value, as the locks do. The MOD track has no MIDI channel. It sends no CCs, and a lane's moves aren't sent out as the knob's CC.

The lanes share their room with the locks and motion. The project holds 96 in all.

## Mix and master

Press **GLO** for the Mix page, with a meter for each track. Each black key belongs to its track, and its mutes are the mixer's: they turn off the track's sound, not its notes. The track keeps playing underneath, so whatever is already in FX I and FX II rings out, and a mixer mute stays as it is whatever the scenes or the song do. The project saves these mutes, but the scenes don't hold them. Arrange's black keys are different, because they mute notes, scene by scene.

- Tap a black key to mute the track's sound. Its own sound and its sends to FX I and FX II fade out over a few milliseconds. Tap it again to bring it back. A crossed speaker replaces the track's number, and its fader dims.
- Hold **SEL** and tap a black key to make the track **wet only**. Its own sound goes off, but its sends stay on, so you hear only its reverb and echoes. A "W" replaces its number. To bring the track back, do the same again, or just tap the key.
- To mute a kit's sounds one by one at the mixer, hold the kit track's black key and press white keys 1 to 11. A lit white key means that sound is heard.
- Hold a black key to solo its track until you let go. Every other track is muted at the mixer. Hold several keys to solo those tracks together. Each key you let go leaves the solo, and when you let go of the last one, the tracks come back as they were. A soloed track is heard even if you had muted it. To keep a solo after you let go, tap the black key twice. The track then stays soloed on every page, and **SOLO** shows to the right of the meters. It stays until you tap a track's black key on Mix again or mute another track there.

A black key is lit when its track is heard, dim when it is wet only, and off when it is muted at the mixer or left out of a solo. FX I and FX II's black keys only select them, and they have no mute. A track whose notes are muted in the scene is dimmed, with a bar under its number, and its meter still moves in gray as its steps go by, so you can tell it from an empty track. Turn **KNOB 1** and **KNOB 2** to set the sends to FX I and FX II, **KNOB 3** to set the pan and **KNOB 4** to set the level. On a drum track, you set the sends for each key on the Sends page of **FX**.

Turn **SELECT** for more pages:

- FX I and FX II are the two send effects (see [FX I and FX II](#fx-i-and-fx-ii)).
- Master EQ has low, mid and high (64 is flat) on **KNOB 1** to **KNOB 3**, and **drive** on **KNOB 4**. At 0, drive is off and the screen says "drive off". Turn it up to drive the whole mix, by up to +8 dB, into a soft clipper just before the limiter. Nothing changes up to about 6 dB under the ceiling. Above that, the peaks are rounded off smoothly, so the mix gets louder and denser, with the tips of the kick and snare shaved and a little grit added. The column at the right of the page rises from the bottom to show how hard you drive, and a gray bar hanging from the top shows how deep the loudest peaks go into the clipper right now. With no bar, nothing is touched, and a short bar means the peaks are just being rounded. If the bar keeps reaching the bottom, the peaks are flattened against the ceiling, with several dB taken off them. You hear that as distortion, so turn drive down.
  **Polish** has no knob: it is the POLISH row in the **SEL** list, under Master EQ, and **ALGORITHM** sets it. It is a
  de-harsh band. It watches the 2 to 5 kHz range and cuts it when that range sticks out above the
  sound on either side of it, which is what a resonant filter parked around 3 kHz does. Evenly bright, dark or noisy
  sound passes untouched. The row sets how far it cuts, up to 9 dB, and only the peaks. It starts at 40 and works
  gently. Turn it to 0 and it is off. Projects saved before polish existed load with it at 40, so they sound a little
  different. The CC for it is 14. Behind the EQ curve, a faint line draws the sound leaving the FM-1: the last 22
  milliseconds of the master output, started at the same point of the wave each time, so a steady tone holds still
  instead of scrolling. It is a flat line when nothing sounds.
  **Boutique master bus (Auto-Silk 8-preset editable mastering suite)** is a finishing stage for the whole mix. It sits after Master FX and before the compressor, and it offers eight stylized presets: **clean** (bypass), **boutique** (flagship 4-band Auto-Silk sweetening, 3.6 kHz silk dip & punchy glue), **analog glue** (British console warmth & silky air), **club punch** (deep mono-locked sub, crisp transient snap & 3:1 punch), **tape warmth** (70s reel-to-reel head bump, rich even harmonics & smooth top), **lofi vinyl** (warm 90 Hz analog record roundness, sweet rolled-off highs, tube/wax saturation & light signal-gated vinyl dust specks), **sp grit** (SP-1200 / MPC boom-bap thump, forward mid bite & pumping squash), and **dream silk** (lush wide stereo halo above 175 Hz & velvety 3.4 kHz silk). Every preset is fully editable right from the **SEL** list on Master EQ and Master out via **BUS FLAVOR**, **BUS A/B** ("A bypass" vs "B active"), **BUS TONE** (spectral tilt from dark vintage warmth to airy sparkle), **BUS DRIVE** (level-matched analog saturation & sub exciter depth), **BUS WIDTH** (mono-safe stereo spread above the mono-sub crossover), and **BUS DUST** (signal-gated analog vinyl dust specks & subtle warm surface floor that fade cleanly to dead silence when playback stops — zero CPU when set to 0 or idle). **PRESETS** on either page cycles the flavors and loads each preset's studio defaults, and Beat Machine templates auto-match the genre's signature master preset (e.g. LoFi → `lofi vinyl`, Synthwave → `tape warmth`, IDM → `sp grit`, Atmo → `dream silk`) alongside dynamic **Polish** (`52`). Older saved projects load their saved flavor with that preset's default trims automatically.
- Master FX has one effect on the whole mix (see [Effects](#effects)).
- Master filter has DJ filters on the drums, on the synths and on the whole mix (below).
- Master out sets the drums' level, the melodic tracks' level, the compressor and the pump. On these pages, the **SEL** list shows their knobs, page by page. It also has BUS FLAVOR and BUS A/B (see Boutique master bus, above), what the pump follows, its release and accent, and the master level.

On Setup, use the knobs to set the lights, the MIDI clock, whether SoundPlant sends MIDI notes, and the theme. The clock can be internal, receive or send (see MIDI, below). Sending notes is on to start with. The theme starts as flora, and you can switch it to tape deck, blueprint, b/w, prism, biolume, acid lab or studio. The page also shows where the tempo comes from (SoundPlant, or a MIDI clock coming in), the USB audio level, the autosave, Bluetooth audio, the Bluetooth MIDI device (see Bluetooth, below) and SoundPlant's version. Under the projects, Setup's **SEL** list shows the version, then TEMPO, the project's tempo, where **ALGORITHM** moves it a whole BPM at a time (hold **HOME** and turn **KNOB 1** for tenths). Below them are the FM-1's own settings, in three groups:

- Bluetooth: BT MIDI, MIDI DEVICE, BT AUDIO and AUDIO DEVICE.
- USB and MIDI: the USB audio level, CLOCK, NOTES, CC IN, OTHER CHANNELS, CC OUT and PROGRAM CHANGE OUT.
- SoundPlant: LIGHTS, THEME, LARGE TYPE (bigger text on the pages), MOTION, AUTOSAVE, LOOP THROWS, KNOB GLIDE, MOD VIEW (see [The synth pages](#the-synth-pages)) and CPU, then ALL NOTES OFF.

Use CPU to set the FM-1's processor speed. It comes set to 360 MHz, and 396 MHz gives about 10 % more room for voices and effects. The new speed starts the next time you turn the FM-1 on, and "(restart)" shows until then. 396 MHz is the top speed the chip's maker gives, but they don't use it for mass production, so it's off to start with. It uses a little more battery and makes the FM-1 a little warmer. If the FM-1 can't start at 396 MHz, it starts at 360 instead.

When a song asks for more than the processor can render, the FM-1 trims voices on its own instead of crackling. It has 16 voices. Once the load has stayed above 85 % it limits new notes to 8 voices and lets go of the newest held notes above that; the limit counts what a voice costs, not just how many sound, so a light sound such as a sub bass takes less of it than a rich one and more of them fit under it. If the load stays above 92 % for another second the limit drops to 6, and a second after that to 4, the least it will go to. When the load has been under 70 % for a second it gives two voices back, and another two each second after that, until all 16 are free. The last page under **GLO** shows the audio load, the voices in use (and the limit, while one holds), the peak since you last heard it, how many times the guard has stepped in and how many blocks were missed.

All of Setup's settings, including the theme, belong to the FM-1, not to the project. Every project you load or start keeps them as you left them. On every page, the header shows the scene that's playing ("S3") before the tempo. The projects are in **GLO**'s **SEL** list. To set the count-in, hold **REC** while stopped and turn **KNOB 2** (COUNT).

**Knob glide** makes a knob you turn by hand take its time. KNOB GLIDE is off to start with. Set it to 1 to 64 bars,
and a knob you turn on a sound page while the sequencer plays no longer jumps. The knob and the saved project show
the value you turned to at once, and the sound walks to it in a straight line over that many bars, counted on the
sequencer's own steps (a bar is 16). It works on the knobs that are smooth, such as a cutoff, a time, a send or a
level, and not on a choice, a switch or a semitone, which still change at once. Turn the same knob again and the walk
starts over from where the sound is, towards the new value. A step's lock still wins on its own step, and the walk
is the sound the locks sit on. Up to eight knobs can walk at once. When a ninth starts, the oldest lands on its
value. Stop the sequencer, or set KNOB GLIDE back to off, and every walk lands on its value. Nothing walks while the
sequencer is stopped. A new project, a loaded project or a new engine on a track ends that track's walks. A MIDI
controller moves its knob at once, and recording a knob's motion writes the value you turned to.

The **LFO** page comes after Master out, and it holds the shared LFO. The project has one, and it moves the tracks you choose. Use it to open the filters of a few tracks together in one sweep, or to make a one-bar loop breathe across a 16-bar section.

- **KNOB 1** sets the shape: off, sine, triangle, saw up, saw down, square or random.
- **KNOB 2** sets the rate, from 16 bars to a sixteenth in time with the tempo, or 0.02 to 10 Hz free.
- **KNOB 3** sets how much, in either direction.
- **KNOB 4** sets what it moves: cutoff, resonance, pitch (up to 12 semitones), pan, volume, the FX I or FX II
  send, or Insert 1's first knob ("insert 1").

Press black keys 1 to 8 to choose the tracks it moves, and their keys light up. The LFO starts again from the beginning when you press **PLAY**, so a long sweep lines up with the bars. On a kit, it moves every sound or just one. Press white keys 1 to 11 to choose one sound, such as a hat's pitch or the snare's send, and press white key 12 to go back to every sound. The "insert 1" destination always moves the whole kit's Insert 1.

**Master FX** puts one effect on the whole mix, after the EQ and before the compressor. You can choose any effect from the list the inserts and FX I and FX II use. For details, see [Master FX](#master-fx).

**Master filter** has three DJ filters, one knob each. **KNOB 1** filters the drums: every kit track, and what they send to FX I and FX II. Their reverb and echoes follow the filter, while what is already ringing in FX I and FX II rings out. **KNOB 2** filters the melodic tracks and what they send, before the drums and the FX returns join them. **KNOB 3** filters the whole mix, returns and all, after the compressor and the pump and before Master EQ's drive and the limiter. Turn a knob left of the middle for a low-pass that closes from 20 kHz down to 60 Hz, or right of it for a high-pass that opens from 20 Hz up to 8 kHz. In the middle (62 to 66) the filter is off and the sound is exactly as it would be without it, and a new project starts there. **KNOB 4** sets the resonance of all three, up to a strong peak at the cutoff, and the level is made up for it so a resonant sweep doesn't jump. A filter glides as you turn it, by hand or over MIDI, and fades in when you leave the middle. To take the drums out for a breakdown, turn **KNOB 1** to the left and leave the bass and chords playing. To thin the synths under a full kick, turn **KNOB 2**. For a build, open the mix's high-pass, and drop it back to the middle on the one. The screen draws each filter's curve, and each knob's bar grows from the middle, to the left for a low-pass and to the right for a high-pass.

A kit's sends go through its own filter too, just as its sound does. That's the dynamic filter on the Filter page under **ENV**. A kit's inserts don't reach its sends, so a kit with drive on Insert 1 sends clean hits to FX I and FX II.

**Pump** is **KNOB 4** on Master out. Each time the kick plays, it lowers the mix by up to 24 dB and lets it swell back up. That's the big-beat breathing of house and French touch. When a kit drives the pump, through its kick or as a kit track, it lowers the melodic tracks and leaves the drums alone, so the kick keeps its punch. When a melodic track or the metronome drives it, it lowers everything. Accented kicks pump harder. The pump works even with comp at 0, and even when the kick is muted. So a silent kick can drive it: write a kick on a track, mute it, and the mix breathes to a beat nobody hears. At 0 the pump is off, and a new project starts there. Its **SEL** list has these rows:

- **pump source** sets what drives the pump. **kick** means any kick of a kit: black key 1, or any key with the kick model. **T1** to **T8** means that track. On a kit track, that means its kicks, so one kit's kick drives the pump and another's doesn't. On a melodic track, it means any note, whether it's a bass, a chord or a muted ghost track. **metronome** means the click, on every beat while it sounds.
- **release** sets how fast the mix swells back, from 10 ms to 1.5 s. It starts at 107 ms. Long releases breathe
  across the beat, and short ones only nick the kick's tail.
- **accent**, when on, makes each hit pump by its velocity, so a soft hit pumps about half as deep as a full one.
  When it's off, every hit pumps fully.
- **master level** sets the output level, which is the drive into the limiter. 100 is unity.

The limiter is the last thing in the mix. It reads ahead (1.5 ms), judges the peaks between the samples too, and keeps
the mix under -1 dBTP of the mix's own full level, however hard you drive it. Hi-hats, noise and tones in the top
octaves can read up to three quarters of a dB over that, because it reads the in-between peaks at one point halfway
between the samples. The MASTER knob on the side only turns the sound down from there.

This pump works on the whole mix. A track's own pump LFO (above) still ducks just that track. Use the track's pump LFO for a bass that gets out of the kick's way while the rest plays on.

<img src="img/screen-mix.png" width="240" alt="Mix: a meter for each track while playing; knobs fx I, fx II, pan and level" title="The mixer"> <img src="img/screen-sends.png" width="240" alt="FX&#x27;s Sends page: the track&#x27;s sends to FX I (delay) and FX II (reverb lush), its pan and level" title="The sends"> <img src="img/screen-master.png" width="240" alt="Master EQ: low, mid and high, flat at 64" title="Master EQ"> <img src="img/screen-master-filter.png" width="240" alt="Master filter: three curves, the drums' a resonant low-pass at 5.8 kHz, the melodic group's and the mix's high-passes at 73 Hz; knobs drums LP 5.8 kHz, mel HP 73 Hz, mix HP 73 Hz, res 90" title="Master filter"> <img src="img/screen-master-out.png" width="240" alt="Master out: bars for drums, melodic, comp and pump; knobs drums 100, melodic 100, comp 30, pump 4.0 dB" title="Master out">

### Bluetooth

SoundPlant can play through Bluetooth headphones or a Bluetooth speaker, and it can connect to a Bluetooth MIDI keyboard or controller. You set both up on Setup, which also shows what each one is doing. Next to **BT audio** it shows off, the name of the device playing, or what it's doing, and next to **BT MIDI** it shows off, on, or the name of the MIDI device connected. When you press **SEL** on Setup, the list opens on BT MIDI. Its Bluetooth rows come in two pairs:

- **BT MIDI** turns Bluetooth MIDI on or off. To switch it, turn **ALGORITHM** or press **SEL**. When it's off, the FM-1 stops showing up as a Bluetooth MIDI device and lets go of any computer, phone or MIDI device connected. Bluetooth audio keeps working. BT MIDI is on to start with.
- **MIDI DEVICE** shows the MIDI device connected, "choose", or "BT MIDI off". Press **SEL** to choose one. If BT
  MIDI is off, turn it on first.
- **BT AUDIO** turns Bluetooth audio on or off. To switch it, turn **ALGORITHM** or press **SEL**. Turning it on connects the device you used last.
- **AUDIO DEVICE** shows the headphones or speaker playing, or "choose". Press **SEL** to choose one.

To connect headphones or a speaker, put them in pairing mode, then press **SEL** on AUDIO DEVICE. The list's first line tells you what to do. It says "looking for devices..." while SoundPlant looks, "choose one and press SEL" once it has found some, or "none found. Turn on pairing". The devices you've used before come first, marked "paired", and the one in use shows "playing" or "connecting" instead. After them come the devices SoundPlant found, marked "new". Turn **SELECT** to one and press **SEL** to connect. A new device is paired and remembered, and SoundPlant remembers four. While Bluetooth audio plays, the FM-1's own speaker and headphone jack are silent. The sound reaches your ears 150 to 300 ms after you play, so use it for listening, not for playing in time.

- **LOOK AGAIN** looks for devices again. The sound stops for a moment while it looks, because the radio can't look
  and play at once.
- **FORGET** forgets a remembered device. Choose the device with **ALGORITHM** and press **SEL**. SoundPlant asks first.

SoundPlant keeps both settings when you restart. BT MIDI stays off if you switched it off. When BT AUDIO is on, SoundPlant reconnects the device you used last. A new project, and every project you load, keeps these settings as they are.

To connect a MIDI keyboard or controller, switch it on, then press **SEL** on MIDI DEVICE. SoundPlant looks for Bluetooth MIDI devices while the list is open, and the list's first line says so. The devices it finds are marked "found". Turn **SELECT** to one and press **SEL** to connect. Its notes and CCs play SoundPlant just as a computer's would, and what SoundPlant sends goes to it too. To disconnect it, press **SEL** on MIDI DEVICE again, then on DISCONNECT. SoundPlant has one Bluetooth MIDI link at a time, so while a computer or phone is connected to the FM-1, SoundPlant can't connect to a device.

In both lists, press **SAVE** or **SEL** to connect the device you've chosen, and press **HOME** to go back.

When a phone or an app asks for a code to pair with the FM-1, the header shows the code on every page ("PIN 042613"), and the screen reader says it. Type it on the phone.

### MIDI

SoundPlant speaks MIDI over USB and over Bluetooth, and it works the same on both. What comes in from either one plays,
and what SoundPlant sends goes out on both.

While SoundPlant runs, the FM-1 shows up as a Bluetooth MIDI device, unless BT MIDI is off. Its name is "FM-1" and four letters and digits of its own ("FM-1 5132"). The name stays the same every time, so you can tell two FM-1s apart. On a Mac, open Audio MIDI Setup, choose Window > Show MIDI Studio, click the Bluetooth button, and click Connect next to your FM-1. On an iPhone or iPad, connect from the app you play with. Most apps have a Bluetooth MIDI button in their MIDI settings. Bluetooth bunches messages together, so SoundPlant plays a clock that comes over Bluetooth by the times the sender stamped on it. The tempo is as steady as over USB, but about 75 ms late. To line SoundPlant up with your DAW, set the DAW's clock delay (or MIDI sync offset) to send the clock about 75 ms early. Notes and CCs play as they arrive.

Use Setup's **CLOCK** knob to decide who keeps time:

- **receive** is the setting to start with. SoundPlant follows a MIDI clock coming in, with its Start, Continue and
  Stop, and sends no clock. With no clock coming in, it plays at its own tempo. Half a second after a clock stops,
  it goes back to its own tempo.
- **send** has SoundPlant keep time and send its clock, with Start, Continue and Stop, over USB and Bluetooth. It
  ignores any clock or Start and Stop coming in.
- **internal** has SoundPlant keep time without following or sending a clock.

Each track has its own channel. T1 to T8 start on channels 1 to 8. To put a track on another channel, use MIDI CHANNEL on the track's **SEL** list (**EDIT**). The track sends its notes and CCs on that channel, and notes and CCs that come in on it play the track. Several tracks can share a channel: they all send on it, and a note that comes in plays them all. FX I is on 9, FX II on 10, and the master and the scenes on 11, as long as no track is set to that channel. Notes on any channel that no track is set to (12 to 16 to start with) play whichever instrument track is selected. If the conductor or the throws track is selected, those notes play the last instrument track you had selected. To keep those channels free for other gear on the same MIDI connection, set OTHER CHANNELS in Setup's **SEL** list (**GLO**) to **ignore**. SoundPlant then ignores everything on a channel that no track, FX or the master is on, including CC 113 to 116. Like CC IN, OTHER CHANNELS belongs to the FM-1 and is kept across projects. Notes on 9 and 10 do nothing while FX I and FX II have them. On a kit track, notes 36 to 46 (C1 to A#1) play black keys 1 to 11, both coming in and going out. Other notes do nothing on a kit. Pitch bend on a track's channel (or on a channel no track is set to) bends that track up to 2 semitones either way.

A sustain pedal (CC 64) works on the tracks of its channel, the same as their notes. While it's down, keys you let go keep sounding until the pedal comes up. Notes you record while it's down last until it comes up.

You can also record SoundPlant on a computer over USB, where it appears as an audio input with ten channels at 44.1 kHz. Channels 1 and 2 carry the master, as you hear it. Channels 3 to 10 carry tracks 1 to 8, one track each, so you can record every track on its own. Each track's channel has the track at its level, before its pan, with its own filter and inserts. The send effects and the master's EQ, Master FX, filters, compressor and pump are only on channels 1 and 2. A track muted on Arrange or at the mixer is silent on its channel. To set the level of all ten, use USB audio on Setup's **SEL** list. With **follows volume**, MASTER sets it. With **full level**, the speaker follows MASTER and the recording stays at full level. With **stereo**, the master is recorded at full level, as with **full level**, and channels 3 to 10 are silent. Use **stereo** when you only record the master, because sending the tracks takes some of SoundPlant's time, which a busy song may need.

On Windows, a DAW such as Reaper uses one audio driver at a time. With WASAPI or ASIO, SoundPlant and the device you
listen on must run at the same rate. Most headphones and speakers are set to 48 kHz, so set yours to 44.1 kHz too:
open Windows' Sound settings, choose the output device, and set its format to 44100 Hz. If it has to stay at
48 kHz, choose DirectSound in your DAW instead, which converts between the two rates. A bridge such as ASIO4ALL also
converts, but what you hear through it can distort. The recording itself stays clean.

The TRS jack is a MIDI input. Notes, CCs, Program Change, and MIDI clock with start and stop all work from it, just as over USB. Only SysEx doesn't. The FM-1 has no MIDI out jack, so SoundPlant sends only over USB and Bluetooth.

Each track's **SEL** list on **EDIT** has MIDI OUT and MIDI CHANNEL. With MIDI OUT on, the track's notes go out on
its channel, as long as Setup's NOTES is on too. A track on the midi engine sends its notes either way. MIDI OUT is on in a new project. To play an outside synth that
listens on a fixed channel, set the track's MIDI CHANNEL to that channel. If a note is still sounding when you change
the channel, it ends on the old one.

Notes that come in play the track, and record, but SoundPlant doesn't send them back out. It doesn't send the arp or
strum they start either, so a DAW that sends them back doesn't cause a loop. The keys you play on SoundPlant and the
sequencer's notes do go out. A track's arp, strum or hold follows the last key that played it. So if a note from
your DAW joins an arp you're holding on SoundPlant, the arp stays off MIDI out until you play a key on SoundPlant again.

A CC moves the matching knob or switch, scaled to its range. On a channel no track is set to, it moves the knob or
switch of the selected instrument track.

| CC | Synth track | Kit track |
| --- | --- | --- |
| 7 | level | level |
| 10 | pan | pan |
| 91 / 93 | send I / send II | every sound's send I / II, moved by the same amount |
| 9 | mute (64 and up: muted) | mute |
| 74 | cutoff | the bus's hi cut |
| 71 | resonance | the bus's low cut |
| 73 | attack | kit attack |
| 72 | release | kit length |
| 75 | decay | - |
| 5 | glide | - |
| 1 | LFO amount | - |
| 76 | LFO rate (on a pump, its source) | - |
| 94 / 95 | Insert 1 mix / Insert 2 mix | Insert 1 mix / Insert 2 mix |
| 16-26 | - | mute sound 1-11 (64 and up: muted) |
| 80-90 | - | pan of sound 1-11 |
| 102-112 | - | level of sound 1-11 |

| CC | FX I / FX II | Master |
| --- | --- | --- |
| 7 | return level | level |
| 14 | - | polish |
| 16-18 / 19 | the effect's knobs 1-3 / the return | EQ low / mid / high / drive |
| 20-23 | - | Master FX: the effect / knob 1 / knob 2 / mix |
| 24-27 | - | drums level / melodic level / comp / pump |
| 28 | - | pump release |
| 29 | - | Master FX: knob 3 |
| 30 / 31 | - | Master filter: the drums' filter / the melodic filter |
| 74 / 75 | low-pass / high-pass | Master filter: the mix's filter (74) |
| 71 | - | Master filter: the resonance (all three) |
| 93 | feed into FX II (channel 9 only) | - |

To have a controller's knobs follow the FM-1's, send CC 113 to 116 on any channel. They turn **KNOB 1** to **KNOB 4** on the page on screen, for the track that's selected, so the same four knobs reach every engine's own knobs and every page. With CC IN set to relative, each value is a turn. SoundPlant doesn't send these CCs back out. With OTHER CHANNELS set to ignore, they work only on the channels SoundPlant uses.

A mute CC (CC 9, or 16 to 26 on a kit) works like a black key on Arrange. It mutes the track's notes and is saved into the scene that's playing. The Mix page's mutes turn off the sound, and they have no CC. The mutes for a kit's sounds work on the first four kit tracks, as on Arrange. While you record, a CC on a track's parameter records into that track's own automation. That works while you hold **REC** during playback, and while you record with **REC** held and **PLAY** pressed.

To choose scenes 1 to 32 over MIDI, send Program Change 0 to 31 on channel 11, or notes 36 to 67 (C1 up) on that channel. This works like Arrange's white keys, and SWITCH SCENES AT decides when the change happens.

Use CC IN, in Setup's **SEL** list (**GLO**), to tell SoundPlant what a controller's knobs send. **absolute** is the setting to start with, for pots and faders. A CC's value is where the parameter goes. **relative** is for endless encoders that send relative values. On a Launchkey, set its encoders to relative. Each message turns the parameter by its amount, in the knob's own steps, so nothing jumps when the FM-1's value and the encoder's disagree. Both of the usual relative codes work: values around 64 (65 is +1, 63 is -1) and signed values (1 is +1, 127 is -1). Mutes work the same in both settings, because a mute is a switch. A value of 64 or more mutes, and less unmutes, so a pad that sends 127 and 0 mutes and unmutes. Like CC OUT, CC IN belongs to the FM-1 and is kept across projects.

CC OUT is in Setup's **SEL** list (**GLO**) and is on to start with. With it on, when you turn a mapped knob or change a mapped **SEL** row by hand, SoundPlant sends its CC on the track's channel, as long as the track's MIDI OUT is on. FX I, FX II and the master always send. Apart from mutes, SoundPlant never sends back what comes in. It never sends locks, automation or presets either. It doesn't send a kit's CC 91 / 93, because each sound's own send is a separate parameter, and that isn't mapped.

Mutes are the exception. With CC OUT on, whenever a track's mute changes, SoundPlant sends CC 9 on the track's channel (127 muted, 0 playing), as long as the track's MIDI OUT is on. It sends it however the mute changed: on Arrange, by a scene, or by a CC 9 that came in. That way a controller's mute pads follow SoundPlant. When the change came from the controller, SoundPlant sends back the same value, so nothing changes there. Only the notes' mutes are sent. The Mix page's mutes and solo send nothing.

PROGRAM CHANGE OUT comes after CC OUT in Setup's **SEL** list and is off to start with. With it on, when the scene changes
on SoundPlant or when you load a project, SoundPlant sends that scene's Program Change on channel 11. A scene change that
came in over MIDI isn't sent back.

## Saving

When you turn the FM-1 on, SoundPlant opens the project you saved or loaded last. It saves by itself three seconds
after your last change, but only once it is stopped and silent, because writing to the flash would cut the sound.
Until it saves, the header says "unsaved" and **SAVE** lights. Press **SAVE** to save at once.

To save to another slot, hold **SAVE** and press white key 1 to 3. You can also choose SAVE TO on **GLO**'s **SEL** list and turn **ALGORITHM** to the slot. If the slot holds another project, SoundPlant asks first. NEW PROJECT starts in the first empty slot. If all three slots are taken, the new project has no slot, and it isn't saved until you use SAVE TO. To save only when you press **SAVE**, press **GLO**, go to Setup and set AUTOSAVE to off in its **SEL** list. That setting applies to every project.

To load another project, hold **HOME** and press white key 1 to 3. The song stops. If you have unsaved changes,
SoundPlant asks first: **SEL** is yes and **HOME** is no. A slot with no project says so, and nothing changes. You can
also pick LOAD PROJECT on **GLO**'s **SEL** list and turn **ALGORITHM** to the slot.

**Demo song.** After Project 3, LOAD PROJECT lists SoundPlant 2.0's flagship built-in demo (`Demo: Night Club`, an upgraded 88-bar 126 BPM House showcase with refreshed 2.0 sounds and Scene 6/7/8 drum fills — trimmed to one built-in song to keep extra flash headroom for presets and features). A demo
loads like a project, with the same question first if you have unsaved changes, but it has no slot of its own. It never
touches your three projects or your presets, and SoundPlant never saves it by itself, so after a change the header
keeps saying "unsaved". Turning the FM-1 off and on opens the project you saved or loaded last, not a demo. To keep a
demo, or your changes to it, press **SAVE**, or pick SAVE TO and turn **ALGORITHM** to a slot. The song goes into
that slot whole, and it is yours from then on. **SAVE** picks the first empty slot. If all three are taken, SoundPlant
asks before it replaces the project in the slot SAVE TO shows. Holding **HOME** and a white key loads your slots only.

A new project starts with a band chosen at random from the factory presets. T1 gets the kit. T2 to T8 get a mono bass, a polyphonic synth, a pad, a mono lead, keys, an effect, and a pluck, bell or voice, and T2 to T8 follow the conductor. To choose another band for T2 to T8, use RANDOMIZE SOUNDS on **HOME**'s **SEL** list. It asks first, and it keeps your patterns, the kit and the mix. A project saves every knob as you left it, not the preset it came from.

Projects have no names. Each project is its slot. **GLO**'s **SEL** list shows them as PROJ 1, PROJ 2 and PROJ 3, each with its tempo and scenes, and marks which slots are empty and which one is open. SAVE TO shows the slot it will save to the same way.

SoundPlant loads projects saved back to 0.5-beta and converts them. A project from before Flora comes in with each synth track as the Flora source nearest to its old engine: FM, wavetable, chord, modal, sample, slice (as Slice 8) or grain, and the rest as analog, with the 303's acid filter kept. Kit and MIDI tracks stay as they were. The scenes go into the thirty-two scenes, and a 0.5-beta project gets MIDI notes switched on and every track's MIDI OUT on, each track on its own channel. A project from before the master polish loads with polish at 40, and one from before the Boutique master bus loads with the bus on at boutique (see [Mix and master](#mix-and-master)), so it can sound a little different. Projects saved by this version don't open in older versions.

You can keep the three projects, the user presets and kits, and your samples on a computer, and put them back later. Open <https://daemon-summoner.github.io/fm1-soundplant/backup/> in Chrome or Edge with the FM-1 connected by USB. A backup holds the projects as they were last saved, so save anything you want in it first. Putting a backup back replaces all three projects and the presets. SoundPlant asks first on its screen, and only while it's stopped. Press **SEL** for yes or **HOME** for no. Once you say yes, the page sends the samples too. This takes about 20 seconds, and the sound stops while they are written. If the backup was made before the page kept samples, your samples stay as they are. To do the same from a terminal, run these in the firmware's folder:

- projects and presets: `python3 base/tools/fm1_backup.py backup FILE --magic LM8B` and `restore FILE`
- samples: `python3 tools/soundplant_samples.py backup FILE` and `restore FILE` (its `restore` also takes the backup
  page's file)

**More demo songs.** The Backup page's "Put demo songs on my FM-1" card puts any of the emulator's demo songs into
your empty project slots, one song to a slot. It takes a backup first and changes nothing else: a slot that holds a
project, your presets and your samples stay as they are. The FM-1 asks first on its screen, as for any restore (**SEL**
yes, **HOME** no). If all three slots hold a project, the page says there is no room.

**Editing a backup.** The Project page, <https://daemon-summoner.github.io/fm1-soundplant/project/>, opens a
backup file and lets you change a project on a computer: the tempo, each track's name, level and pan, the steps of
every pattern, the scenes and the song. It saves a new file and leaves the one you opened alone; put the new one back
with the Backup page. It checks the result against what the FM-1 can store and won't save one it can't. Everything
else in the file goes back exactly as it was, so the presets, the samples and the sound settings stay. The same page
saves a pattern or a scene as a MIDI file, and reads a MIDI file into a pattern after a preview that lists what it can't hold.

To keep a track's sound, go to a sound page, hold **SAVE** and press white key 1 to 16. The sound becomes that
user preset, U1 to U16. For U17 to U64, use SAVE AS PRESET on the page's **SEL** list.

To load preset packs or share your own, use the site's Presets page (<https://daemon-summoner.github.io/fm1-soundplant/presets/>) in Chrome or Edge, with the FM-1 connected by USB. It shows a library beside the FM-1's 64 user presets and 8 user kits. Open a preset pack, a backup, or a Juno-106 or Prophet-5 bank of your own. A bank is a `.syx` file, and the page turns its patches into Flora analog sounds. Drag the presets and kits you want onto the FM-1's slots, or select several and click a slot to fill the slots from there on, then press **Send to the FM-1**. SoundPlant saves each one and says so. Sending replaces only the slots you filled. To rename a preset or kit on the FM-1, use **Rename** beside it, type the name (up to 11 characters) and press Enter. To keep what the FM-1 holds as a pack, to share or to put back later, use **Save the FM-1's presets**.

## Export a song

Use the export page to make a WAV file of a project's song, or of one of its scenes played up to 16 times. Open <https://daemon-summoner.github.io/fm1-soundplant/export/> and open a backup there. It can be one you saved on the backup page, or one saved with Save backup in the emulator. Or read it straight from the FM-1: connect it by USB and press **Read from the FM-1** in Chrome or Edge. This reads the projects, the presets and the samples, and changes nothing on the FM-1. The samples take the longest, up to a minute. SoundPlant can keep playing, but if you have changes that aren't saved yet, stop it first so they're in the export too. Then choose the project and what to play, and press **Export**. Once through a scene lasts as long as its longest track that plays. Your browser renders it faster than real time, so you don't need the FM-1 for it. The file is 16-bit, 44.1 kHz stereo, at the level SoundPlant sends to USB audio. It goes on after the music until the reverb and the echoes fade out. Every voice sounds in the file, so a busy song can sound fuller than it does on the FM-1.

Press **Export stems** instead for a zip of the same render. It holds the master as master.wav, and each of tracks 1 to 8 as a mono WAV of its own, named after its track, engine and sound. All nine files are the same length, so they line up from the start. Each track's file has the track dry, at its level and before its pan, with its own filter and inserts. Its sends to FX I and FX II, those effects, and the master's EQ, Master FX, filters, compressor and pump are only in master.wav. A muted track's file is silent. These are the same tracks SoundPlant sends over USB audio. The zip also holds the notes, as notes.mid.

Press **Export MIDI** to save the notes as you wrote them, in a MIDI file at the project's tempo. It's ready right away, because nothing plays. It has a track for each of T1 to T8 that has notes, with each step's notes, velocity, length and nudge. Patterns loop and scenes follow the song, as they do when SoundPlant plays. Muted tracks and kit sounds are left out. A step with a chance or a condition is always in the file. Swing, players such as the arp, the conductor, weaves, throws, step tricks, locks and MOD aren't in it, so it can sound different from the audio. It starts at the same point and has the same tempo as the stems, so the two line up. A kit's black keys 1 to 11 are the notes 36 to 46 (C1 to A#1). On a slice track, each note chooses a slice.

## In the browser

SoundPlant runs in a browser tab, on the real firmware, at the FM-1's 44.1 kHz. Open <https://daemon-summoner.github.io/fm1-soundplant/emu/> and switch the FM-1 on. It plays through your speakers, and everything in this manual works there, except what needs the real hardware: the USB, Bluetooth and TRS connections. It is the firmware, not a recording, so a busy song is as busy as it would be on the FM-1.

- **The buttons.** Click or touch the buttons and the keys, and drag a knob up or down, or turn the scroll wheel over it. Several fingers at once work on a touch screen. To hold a button down with the mouse, **Shift**-click it, or right-click it, and click again to let go. A step held that way takes its locks from the knobs.
- **The keyboard.** White keys 1 to 8 are **Q** to **I**, and 9 to 16 are **A** to **K**. Black keys 1 to 11 are **1** to **0** and **-**. Hold **Esc** for **HOME**, the shift key, and press **/** for **SEQ**. **Space** is **PLAY** and **Enter** is **REC**. **Z** and **X** are OCT- and OCT+. **Up** and **Down** turn **SELECT**, **[** and **]** turn **ALGORITHM**, and **,** and **.** turn **PRESETS**. **Tab** walks through the knobs, buttons and keys, and there **Space** or **Enter** presses the one you are on and the arrow keys turn a knob.
- **The Hold row.** Under the panel, HOME, SEQ, REC and SEL hold that button down until you click it again, so you can use a mouse for a two-button press. Hold Any does the same for any button or step key. **Release all** lets go of everything.
- **The screen.** Panel, Big and Studio change the size of the FM-1. Big puts the FM-1's own screen large above the board, and Studio puts it beside the board. A wide window starts in Studio, and the page remembers your choice.

**Night Garden.** The Night Garden button opens a full-screen garden with a plant for each track. A plant plucks, blooms and scatters pollen when its track plays. Its filter opens it, its sends haze and echo it, and a mute wilts it. The patterns seed the garden, so every song grows its own, and Regrow plants another. Calm, Trippy and Wild set how far the camera moves and how often the picture glitches. With reduced motion on in your system, it stays Calm. Panel sets whether the FM-1's panel is small, large or off over the garden, Screen sets whether its screen is docked, large or huge, and Full screen and Close are what they say. The garden only draws and listens. It never changes the sound, and it needs WebGL 2. It is not the Garden page of the FM-1 (see [The Garden Perform Desk](#the-garden-perform-desk-generative-suite)).

**Demo songs.** The box under the panel lists songs in different styles, all made with SoundPlant's own sounds. Load and play opens the Song page and plays the song from its first slot, and Load only leaves it for you to look at. A song replaces all three of the emulator's projects and its user presets, so the page asks first, and Undo puts back what you had. It won't load while the FM-1 plays. To see a song grow, load it and open the Night Garden.

**Preset lab.** Under the demo songs, the Preset lab lists the factory presets by engine. Click one, or press **Enter** on it, to put it on the track you choose in Put it on (the FM-1's selected track to begin with) and hear a short phrase, and Play again plays it again. With the list focused, **Q** to **I** and **A** to **K** play the sound. **KNOB 1** to **KNOB 4** shape it, and the lab shows each knob's name and value. Find a sound filters by name, engine, role or genre. Randomize sets the track's knobs at random and plays them. Copy patch link copies a link that holds the track's sound. When someone opens it and switches the FM-1 on, the sound loads onto the selected track, or onto T2 if that track is a kit. The sound replaces that track's sound in the project, and **HOME** + **REC** undoes it.

**Saving.** **SAVE** keeps the projects in this browser, as the FM-1 keeps them in its memory. Factory reset forgets them. Save backup writes the projects and the presets to a file, which the Backup, Project and Export pages read too, and Load backup puts one back.

The same site has the other tools, each in Chrome or Edge:

- Install writes SoundPlant to your FM-1 (see Troubleshooting if it won't start).
- Samples keeps your sample bank (see [Samples](#samples)).
- Presets, Backup and Project load presets, back up the FM-1 and edit its projects (see [Saving](#saving)).
- Export makes WAV, stem and MIDI files of a song (see [Export a song](#export-a-song)).

## Page by page

| Button | Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 | Keys |
| --- | --- | --- | --- | --- | --- | --- |
| HOME | Arrange | tempo | groove | amount | the track's pattern | white: scenes (OCT: 17 to 32), black: the scene's note mutes (hold a kit's: white 1-11 are its sounds); SEL: copy, paste and clear scene, randomize sounds, all notes off |
| HOME, SELECT | Song | slot | scene | bars | at end | white: add a scene (OCT: 17 to 32) |
| HOME, SELECT x2 | Garden | energy | evolve | chords | bloom | SEL: style, plant all, plant static, grow song, freeze all; history, re-seed all, anchor all, snap back all, chord rate; world, roll chest, reset quest, quest seed; randomize sounds, all notes off; PRESETS: the history |
| SEQ | Steps | pattern | length | scale | groove | white: steps, black: sound (drums); SEQ held: a keyboard |
| SEQ, a step held | Steps | velocity | length | chance | pitch | white: length or more steps, black: sounds; PRESETS: the step's sound shown (drums: velocity, chance and tricks are its) |
| SEQ, a step held + ARP | Steps | trick 1 | its value | trick 2 | its value | PRESETS: the step's sound shown (drums) |
| SEQ, SELECT | Steps 2 | quant | gate | groove | shape | (the steps, as on Steps) |
| SEQ (MOD) | Lanes | the scene's MOD pattern | length | scale | the value on the step held, or the step tapped last (REC held while playing: the knob itself, written as it moves) | white: steps (tap: a value or none; hold + KNOB 4: its value), OCT: bars; ALGO: the lane; PRESETS: the lane's shape; SEL: the lanes (SEL chooses one), this lane (SHAPE, its target, LEARN TARGET, remove, clear), a new lane, LEARN |
| EDIT | Engine | source | the source's three (see [Flora](#flora)) | | | play; SEL: synth type, category, sound actions |
| EDIT, SELECT (sample, custom) | Slices | slice | start | fine | zoom | play: a key plays its slice; SEL: split, merge, even slices, use sample's slices |
| EDIT, SELECT | Osc 2 | gen 2 | tune (color on noise) | shape | level | play |
| EDIT, SELECT twice | Mod | shaper | env>mod | env dst | drift | play |
| EDIT, SELECT 3 times | Mix | fine | sub | width | low cut | play; SEL: sub wave |
| EDIT, SELECT 4 times | Play | mode | porta | bend | octave | play |
| EDIT, SELECT 5 times | Play 2 | group | pitch env | vel sens | volume | play |
| EDIT (midi) | Engine, Engine 2, Play, Play 2 | knob 1 to 4 (each sends its CC); knob 5 to 8; mode, porta, bend, volume; octave | | | | play; SEL: KNOB 1 CC to KNOB 8 CC, scramble |
| EDIT, drum track | Engine, Sound, Sends | the key's knobs; model, random, pan, volume; its fx I, fx II | | | | black: the key |
| ENV | Envelope | attack | decay | sustain | release | play |
| ENV, SELECT | Filter | cutoff | reso | env | keytrack | play; PRESETS: the type |
| ENV, SELECT twice | Filter env | attack | decay | sustain | release | play |
| ENV, SELECT 3 or 4 times | Mod env 1, Mod env 2 | attack | decay | release | amount | play; SEL: TARGET, SUSTAIN, LOOP |
| ENV, drum track | Envelope | the key's attack | hold | decay | delay | black: the key |
| ENV, drum track, SELECT | Filter | the key's cutoff | reso | env | drive | black: the key; PRESETS: the type |
| ENV, drum track, SELECT twice | Kit env | delay | attack | random | length | play |
| ENV, drum track, SELECT 3 times | Kit filter | low cut | comp | drive | hi cut | play; PRESETS: on or off |
| FX | Insert 1 | the effect's first | second | third | mix | play; PRESETS: the effect; SEL: the effects, its extras |
| FX, SELECT | Insert 2 | the effect's first | second | third | mix | play; PRESETS: the effect; SEL: the effects, its extras |
| FX, SELECT twice | Sends | fx I | fx II | pan | level | play; SEL: FX I, FX II (their pages) |
| FX, SELECT 3 times | Throws | latch | mode (throws or glitch lab) | target (glitch lab) | depth (glitch lab) | low: drum throws, high: melodic throws; in glitch lab, low: time glitches, high: stack mods; SEL: bake glitch to bar, gate pattern, stair mode |
| LFO | LFO | type | the type's three | | | play |
| LFO, SELECT | LFO 2 | the type's fourth and fifth | | | | play |
| ARP | Players | player | its first | its second | its third | play, through the player (random: Players 2 has its randomization, Players 3 the octaves down and up) |
| ARP, SELECT | Players 2, Hold | the arp's gate, style, glide, stereo; hold, keys | | | | play |
| ARP, SELECT (after Hold) | Weave | from | pattern | rule | plays | black: the track woven in, white: its pattern; SEL: KEEP AS PATTERN |
| ARP, SELECT (after Weave) | Gen | mode | seed: role; turing: len; euclid: hits; contour: shape | seed: dens; turing: mutate; euclid: steps; contour: dens | seed: phrase; turing: range; euclid: rot; contour: grav | play; PRESETS: the seed; SEL: freeze to pattern, re-seed, anchor snapshot, snap back, history, octave, timbre motion |
| ARP, SELECT (after Gen) | Gen timbre | the mode's own (seed, grav, drift or syncop) | timbre | depth | accent | play; PRESETS: the seed |
| ARP, SELECT (after Gen timbre) | Chord Studio | split | bank | voicing | perform | play; PRESETS: the bank; SEL: conductor lock, chord latch, chord octave, right arp speed and pat, chord gravity, generate prog, re-time prog, mutate prog, prog timing, style, bars, spice, seed |
| ARP, SELECT (after Chord Studio) | Chord Split | v-lead | l-nbr | ch trk | mel trk | play |
| GLO | Mix | FX I | FX II | pan | level | black: tap to mute the sound, SEL held + tap: wet only, hold to solo (several together), a kit's held: white 1-11 its sounds; SEL: the projects, load, save to, new project; on a Flora track SC DUCK, TILT EQ; perform: CONTROL ALL, FILL NOW, AUTO-FILL, SNAP STATE, RELOAD STATE |
| GLO, SELECT | FX I, FX II | the effect's first | second | third | return | play; PRESETS: the effect; SEL: the effects, its extras, high-pass, low-pass, to FX II |
| GLO, SELECT | Master EQ | low | mid | high | drive | SEL: BUS FLAVOR, BUS A/B, POLISH |
| GLO, SELECT | Master FX | the effect's first | second | third | mix | PRESETS: the effect; SEL: the effects, its extras |
| GLO, SELECT | Master filter | drums | melodic | mix | res | |
| GLO, SELECT | Master out | drums | melodic | comp | pump | SEL: BUS FLAVOR, BUS A/B, pump source, release, accent, level |
| GLO, SELECT | LFO | shape | rate | amount | target | black: the tracks it moves; white 1-11: a kit's sound, 12 all |
| GLO, SELECT | Setup | lights | clock | notes | theme | SEL: the version, tempo, Bluetooth MIDI and audio, their devices, USB audio, CC IN, CC OUT, PROGRAM CHANGE OUT, LARGE TYPE, MOTION, AUTOSAVE, LOOP THROWS, KNOB GLIDE, MOD VIEW, CPU, ALL NOTES OFF |

The aux tracks have their own **EDIT** pages:

- On COND, the first page has key, scale, keys to and snap. On page 2, press the black keys to switch each track's routing on or off. Page 3 is Follow, where you turn **KNOB 1** or press a black key to choose the track the chords come from.
- THROW and WEAVE have one knob on their Engine page, latch. The Throws page on **FX** has the rest of THROW's settings, and the Weave page on **ARP** has WEAVE's.
- MOD has its Lanes page on **SEQ** and **EDIT** alike.
- FX I and FX II have the effect's three knobs and the return. Page 2 has hp, lp and the send to FX II.

## Questions

### Is there a chord or scale mode?

Yes, the conductor. Turn **ALGORITHM** to COND to set the song's key and scale and play its chords, and the tracks that follow it move with them. The strum player builds a chord in the key from one key, Flora's chord source plays a four-voice chord from each note, and the Chord Studio splits the keys into a chord side and a melody side. For details, see [Following the conductor](#following-the-conductor) and [Chord Studio](#chord-studio).

### Can the arp play the chords I write on steps?

Yes. With the arp on, a step's notes play as an arpeggio for as long as the step lasts. Give the step a longer length for more notes. For details, see [Players](#players).

### Does live recording quantize?

Yes. Hold **REC** while stopped and turn **KNOB 3** (QUANT) to set how far notes are pulled onto the steps, from 0 to 100 %.

### Can it record knob movements?

Yes. While it plays, hold **REC** on a sound page and turn a knob. The motion is recorded for as long as you hold **REC**. To move a knob over many bars instead, use a lane on the MOD track.

### Is there sidechain?

Yes, the pump. Press **GLO**, turn **SELECT** to Master out and turn **KNOB 4**. The whole mix ducks with the kick. Press **SEL** to choose what drives it and how fast it comes back. To duck one Flora track alone, set SC DUCK in the **SEL** list on Mix.

### Can I use my own drum samples?

Yes. Use Make a kit on [the samples page](https://daemon-summoner.github.io/fm1-soundplant/samples/) to put your samples on a kit's black keys and save it as a user kit. You can also set any kit key's model to sample and choose a sample there.

### Can I control SoundPlant from a MIDI controller?

Yes. Notes and CCs come in over USB, Bluetooth and the TRS jack. Each track listens on its own channel (T1 to T8 start on channels 1 to 8, and MIDI CHANNEL on a track's **SEL** list changes it), and a CC moves the matching knob. CC 113 to 116 on any channel turn **KNOB 1** to **KNOB 4** on the page on screen. For details, see MIDI in [Mix and master](#mix-and-master).

### Where is the tempo?

Press **HOME** and turn **KNOB 1**. You can also hold **HOME** and turn **SELECT** on any page, or set TEMPO on GLO's Setup list.

### Is SoundPlant the same as the firmware it was made from?

No. SoundPlant is a fork of Charles Vestal's FM-1 firmware. It is a separate firmware with its own synth, Flora, and its own generators and tools, and its card on The Firmware Hub says SoundPlant.

## Troubleshooting

To put the FM-1 in update mode, hold **REC** while you switch it on. If you installed m-bootloader with the web installer, the installer can reach the FM-1 in this mode, and you can hold **PLAY** instead to open m-bootloader's recovery menu. Without m-bootloader, **REC** starts the chip's own update mode, which only the rescue below can reach.

If SoundPlant crashes, it shows a red CRASH screen and restarts by itself a few seconds later. If you report the
problem, include the numbers on that screen (a photo is easiest) and what you were doing.

If SoundPlant crashes twice in a row while starting, it starts in SAFE MODE instead. There's no sound, but USB works,
so the web installer can reach it. Install SoundPlant again, or put the stock firmware back from the same page. Press
**PLAY** to try starting SoundPlant normally again. If even safe mode fails twice, the FM-1 drops into the chip's own
update mode, and only the rescue below can reach it.

### Recovering an FM-1 that won't start

An FM-1 in the chip's own update mode shows a blank screen, and neither the web installer nor M-VAVE's updater can see it. On a Mac, a script can put M-VAVE's firmware back using the USB cable you already have. M-VAVE's own M-FLASHER can do the same.

Open Terminal, paste this line and press Return:

```
bash -c "$(curl -fsSL https://raw.githubusercontent.com/hugelton/felucca-bsp/main/tools/fm1_rescue.sh)"
```

1. If a window asks to install the command line developer tools, click Install. When it's finished, paste the line
   again.
2. If it asks for a password, type your Mac password (nothing shows as you type) and press Return.
3. When it says it's waiting, plug the FM-1 in and switch it on. If it starts normally instead, switch it off, then
   hold **REC** while you switch it back on. The script catches it and checks the chip. It saves a backup of the
   FM-1's memory in the `fm1-rescue` folder in your home folder, and asks before it writes anything.
4. Type **yes** and press Return. Don't unplug anything until it says it's restarting the FM-1. The FM-1 then
   starts into its original firmware, and you can install SoundPlant again from there.

The script downloads M-VAVE's FM-1 firmware (V16 and V15) and JieLi's flash loader, and checks them against known
fingerprints. It writes only the firmware area of the memory, never the bootloader or the FM-1's own settings, and
it checks everything it writes. Running it again is always safe. If it fails, copy everything in the Terminal
window and [open an issue](https://github.com/daemon-summoner/fm1-soundplant/issues). If the FM-1 never shows up at all,
Felucca's [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) can still reach it. It's a small
RP2040 board wired to the USB lines.

## Screen reader

Connect the FM-1 by USB and open https://charlesvestal.github.io/fm1-reader/ in Chrome or Edge. SoundPlant then
speaks each page, knob value, step, scene and message as it changes, and reads the whole screen when you ask. The
words it uses are published with this site, so every version reads its own screen correctly.

## Credits

SoundPlant's way of working owes a great deal to teenage engineering's OP-XY. SoundPlant is not affiliated with teenage
engineering. It is built on fm1-base and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton Instruments), and it
borrows Polly's menus and X0X's sequencer discipline. The idea for the export page came from Bloomy, gfcalvi's fork of
the firmware SoundPlant was made from.

The 909 models are 9W9's circuits by athousanddetails (GPL-3.0), which makes SoundPlant GPL-3.0 as a whole. The x drums are after Omodaka9375's MACHINEDRUM, sophie is Matt Estela's Sophie, and clang is digisophie (all MIT). The plate reverb is after 9W9 by athousanddetails, and its PlayStation modes are PSXVerb's. Lush and lush S follow Jon Dattorro's plate design, which Mutable Instruments' Clouds and Rings also use.

The factory breaks are free loops by u/FCTRYBEATS. The 909 kick, snare and clap are renders of 9W9 by
athousanddetails, and the hat is ER-99's, by Matthew Cieplak. The recorded instruments come from the Versilian
Studios Chamber Orchestra 2 Community Edition (CC0).

Bluetooth runs on Optimist's own stack by Henri David (MPL-2.0), with Android's SBC encoder (Apache-2.0), micro-ecc
by Kenneth MacKay (BSD-2-Clause), and the radio's set-up after JieLi's AC79 SDK (Apache-2.0).
