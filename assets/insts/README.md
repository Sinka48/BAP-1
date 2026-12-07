# The instruments' samples

Single notes of real instruments, from which the keys, the hook, the horn stabs and the bass are played (as a
beat's are from a record). `tools/gen_insts.py` trims and fades each, brings it to its rate and packs it as
8-bit mu-law into `app/dsp/insts.h`, read in place from the flash.

| Files | Instrument | From | Licence |
|---|---|---|---|
| `wurli_*` | Wurlitzer EP200 electric piano | E-Pianos by Greg Sullivan, <https://github.com/sfzinstruments/GregSullivan.E-Pianos> | CC BY 3.0: credit Greg Sullivan |
| `piano_*` | Upright piano (sampled by Simon Dalzell, Ivy Audio) | VSCO 2 Community Edition, Versilian Studios, <https://github.com/sgossner/VSCO-2-CE> | CC0 1.0 |
| `trumpet_*`, `flute_*` | Trumpet (staccato), flute | VSCO 2 Community Edition, Versilian Studios | CC0 1.0 |
| `guitar_*` | Electric guitar | Black And Green Guitars by Karoryfer Samples, <https://github.com/sfzinstruments/karoryfer.black-and-green-guitars> | CC0 1.0 |
| `bass_*` | Upright bass, plucked | Meatbass by Karoryfer Samples, <https://github.com/sfzinstruments/karoryfer.meatbass> | CC0 1.0 |
| `strings_*`, `marimba_*`, `trombone_*`, `pizz` | Cello section (sustained), marimba, tenor trombone (staccato), violin pizzicato | VSCO 2 Community Edition, Versilian Studios | CC0 1.0 |
| `orch_hit` | An orchestra hit: staccato trumpets, horn, trombone, tuba and a timpani stroke, each brought to a note of C (octaves and a fifth) and stacked by `tools/gen_hit.py` | VSCO 2 Community Edition, Versilian Studios | CC0 1.0 |
| `crash` | A 17" crash cymbal (played backwards, as a swell) | Big Rusty Drums by Karoryfer Samples, <https://github.com/sfzinstruments/karoryfer.big-rusty-drums> | CC0 1.0 |

The Wurlitzer's notes are used under Creative Commons Attribution 3.0 Unported
(<https://creativecommons.org/licenses/by/3.0/>): they are cut, resampled and re-encoded here. Anything that
ships this firmware must keep this credit.
