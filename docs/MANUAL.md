# BAP-1 manual

BAP-1 is a boom bap beat machine for the M-VAVE FM-1. It is a fork of
[HYP-1](https://github.com/RustyPawz/fm1-HYP1) by RedtailWorks (RustyPawz), which is a fork of
[AMB-1](https://github.com/charlesvestal/fm1-amb) by Charles Vestal. Made by s1nka ([s1nka.com](https://s1nka.com)).
HYP-1's own manual is kept at [HYP-1_MANUAL.md](HYP-1_MANUAL.md).

> **Status.** Everything here is checked against the code and the simulator. Nobody has run this build on a
> real FM-1 yet. Install at your own risk.

## Contents

1. [How it works](#1-how-it-works)
2. [Install](#2-install)
3. [First five minutes](#3-first-five-minutes)
4. [Controls](#4-controls)
5. [Shortcuts: holds and two-button combos](#5-shortcuts-holds-and-two-button-combos)
6. [The pages](#6-the-pages)
7. [Pieces (presets) and saving](#7-pieces-presets-and-saving)
8. [Drum sequencer](#8-drum-sequencer)
9. [Bass sequencer](#9-bass-sequencer)
10. [Chop sequencer](#10-chop-sequencer)
11. [Song mode](#11-song-mode)
12. [FX menu](#12-fx-menu)
13. [Performing: breakdown, build, drop, freeze](#13-performing-breakdown-build-drop-freeze)
14. [Playing a part by hand](#14-playing-a-part-by-hand)
15. [Feel, Tricks and Dust](#15-feel-tricks-and-dust)
16. [Lights](#16-lights)
17. [MIDI](#17-midi)
18. [Troubleshooting](#18-troubleshooting)
19. [Credits](#19-credits)
20. [Pad mode and recording](#20-pad-mode-and-recording)
21. [Hook sequencer](#21-hook-sequencer)
22. [Scenes and song mutes](#22-scenes-and-song-mutes)
23. [Soft hits, chance, undo, copy and paste](#23-soft-hits-chance-undo-copy-and-paste)
24. [Your own chords, tap tempo, sidechain, MIDI in](#24-your-own-chords-tap-tempo-sidechain-midi-in)

---

## 1. How it works

BAP-1 plays by itself from power-on. You steer it, or take over any part of it.

| Part | What it is |
|---|---|
| Keys | A two-chord loop is played once into memory like a phrase sampled off a record (8-bit, pitched up), slowed back down and struck in 8 slices. Sampled sounds: E-Piano, Piano, Guitar, Strings, Marimba, Harp, Bells, Organ, Xylo. Synthesized sounds, played live and not chopped: Rhodes, Vibes, Glass, Pad. |
| Bass | A 16-step line under the chords. Sounds: Upright, Filtered (the low end of the record itself), Sine, Tuba, Sub, Saw, Square, FM, Round, Organ, Bassoon. |
| Hook | A horn line and stabs that answer the keys. Sounds: Horn, Flute, Trombone, Pizz, Clarinet, Violin, F Horn, Sax, Vibes, Organ, Whistle, Lead, Oboe. |
| Drums | A sampled kit of six drums (kick, snare, clap, closed hat, open hat, perc), 9 kits, six patterns per piece. |
| Mix | A sampler model (SP-1200, S950, MPC60, Clean), tape glue, record wobble, echo and reverb. |

Every part has three levels of control:

1. **Auto.** The firmware writes the part.
2. **Pattern.** You pick one of the ready patterns with a knob (bass line, hook lick, chops, chord loop, drum pattern).
3. **By hand.** You write the steps yourself in a sequencer (drums, bass, chops, hook), play the part on the keys, or strike drums and slices in pad mode and record them.

---

## 2. Install

1. Open the web installer in Chrome or Edge: <https://sinka48.github.io/BAP-1/install/>
2. Connect the FM-1 with a USB data cable. Close anything that holds its MIDI port (a DAW, for instance).
3. Press Install. Do not unplug while it writes. The FM-1 restarts into BAP-1.

**Going back:** "Back to the stock firmware" at the bottom of the installer puts M-VAVE's firmware back.
Holding **REC** while switching the FM-1 on enters update mode. If an install is cut off, run it again.

**Try before installing:** the emulator runs the same code in the browser:
<https://sinka48.github.io/BAP-1/emu/>

---

## 3. First five minutes

1. Switch on. The boot card shows ("MADE BY S1NKA"), then a piece starts. Any button skips the card.
2. Turn **PRESETS** to hear the 20 pieces.
3. Turn **SELECT** to walk the pages. The four knobs under the screen change what the page shows.
4. Press **SEQ** for the drums. Hold **SEQ** for the step sequencer and tap white keys to change the beat.
5. Hold **ARP** to edit the bass notes. Hold **ENV** to edit the chops.
6. Press **FX** and hold keys for effects. **OCT-** / **OCT+** choose which instrument they hit.
7. Tap **SAVE** for a breakdown, tap again for a build and drop.
8. Like it? Press **GLO**, then **SAVE**: the piece is stored.

---

## 4. Controls

| Control | Tap or turn | Other uses |
|---|---|---|
| MASTER | Volume | |
| SELECT | Next or previous page | With HOME held: tempo, from any page |
| PRESETS | The piece, 01 to 20, at once | With SEL held while playing: the piece changes on the next bar |
| ALGORITHM | The mode of the scale | With SEL held: the sound of the part on screen (on drum pages: the whole kit) |
| KNOB 1 to 4 | The four values of the page | A quick long turn accelerates, a few clicks stay exact |
| HOME | Tempo, again: Song, again: Scenes | Hold + SELECT: tempo. Hold + tap REC: tap tempo |
| ENV | Keys, again: Chords, again: Sample | Hold: chop sequencer. SEL + ENV: play the part by hand |
| LFO | Hook, again: Hook env | Hold: hook sequencer |
| ARP | Bass, again: Bass line, again: Bass tone | Hold: bass sequencer |
| SEQ | Drums, again: Kit, Drum drift, Drum mix, Chance | Hold: drum sequencer. Tap inside it: back to Drums. SEL + SEQ: pad mode |
| GLO | Global, again: Dust, Feel, Tricks, Mix | SEL + GLO: remote (the panel plays the browser emulator) |
| EDIT | The next chord, on the next bar | Held in the drum sequencer + a step: a soft hit |
| FX | FX menu on and off | |
| SAVE | Breakdown, again: build and drop | Hold: drop. On Global: store the piece, hold: factory reset. In FX, held: lock mode |
| SEL | Shift (held) | See section 5 |
| PLAY | Play and stop | |
| REC | Freeze on and off | In pad mode: record on and off. Held at power-on: update mode |
| OCT- / OCT+ | Octave of the part on screen, else of the whole song (-3 to +3) | Drum sequencer: the drum. Song page: the slot. FX menu: the FX target |
| Keys | Add or remove that note from the scale (the root stays, at least 3 notes) | Sequencers: steps. FX menu: effects. By hand: notes |

---

## 5. Shortcuts: holds and two-button combos

There is no double-click in BAP-1. A second **tap** of the same button moves to the next page of its group
or to the next stage (SAVE). Everything else is a hold or a combo.

### Holds

| Hold | Time | What happens |
|---|---|---|
| SEQ | 0.4 s | Drum sequencer opens |
| ARP | 0.4 s | Bass sequencer opens |
| ENV | 0.4 s | Chop sequencer opens |
| LFO | 0.4 s | Hook sequencer opens |
| SAVE | 0.5 s | Drop on the next bar (from the groove: a breakdown) |
| SAVE on Global | 1.5 s | The piece goes back to its factory settings and out of the store |
| SAVE in the FX menu | while held | Lock mode: tapped keys lock their effect on or off |
| SEL alone | 0.4 s | A hint of what shift does on this page |
| HOME, GLO, EDIT, REC, OCT-, OCT+ alone | 0.9 s | A help card for that button. A key, a knob or another button closes it |
| REC at power-on | | Update mode |

### Combos

| Combo | What happens |
|---|---|
| HOME + turn SELECT | Tempo, from any page |
| SEL + turn ALGORITHM | Next or previous sound of the part on screen (Keys, Hook, Bass). On drum pages: all four drums to the next kit |
| SEL + turn PRESETS | While playing: the piece is queued and changes on the bar. Turn back to the current one to cancel |
| SEL + white key 1 to 6 | Drum pattern 1 to 6, on the next bar |
| SEL + ENV | The part on screen leaves the algorithm and is played by hand on the keys. Again: back |
| SEL + black key 1 to 6 (drum sequencer) | Copy the pattern being edited to pattern 1 to 6 |
| SEL + OCT- (drum sequencer) | Clear this drum's lane |
| SEL + OCT+ (drum sequencer) | Put back the piece's factory lane |
| SEL + GLO | Remote: the FM-1's panel plays the browser emulator over USB and the FM-1 goes quiet. Again: back |
| HOME + tap REC | Tap tempo |
| SEL + SEQ | Pad mode on and off |
| SEL + black key 1 to 4 (outside the drum sequencer) | Mute scene 1 to 4 on, again off |
| EDIT + step key (drum sequencer) | A soft hit (a ghost note), again a full one |
| SEL + REC (any sequencer) | Undo, again redo |
| SEL + FX (any sequencer) | Copy the pattern or the line |
| SEL + SAVE (any sequencer) | Paste it |
| FX on, SAVE + key | Lock that effect on (or off) |
| FX on, hold keys then press SAVE | Those effects lock |
| FX on, OCT- / OCT+ | FX target: All, Drums, Keys, Bass, Hook |

---

## 6. The pages

SELECT walks them in this order. The button column shows the faster way.

| Page | Button | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
|---|---|---|---|---|---|
| Tempo | HOME | Tempo (60 to 190) | Style (Chop, Soul, Loose) | Evolve | Motion |
| Song | HOME x2 | Song (Off, On) | Section | Pattern | Bars |
| Scenes | HOME x3 | Scene 1 | Scene 2 | Scene 3 | Scene 4 |
| Keys | ENV | Level | Sound | Bright | Slowed |
| Chords | ENV x2 | Chord | Voicing | Drift | Loop |
| Sample | ENV x3 | Chops | Reverse | Octave | Tremolo |
| Hook | LFO | Level | Sound | Stabs | Cutoff |
| Hook env | LFO x2 | Lick | Decay | Amount | Answer |
| Bass | ARP | Level | Sound | Cutoff | Decay |
| Bass line | ARP x2 | Density | Length | Range | Pattern |
| Bass tone | ARP x3 | Sub | Slide | Late | Accent |
| Drums | SEQ | Level | Drive | Swing | Pattern |
| Kit | SEQ x2 | Kick | Snare | Hats | Perc |
| Drum drift | SEQ x3 | Change | Every | Pool | Mutate |
| Drum mix | SEQ x4 | Punch | Kick sub | Clap | Hat fills |
| Chance | SEQ x5 | Kick | Snare | Hats | Perc |
| Space | SELECT only | Echo | Echo time | Reverb | Size |
| Global | GLO | Root | Theme | Tune | MIDI out |
| Dust | GLO x2 | Sampler | Glue | Wobble | Loose |
| Feel | GLO x3 | Producer | Hat swing | Loose | Push |
| Tricks | GLO x4 | Skip one | Shaker | Alt pitch | Bass loop |
| Mix | GLO x5 | Sidechain | Auto swing | MIDI in | |
| Drum sequencer | hold SEQ | Level | Tune | Decay | Pattern |
| Bass sequencer | hold ARP | Note | Mark | Length | Pattern |
| Chop sequencer | hold ENV | Slice | Chops | Reverse | Octave |
| Hook sequencer | hold LFO | Note | Length | Decay | Lick |

### What the knobs do

**Tempo.** *Style* is the overall approach: Chop (short hard chops with air between them), Soul (the loop rings,
horns up front), Loose (soft and late). *Evolve* makes the bass, chords and chops more restless. *Motion* is the
automatic arrangement when Song is off: a four-bar intro, and now and then a part muted for a bar as if by a
hand. At 0 everything plays all the time.

**Keys.** *Slowed* is how many semitones the record was pitched up when sampled and is slowed back down by
(1 to 7). More means grainier and darker. Off: no record, the keys are played live.

**Chords.** *Chord*: Auto, Triads, 7ths, 9ths, Sus, Dub, Fourths. *Voicing*: Close or Open. *Drift*: how long a
chord loop lasts before the harmony moves on (20 s to 5 min). *Loop*: Auto, one of 14 written two-chord loops, or User (your own two chords, section 24).

**Sample.** *Chops*: Auto, one of 8 ready chop patterns, or User (your own, section 10). *Reverse*: how often a
chop plays backwards. *Octave*: how often one jumps an octave up. *Tremolo*: the electric piano's stereo tremolo.

**Hook.** *Stabs*: level of the horn stabs (0: none). *Cutoff*: the hook's filter. **Hook env.** *Lick*: Auto,
one of 12 written licks, or User (your own, section 21). *Answer*: the lick is answered by another instrument.

**Bass.** *Cutoff* and *Decay* shape the note. **Bass line.** *Density*: how many steps play. *Length*: the
line's length, 1 to 16 steps. *Range*: how many octaves it uses. *Pattern*: Auto, one of 16 written lines, or
User (your own, section 9). **Bass tone.** *Sub*: a sine under the bass. *Slide*: glide between notes. *Late*:
the bass behind the beat, up to half a step. *Accent*: how hard marked steps hit.

**Drums.** *Drive*: saturation. *Swing*: the kick's and snare's swing. *Pattern*: 1 to 6. **Kit.** Each drum
can come from a different kit: Dusty, Knock, Jazz, Crunch, Break, Rim, Boom, 808, Congas (hand percussion: congas, a tambourine, claves). **Drum drift.** The patterns
change by themselves: *Change* (Off, Next, Random), *Every* (with the chord, or 4 to 64 bars), *Pool* (which
patterns it may use), *Mutate* (Off, Shift, Morph). Drum drift is off while Song is on. **Drum mix.** *Punch*:
the drum group's compressor. *Kick sub*: a sine under the kick. *Clap*: a clap layered on the snare. *Hat fills*:
open strokes and doubles on the hats.

**Space.** *Echo time*: 1/8, 3/16, 1/4, dotted 1/4, 1/2, 1 bar.

**Global.** *Root*: the key. *Theme*: Pads (BAP-1's own pad-machine look), Synth, Acid, Ice, Ember, Phosphor.
*Tune*: +/- 50 cents. *MIDI out*: On or Off. Theme, Tune and MIDI out belong to the player, not to the piece,
and are stored by themselves two seconds after a change.

Dust, Feel and Tricks: section 15.

---

## 7. Pieces (presets) and saving

There are 20 pieces. Each holds every setting, the scale, and six drum patterns.

| # | Key, tempo | Character |
|---|---|---|
| 01 | A Dorian, 90 | Electric piano loop, bass filtered out of it, a horn |
| 02 | G Dorian, 94 | Ninths, a flute |
| 03 | Bb Mixolydian, 88 | Piano, a long boom kick, S950 |
| 04 | C Dorian, 96 | Guitar chords, claps |
| 05 | D minor, 92 | Piano chops, hard drums, MPC60 |
| 06 | B minor, 96 | A chopped break, fourths on the electric piano |
| 07 | E Phrygian, 86 | Crushed drums, a dark guitar |
| 08 | F minor, 84 | Soft drums, a sine bass, loose |
| 09 | F# minor, 87 | A long boom, a guitar, an upright |
| 10 | Eb major, 80 | A rim for a snare, a flute, barely there |
| 11 | C# pentatonic minor, 100 | Bells, plucked strings, rims, dry |
| 12 | Ab major, 72 | Strings, a flute, a slowed record, a big hall |
| 13 | F Dorian, 104 | Piano stabs pitched down, a trombone, SP-1200 |
| 14 | D Lydian, 86 | Everything late but the hats, a sine bass, a shaker |
| 15 | C Phrygian, 78 | A detuned piano off a warped record, a violin, a long boom |
| 16 | G Mixolydian, 92 | An 808, a sliding saw bass, strings, a whistle lead |
| 17 | E pentatonic major, 98 | A drummer's break with ghost notes, a guitar, a French horn |
| 18 | Bb minor, 68 | A harp in octaves and a flute, far off |
| 19 | F# pentatonic minor, 110 | Backwards piano chops, an FM bass, hat rolls, hard |
| 20 | Eb Dorian, 82 | A hard triplet shuffle, strings on tape, a clarinet |

| Action | How |
|---|---|
| Change piece now | Turn PRESETS |
| Change piece on the bar | SEL + turn PRESETS while playing |
| Store the piece | GLO (Global page), then tap SAVE. Playing, the music hushes for a moment while it writes |
| Back to factory | On Global, hold SAVE 1.5 s |

While the power is on, every piece keeps your changes as you leave it, stored or not. A mark in the header
shows a piece with changes that are not stored. After a power cycle only stored pieces come back as you left
them. Power-on starts a random piece. One that was never stored is nudged a little each time (levels, tone, tempo).

---

## 8. Drum sequencer

Hold **SEQ**. Six drums, sixteen steps, the pattern chosen on knob 4.

| Do | How |
|---|---|
| Turn a hit on or off | Tap one of the 16 white keys (lit: a hit; the playhead runs across them) |
| Choose the drum | OCT- / OCT+ (kick, snare, clap, hat, open hat, perc) |
| That drum's level, tune, decay | Knobs 1 to 3 |
| Choose the pattern to edit | Knob 4, or SEL + white key 1 to 6 |
| Copy the pattern | SEL + black key 1 to 6 |
| Clear the drum's lane | SEL + OCT- |
| Factory lane back | SEL + OCT+ |
| Leave | Tap SEQ |

A snare on steps 5 and 13 is the backbeat. A snare written anywhere else is played quietly, as a ghost note.

---

## 9. Bass sequencer

Hold **ARP**. The page shows the line you hear, whichever pattern is playing. The first edit copies that line
into your own and sets Pattern to **User**.

| Do | How |
|---|---|
| Pick a step | Tap its white key |
| Turn the picked step off or on | Tap the same key again (on: the chord's root) |
| The step's note | Knob 1. "-" is a rest. 1 to 7 are the notes of the current chord's scale. L before the number is an octave lower, H an octave higher |
| The step's mark | Knob 2: none, Acc (accent), Slide, Both |
| The line's length | Knob 3, 1 to 16 steps |
| Back to a ready line | Knob 4, Pattern (your steps are kept under User) |

Notes are written as degrees, not fixed pitches, so the line follows the chords.

---

## 10. Chop sequencer

Hold **ENV**. Sixteen steps of what happens to the sampled loop. The first edit copies the playing pattern
and sets Chops to **User**.

| Do | How |
|---|---|
| Pick a step | Tap its white key |
| Switch the picked step | Tap the same key again: between "runs on" and the slice that belongs at that step |
| The step | Knob 1. "-": the sound runs on. 1 to 8: strike that slice of the loop. x: cut to silence |
| Back to a ready pattern | Knob 2, Chops |
| Reverse, Octave | Knobs 3 and 4, as on the Sample page |

Slices 1 to 4 are the first chord of the loop, 5 to 8 the second.

---

## 11. Song mode

Press **HOME** twice. A song is eight slots played round and round.

| Do | How |
|---|---|
| Song on or off | Knob 1. It is one switch for the whole song, not for a slot. Turned on, the song starts from the slot on screen |
| Jump to a slot | Choose it with OCT- / OCT+ and tap EDIT: the song goes there on the next bar |
| Leave a slot out | Its Section to "-" |
| Choose the slot | OCT- / OCT+ |
| The slot's section | Knob 2 |
| The slot's drum pattern | Knob 3, 1 to 6 |
| The slot's length | Knob 4: 1, 2, 4 or 8 bars |

| Section | What plays |
|---|---|
| - | An empty slot, skipped |
| Intro | Hats and keys, the filter opening |
| Verse | No hook. Its last two bars lead into a Hook that follows |
| Hook | Everything, the hook up front |
| Break | No kick, no snare |
| Drop | Drums and bass only |
| Outro | An intro backwards, the filter closing |

The last bar of each section turns around with a fill. The factory song is: Intro, Verse, Hook, Verse, Hook,
Break, Hook, Outro. With Song off, Motion arranges by itself.

---

## 12. FX menu

Press **FX**. Now every key is an effect for as long as it is held. The screen lists them all.

| Key | Effect | Key | Effect | Key | Effect |
|---|---|---|---|---|---|
| F3 | Repeat 1/2 | D4 | Repeat 1/32 | B4 | Mute snare |
| F#3 | Scratch | D#4 | Fill | C5 | Mute hook |
| G3 | Repeat 1/4 | E4 | Reverse | C#5 | Solo hook |
| G#3 | Cuts | F4 | Tape stop | D5 | Mute bass |
| A3 | Repeat 1/6 | F#4 | Solo kick | D#5 | Solo bass |
| A#3 | Throw (echo) | G4 | Mute kick | E5 | Mute keys |
| B3 | Repeat 1/8 | G#4 | Solo hats | F5 | Low-pass |
| C4 | Repeat 1/16 | A4 | Mute hats | F#5 | Solo keys |
| C#4 | Crush | A#4 | Solo snare | G5 | High-pass |

| Do | How |
|---|---|
| Choose what the effects hit | OCT- / OCT+: All, Drums, Keys, Bass, Hook. A repeat on Keys repeats only the keys |
| Lock an effect on | Hold SAVE and tap its key. Tap again to unlock |
| Lock several at once | Hold their keys, then press SAVE |
| Unlock one | Tap its key (without SAVE) |
| Close | FX again. Locked effects stay on and FX blinks |

Tapping SAVE alone in the FX menu is still the breakdown. The FX target is stored with the piece.

---

## 13. Performing: breakdown, build, drop, freeze

| Move | How | What happens |
|---|---|---|
| Breakdown | Tap SAVE | On the next bar the drums drop out. It lasts until you end it |
| Cancel | Tap SAVE again before the bar | Never mind |
| Build | Tap SAVE in a breakdown | Four bars of build, then the drop |
| Drop | Hold SAVE | Straight back in on the next bar |
| Freeze | REC | The chord holds and the reverb rings on. Again: it moves on |
| Next chord | EDIT | On the next bar |
| Next pattern | SEL + white key 1 to 6 | On the next bar |
| Next piece | SEL + PRESETS | On the next bar |
| Mute or solo a part | FX, then its key | While held, or locked with SAVE |

---

## 14. Playing a part by hand

1. Go to a page of the part: Keys (ENV), Hook (LFO) or Bass (ARP).
2. Hold **SEL** and press **ENV**. The part stops following the algorithm.
3. The keys now play it, on that part's pages. OCT- / OCT+ move its octave.
4. **SEL + ENV** again gives it back to the music.

On any other page the keys still edit the scale.

---

## 15. Feel, Tricks and Dust

**Feel** (GLO x3)

| Knob | What |
|---|---|
| Producer | Sets a whole group of settings at once in the manner of a producer, then you can change any of them. Dilla: straight hats, everything else late, a sine bass, chords pushed. Premier: tight re-struck stabs, MPC60. Pete Rock: the loop, horns, bass filtered off the record, SP-1200. RZA: slowed far, a piano, wobble. Madlib: the loop barely touched, dusty |
| Hat swing | The hats' own swing, apart from the kick's and snare's (50% is straight) |
| Loose | Not random: each part gets a fixed shift, the same every bar. Kick early, snare late, hats uneven |
| Push | The bar's second chord lands a sixteenth early |

**Tricks** (GLO x4)

| Knob | What |
|---|---|
| Skip one | Every second bar starts without its kick |
| Shaker | A low shaker behind the hats' off-beats |
| Alt pitch | Every fourth bar the chops play at another pitch: -5, -4, -3 or +1 semitones |
| Bass loop | The bass phrase is 1 bar, or 3 or 7 bars with the last bar played another way |

**Dust** (GLO x2)

| Knob | What |
|---|---|
| Sampler | The whole mix through an old sampler's converters: SP-1200, S950, MPC60, or Clean |
| Glue | Tape saturation and a compressor |
| Wobble | The record's wow and flutter on the keys |
| Loose | The same Loose as on Feel |

---

## 16. Lights

| Light | Meaning |
|---|---|
| A page button | Its group of pages is on screen |
| PLAY | Playing |
| REC | Frozen |
| SAVE | Lit: a breakdown or build. Blinking: one is waiting for the bar |
| FX | Lit: the menu is open. Blinking: effects are locked on with the menu closed |
| Keys, normally | The notes in the scale |
| Keys, in a sequencer | The steps that play, and the playhead |
| Keys, SEL held | White 1 to 6: the chosen pattern lit, the playing one blinking. In the drum sequencer the black keys show copy targets |
| Keys, FX menu | The effects that are on |

---

## 17. MIDI

MIDI out is inherited from HYP-1. MIDI in has BAP-1's play modes.

| Direction | What |
|---|---|
| Out (USB) | Keys on channel 1, hook on 3, bass on 4, drums on 10 (General MIDI notes), clock with start and stop |
| In (USB and the TRS jack) | Set by Mix > MIDI in. Scale: channel 1 notes add or remove their note from the scale. Keys, Bass, Hook: the notes play that part. Drums: General MIDI drum notes strike the kit. Clock and start / stop drive the tempo |

The FM-1 also appears as a USB audio input on a computer, so the music can be recorded over USB.

---

## 18. Troubleshooting

| Problem | Try |
|---|---|
| No sound | MASTER, and PLAY lit. A part's level can be 0: knob 1 on its page |
| The keys do nothing musical | Normally they edit the scale. Use SEL + ENV on a part's page to play it |
| My bass or chop edits vanished | Pattern (or Chops) was turned away from User. Turn it back to User |
| Drum drift does nothing | It is off while Song is on |
| A piece came back different after power-on | It was not stored (GLO, then SAVE) |
| The installer does not find the FM-1 | Chrome or Edge, a data cable, no DAW holding the MIDI port |
| An install was cut off | Run it again. Or hold REC at power-on for update mode |
| Something is wrong | Please open an issue on this repository with the piece number and what you did |

---

## 19. Credits

BAP-1 by s1nka ([s1nka.com](https://s1nka.com)). A fork of [HYP-1](https://github.com/RustyPawz/fm1-HYP1) by RedtailWorks (RustyPawz), itself
a fork of [AMB-1](https://github.com/charlesvestal/fm1-amb) by Charles Vestal, built on fm1-base and
felucca-bsp, from Felucca by Leo Kuroshita (Hügelton Instruments). GPL-3.0-only.

---

## 20. Pad mode and recording

**SEL + SEQ** turns pad mode on. The header says PADS. On every page the keys are now pads:

| Keys | Pad |
|---|---|
| White 1 to 6 | Kick, snare, clap, hat, open hat, perc |
| White 9 to 16 | Slices 1 to 8 of the sampled loop (needs a sampled keys sound and Slowed on) |

| Do | How |
|---|---|
| Record what you play | In pad mode tap **REC** (it blinks, the header says PADS REC), with the music playing |
| Where it lands | At the step playing. A drum goes into the pattern playing, a slice into your chop pattern (Chops becomes User) |
| Take it back | SEL + REC in any sequencer (undo) |
| Leave pad mode | SEL + SEQ again |

In pad mode REC is record, not freeze. Recording is quantized to sixteenths.

---

## 21. Hook sequencer

Hold **LFO**. Sixteen steps, played in both bars of the hook. The first edit copies the lick playing and sets
Lick to **User**.

| Do | How |
|---|---|
| Pick a step | Tap its white key |
| Turn the picked step off or on | Tap the same key again (on: the tonic) |
| The note | Knob 1: "-" a rest, 1 to 12, steps of the key's pentatonic scale. 3 is the tonic, 8 its octave |
| How long it sounds | Knob 2: 1, 2, 4 or 6 steps |
| Back to a ready lick | Knob 4, Lick |

---

## 22. Scenes and song mutes

A scene is a set of mutes you switch on with one key. There are four, stored with the piece.

| Do | How |
|---|---|
| Open the page | HOME three times |
| Choose which scene to write | OCT- / OCT+ |
| Put a part in or out of its mutes | White keys 1 to 6: kick, hats, snare, hook, bass, keys |
| Switch a scene on or off | Its black key (1 to 4) on the Scenes page, or **SEL + black key 1 to 4** from any page but the drum sequencer |

The knobs show each scene as six letters: K kick, H hats, S snare, M melody (the hook), B bass, C chords (the
keys). One scene is on at a time. The header says SCENE while one is.

**Song mutes.** On the Song page, white keys 1 to 6 mute the same six parts for the slot chosen (OCT- / OCT+),
so a verse can drop the hats or a hook can lose the bass. Effects per section are not there yet.

---

## 23. Soft hits, chance, undo, copy and paste

| Feature | How |
|---|---|
| Soft hit (ghost note) | Drum sequencer: hold EDIT and tap a step. It shows at half height. Again: a full hit |
| Chance | SEQ five times: how often the written hits of the kick, the snare and clap, the hats, the perc play (100%: always) |
| Undo | SEL + REC in any sequencer: back to before your last run of edits. Again: redo |
| Copy | SEL + FX: the drum pattern, or the line (bass, chops, hook) |
| Paste | SEL + SAVE: into the pattern chosen, or over the line. A drum pattern only pastes into the drum sequencer, a bass line into the bass sequencer, and so on |

---

## 24. Your own chords, tap tempo, sidechain, MIDI in

| Feature | How |
|---|---|
| Your own two chords | Chords page, Loop to **User**. White keys 1 to 7 choose the first chord (I to VII of the scale), white keys 9 to 15 the second. They change on the next bar |
| Tap tempo | Hold HOME and tap REC in time |
| Sidechain | GLO five times (Mix), knob 1: the kick ducks the keys, the bass and the hook |
| Auto swing | Mix, knob 2: more swing under 92 BPM, less over it |
| MIDI in | Mix, knob 3: what incoming notes do (section 17). It belongs to the player, not the piece |
