# The drums' samples

The hits in `src/` are from Big Rusty Drums by Karoryfer Samples
(<https://github.com/sfzinstruments/karoryfer.big-rusty-drums>), released under CC0 1.0 (`CC0-LICENSE.txt`):
a 24" kick (close and overhead microphones, damped and open), a 14" snare (centre, rimshot, brush, side
stick; top, bottom and overhead), 14" hi-hats (closed, tight, half open, open) and an 18" tom.

`tools/gen_drums.py` mixes the microphones, trims and fades each hit, brings it to 22.05 kHz and packs it as
8-bit mu-law (about 12 bits of range, as the E-mu samplers of the 1980s kept theirs) into `app/dsp/drums.h`,
which the firmware reads in place from the flash (about 65 KB).

## Hand percussion (the Congas kit)

`tumba`, `quinto`, `tamb`, `tamb_shake`, `claves`: a low and a high conga, a tambourine struck and shaken, claves, from
VSCO 2 Community Edition by Versilian Studios (<https://github.com/sgossner/VSCO-2-CE>), released under CC0 1.0.
