/* SPDX-License-Identifier: GPL-3.0-only */
/* The instrument (amb.h). One compilation unit, -O2. */
#include "amb.h"
#include "fastmath.h"

#if defined EN_HOST || defined PLAT_HOST
#define EN_POOL
#else
#define EN_POOL __attribute__((section(".pool")))
#endif
#define BARRIER() __asm__ volatile("" ::: "memory")

const char *const EN_NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const char *const EN_MODE_NAME[EN_NMODES] = {"Ionian", "Dorian", "Phrygian", "Lydian", "Mixolyd.", "Aeolian",
                                             "Pent maj", "Pent min"};
#define B(a, b, c, d, e, f, g) (1u << (a) | 1u << (b) | 1u << (c) | 1u << (d) | 1u << (e) | 1u << (f) | 1u << (g))
const uint16_t EN_MODE_POOL[EN_NMODES] = {
    B(0, 2, 4, 5, 7, 9, 11), B(0, 2, 3, 5, 7, 9, 10), B(0, 1, 3, 5, 7, 8, 10), B(0, 2, 4, 6, 7, 9, 11),
    B(0, 2, 4, 5, 7, 9, 10), B(0, 2, 3, 5, 7, 8, 10), B(0, 2, 4, 7, 9, 9, 9),  B(0, 3, 5, 7, 10, 10, 10)};
#undef B
const char *const EN_LANE_NAME[EN_NLANE] = {"Kick", "Snare", "Clap", "Hat", "Open hat", "Perc"};

static const en_param_t PARAMS[P_NPARAMS] = {
    [P_PAD] = {"Keys", 0, 100, 70},         [P_ACID] = {"Bass", 0, 100, 72},       [P_BASS] = {"Hook", 0, 100, 60}, 
    [P_PULSE] = {"Drums", 0, 100, 90},      [P_NOISE] = {"Vinyl", 0, 0, 0},   
    [P_TEMPO] = {"Tempo", 60, 190, 90},    [P_EVOLVE] = {"Evolve", 0, 100, 20},   [P_MOTION] = {"Motion", 0, 100, 35},
    [P_DRIFT] = {"Drift", 0, 100, 60},
    [P_BRIGHT] = {"Bright", 0, 100, 42},    [P_PADTONE] = {"Sound", 0, EN_NKEYS - 1, 0},     [P_DETUNE] = {"Detune", 0, 100, 30},
    [P_PE_ATK] = {"Attack", 0, 100, 45},    [P_PE_HOLD] = {"Hold", 0, 100, 35},    [P_PE_REL] = {"Release", 0, 100, 66},
    [P_PE_REST] = {"Rest", 0, 100, 20},
    [P_PL_RATE] = {"Rate", 0, 7, 4},        [P_PL_DEPTH] = {"Depth", 0, 100, 0},   [P_PL_SHAPE] = {"Shape", 0, 5, 0},
    [P_PL_DEST] = {"Target", 0, 3, 0},
    [P_NZ_COLOR] = {"Crackle", 0, 100, 55}, [P_NZ_TONE] = {"Tone", 0, 100, 62},    [P_NZ_PUMP] = {"Hiss", 0, 100, 40},
    [P_BASSOCT] = {"Octave", -3, 3, 0},     [P_DR_CUT] = {"Cutoff", 0, 100, 70},   [P_DR_RES] = {"Reso", 0, 100, 10},
    [P_DE_TRIG] = {"Trigger", 0, 5, 5},     [P_DE_ATK] = {"Attack", 0, 100, 12},   [P_DE_DEC] = {"Decay", 0, 100, 38},
    [P_DE_AMT] = {"Amount", 0, 100, 20},
    [P_DL_RATE] = {"Rate", 0, 7, 4},        [P_DL_DEPTH] = {"Depth", 0, 100, 0},   [P_DL_SHAPE] = {"Shape", 0, 5, 0},
    [P_DL_DEST] = {"Target", 0, 3, 0},
    [P_AC_CUT] = {"Cutoff", 0, 100, 34},    [P_AC_RES] = {"Reso", 0, 100, 12},     [P_AC_ENV] = {"Env mod", 0, 100, 22},
    [P_AC_DEC] = {"Decay", 0, 100, 50},     [P_AC_ACC] = {"Accent", 0, 100, 35},   [P_AC_SLIDE] = {"Slide", 0, 100, 12},
    [P_AC_WAVE] = {"Sound", 0, EN_NBASS - 1, 0},
    [P_AC_DENS] = {"Density", 0, 100, 38},  [P_AC_LEN] = {"Length", 1, 16, 16},    [P_AC_RANGE] = {"Range", 1, 3, 1},
    [P_AC_MUT] = {"Mutate", 0, 100, 0},    [P_AC_OCT] = {"Bass oct", -3, 3, 0},
    [P_DRIVE] = {"Drive", 0, 100, 45},      [P_SWING] = {"Swing", 0, 100, 36},     [P_PATTERN] = {"Pattern", 0, EN_NPAT - 1, 1},
    [P_LANE_LVL(0)] = {"Level", 0, 100, 88}, [P_LANE_TUNE(0)] = {"Tune", -50, 50, 0}, [P_LANE_DEC(0)] = {"Decay", 0, 100, 45},
    [P_LANE_LVL(1)] = {"Level", 0, 100, 80}, [P_LANE_TUNE(1)] = {"Tune", -50, 50, 0}, [P_LANE_DEC(1)] = {"Decay", 0, 100, 45},
    [P_LANE_LVL(2)] = {"Level", 0, 100, 50}, [P_LANE_TUNE(2)] = {"Tune", -50, 50, 0}, [P_LANE_DEC(2)] = {"Decay", 0, 100, 35},
    [P_LANE_LVL(3)] = {"Level", 0, 100, 55}, [P_LANE_TUNE(3)] = {"Tune", -50, 50, 0}, [P_LANE_DEC(3)] = {"Decay", 0, 100, 30},
    [P_LANE_LVL(4)] = {"Level", 0, 100, 42}, [P_LANE_TUNE(4)] = {"Tune", -50, 50, 0}, [P_LANE_DEC(4)] = {"Decay", 0, 100, 35},
    [P_LANE_LVL(5)] = {"Level", 0, 100, 45}, [P_LANE_TUNE(5)] = {"Tune", -50, 50, 0}, [P_LANE_DEC(5)] = {"Decay", 0, 100, 30},
    [P_ECHO] = {"Echo", 0, 100, 24},        [P_ETIME] = {"Echo time", 0, 5, 1},    [P_REVERB] = {"Reverb", 0, 100, 30},
    [P_SIZE] = {"Size", 0, 100, 40},
    [P_ROOT] = {"Root", 0, 11, 9},          [P_MODE] = {"Mode", 0, EN_NMODES - 1, 1}, [P_TUNE] = {"Tune", -50, 50, 0},
    [P_MIDI] = {"MIDI out", 0, 1, 1},       [P_THEME] = {"Theme", 0, EN_NTHEME - 1, 0},
    [P_STYLE] = {"Style", 0, EN_NSTYLE - 1, 1},
    [P_LINKS] = {"Links", 0, 1, 0},         [P_LK_KICK] = {"Kick", 0, 100, 50},    [P_LK_SNARE] = {"Snare", 0, 100, 40},
    [P_LK_HAT] = {"Hats", 0, 100, 50},      [P_LK_PERC] = {"Perc", 0, 1, 0},
    [P_OCT] = {"Song oct", -3, 3, 0},       [P_PAD_OCT] = {"Pad oct", -3, 3, 0},
    [P_DR_INST] = {"Sound", 0, EN_NHOOK - 1, 0},
    [P_KIT_KICK] = {"Kick", 0, EN_NKIT - 1, 0}, [P_KIT_SNARE] = {"Snare", 0, EN_NKIT - 1, 0},
    [P_KIT_HAT] = {"Hats", 0, EN_NKIT - 1, 0},  [P_KIT_PERC] = {"Perc", 0, EN_NKIT - 1, 0},
    [P_PAD_MAN] = {"Pad hand", 0, 1, 0},     [P_DR_MAN] = {"Drone hand", 0, 1, 0}, [P_AC_MAN] = {"Acid hand", 0, 1, 0},
    [P_CHORD] = {"Chord", 0, EN_NCHORD - 1, 0}, [P_VOICING] = {"Voicing", 0, 1, 0},
    [P_DD_CHANGE] = {"Change", 0, 2, 2}, [P_DD_EVERY] = {"Every", 0, 5, 3}, [P_DD_POOL] = {"Pool", 2, EN_NPAT, 5},
    [P_DD_MUTATE] = {"Mutate", 0, 2, 0},
    [P_LOFI] = {"Sampler", 0, EN_NSAMPLER - 1, 0},      [P_GLUE] = {"Glue", 0, 100, 45},       [P_WOBBLE] = {"Wobble", 0, 100, 30},
    [P_LOOSE] = {"Loose", 0, 100, 25},      [P_STABS] = {"Stabs", 0, 100, 0},
    [P_SLOW] = {"Slowed", 0, 7, 4},       [P_CUTS] = {"-", 0, 0, 0},
    [P_AC_PAT] = {"Pattern", 0, EN_AC_USER, 0},     [P_HK_PAT] = {"Lick", 0, EN_HK_USER, 0},       [P_CH_PAT] = {"Chops", 0, EN_CH_USER, 0},
    [P_PROG] = {"Loop", 0, EN_PROG_USER, 0},          [P_CH_REV] = {"Reverse", 0, 100, 15},  [P_CH_OCT] = {"Octave", 0, 100, 12},
    [P_CH_TREM] = {"Tremolo", 0, 100, 50},  [P_HK_ANS] = {"Answer", 0, 1, 1},      [P_AUTOFX] = {"-", 0, 0, 0},
    [P_AC_SUB] = {"Sub", 0, 100, 50},       [P_DB_PUNCH] = {"Punch", 0, 100, 60},  [P_KK_SUB] = {"Kick sub", 0, 100, 60},
    [P_SN_CLAP] = {"Clap", 0, 100, 60},     [P_HAT_FILL] = {"Hat fills", 0, 100, 60},
    [P_PRODUCER] = {"Producer", 0, 5, 0},   [P_SW_HAT] = {"Hat swing", 0, 100, 36}, [P_PUSH] = {"Push", 0, 1, 0},
    [P_AC_LATE] = {"Late", 0, 100, 0},      [P_SONG] = {"Song", 0, 1, 0},
    [P_KK_SKIP] = {"Skip one", 0, 1, 0},    [P_SHAKER] = {"Shaker", 0, 100, 0},    [P_CH_ALT] = {"Alt pitch", 0, 4, 0},
    [P_AC_BARS] = {"Bass loop", 0, 2, 0},   [P_FX_TGT] = {"FX on", 0, 4, 0},
    [P_SIDE] = {"Sidechain", 0, 100, 0},    [P_ASWING] = {"Auto swing", 0, 1, 0},  [P_MIDI_IN] = {"MIDI in", 0, 4, 0},
    [P_CHANCE] = {"Kick", 0, 100, 100},     [P_CHANCE + 1] = {"Snare", 0, 100, 100}, [P_CHANCE + 2] = {"Hats", 0, 100, 100},
    [P_CHANCE + 3] = {"Perc", 0, 100, 100},
    [P_SCENE] = {"Scene", 0, 63, 0},        [P_SCENE + 1] = {"Scene", 0, 63, 0},   [P_SCENE + 2] = {"Scene", 0, 63, 0},
    [P_SCENE + 3] = {"Scene", 0, 63, 0},
#define SGM(i) [P_SGM + (i)] = {"Mutes", 0, 63, 0}
    SGM(0), SGM(1), SGM(2), SGM(3), SGM(4), SGM(5), SGM(6), SGM(7),
    [P_UCH] = {"Chord 1", 0, 6, 0},         [P_UCH + 1] = {"Chord 2", 0, 6, 3},
#define HS(i) [P_HS + (i)] = {"Steps", 0, 16383, 0}
    HS(0), HS(1), HS(2), HS(3), HS(4), HS(5), HS(6), HS(7),
#define BS(i) [P_BS + (i)] = {"Steps", 0, 16383, 0}
    BS(0), BS(1), BS(2), BS(3), BS(4), BS(5), BS(6), BS(7),
#define CS(i) [P_CS + (i)] = {"Chops", 0, 4095, 0}
    CS(0), CS(1), CS(2), CS(3), CS(4), CS(5),
#define SG(i, t, pt, l) [P_SG + (i)] = {"Slot", 0, 255, (t) | (pt) << 3 | (l) << 6}
    SG(0, 1, 0, 2), SG(1, 2, 1, 3), SG(2, 3, 1, 3), SG(3, 2, 2, 3), SG(4, 3, 1, 3), SG(5, 4, 0, 2), SG(6, 3, 3, 3), SG(7, 6, 0, 2),   /* a song
                                                 * to start from: in, verse, hook, verse, hook, break, hook, out */
};
const en_param_t *en_param_info(int i) { return (i >= 0 && i < P_NPARAMS) ? &PARAMS[i] : &PARAMS[0]; }
int en_par_global(int p) { return p == P_TUNE || p == P_MIDI || p == P_THEME || p == P_MIDI_IN; }

/* the pieces' factory drum patterns: six for each piece (tools/gen_pats.py writes them) */
#include "pats.h"
volatile uint16_t en_pats[EN_NPAT][EN_NLANE];
volatile uint16_t en_soft[EN_NPAT][EN_NLANE];
volatile uint8_t en_song_from;

/* the pieces: each the defaults above with a few changed (a parameter, its value; -1 ends), its own
 * kit's sound (the lanes) among them. Numbered on the screen; the names are for reading here. */
#define LV(l) P_LANE_LVL(l)
#define TU(l) P_LANE_TUNE(l)
#define DE(l) P_LANE_DEC(l)
#define KIT(k) P_KIT_KICK, k, P_KIT_SNARE, k, P_KIT_HAT, k, P_KIT_PERC, k   /* all four drums from kit k */
#define ST_CHOP 0
#define ST_SOUL 1
#define ST_LOOSE 2
/* SOUL (the horns, the filtered bass, the hats dead straight over a swung kick and snare) */
static const int16_t PC_DUSTY[] = {-1};        /* 01: A Dorian, 90: the Wurlitzer ringing, its own bass filtered out of it, a horn */
static const int16_t PC_STOOP[] = {P_TEMPO, 94, P_ROOT, 7, P_MODE, 1, KIT(0), P_PADTONE, 0, P_CHORD, EN_CH_9TH, P_VOICING, 1,
    P_AC_DENS, 55, P_SWING, 42, P_BRIGHT, 48, P_DR_INST, 1, LV(5), 50, -1};   /* 02: G Dorian ninths, a flute */
static const int16_t PC_ROOFTOP[] = {P_TEMPO, 88, P_ROOT, 10, P_MODE, 4, KIT(6), P_PADTONE, 1, P_BRIGHT, 44, P_PE_REL, 60,
    P_AC_DENS, 45, P_SWING, 38, P_CHORD, EN_CH_7TH, P_LOFI, 1, -1};          /* 03: Bb Mixolydian, the piano, a long boom, an S950 */
static const int16_t PC_UPTOWN[] = {P_TEMPO, 96, P_ROOT, 0, P_MODE, 1, KIT(0), P_KIT_SNARE, 1, P_PADTONE, 2, P_BRIGHT, 50,
    P_PE_REL, 55, P_AC_DENS, 55, P_SWING, 34, P_CHORD, EN_CH_7TH, LV(2), 55, -1};   /* 04: C Dorian, 96: a guitar's chords, claps */
/* CHOP (short hard chops with air between them, horn stabs, an upright bass, hard drums) */
static const int16_t PC_CORNER[] = {P_STYLE, ST_CHOP, P_PAD, 80, P_TEMPO, 92, P_ROOT, 2, P_MODE, 5, KIT(1), P_PADTONE, 1, P_BRIGHT, 46,
    P_PE_REL, 34, P_AC_WAVE, 0, P_AC_DENS, 42, P_SWING, 28, P_LOOSE, 12, P_DRIVE, 60, P_STABS, 60, P_BASS, 0, P_REVERB, 14,
    P_CHORD, EN_CH_7TH, P_LOFI, 2, -1};                                      /* 05: D minor, piano chops, an MPC60 */
static const int16_t PC_CIPHER[] = {P_STYLE, ST_CHOP, P_PAD, 80, P_TEMPO, 96, P_ROOT, 11, P_MODE, 5, KIT(4), P_KIT_KICK, 1, P_PADTONE, 0,
    P_BRIGHT, 44, P_PE_REL, 30, P_AC_WAVE, 0, P_AC_DENS, 50, P_SWING, 26, P_LOOSE, 10, P_DRIVE, 65, P_EVOLVE, 55, P_STABS, 55,
    P_BASS, 45, P_DR_INST, 0, P_CHORD, EN_CH_4THS, P_LOFI, 2, -1};           /* 06: B minor, a chopped break, fourths on the Wurlitzer */
static const int16_t PC_SMOKE[] = {P_STYLE, ST_CHOP, P_PAD, 82, P_TEMPO, 86, P_ROOT, 4, P_MODE, 2, KIT(3), P_PADTONE, 2, P_BRIGHT, 36,
    P_PE_REL, 38, P_AC_WAVE, 0, P_AC_DENS, 40, P_SWING, 32, P_STABS, 50, P_BASS, 0, P_REVERB, 24, P_SIZE, 50,
    P_CHORD, EN_CH_SUS, -1};                                                  /* 07: E Phrygian, crushed drums, a dark guitar */
/* LOOSE (soft, late, nothing quite on the grid) */
static const int16_t PC_BASEMENT[] = {P_STYLE, ST_LOOSE, P_TEMPO, 84, P_ROOT, 5, P_MODE, 5, KIT(2), P_PADTONE, 0, P_CHORD, EN_CH_9TH,
    P_BRIGHT, 38, P_PE_REL, 74, P_AC_WAVE, 2, P_AC_CUT, 40, P_AC_DENS, 42, P_SWING, 50, P_LOOSE, 80, P_GLUE, 60, P_BASS, 45,
    P_DR_INST, 1, P_REVERB, 26, P_LOFI, 2, LV(0), 84, LV(1), 74, LV(3), 48, -1};   /* 08: F minor ninths, soft drums, a sine under them */
static const int16_t PC_SUBWAY[] = {P_STYLE, ST_LOOSE, P_TEMPO, 87, P_ROOT, 6, P_MODE, 5, KIT(6), P_KIT_SNARE, 1, P_PADTONE, 2,
    P_BRIGHT, 34, P_AC_WAVE, 0, P_AC_DENS, 36, P_SWING, 46, P_LOOSE, 70, P_GLUE, 55, P_BASS, 0, P_CHORD, EN_CH_7TH,
    P_REVERB, 24, DE(0), 65, -1};                                             /* 09: F# minor, a long boom, a guitar, an upright */
static const int16_t PC_LATE_NIGHT[] = {P_STYLE, ST_LOOSE, P_TEMPO, 80, P_ROOT, 3, P_MODE, 0, KIT(2), P_KIT_SNARE, 5, P_PADTONE, 0,
    P_CHORD, EN_CH_9TH, P_VOICING, 1, P_BRIGHT, 40, P_PE_REL, 78, P_AC_WAVE, 2, P_AC_DENS, 38, P_ACID, 64, P_SWING, 48,
    P_LOOSE, 90, P_GLUE, 60, P_BASS, 44, P_DR_INST, 1, P_REVERB, 30, P_SIZE, 55, P_DRIFT, 70, P_LOFI, 2, LV(0), 80,
    -1};                                                                      /* 10: Eb major ninths, 80: a rim, a flute, barely there */
/* THE SECOND TEN: each as far from the others as the settings go */
static const int16_t PC_WOODSHED[] = {P_STYLE, ST_CHOP, P_TEMPO, 100, P_ROOT, 1, P_MODE, 7, KIT(5), P_PADTONE, 6, P_DR_INST, 3,
    P_AC_WAVE, 0, P_REVERB, 8, P_ECHO, 10, P_LOFI, 3, P_SWING, 22, P_SW_HAT, 22, P_AC_PAT, 3, P_HK_PAT, 2, P_CH_PAT, 1, P_PROG, 1,
    P_CHORD, EN_CH_TRIAD, P_STABS, 70, P_SLOW, 2, P_BRIGHT, 60, P_PE_REL, 28, P_BASS, 50,
    -1};                                                                      /* 11: C# pentatonic, 100: bells, plucked strings, rims, dry */
static const int16_t PC_VELVET[] = {P_STYLE, ST_SOUL, P_PAD, 60, P_TEMPO, 72, P_ROOT, 8, P_MODE, 0, KIT(2), P_PADTONE, 3, P_DR_INST, 1,
    P_AC_WAVE, 1, P_REVERB, 55, P_SIZE, 75, P_SLOW, 6, P_PE_ATK, 65, P_PE_REL, 85, P_AC_PAT, 5, P_HK_PAT, 4, P_PROG, 3,
    P_CHORD, EN_CH_9TH, P_SWING, 44, P_LOFI, 1, P_AC_DENS, 30, P_GLUE, 65, LV(0), 80, LV(3), 44,
    -1};                                                                      /* 12: Ab major, 72: strings, a flute, a slowed record, a hall */
static const int16_t PC_HEADNOD[] = {P_STYLE, ST_CHOP, P_PAD, 82, P_TEMPO, 104, P_ROOT, 5, P_MODE, 1, KIT(3), P_PADTONE, 1, P_DR_INST, 2,
    P_LOFI, 0, P_CH_ALT, 3, P_CH_PAT, 3, P_AC_PAT, 7, P_HK_PAT, 6, P_PROG, 5, P_DRIVE, 75, P_STABS, 80, P_BASS, 55, P_SWING, 30,
    P_SW_HAT, 30, P_REVERB, 10, P_DB_PUNCH, 85, P_PE_REL, 30, P_AC_DENS, 48, P_CHORD, EN_CH_7TH, P_LOOSE, 15,
    -1};                                                                      /* 13: F Dorian, 104: piano stabs pitched down, a trombone, an SP-1200 */
static const int16_t PC_DRUNK[] = {P_STYLE, ST_LOOSE, P_TEMPO, 86, P_ROOT, 2, P_MODE, 3, KIT(0), P_KIT_SNARE, 5, P_PADTONE, 0,
    P_LOOSE, 95, P_SW_HAT, 0, P_SWING, 30, P_AC_LATE, 75, P_PUSH, 1, P_AC_WAVE, 2, P_SHAKER, 50, P_KK_SKIP, 1, P_AC_BARS, 2,
    P_LOFI, 2, P_SLOW, 3, P_CHORD, EN_CH_9TH, P_VOICING, 1, P_AC_PAT, 9, P_PROG, 7, P_CH_PAT, 5, P_BASS, 30, P_GLUE, 60,
    P_PE_REL, 76, P_BRIGHT, 36, -1};                                          /* 14: D Lydian, 86: everything late but the hats, a sine bass, a shaker */
static const int16_t PC_CHAMBER[] = {P_STYLE, ST_LOOSE, P_TEMPO, 78, P_ROOT, 0, P_MODE, 2, KIT(6), P_PADTONE, 1, P_DR_INST, 5,
    P_SLOW, 7, P_WOBBLE, 55, P_LOFI, 1, P_AC_WAVE, 2, P_SWING, 20, P_SW_HAT, 20, P_LOOSE, 60, P_DETUNE, 60, P_HK_PAT, 8,
    P_PROG, 9, P_AC_PAT, 11, P_CHORD, EN_CH_SUS, P_REVERB, 36, P_SIZE, 60, P_NZ_COLOR, 80, P_BRIGHT, 32, P_AC_DENS, 30,
    DE(0), 70, -1};                                                           /* 15: C Phrygian, 78: a detuned piano off a warped record, a violin, a long boom */
static const int16_t PC_PLANET[] = {P_STYLE, ST_SOUL, P_TEMPO, 92, P_ROOT, 7, P_MODE, 4, KIT(7), P_PADTONE, 3, P_DR_INST, 10,
    P_AC_WAVE, 5, P_AC_SUB, 90, P_KK_SUB, 90, P_ECHO, 48, P_ETIME, 3, P_AC_PAT, 13, P_PROG, 11, P_HK_PAT, 10, P_CHORD, EN_CH_7TH,
    P_HAT_FILL, 80, P_SWING, 24, P_SW_HAT, 24, P_AC_SLIDE, 40, P_LOFI, 3, P_LOOSE, 8, P_BRIGHT, 55, DE(0), 80, LV(2), 60,
    -1};                                                                      /* 16: G Mixolydian, 92: an 808, a sliding saw bass, strings, a whistle lead */
static const int16_t PC_BLOCK[] = {P_STYLE, ST_SOUL, P_TEMPO, 98, P_ROOT, 4, P_MODE, 6, KIT(4), P_PADTONE, 2, P_DR_INST, 6,
    P_AC_WAVE, 1, P_PROG, 13, P_AC_PAT, 15, P_HK_PAT, 12, P_CH_PAT, 7, P_SWING, 52, P_SW_HAT, 0, P_STABS, 45, P_CHORD, EN_CH_TRIAD,
    P_DRIVE, 55, P_BASS, 66, P_AC_DENS, 52, P_BRIGHT, 52, P_REVERB, 20, LV(5), 60,
    -1};                                                                      /* 17: E pentatonic major, 98: a break, a guitar, a French horn */
static const int16_t PC_FOG[] = {P_STYLE, ST_LOOSE, P_PAD, 84, P_ACID, 82, P_BASS, 70, P_TEMPO, 68, P_ROOT, 10, P_MODE, 5, KIT(2), P_KIT_KICK, 6, P_PADTONE, 5, P_DR_INST, 1,
    P_REVERB, 60, P_SIZE, 80, P_CH_TREM, 90, P_CH_OCT, 70, P_LOOSE, 70, P_SLOW, 5, P_AC_WAVE, 0, P_AC_DENS, 28, P_PROG, 2,
    P_AC_PAT, 2, P_HK_PAT, 1, P_ECHO, 40, P_ETIME, 4, P_LOFI, 3, P_PL_DEPTH, 40, P_SWING, 46, P_PE_REL, 80, LV(0), 78, LV(1), 66,
    -1};                                                                      /* 18: Bb minor, 68: a harp in octaves and a flute, far off */
static const int16_t PC_SPRINT[] = {P_STYLE, ST_CHOP, P_PAD, 84, P_TEMPO, 110, P_ROOT, 6, P_MODE, 7, KIT(1), P_PADTONE, 1, P_DR_INST, 3, P_AC_WAVE, 7,
    P_CH_REV, 45, P_HAT_FILL, 100, P_DB_PUNCH, 90, P_AC_PAT, 4, P_PROG, 4, P_HK_PAT, 3, P_CH_PAT, 8, P_SWING, 18, P_SW_HAT, 18,
    P_LOOSE, 5, P_DRIVE, 80, P_LOFI, 0, P_REVERB, 8, P_AC_DENS, 60, P_STABS, 75, P_CH_ALT, 1, P_PE_REL, 26, P_BASS, 40,
    P_CHORD, EN_CH_4THS, -1};                                                 /* 19: F# pentatonic minor, 110: backwards piano chops, hat rolls, hard */
static const int16_t PC_SHUFFLE[] = {P_STYLE, ST_SOUL, P_PAD, 56, P_TEMPO, 82, P_ROOT, 3, P_MODE, 1, KIT(5), P_KIT_KICK, 0, P_PADTONE, 3, P_DR_INST, 4,
    P_AC_WAVE, 1, P_PROG, 6, P_AC_PAT, 6, P_HK_PAT, 5, P_CH_PAT, 2, P_CHORD, EN_CH_DUB, P_SWING, 60, P_SW_HAT, 60, P_GLUE, 75,
    P_WOBBLE, 60, P_LOFI, 1, P_PE_ATK, 70, P_REVERB, 40, P_HK_ANS, 0, P_BASS, 54, P_AC_DENS, 44, LV(3), 50,
    -1};                                                                      /* 20: Eb Dorian, 82: a hard shuffle, strings on tape, a clarinet */
#undef LV
#undef TU
#undef DE
#undef KIT
static const int16_t *const PIECES[EN_NPIECES] = {
    PC_DUSTY, PC_STOOP, PC_ROOFTOP, PC_UPTOWN, PC_CORNER,
    PC_CIPHER, PC_SMOKE, PC_BASEMENT, PC_SUBWAY, PC_LATE_NIGHT,
    PC_WOODSHED, PC_VELVET, PC_HEADNOD, PC_DRUNK, PC_CHAMBER,
    PC_PLANET, PC_BLOCK, PC_FOG, PC_SPRINT, PC_SHUFFLE,
};
static const char *const PIECE_NAME[EN_NPIECES] = {"01", "02", "03", "04", "05", "06", "07", "08", "09", "10",
                                                    "11", "12", "13", "14", "15", "16", "17", "18", "19", "20"};

const char *en_piece_name(int i) { return PIECE_NAME[(unsigned)i < EN_NPIECES ? i : 0]; }
void en_piece(int i, int16_t *par, uint16_t *pool)
{
    int p;
    const int16_t *c;
    i = (unsigned)i < EN_NPIECES ? i : 0;
    for (p = 0; p < P_NPARAMS; p++)
        par[p] = PARAMS[p].def;
    for (c = PIECES[i]; c[0] >= 0; c += 2)
        par[c[0]] = c[1];
    *pool = EN_MODE_POOL[par[P_MODE]];
}
void en_piece_pats(int i, uint16_t pats[EN_NPAT][EN_NLANE])
{
    int p, l;
    i = (unsigned)i < EN_NPIECES ? i : 0;
    for (p = 0; p < EN_NPAT; p++)
        for (l = 0; l < EN_NLANE; l++)
            pats[p][l] = EN_PIECE_PATS[i][p][l];
}

static const char *const ETIME_NAME[6] = {"1/8", "3/16", "1/4", "1/4.", "1/2", "1 bar"};
static const float ETIME_BEATS[6] = {0.5f, 0.75f, 1.0f, 1.5f, 2.0f, 4.0f};
static const char *const LFO_RATE_NAME[8] = {"1/4", "1/2", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars", "32 bars"};
static const float LFO_RATE_BEATS[8] = {1.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f, 64.0f, 128.0f};
static const char *const LFO_SHAPE_NAME[6] = {"Sine", "Triangle", "Saw", "Square", "S&H", "Drift"};
static const char *const PAD_DEST_NAME[4] = {"Filter", "Level", "Pan", "Pitch"};
static const char *const DRONE_DEST_NAME[4] = {"Cutoff", "Pitch", "Level", "Drive"};
static const char *const SAMPLER_NAME[EN_NSAMPLER] = {"SP-1200", "S950", "MPC60", "Clean"};
static const char *const STYLE_NAME[EN_NSTYLE] = {"Chop", "Soul", "Loose"};
static const char *const TRIG_NAME[6] = {"Chord", "1 bar", "2 bars", "4 bars", "8 bars", "Off"};
static const char *const THEME_NAME[EN_NTHEME] = {"Pads", "Synth", "Acid", "Ice", "Ember", "Phosphor"};
/* the voice bank: what each voice can play (the sounds themselves: PAD_SOUND, DRONE_SOUND, ACID_SOUND, and
 * the kits: the old styles' drums) */
const char *const EN_PAD_SOUND[EN_NSOUND] = {"E-Piano", "Piano", "Guitar", "Strings", "Marimba", "Harp", "Bells", "Organ",
                                             "Rhodes", "Vibes", "Glass", "Pad", "Xylo", "E-Piano", "E-Piano", "E-Piano"};
const char *const EN_DRONE_SOUND[EN_NSOUND] = {"Horn", "Flute", "Trombone", "Pizz", "Clarinet", "Violin", "F Horn", "Sax",
                                               "Vibes", "Organ", "Whistle", "Lead", "Oboe", "Horn", "Horn", "Horn"};
const char *const EN_ACID_SOUND[EN_NSOUND] = {"Upright", "Filtered", "Sine", "Tuba", "Sub", "Saw", "Square", "FM",
                                              "Round", "Organ", "Bassoon", "Upright", "Upright", "Upright", "Upright", "Upright"};
const char *const EN_KIT_NAME[EN_NKIT] = {"Dusty", "Knock", "Jazz", "Crunch", "Break", "Rim", "Boom", "808", "Congas"};

/* the envelopes' times, from their knobs (0..100), in seconds */
static float pe_atk_s(int v) { return 0.05f * fm_exp2f((float)v * 0.0764f); }        /* 0.05 .. 10 s */
static float pe_hold_s(int v) { return 8.0f * (float)(v * v) * 0.0001f; }              /* 0 .. 8 s */
static float pe_rel_s(int v) { return 0.1f * fm_exp2f((float)v * 0.0691f); }          /* 0.1 .. 12 s */
static float pe_rest_s(int v) { return 6.0f * (float)(v * v) * 0.0001f; }             /* 0 .. 6 s */
static float de_atk_s(int v) { return 0.01f * fm_exp2f((float)v * 0.0864f); }         /* 0.01 .. 4 s */
static float de_dec_s(int v) { return 0.05f * fm_exp2f((float)v * 0.0832f); }         /* 0.05 .. 16 s */

static char *itoa_s(int v, char *b)
{
    char t[8];
    int n = 0, neg = v < 0;
    if (neg)
        v = -v;
    do {
        t[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 6);
    if (neg)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}

static void secs_text(float s, char *b)          /* "0.25s", "2.4s", "12s" */
{
    if (s < 1.0f) {
        int ms = (int)(s * 100.0f + 0.5f);
        *b++ = '0';
        *b++ = '.';
        *b++ = (char)('0' + ms / 10 % 10);
        *b++ = (char)('0' + ms % 10);
    } else if (s < 10.0f) {
        int d = (int)(s * 10.0f + 0.5f);
        *b++ = (char)('0' + d / 10);
        *b++ = '.';
        *b++ = (char)('0' + d % 10);
    } else {
        b = itoa_s((int)(s + 0.5f), b);
    }
    *b++ = 's';
    *b = 0;
}

static float drift_secs(int v) { return 20.0f * fm_exp2f((float)v * 0.039069f); }   /* 20 s .. 5 min */

void en_field_text(int kind, int v, char *b)
{
    static const char *const SEC[7] = {"-", "Intro", "Verse", "Hook", "Break", "Drop", "Outro"};
    static const char *const BARS[4] = {"1", "2", "4", "8"};
    static const char *const MARK[4] = {"-", "Acc", "Slide", "Both"};
    const char *s = 0;
    switch (kind) {
    case 0: s = SEC[(unsigned)v < 7u ? v : 0]; break;
    case 1: b[0] = (char)('1' + (v & 7)), b[1] = 0; return;
    case 2: s = BARS[v & 3]; break;
    case 3:                                      /* the chord's degree (L, H: the octave under, over) */
        if (v <= 0) {
            b[0] = '-', b[1] = 0;
        } else {
            const int o = (v - 1) / 7;
            if (o != 1)
                *b++ = o ? 'H' : 'L';
            b[0] = (char)('1' + (v - 1) % 7), b[1] = 0;
        }
        return;
    case 4: s = MARK[v & 3]; break;
    case 6: if (v <= 0) { b[0] = '-', b[1] = 0; } else { b = itoa_s(v, b); *b = 0; } return;   /* the hook's note */
    case 7: { static const char *const L[4] = {"1", "2", "4", "6"}; s = L[v & 3]; break; }   /* and its length, steps */
    default: b[0] = v <= 0 ? '-' : v >= 9 ? 'x' : (char)('0' + v), b[1] = 0; return;
    }
    while ((*b++ = *s++) != 0) {
    }
}

void en_param_text(int i, int v, char *b)
{
    static const char *const ONOFF[2] = {"Off", "On"};
    const char *s = 0;
    switch (i) {
    case P_ETIME: s = ETIME_NAME[(unsigned)v < 6u ? v : 0]; break;
    case P_MIDI: s = ONOFF[v ? 1 : 0]; break;
    case P_PADTONE: s = EN_PAD_SOUND[(unsigned)v < EN_NSOUND ? v : 0]; break;
    case P_DR_INST: s = EN_DRONE_SOUND[(unsigned)v < EN_NSOUND ? v : 0]; break;
    case P_KIT_KICK: case P_KIT_SNARE: case P_KIT_HAT: case P_KIT_PERC: s = EN_KIT_NAME[(unsigned)v < EN_NKIT ? v : 0]; break;
    case P_MODE: s = EN_MODE_NAME[(unsigned)v < EN_NMODES ? v : 0]; break;
    case P_ROOT: s = EN_NOTE_NAME[(unsigned)v < 12u ? v : 0]; break;
    case P_PL_RATE: case P_DL_RATE: s = LFO_RATE_NAME[v & 7]; break;
    case P_PL_SHAPE: case P_DL_SHAPE: s = LFO_SHAPE_NAME[(unsigned)v < 6u ? v : 0]; break;
    case P_PL_DEST: s = PAD_DEST_NAME[v & 3]; break;
    case P_DL_DEST: s = DRONE_DEST_NAME[v & 3]; break;
    case P_LOFI: s = SAMPLER_NAME[(unsigned)v < EN_NSAMPLER ? v : 0]; break;
    case P_SLOW: if (!v) s = "Off"; break;
    case P_AC_PAT: case P_HK_PAT: case P_CH_PAT: case P_PROG: if (!v) s = "Auto"; else if ((i == P_AC_PAT && v == EN_AC_USER) || (i == P_CH_PAT && v == EN_CH_USER) || (i == P_HK_PAT && v == EN_HK_USER) || (i == P_PROG && v == EN_PROG_USER)) s = "User"; break;
    case P_HK_ANS: case P_PUSH: case P_SONG: case P_KK_SKIP: case P_ASWING: s = v ? "On" : "Off"; break;
    case P_SCENE: case P_SCENE + 1: case P_SCENE + 2: case P_SCENE + 3:
    case P_SGM: case P_SGM + 1: case P_SGM + 2: case P_SGM + 3: case P_SGM + 4: case P_SGM + 5: case P_SGM + 6: case P_SGM + 7: {
        static const char L[7] = "KHSMBC";      /* kick, hats, snare, melody (the hook), bass, chords (the keys) */
        int k;
        if (!(v & 63)) { s = "None"; break; }
        for (k = 0; k < 6; k++)
            *b++ = (v >> k & 1) ? L[k] : '-';
        *b = 0;
        return;
    }
    case P_MIDI_IN: { static const char *const N[5] = {"Scale", "Keys", "Bass", "Hook", "Drums"}; s = N[(unsigned)v < 5u ? v : 0]; break; }
    case P_SIDE: if (!v) s = "Off"; break;
    case P_CHANCE: case P_CHANCE + 1: case P_CHANCE + 2: case P_CHANCE + 3: b = itoa_s(v, b); *b++ = '%'; *b = 0; return;
    case P_UCH: case P_UCH + 1: { static const char *const N[7] = {"I", "II", "III", "IV", "V", "VI", "VII"}; s = N[(unsigned)v < 7u ? v : 0]; break; }
    case P_FX_TGT: { static const char *const N[5] = {"All", "Drums", "Keys", "Bass", "Hook"}; s = N[(unsigned)v < 5u ? v : 0]; break; }
    case P_CH_ALT: { static const char *const N[5] = {"Off", "-5", "-4", "-3", "+1"}; s = N[(unsigned)v < 5u ? v : 0]; break; }
    case P_AC_BARS: { static const char *const N[3] = {"1 bar", "3 bars", "7 bars"}; s = N[(unsigned)v < 3u ? v : 0]; break; }
    case P_PRODUCER: { static const char *const N[6] = {"Off", "Dilla", "Premier", "Pete Rock", "RZA", "Madlib"}; s = N[v % 6]; break; }
    case P_SW_HAT: b = itoa_s(50 + v / 4, b); *b++ = '%'; *b = 0; return;
    case P_STYLE: s = STYLE_NAME[(unsigned)v < EN_NSTYLE ? v : 0]; break;
    case P_DE_TRIG: s = TRIG_NAME[(unsigned)v < 6u ? v : 0]; break;
    case P_AC_WAVE: s = EN_ACID_SOUND[(unsigned)v < EN_NSOUND ? v : 0]; break;
    case P_THEME: s = THEME_NAME[(unsigned)v < EN_NTHEME ? v : 0]; break;
    case P_LINKS: s = ONOFF[v ? 1 : 0]; break;
    case P_LK_PERC: s = v ? "Clock" : "Off"; break;
    case P_CHORD: s = EN_CHORD_NAME[(unsigned)v < EN_NCHORD ? v : 0]; break;
    case P_VOICING: s = v ? "Open" : "Close"; break;
    case P_DD_CHANGE: { static const char *const C[3] = {"Off", "Next", "Random"}; s = C[(unsigned)v < 3u ? v : 0]; break; }
    case P_DD_EVERY: { static const char *const E[6] = {"Chord", "4 bars", "8 bars", "16 bars", "32 bars", "64 bars"}; s = E[(unsigned)v < 6u ? v : 0]; break; }
    case P_DD_MUTATE: { static const char *const M[3] = {"Off", "Shift", "Morph"}; s = M[(unsigned)v < 3u ? v : 0]; break; }
    default: break;
    }
    if (s) {
        int k = 0;
        while (s[k] && k < 9) {
            b[k] = s[k];
            k++;
        }
        b[k] = 0;
        return;
    }
    if (i == P_DRIFT) {
        int sec = (int)(drift_secs(v) + 0.5f);
        if (sec < 60) {
            b = itoa_s(sec, b);
            *b++ = 's';
            *b = 0;
        } else {
            b = itoa_s(sec / 60, b);
            *b++ = ':';
            *b++ = (char)('0' + sec % 60 / 10);
            *b++ = (char)('0' + sec % 10);
            *b = 0;
        }
        return;
    }
    switch (i) {
    case P_PE_ATK: secs_text(pe_atk_s(v), b); return;
    case P_PE_HOLD: secs_text(pe_hold_s(v), b); return;
    case P_PE_REL: secs_text(0.25f * fm_exp2f((float)v * 0.04f), b); return;   /* a chop's ring */
    case P_PE_REST: secs_text(pe_rest_s(v), b); return;
    case P_DE_ATK: secs_text(de_atk_s(v), b); return;
    case P_DE_DEC: secs_text(de_dec_s(v), b); return;
    case P_PATTERN: itoa_s(v + 1, b); return;
    case P_DD_POOL: *b++ = '1'; *b++ = '-'; itoa_s(v, b); return;
    case P_AC_RANGE: b = itoa_s(v, b); *b++ = ' '; *b++ = 'o'; *b++ = 'c'; *b++ = 't'; *b = 0; return;
    case P_SWING: b = itoa_s(50 + v / 4, b); *b++ = '%'; *b = 0; return;
    default: break;
    }
    if ((i == P_TUNE || i == P_AC_OCT || i == P_BASSOCT || i == P_OCT || i == P_PAD_OCT || (i >= P_LANE && i < P_ECHO && (i - P_LANE) % 3 == 1)) && v > 0)
        *b++ = '+';
    itoa_s(v, b);
}

/* ------------------------------------------------------- the pure parts --- */
uint32_t en_euclid(int k, int n, int rot)
{
    /* Bjorklund's algorithm (as Toussaint's "The Euclidean Algorithm Generates Traditional Musical
     * Rhythms"): k groups "x" and n - k groups ".", the remainders folded onto the heads until at most
     * one remains. Groups are bit strings, LSB first: (bits, length). */
    uint32_t gb[32], m = 0;
    uint8_t gl[32];
    int ng, heads, tails, i, pos = 0;
    if (n <= 0 || n > 32 || k <= 0)
        return 0;
    if (k > n)
        k = n;
    for (i = 0; i < n; i++) {
        gb[i] = i < k ? 1u : 0u;
        gl[i] = 1;
    }
    ng = n;
    heads = k;
    tails = n - k;
    while (tails > 1 && heads > 0) {
        int pairs = heads < tails ? heads : tails;
        for (i = 0; i < pairs; i++) {           /* a tail onto each head */
            gb[i] |= gb[ng - pairs + i] << gl[i];
            gl[i] = (uint8_t)(gl[i] + gl[ng - pairs + i]);
        }
        if (heads > tails) {                    /* the unpaired heads become the new tails */
            tails = heads - pairs;
            heads = pairs;
        } else {
            tails -= pairs;
            heads = pairs;
        }
        ng = heads + tails;
    }
    for (i = 0; i < ng; i++) {
        uint32_t j;
        for (j = 0; j < gl[i]; j++)
            if (gb[i] >> j & 1u)
                m |= 1u << (((pos + (int)j + rot) % n + n) % n);
        pos += gl[i];
    }
    return m;
}

int en_scale(uint32_t pool, int *steps)
{
    int i, m = 0;
    pool |= 1u;
    for (i = 0; i < 12; i++)
        if (pool >> i & 1u)
            steps[m++] = i;
    return m;
}

const char *const EN_CHORD_NAME[EN_NCHORD] = {"Auto", "Triads", "7ths", "9ths", "Sus", "Dub", "Fourths"};

int en_chord_kind(uint32_t pool, int root, int deg, int kind, int *pcs)
{
    /* the scale steps above the degree to take, in order (then what's left, should they repeat) */
    static const uint8_t OFF[5][7] = {
        {0, 2, 4, 6, 1, 3, 5},                  /* thirds: 1 3 5 7 */
        {0, 2, 6, 1, 4, 3, 5},                  /* ninths: 1 3 7 9 (the fifth left out) */
        {0, 3, 4, 6, 1, 2, 5},                  /* sus: 1 4 5 b7 */
    };
    static const uint8_t SHAPE[2][4] = {{0, 3, 10, 14}, {0, 5, 10, 15}};   /* dub: m9 (no fifth); fourths */
    int st[12], m = en_scale(pool, st), want, n = 0, i, j;
    const uint8_t *off = OFF[0];
    deg = ((deg % m) + m) % m;
    if (kind == EN_CH_DUB || kind == EN_CH_4THS) {   /* a fixed shape on the degree's note */
        for (i = 0; i < 4; i++)
            pcs[i] = (root + st[deg] + SHAPE[kind == EN_CH_4THS][i]) % 12;
        return 4;
    }
    want = kind == EN_CH_TRIAD ? 3 : kind == EN_CH_AUTO ? (m >= 6 ? 4 : 3) : 4;
    if (kind == EN_CH_9TH)
        off = OFF[1];
    else if (kind == EN_CH_SUS)
        off = OFF[2];
    for (i = 0; i < 7 && n < want; i++) {
        int pc = (root + st[(deg + off[i]) % m]) % 12, dup = 0;
        for (j = 0; j < n; j++)
            dup |= pcs[j] == pc;
        if (!dup)
            pcs[n++] = pc;
    }
    return n;
}
int en_chord_tones(uint32_t pool, int root, int deg, int *pcs) { return en_chord_kind(pool, root, deg, EN_CH_AUTO, pcs); }

static int nearest(int from, int pc, int lo, int hi)    /* the note of class pc nearest from, in lo..hi */
{
    int n = from + ((pc - from) % 12 + 12) % 12;          /* at or above */
    if (n - from > 6)
        n -= 12;
    while (n < lo)
        n += 12;
    while (n > hi)
        n -= 12;
    return n;
}

void en_voice_lead(const int *from, const int *pcs, int nt, int *to, int lo, int hi)
{
    static const uint8_t PERM[24][4] = {
        {0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, {0, 3, 1, 2}, {0, 3, 2, 1},
        {1, 0, 2, 3}, {1, 0, 3, 2}, {1, 2, 0, 3}, {1, 2, 3, 0}, {1, 3, 0, 2}, {1, 3, 2, 0},
        {2, 0, 1, 3}, {2, 0, 3, 1}, {2, 1, 0, 3}, {2, 1, 3, 0}, {2, 3, 0, 1}, {2, 3, 1, 0},
        {3, 0, 1, 2}, {3, 0, 2, 1}, {3, 1, 0, 2}, {3, 1, 2, 0}, {3, 2, 0, 1}, {3, 2, 1, 0}};
    int t[4], p, v, best = 1 << 30;
    for (v = 0; v < 4; v++)
        t[v] = pcs[v < nt ? v : 0];                        /* three tones: the root doubled */
    for (p = 0; p < 24; p++) {
        int c = 0, n[4], a, b;
        for (v = 0; v < 4; v++) {
            n[v] = nearest(from[v], t[PERM[p][v]], lo, hi);
            c += n[v] > from[v] ? n[v] - from[v] : from[v] - n[v];
        }
        for (a = 0; a < 4; a++)                            /* no two voices on one note */
            for (b = a + 1; b < 4; b++)
                if (n[a] == n[b])
                    c += 40;
        if (c < best) {
            best = c;
            for (v = 0; v < 4; v++)
                to[v] = n[v];
        }
    }
}

const char *en_chord_name(const int *pcs, int n, char *buf)
{
    uint32_t iv = 0;
    int i, k = 0, third, fifth;
    const char *q = "", *r = EN_NOTE_NAME[pcs[0] % 12];
    for (i = 1; i < n; i++)
        iv |= 1u << ((pcs[i] - pcs[0] + 12) % 12);
    third = iv >> 4 & 1u ? 4 : iv >> 3 & 1u ? 3 : 0;
    fifth = iv >> 7 & 1u ? 7 : iv >> 6 & 1u ? 6 : iv >> 8 & 1u ? 8 : 0;
    if (third == 4) {
        q = fifth == 8 ? "aug" : iv >> 11 & 1u ? (iv >> 2 & 1u ? "M9" : "M7") : iv >> 10 & 1u ? (iv >> 2 & 1u ? "9" : "7")
            : iv >> 9 & 1u ? "6"
            : iv >> 2 & 1u ? "add9" : "";
    } else if (third == 3) {
        if (fifth == 6)
            q = iv >> 10 & 1u ? "m7b5" : iv >> 9 & 1u ? "dim7" : "dim";
        else if (iv >> 10 & 1u)
            q = iv >> 5 & 1u ? "m11" : iv >> 2 & 1u ? "m9" : "m7";
        else
            q = iv >> 11 & 1u ? "mM7" : iv >> 9 & 1u ? "m6" : iv >> 2 & 1u ? "madd9" : "m";
    } else {
        q = iv >> 5 & 1u ? (iv >> 10 & 1u ? "7sus4" : "sus4") : iv >> 2 & 1u ? "sus2" : "5";
    }
    while (*r)
        buf[k++] = *r++;
    while (*q)
        buf[k++] = *q++;
    buf[k] = 0;
    return buf;
}

/* ------------------------------------------------------------ commands --- */
enum { C_SET, C_POOL, C_PLAY, C_NEXT, C_FREEZE, C_SEED, C_PANIC, C_CLOCK, C_REGROW, C_SECTION, C_FX, C_MUTE, C_NOTE, C_HUSH };
static uint8_t muted;                            /* remote: no sound, no MIDI (C_MUTE, after what's queued) */
static uint8_t hush;                             /* a store while playing: fade out, hold, fade back in (C_HUSH) */
static float hush_g = 1.0f;                      /* its gain, 0..1 */
volatile uint8_t en_hushed;                      /* faded right out: the flash can be written */
#define QN 256u                                  /* more than every parameter at once (project_apply), with room */
static uint32_t q[QN];
static volatile uint32_t q_w, q_r;
static void post(uint32_t c, int a, int b)
{
    uint32_t w = q_w;
    if (w - q_r >= QN)
        return;                                   /* full: dropped (never, at the UI's rate) */
    q[w % QN] = c << 24 | ((uint32_t)a & 0xFFu) << 16 | ((uint32_t)b & 0xFFFFu);
    BARRIER();
    q_w = w + 1;
}
void en_set(int p, int v) { post(C_SET, p, v); }
void en_pool(uint32_t pool) { post(C_POOL, 0, (int)(pool & 0xFFFu)); }
void en_play(int on) { post(C_PLAY, on, 0); }
void en_next(void) { post(C_NEXT, 0, 0); }
void en_freeze(int on) { post(C_FREEZE, on, 0); }
void en_seed(uint32_t s) { post(C_SEED, 0, (int)(s & 0xFFFFu)); }
void en_panic(void) { post(C_PANIC, 0, 0); }
void en_mute(int on) { post(C_MUTE, on, 0); }
void en_hush(int on) { post(C_HUSH, on, 0); }
void en_note(int voice, int note, int on) { post(C_NOTE, voice, (note & 0x7F) | (on ? 0x100 : 0)); }
void en_clock(int msg) { post(C_CLOCK, msg, 0); }
void en_regrow(void) { post(C_REGROW, 0, 0); }
void en_section(int cmd) { post(C_SECTION, cmd, 0); }
void en_fx(uint32_t mask)                       /* in two halves: the queue carries 16 bits */
{
    post(C_FX, 0, (int)(mask & 0xFFFFu));
    post(C_FX, 1, (int)(mask >> 16 & 0xFFFFu));
}

/* -------------------------------------------------------------- state --- */
volatile uint8_t en_playing, en_frozen, en_ext;
volatile uint8_t en_chord[EN_NPAD], en_chord_root, en_chord_n;
volatile float en_drift, en_pad_level, en_bass_level;
volatile float en_noise_level, en_acid_level;
volatile uint8_t en_acid_len = 16, en_acid_pos;
volatile uint16_t en_acid_gate, en_acid_acc;
volatile float en_acid_glow;
volatile uint8_t en_held;
volatile uint8_t en_drum_pos;
volatile float en_drum_glow[EN_NDRUM];
volatile uint8_t en_pat_now, en_pat_next;
volatile uint8_t en_song_slot, en_song_bar;
volatile uint16_t en_hook_gate;
volatile int8_t en_acid_off[16], en_acid_oct[16];
volatile uint16_t en_acid_slide;
volatile uint32_t en_bars;
volatile float en_arc;
volatile uint8_t en_pulse_rest;
volatile uint8_t en_pad_note[EN_NPAD];
volatile float en_pad_amp[EN_NPAD];

static int16_t par[P_NPARAMS];
static int links_on(void) { return par[P_LINKS] != 0; }
static uint32_t pool = 0xAADu;                  /* Ionian until told */
static int nsteps, steps[12];                   /* the scale */
static int deg;                                 /* the chord's scale degree */
static int chord_pcs[4], chord_nt;
static float tunefac = 1.0f;
static uint32_t rng = 0x9E3779B9u;

static uint32_t rnd(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}
static float frand(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }
static int irand(int n) { return n > 0 ? (int)((rnd() >> 8) % (uint32_t)n) : 0; }

static void midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    if (par[P_MIDI] && !muted)
        en_midi_out(st, d1, d2);
}

static float mtof(float n) { return 440.0f * tunefac * fm_exp2f((n - 69.0f) * (1.0f / 12.0f)); }

/* a sine table: 1024 points a turn, plus one */
#define SN 1024
static float sint[SN + 1];
static inline float sine(float ph)              /* ph in turns, any value >= 0 */
{
    float x = (ph - (float)(int)ph) * (float)SN;
    int i = (int)x;
    float f = x - (float)i;
    return sint[i] + (sint[i + 1] - sint[i]) * f;
}

static inline float sine_any(float ph)          /* ph in turns, any value (FM's phases go below 0) */
{
    float fl = (float)(int)ph;
    if (ph < fl)
        fl -= 1.0f;
    return sine(ph - fl);
}

/* ------------------------------------------------- slow random motion --- */
#define NMOD 10                                 /* 0..5 the pads', 6..8 the echo's, 9 the drone's */
#define NMOD_PAD 6
static struct {
    float v, tgt, rate;
    uint32_t left;                              /* samples until a new target */
} mod[NMOD];

static void mods_step(uint32_t n)
{
    int i;
    for (i = 0; i < NMOD; i++) {
        if (mod[i].left <= n) {
            float secs = 7.0f + 33.0f * frand();
            mod[i].tgt = frand() * 2.0f - 1.0f;
            mod[i].left = (uint32_t)(secs * EN_SR);
            mod[i].rate = (float)n / (secs * EN_SR * 0.5f);
        } else {
            mod[i].left -= n;
        }
        mod[i].v += (mod[i].tgt - mod[i].v) * fm_minf(mod[i].rate, 1.0f);
    }
}
static float motion;                            /* 0..1: Motion */

/* -------------------------------------------------- the voice bank --- */
/* What each voice plays. The drums: a kit for each of the kick, the snare (with the clap), the hats (closed
 * and open) and the perc (KITS: the first five were the old styles'). The pad, drone and acid: sixteen
 * sounds each (PAD_SOUND, DRONE_SOUND, ACID_SOUND below). Before 1.0.27 a piece had one style for all of
 * it; en_style_sounds turns a stored style into these. */
typedef struct {
    float k_start, k_drop, k_dec0, k_dec1, k_click, k_drive, k_rumble;   /* kick: its sweep from k_start times
                                                 * its note, the drop's speed, its decay, click, drive, a rumble */
    float sn_f1, sn_f2, sn_noise, sn_body, sn_dec;   /* snare: its two tones (Hz), noise, body, decay */
    float cl_gap, cl_dec;                       /* clap: its bursts apart (samples), its tail */
    float h_metal, h_noise, h_dec, oh_dec;      /* hats: the metal's pitch, the noise in it, the decays */
    float p_freq, p_ratio, p_idx;               /* perc: its note (Hz), the modulator's ratio, its index */
    float duck, chop, crush;                    /* the kick's: its duck; chops and crush (the drums all) */
    float k_knock, sn_crack;                    /* the kick's knock (a short thud an octave and a half up); the
                                                 * snare's crack (a burst of bright noise on the hit) */
} kit_t;
static const kit_t KITS[EN_NKIT] = {
    /* Dusty: a round thump, a snare with its noise up, soft short hats, a rim; a sampler's twelve bits on it */
    {3.4f, 0.0013f, 0.14f, 0.5f, 0.2f, 1.4f, 0.0f,
     195.0f, 340.0f, 1.55f, 0.75f, 0.85f, 330.0f, 0.9f,
     0.92f, 0.9f, 0.7f, 0.9f, 620.0f, 1.48f, 1.0f, 0.5f, 0.0f, 0.3f, 0.55f, 0.7f},
    /* Knock: a hard, short kick, a cracking snare, tight hats */
    {4.6f, 0.002f, 0.11f, 0.4f, 0.42f, 2.0f, 0.0f,
     215.0f, 372.0f, 1.75f, 0.9f, 0.7f, 300.0f, 0.8f,
     1.0f, 0.8f, 0.6f, 0.8f, 500.0f, 1.48f, 1.2f, 0.6f, 0.0f, 0.18f, 0.9f, 1.0f},
    /* Jazz: a soft kick, a snare as brushes, wide airy hats, a conga */
    {2.6f, 0.001f, 0.16f, 0.5f, 0.08f, 1.0f, 0.0f,
     180.0f, 300.0f, 1.25f, 0.5f, 1.1f, 400.0f, 1.2f,
     1.2f, 1.0f, 0.9f, 1.3f, 300.0f, 1.0f, 0.6f, 0.35f, 0.0f, 0.0f, 0.3f, 0.35f},
    /* Crunch: everything driven and crushed hard, as off an old sampler at half speed */
    {4.0f, 0.0016f, 0.12f, 0.45f, 0.3f, 2.4f, 0.0f,
     230.0f, 400.0f, 1.8f, 0.8f, 0.75f, 300.0f, 0.8f,
     1.1f, 1.0f, 0.6f, 0.8f, 300.0f, 1.0f, 0.9f, 0.5f, 0.0f, 0.7f, 0.8f, 0.9f},
    /* Break: a distorted kick, a cracking snare, noisy hats, a tom; chopped (ghosts, rolls) and crushed */
    {6.0f, 0.0022f, 0.1f, 0.45f, 0.45f, 2.5f, 0.2f,
     240.0f, 420.0f, 1.6f, 0.8f, 0.6f, 300.0f, 0.8f,
     1.3f, 1.0f, 0.6f, 0.8f, 200.0f, 1.0f, 0.9f, 0.6f, 1.0f, 0.6f, 0.6f, 0.9f},
    /* Rim: a short clicky kick, a rimshot, tight hats, a woodblock */
    {4.0f, 0.0018f, 0.08f, 0.35f, 0.5f, 1.0f, 0.0f,
     400.0f, 820.0f, 0.5f, 1.0f, 0.5f, 300.0f, 0.6f,
     1.4f, 0.3f, 0.5f, 0.7f, 720.0f, 2.0f, 0.8f, 0.4f, 0.0f, 0.0f, 0.4f, 0.5f},
    /* Boom: a long low boom with a knock on top, a fat snare, a shaker's hats */
    {3.0f, 0.0009f, 0.24f, 1.2f, 0.3f, 1.2f, 0.0f,
     200.0f, 350.0f, 1.6f, 0.9f, 1.0f, 340.0f, 1.1f,
     1.3f, 1.2f, 0.8f, 1.0f, 420.0f, 1.48f, 1.0f, 0.55f, 0.0f, 0.15f, 0.7f, 0.8f},
    /* 808: a long boom, a snappy snare, a wide clap, a cowbell */
    {2.2f, 0.0007f, 0.3f, 1.6f, 0.08f, 0.5f, 0.0f,
     238.0f, 476.0f, 1.0f, 0.9f, 1.1f, 380.0f, 1.6f,
     1.15f, 0.5f, 0.8f, 1.8f, 540.0f, 1.48f, 1.2f, 0.6f, 0.0f, 0.0f, 0.15f, 0.4f},
    /* Congas: hands on skins: a low conga for the kick, a high one's slap for the snare, a tambourine, claves */
    {2.6f, 0.001f, 0.16f, 0.5f, 0.08f, 1.0f, 0.0f,
     180.0f, 300.0f, 1.25f, 0.5f, 1.1f, 400.0f, 1.2f,
     1.2f, 1.0f, 0.9f, 1.3f, 300.0f, 1.0f, 0.6f, 0.3f, 0.0f, 0.0f, 0.3f, 0.35f},
};
/* The kits' samples (drums.h: real drums, hit once each, CC0): which hit each drum plays (-1: none, the drum is
 * made from sines and noise as above, as the 808's is and every kit's clap) and how fast (under 1: pitched down,
 * as a break slowed to fit a sampler's seconds). */
#include "drums.h"
typedef struct { int8_t k, s, h, o, p; float rk, rs, rh, rp, sub, lay; } ksmp_t;   /* sub: a sine under the kick; lay: a clap
                                                 * laid on the backbeat's snare, as two hits stacked on one pad */
static const ksmp_t KSMP[EN_NKIT] = {
    {DRS_KICK, DRS_SNARE, DRS_HAT, DRS_HAT_HALF, DRS_STICK, 0.84f, 0.89f, 0.94f, 1.0f, 0.5f, 0.0f},          /* Dusty */
    {DRS_KICK, DRS_RIMSHOT, DRS_HAT_TIGHT, DRS_HAT_HALF, DRS_STICK, 1.0f, 0.94f, 1.0f, 0.9f, 0.7f, 0.6f},    /* Knock */
    {DRS_KICK_OPEN, DRS_BRUSH, DRS_HAT, DRS_HAT_OPEN, DRS_STICK, 1.0f, 1.0f, 1.06f, 1.06f, 0.2f, 0.0f},      /* Jazz */
    {DRS_KICK, DRS_SNARE, DRS_HAT, DRS_HAT_HALF, DRS_TOM, 0.75f, 0.79f, 0.84f, 0.9f, 0.6f, 0.5f},            /* Crunch */
    {DRS_KICK, DRS_RIMSHOT, DRS_HAT_TIGHT, DRS_HAT_HALF, DRS_TOM, 1.06f, 1.12f, 1.1f, 1.2f, 0.4f, 0.35f},     /* Break */
    {DRS_KICK, DRS_STICK, DRS_HAT_TIGHT, DRS_HAT_HALF, -1, 0.94f, 1.0f, 1.0f, 1.0f, 0.4f, 0.0f},             /* Rim */
    {DRS_KICK_OPEN, DRS_SNARE, DRS_HAT, DRS_HAT_OPEN, DRS_TOM, 0.8f, 0.84f, 0.9f, 0.75f, 0.9f, 0.6f},        /* Boom */
    {-1, -1, -1, -1, -1, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f},                                                /* 808: the machine */
    {DRS_TUMBA, DRS_QUINTO, DRS_TAMB, DRS_TAMB_SHAKE, DRS_CLAVES, 0.8f, 1.0f, 1.0f, 1.0f, 0.6f, 0.0f},        /* Congas */
};
static const kit_t *KK = &KITS[0], *KS = &KITS[0], *KH = &KITS[0], *KP = &KITS[0];

/* The instruments (insts.h): single notes of real ones (a Wurlitzer, a piano, a guitar, a trumpet, a flute, an
 * upright bass), from which the keys, the hook, the stabs and the bass are played, each note off the nearest
 * recorded one, faster or slower: a sampler, and what a sampler does to a sound. */
#include "insts.h"
typedef struct {
    const ins_zone_t *z;                        /* the recorded note in use, or 0: silent */
    float pos, inc;
} smp_t;

static void smp_strike(smp_t *v, int ins, float note)   /* a note struck: the nearest recording, from its start */
{
    const ins_zone_t *z = &INS_ZONE[INS[ins].first];
    int k, best = 0;
    float bd = 1e9f;
    for (k = 0; k < INS[ins].n; k++) {
        const float d = fm_fabsf(note - (float)z[k].root);
        if (d < bd)
            bd = d, best = k;
    }
    v->z = &z[best];
    v->pos = 0.0f;
}

static inline void smp_pitch(smp_t *v, float note)   /* its speed for a note (MIDI, any fraction) */
{
    if (v->z)
        v->inc = v->z->rate * fm_exp2f((note - (float)v->z->root) * (1.0f / 12.0f));
}

static inline float smp_read(smp_t *v)          /* the next sample of it (0 past its end) */
{
    const ins_zone_t *z = v->z;
    uint32_t i;
    float a;
    const uint8_t *d;
    if (!z)
        return 0.0f;
    i = (uint32_t)v->pos;
    if (i + 1u >= z->len) {
        v->z = 0;
        return 0.0f;
    }
    d = &INS_DATA[z->off + i];
    a = DRS_MU[d[0]];
    a += (DRS_MU[d[1]] - a) * (v->pos - (float)i);
    v->pos += v->inc;
    return a;
}   /* kick, snare and
                                                 * clap, hats, perc: each its kit */

/* the pad's sounds: the oscillator, stabs (chords on the off-beats) or breaths, its bus filter and level */
enum { PO_RHODES, PO_VOICES, PO_STRINGS, PO_GLASS, PO_ORGAN, PO_WARM, PO_SUPER, PO_PWM, PO_HOLLOW, PO_SINE, PO_PIANO, PO_VIBES,
       PO_GUITAR, PO_SMP };
#define KEYS_EP {PO_SMP, 1, 2.6f, 1.9f, INS_WURLI}
static const struct { uint8_t osc, stabs; float fc, g; uint8_t ins; } PAD_SOUND[EN_NSOUND] = {
    KEYS_EP,                                    /* E-Piano: a Wurlitzer's chords, the chop a beat is built on */
    {PO_SMP, 1, 3.0f, 1.9f, INS_PIANO},         /* Piano: an upright */
    {PO_SMP, 1, 2.8f, 2.0f, INS_GUITAR},        /* Guitar: an electric's chords */
    {PO_SMP, 1, 3.2f, 1.9f, INS_STRINGS},       /* Strings: a cello section, a bar of a soundtrack */
    {PO_SMP, 1, 3.4f, 1.8f, INS_MARIMBA},       /* Marimba: wood, short */
    {PO_SMP, 1, 3.4f, 2.0f, INS_HARP},          /* Harp: plucked, a soundtrack's */
    {PO_SMP, 1, 3.6f, 2.4f, INS_BELLS},         /* Bells: a glockenspiel far under its own pitch: a music box, a vibraphone's cousin */
    {PO_SMP, 1, 2.8f, 2.0f, INS_ORGAN},         /* Organ: a small pipe organ's quiet stop */
    {PO_RHODES, 1, 2.6f, 1.6f, INS_WURLI},      /* Rhodes: FM, played live (the synthesized ones are not sampled to a record) */
    {PO_VIBES, 1, 3.0f, 1.5f, INS_WURLI},       /* Vibes: a struck bar and its motor */
    {PO_GLASS, 1, 3.0f, 1.8f, INS_WURLI},       /* Glass: an FM bell */
    {PO_WARM, 1, 2.4f, 1.7f, INS_WURLI},        /* Pad: soft triangles */
    {PO_SMP, 1, 3.6f, 2.8f, INS_XYLO},          /* Xylo: a xylophone, dry and bright */
    KEYS_EP, KEYS_EP,
    KEYS_EP,                                    /* (the places past EN_NKEYS are not used) */
};
enum { DO_SAWS, DO_REESE, DO_PULSE, DO_FM, DO_ORGAN, DO_SINE, DO_SQUARE, DO_HOOVER, DO_FIFTHS, DO_METAL, DO_SYNC, DO_FLUTE,
       DO_SAX, DO_VIBES, DO_SMP };
typedef struct { uint8_t osc; float saw, sub, drive, cut, g; uint8_t ins; } drone_snd_t;
#define HOOK_HORN {DO_SMP, 1.0f, 0.0f, 1.3f, 1.0f, 1.3f, INS_HORN}
static const drone_snd_t DRONE_SOUND[EN_NSOUND] = {
    HOOK_HORN,                                  /* Horn: a trumpet's short notes: a horn line off a record */
    {DO_SMP, 1.0f, 0.0f, 0.9f, 1.0f, 1.5f, INS_FLUTE},   /* Flute: one note of one, played slower for the rest (and breathier for it) */
    {DO_SMP, 1.0f, 0.0f, 1.3f, 1.0f, 1.4f, INS_TROMBONE},   /* Trombone: short, low, brassy */
    {DO_SMP, 1.0f, 0.0f, 0.9f, 1.0f, 1.6f, INS_PIZZ},       /* Pizz: a violin plucked */
    {DO_SMP, 1.0f, 0.0f, 1.1f, 1.0f, 1.5f, INS_CLARINET},   /* Clarinet: short and woody */
    {DO_SMP, 1.0f, 0.0f, 1.0f, 1.0f, 1.5f, INS_VIOLIN},     /* Violin: one bowed note */
    {DO_SMP, 1.0f, 0.0f, 1.2f, 1.0f, 1.4f, INS_FHORN},      /* F Horn: a French horn's short notes */
    {DO_SAX, 1.0f, 0.0f, 1.2f, 1.0f, 1.3f, INS_HORN},       /* Sax: a reed, synthesized */
    {DO_VIBES, 1.0f, 0.0f, 1.0f, 1.0f, 1.5f, INS_HORN},     /* Vibes */
    {DO_ORGAN, 1.0f, 0.0f, 1.1f, 1.0f, 1.5f, INS_HORN},     /* Organ: drawbars */
    {DO_SINE, 1.0f, 0.0f, 1.0f, 1.0f, 1.5f, INS_HORN},      /* Whistle: a sine, the G-funk lead */
    {DO_SQUARE, 1.0f, 0.0f, 1.1f, 0.7f, 1.2f, INS_HORN},    /* Lead: a square */
    {DO_SMP, 1.0f, 0.0f, 1.1f, 1.0f, 1.5f, INS_OBOE},       /* Oboe: short, nasal, a soundtrack's */
    HOOK_HORN, HOOK_HORN,
    HOOK_HORN,                                  /* (the places past EN_NHOOK are not used) */
};
/* the acid's: the oscillator, its drive and level */
enum { AO_SAW, AO_SQUARE, AO_SYNC, AO_PLUCK, AO_PWM, AO_CHIP, AO_SUB, AO_TRANCE, AO_BLEEP, AO_FIFTH, AO_BELL, AO_ORGAN,
       AO_LASER, AO_FOLD, AO_SOFT, AO_UPRIGHT, AO_FILT, AO_SMP };
typedef struct { uint8_t osc; float drive, g; uint8_t ins; } acid_snd_t;
#define BASS_UP {AO_SMP, 1.5f, 0.76f, INS_BASS}
static const acid_snd_t ACID_SOUND[EN_NSOUND] = {
    BASS_UP,                                    /* Upright: a plucked double bass */
    {AO_FILT, 1.8f, 0.95f, INS_BASS},                     /* Filtered: the keys' own notes, slowed down to the bass's and everything
                                                 * above it filtered off, then turned up: how the bass of a beat was made */
    {AO_BLEEP, 1.2f, 0.52f, INS_BASS},          /* Sine: the test tone an Akai sampler woke up with */
    {AO_SMP, 1.5f, 0.80f, INS_TUBA},            /* Tuba: a brass band's bass, short */
    {AO_SUB, 1.3f, 0.77f, INS_BASS},            /* Sub: a saw and a square an octave under it */
    {AO_SAW, 1.4f, 0.80f, INS_BASS},            /* Saw: a synthesizer's bass, as on a funk record */
    {AO_SQUARE, 1.3f, 0.70f, INS_BASS},         /* Square: hollow */
    {AO_PLUCK, 1.3f, 0.70f, INS_BASS},          /* FM: a plucked FM bass */
    {AO_SOFT, 1.2f, 0.75f, INS_BASS},           /* Round: a triangle */
    {AO_ORGAN, 1.2f, 0.70f, INS_BASS},          /* Organ: the pedals */
    {AO_SMP, 1.5f, 0.85f, INS_BASSOON},         /* Bassoon: a reed's short low notes */
    BASS_UP, BASS_UP, BASS_UP, BASS_UP,
    BASS_UP,                                    /* (the places past EN_NBASS are not used) */
};

static int pad_snd(void) { return (unsigned)par[P_PADTONE] < EN_NSOUND ? par[P_PADTONE] : 0; }
static int pad_stabs(void) { return PAD_SOUND[pad_snd()].stabs; }
static int pad_osc(void) { return PAD_SOUND[pad_snd()].osc; }
/* The record (below, before the chops): the keys' loop, a bar of it, played once into memory and from there on
 * struck off it in slices, as a phrase off an LP in a sampler. */
static uint8_t rec_dirty = 1;                   /* it is to be recorded again */
static float rec_detune;                        /* this loop's record a little off pitch (WOBBLE), as a varispeeded sample is */
static int pad_osc(void);
static int rec_have(void) { return pad_stabs() && pad_osc() == PO_SMP && par[P_SLOW] > 0; }   /* there is one */
static int rec_on(void) { return rec_have() && !par[P_PAD_MAN]; }      /* and the algorithm strikes it (by hand: the keys do) */
static uint8_t chop_pat[2];                     /* the chops' pattern, each bar of two */
static uint8_t stabs_were;                      /* the pad was stabbing (to start the breaths again after) */

void en_style_sounds(int16_t *p)                /* (HYP-1's stored styles: none of them here) */
{
    (void)p;
}

static float stab_env, stab_k = 0.99f;          /* the pad's stabs: the envelope, its fall each 32 samples */

/* ---------------------------------------------------------------- links --- */
/* The drums patched into the voices (P_LINKS on, SEL + SEQ): each kick opens the drone's filter for a
 * moment (a rolling bass from the kick's pattern), each snare or clap flashes the pad's filter open, a
 * hat on an acid note accents it, and the perc lane can be the acid's clock (it steps only on a perc
 * hit; in a breakdown, with the drums out, it runs free again). Each by its amount (0: none). */
static float lk_kick, lk_snare;                 /* their envelopes, 1 at a hit, falling */
static uint8_t lk_hat;                          /* a hat on this sixteenth */
static int links_on(void);

/* ---------------------------------------------------------------- pad --- */
/* Breathing voices, as the sung tape loops of Music for Airports' "2/1": each voice swells in, hangs
 * and fades on its own cycle (the pad's envelope: attack, hold, release, rest; each voice's a little
 * longer than the last, so they drift apart), taking its note of the chord as it starts, so the chord
 * forms and dissolves rather than sitting there. The timbre: two saws a few
 * cents apart through two formant band-passes, a vowel that Bright moves from "oo" through "ah" to
 * "eh", with a little of the first formant's low-pass for body. */
typedef struct {
    float ph[2], inc[2];
    float note, target;                         /* MIDI: the note of this breath, the next one's */
    float t, rate, peak, amp;                   /* t 0..1 through the breath, per 32 samples */
    float fa, fh, fr;                           /* the breath's attack, hold and release, as parts of it */
    float ic[4];                                /* the two filters' states */
    float c1[4], c2[4];                         /* their coefficients: a1, a2, a3, k */
    float vib, pan;
    float hf;                                   /* a handoff's fade: 1 normal */
    uint8_t midi_note, hand;                    /* hand: 1 fading out of the old key, 2 into the new */
    uint8_t voices;                             /* this breath's oscillator (PO_*) */
    uint8_t play;                               /* played from the keys: 1 held, 2 let go (ringing out), 0 not */
    uint8_t pnote;                              /* the key that plays it */
    uint32_t pord;                              /* when it was played (the oldest is taken first) */
    float pamp;                                 /* a played note's envelope, 0..1 */
    smp_t smp;                                  /* the note's sample */
} pad_t;
static pad_t pad[EN_NPAD];
static float pad_gate, pad_gain, pad_vol, bright, detune = 0.00144f;
static const float PAD_PAN[EN_NPAD] = {-0.55f, -0.18f, 0.18f, 0.55f};
static const float BREATH[EN_NPAD] = {1.0f, 1.21f, 1.43f, 1.67f};    /* unequal cycles, as 2/1's 12..20 s loops */
static const float START_T[EN_NPAD] = {0.0f, 0.9f, 0.82f, 0.95f};    /* the first breaths overlap */
static const float VOWEL[4][2] = {{320.0f, 800.0f}, {480.0f, 900.0f}, {730.0f, 1090.0f}, {530.0f, 1840.0f}};
static float arcm;                              /* the slow arc, -1 sparse .. +1 full, times Motion */
static float pad_filt, pad_lvl = 1.0f, pad_pan, pad_pitch;   /* the pad's LFO, where it goes this chunk */
static float wow_st, wow_ph, flt_ph;            /* Wobble: a record's wow and flutter on the keys (semitones) */

static float breath(const pad_t *v, float t)    /* rise, hang, fall, rest: the envelope */
{
    if (t < v->fa)
        return 0.5f - 0.5f * fm_cosf(FM_PI * t / v->fa);
    t -= v->fa;
    if (t < v->fh)
        return 1.0f;
    t -= v->fh;
    if (t < v->fr)
        return 0.5f + 0.5f * fm_cosf(FM_PI * t / v->fr);
    return 0.0f;
}

/* the LFOs (the pad's, the drone's): synced to the tempo, 1/4 note .. 32 bars a cycle; sine, triangle,
 * saw, square, sample and hold, or a drift (a smooth wander to a new random place each cycle) */
typedef struct {
    float ph, v, a, b;                          /* the phase (turns); the value -1..1; S&H / drift: from, to */
} lfo_t;
static lfo_t pad_lfo, drone_lfo;
static float frand(void);
static void lfo_step(lfo_t *l, int rate, int shape, float n, float step_samples)
{
    float p;
    l->ph += n / (step_samples * 4.0f * LFO_RATE_BEATS[rate & 7]);
    if (l->ph >= 1.0f) {
        l->ph -= (float)(int)l->ph;
        l->a = l->b;
        l->b = frand() * 2.0f - 1.0f;
    }
    p = l->ph;
    switch (shape) {
    case 0: l->v = fm_sinf(FM_TWO_PI * p); break;
    case 1: l->v = p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p; break;
    case 2: l->v = 2.0f * p - 1.0f; break;
    case 3: l->v = p < 0.5f ? 1.0f : -1.0f; break;
    case 4: l->v = l->b; break;
    default: l->v = l->a + (l->b - l->a) * (0.5f - 0.5f * fm_cosf(FM_PI * p)); break;
    }
}

static void svf_coefs(float *c, float f, float k)
{
    float g = fm_tanf(FM_PI * fm_clampf(f, 40.0f, 16000.0f) * (1.0f / EN_SR));
    c[0] = 1.0f / (1.0f + g * (g + k));
    c[1] = g * c[0];
    c[2] = g * c[1];
    c[3] = k;
}

static inline float svf_lp(float x, const float *c, float *s)   /* TPT SVF (Zavalishin): the low-pass */
{
    float v3 = x - s[1], v1 = c[0] * s[0] + c[1] * v3, v2 = s[1] + c[1] * s[0] + c[2] * v3;
    s[0] = 2.0f * v1 - s[0];
    s[1] = 2.0f * v2 - s[1];
    return v2;
}

static void midi(uint32_t st, uint32_t d1, uint32_t d2);
static void pad_breathe(pad_t *v, int i)        /* a new breath: its length, its strength, its note */
{
    float a = pe_atk_s(par[P_PE_ATK]), h = pe_hold_s(par[P_PE_HOLD]), r = pe_rel_s(par[P_PE_REL]),
          secs = a + h + r + pe_rest_s(par[P_PE_REST]);
    secs = fm_maxf(secs, 0.3f);
    v->fa = fm_maxf(a / secs, 0.002f);
    v->fh = h / secs;
    v->fr = fm_maxf(r / secs, 0.002f);
    secs *= BREATH[i] * (0.85f + 0.3f * frand());
    v->rate = 32.0f / (secs * EN_SR);
    v->peak = 0.6f + 0.4f * frand();
    if (en_playing && v->midi_note)
        midi(0x80, v->midi_note, 0);
    v->note = v->target;
    v->voices = (uint8_t)pad_osc();
    v->midi_note = (uint8_t)v->target;
    if (en_playing && !par[P_PAD_MAN])
        midi(0x90, v->midi_note, (uint32_t)(50.0f + 40.0f * v->peak));
}

/* a new key (piece, root, scale): the voices still singing the old one fade out in about a second and
 * breathe again on the new chord; a voice at rest just takes its new note. Chord drift doesn't do
 * this: there the old notes are meant to hang over */
#define HAND_STEP (32.0f / (1.0f * EN_SR))
static void pad_handoff(void)
{
    int i;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        if (v->play)                            /* played from the keys: left alone */
            continue;
        if (v->amp > 0.002f && ((float)v->midi_note != v->target || v->voices != pad_osc()))
            v->hand = 1;
        else if (!v->hand)
            v->note = v->target;
    }
}

/* a chord change: a voice singing a note the new chord doesn't have fades out in about a second and
 * breathes in on its new note; a voice on a shared note holds it to the end of its breath */
static void pad_leave(void)
{
    int i, k;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        int pc = v->midi_note % 12, shared = 0;
        if (v->play)
            continue;
        for (k = 0; k < chord_nt; k++)
            shared |= chord_pcs[k] == pc;
        if (v->amp > 0.002f && !shared && v->hand != 1)   /* (one still fading in on the last chord's note: out again) */
            v->hand = 1;
        else if (v->amp <= 0.002f && !v->hand)
            v->note = v->target;
    }
}

static void pad_coefs(pad_t *v, int i)          /* every 32 samples: the breath, pitch, the vowel */
{
    float f, vw, f1, f2;
    int a;
    if (v->hand == 1) {                         /* out of the old key */
        v->hf -= HAND_STEP;
        if (v->hf <= 0.0f) {
            v->hf = 0.0f;
            v->hand = 2;
            v->t = 0.15f;                       /* a breath already rising, on the new chord */
            pad_breathe(v, i);
        }
    } else if (v->hand == 2) {                  /* into the new */
        v->hf += HAND_STEP * 0.6f;
        if (v->hf >= 1.0f) {
            v->hf = 1.0f;
            v->hand = 0;
        }
    }
    if (v->play) {                              /* played: its own envelope (Pad env's attack and release, quicker) */
        float rel = fm_clampf(pe_rel_s(par[P_PE_REL]) * 0.35f, 0.08f, 3.0f),
              atk = fm_clampf(pe_atk_s(par[P_PE_ATK]) * 0.12f, 0.006f, 2.0f);
        if (v->play == 1)
            v->pamp = fm_minf(v->pamp + 32.0f / (atk * EN_SR), 1.0f);
        else if ((v->pamp -= 32.0f / (rel * EN_SR)) <= 0.0f) {
            v->pamp = 0.0f;
            v->play = 0;
            v->note = v->target;
            v->hand = 0;
            v->hf = 1.0f;
            v->t = 0.0f;                        /* a breath from the start: rising again (when it's back) */
            if (!par[P_PAD_MAN])
                pad_breathe(v, i);
        }
    } else if (!pad_stabs() && !par[P_PAD_MAN]) {   /* stabs: the tick plays them; off the algorithm: none */
        v->t += v->rate;
        if (v->t >= 1.0f) {
            v->t -= 1.0f;
            pad_breathe(v, i);
        }
    }
    v->vib += (4.6f + 0.4f * (float)i) * 32.0f / EN_SR;
    if (v->vib >= 1.0f)
        v->vib -= 1.0f;
    f = mtof(v->note + 0.08f * motion * mod[i].v + pad_pitch + wow_st);     /* a slow drift, as tape; the LFO; the wow */
    smp_pitch(&v->smp, v->note + pad_pitch + wow_st);
    v->inc[0] = f * (1.0f - detune) * (1.0f / EN_SR);   /* Detune: 2.5 .. 25 cents either way */
    v->inc[1] = f * (1.0f + detune) * (1.0f / EN_SR);
    vw = fm_clampf((float)bright * 0.01f + 0.25f * arcm + 0.2f * motion * mod[(i + 2) % NMOD_PAD].v + 0.4f * pad_filt,
                   0.0f, 1.0f) * 2.999f;
    a = (int)vw;
    vw -= (float)a;
    f1 = VOWEL[a][0] + (VOWEL[a + 1][0] - VOWEL[a][0]) * vw;
    f2 = VOWEL[a][1] + (VOWEL[a + 1][1] - VOWEL[a][1]) * vw;
    svf_coefs(v->c1, f1 * (1.0f + 0.03f * (float)i), 0.45f);
    svf_coefs(v->c2, f2 * (1.0f - 0.02f * (float)i), 0.3f);
}

static inline float blep_saw(float t, float dt)
{
    float y = 2.0f * t - 1.0f;
    if (t < dt) {
        float x = t / dt;
        y -= x + x - x * x - 1.0f;
    } else if (t > 1.0f - dt) {
        float x = (t - 1.0f) / dt;
        y -= x * x + x + x + 1.0f;
    }
    return y;
}

/* ----------------------------------------------------------------- drone --- */
/* (bass in the code) Three saws a few cents apart and a sub-octave sine, through two low-passes in a
 * row (24 dB, the first resonant), a little driven. The note hardly moves (the chord's root, gliding
 * when the chord changes); what moves is the filter: CUTOFF and RESO, its envelope (retriggered on
 * each chord or every 1 .. 8 bars), its LFO (to the cutoff, the pitch, the level or the drive), a slow
 * random drift, the arc, and the sections (it closes in a breakdown, opens through the build). */
static struct {
    float ph[3], sph, mph, note, target, amp;   /* mph: Metal's modulator, Sync's slave */
    float s[4], c1[4], c2[4];                   /* the filters' states, their coefficients */
    float env;                                  /* its envelope, 0..1 */
    float gtarget;                              /* the chord's root, while the keys play it */
    float vib;                                  /* a vibrato's phase (the flute, the whistle) */
    smp_t smp;                                  /* the note's sample */
    uint8_t midi_note, rest, env_up;            /* env_up: attacking */
    uint8_t play;                               /* played from the keys */
} bass;
static float bass_vol, reso_k = 1.0f;
static const float GLIDE_K = 1.0f / (0.6f * EN_SR);
static float brk;                               /* the sections, smoothed: +1 breakdown, -0.5 build, 0 groove */
static float duck_env, duck_dec = 0.9997f;      /* the kick's sidechain: 1 just hit, falling */

/* ------------------------------------------------------------------ acid --- */
/* A 303-ish line, made up as it goes: a loop of LENGTH sixteenths (1 .. 16, so it can turn against the
 * bar), each step a note or a rest (DENSITY), the note a chord tone (now and then another of the
 * scale) within RANGE octaves, some steps accented, some sliding into the next. MUTATE re-rolls a
 * few steps each time round; the notes follow the chord. The voice: a saw or a square through two
 * low-passes in a row, the first resonant, driven between them; an envelope sweeps the cutoff (ENV MOD,
 * DECAY), an accent sweeps it further and plays louder (ACCENT); a slide glides the pitch without a
 * new attack. */
static struct {
    float ph, inc, inc_t, amp, amp_t, env, edec, acc, s[4], c1[4], c2[4];
    float thump;                                /* each note's knock on the filter, ~25 ms */
    smp_t smp;                                  /* the note's sample (the upright; the keys', for Filtered) */
    float sk;                                   /* its speed for a pitch of 1 */
    int32_t gate_left;                          /* samples until the note's gate closes; -1 held (a slide) */
    uint8_t note, sliding;
    uint8_t play;                               /* played from the keys: the line steps on, silent */
    float ps, p3, lph;                          /* more phases (sync, sub, the trance saws...), the PWM's LFO */
} acid;
static int8_t ac_off[EN_NSTEP], ac_oct[EN_NSTEP];   /* each step: scale steps above the chord's degree, octave */
static uint16_t ac_gate, ac_accent, ac_slide;       /* bit s: step s plays; is accented; slides into the next */
static int ac_pos;
static float acid_vol;

/* ----------------------------------------------------------------- noise --- */
/* A bed of noise, in eight colours: white; pink (-3 dB an octave, Paul Kellet's filter); brown (-6 dB,
 * a leaky sum); blue (+3 dB: pink, differenced); violet (+6 dB: white, differenced); grey (loud at both
 * ends, as the ear hears flat); vinyl (crackle, as dust on a record, over a little hiss and rumble); yellow (pink through
 * a band-pass at ~1.8 kHz: a radio's hiss). TONE closes a low-pass on it; PUMP ducks it with the kick,
 * harder than the rest. Two generators, left and right. */
typedef struct {
    float b0, b1, b2, br, pw, pp, y1, y2, crack, lp;
    uint32_t rng;
} nz_t;
static nz_t nz[2] = {{.rng = 0x1234567u}, {.rng = 0x89ABCDEu}};
static float noise_vol, nz_lp_k = 0.5f, nz_pump = 0.1f, nz_crk = 0.9973f, nz_hiss = 0.4f;   /* nz_crk: the crackle's threshold */

/* ----------------------------------------------------------------- drums --- */
/* six voices, one a lane: a kick (a sine falling fast from five times its note, a click, driven), a
 * snare (two tuned sines and band-passed noise), a clap (three bursts of noise, then its tail), a
 * closed and an open hat (the 808's six squares' metal and noise, high-passed; the closed chokes the
 * open), a perc (an FM blip: a rim or a tom, by its tune). Each lane its level, tune and decay. */
typedef struct {
    float ph, inc, inc_end, amp, adec, idx, x1, x2, att, mph[4], pend, t, hp, ph2, inc2;
    const uint8_t *sd;                          /* a sample playing (drums.h), or 0: the drum is synthesized */
    uint32_t slen;
    float spos, sinc;                           /* where in it, and how fast (0.5: its own pitch, at 22.05 kHz) */
    float kn, kph, kinc, crk, inc2_end;         /* the kick's knock (its envelope, phase, pitch); the snare's crack,
                                                 * its second tone's resting pitch */
    int32_t wait;                               /* swing: samples until a hit that waits (pend: its velocity) */
    uint8_t on, note;
} drum_t;
static drum_t drum[EN_NDRUM];
static float side_env, side_duck = 1.0f;         /* the sidechain: the kick's envelope, and what it leaves of the rest */
static float pulse_vol, swing, aswing = 1.0f, drive_k = 1.0f, lane_g[EN_NDRUM], lane_tune[EN_NDRUM], lane_dec[EN_NDRUM];
static float step_len, pulse_left;               /* a sixteenth, in samples; to the next MIDI clock pulse */
static uint32_t noise = 22222u;
static const uint8_t DRUM_GM[EN_NDRUM] = {36, 38, 39, 42, 46, 37};   /* kick, snare, clap, hats, side stick */
/* the hats' metal: four square waves at the 808's inharmonic ratios (Hz / EN_SR); the style's pitch */
static const float HAT_INC[4] = {304.4f / EN_SR, 369.6f / EN_SR, 522.7f / EN_SR, 800.0f / EN_SR};
static float hat_inc[4] = {304.4f / EN_SR, 369.6f / EN_SR, 522.7f / EN_SR, 800.0f / EN_SR};


/* ------------------------------------------------------------------ space --- */
static float echo_send, rev_send, echo_len, echo_len_t, echo_fb = 0.55f, echo_fbx = 0.55f;   /* echo_fbx: with a throw */
static float rev_in_gain = 1.0f;                /* falls to 0 while frozen */

/* -------------------------------------------------------------- harmony --- */
static void scale_set(void)
{
    nsteps = en_scale(pool, steps);
}

static int acid_note(int s)                     /* acid step s's note: from the chord's degree, in its register */
{
    int d = deg + ac_off[s], o = d / nsteps, n;
    n = 24 + par[P_ROOT] + steps[d % nsteps] + 12 * o;     /* its low octave: E1 .. Eb2, wherever the chord is */
    while (n < 28)
        n += 12;
    while (n > 39)
        n -= 12;
    n += 12 * (ac_oct[s] + par[P_AC_OCT] + par[P_OCT]);
    while (n > 96)
        n -= 12;
    while (n < 24)
        n += 12;
    return n;
}

static void pad_retarget(void)                  /* the chord's tones to the four voices */
{
    int from[4], to[4], i;
    chord_nt = en_chord_kind(pool, par[P_ROOT], deg, par[P_CHORD], chord_pcs);
    for (i = 0; i < EN_NPAD; i++)
        from[i] = (int)(pad[i].target + 0.5f);
    {   /* the pad's register (C3 .. F5), moved by its octaves and the song's, within C1 .. C8 */
        int sh = 12 * (par[P_PAD_OCT] + par[P_OCT]), lo = 48 + sh, hi = 77 + sh;
        while (lo < 24)
            lo += 12, hi += 12;
        while (hi > 108)
            lo -= 12, hi -= 12;
        en_voice_lead(from, chord_pcs, chord_nt, to, lo, hi);
        if (par[P_VOICING]) {                   /* open: drop 2, the second voice from the top an octave down */
            int a = -1, b = -1;
            for (i = 0; i < EN_NPAD; i++)
                if (a < 0 || to[i] > to[a])
                    a = i;
            for (i = 0; i < EN_NPAD; i++)
                if (i != a && (b < 0 || to[i] > to[b]))
                    b = i;
            if (to[b] - 12 >= lo - 7)
                to[b] -= 12;
        }
    }
    for (i = 0; i < EN_NPAD; i++) {             /* each voice takes its note at its next breath */
        pad[i].target = (float)to[i];
        en_chord[i] = (uint8_t)to[i];
    }
    en_chord_root = (uint8_t)chord_pcs[0];
    en_chord_n = (uint8_t)chord_nt;
}

static void bass_to(int pc)
{
    int n = 36 + pc % 12 + 12 * (par[P_BASSOCT] + par[P_OCT]);   /* C2..B2, its octaves and the song's */
    while (n < 24)                              /* kept where it can be heard: C1 .. B5 */
        n += 12;
    while (n > 83)
        n -= 12;
    bass.gtarget = (float)n;                    /* (the chord's root, kept; the hook plays its own notes: hook_step) */
}

static float drift_left, drift_total, evolve;   /* evolve: Evolve, 0..1 */
static uint8_t change_pending, fifth_done;

static void drift_reset(void)
{
    drift_total = drift_secs(par[P_DRIFT]) * (0.7f + 0.6f * frand()) * EN_SR;
    drift_left = drift_total;
    fifth_done = 0;
}

/* The chords go round a short loop, as a sample would: two or four of them (PROGS: scale degrees, the
 * home chord first or last), each a bar or two long. Drift's time, or EDIT, flips it: another loop, and
 * another rhythm for the keys' chops (CHOPS: bit s, a chord struck on sixteenth s). */
#define NPROG 14
static const int8_t PROGS[NPROG][5] = {            /* how many, then the degrees */
    {2, 0, 3}, {2, 0, 5}, {2, 0, 6}, {2, 0, 4}, {2, 0, 1}, {2, 3, 0},
    {4, 0, 5, 3, 4}, {4, 0, 3, 6, 2}, {4, 0, 6, 5, 6}, {4, 1, 4, 0, 0}, {4, 0, 0, 3, 4}, {4, 5, 4, 0, 0},
    {4, 0, 2, 3, 6}, {4, 3, 2, 1, 0},
};
#define NCHOP 10
static const uint16_t CHOPS[NCHOP] = {
    0x0481u,    /* x......x..x..... */
    0x0101u,    /* x.......x....... */
    0x0409u,    /* x..x......x..... */
    0x1041u,    /* x.....x.....x... */
    0x2401u,    /* x.........x..x.. */
    0x0904u,    /* ..x.....x..x.... */
    0x0411u,    /* x...x.....x..... */
    0x0049u,    /* x..x..x......... */
    0x4001u,    /* x.............x. */
    0x0885u,    /* x.x....x...x.... */
};
static int8_t prog[4] = {0, 3, 0, 3};
static uint8_t prog_n = 2, prog_i, prog_bars = 2, prog_bar, prog_id;
static uint16_t chop_mask = 0x0481u;

static void hk_grow(void);
static void chord_to(int d)                     /* the chord on degree d: the keys, the bass, the drone */
{
    deg = d % nsteps;
    pad_retarget();
    pad_leave();
    bass_to(chord_pcs[0]);
    if (par[P_DE_TRIG] == 0)
        bass.env_up = 1;                        /* the drone's envelope: on each chord */
}

static void prog_roll(int home)                 /* a new loop (home: the first one, the plainest) */
{
    int k, id = home ? 0 : irand(NPROG);
    if (!home && id == prog_id)
        id = (id + 1 + irand(NPROG - 1)) % NPROG;
    if (par[P_PROG] > 0)                        /* LOOP 1..14: that one */
        id = (par[P_PROG] - 1) % NPROG;
    prog_id = (uint8_t)id;
    prog_n = (uint8_t)PROGS[id][0];
    for (k = 0; k < 4; k++)
        prog[k] = PROGS[id][1 + k % prog_n];
    if (par[P_PROG] == EN_PROG_USER) {          /* the player's own two chords */
        prog_n = 2;
        for (k = 0; k < 4; k++)
            prog[k] = (int8_t)par[P_UCH + (k & 1)];
    }
    prog_bars = (uint8_t)(prog_n == 2 ? 2 : frand() < 0.6f ? 1 : 2);
    if (!pad_stabs())                           /* keys that breathe: the chords twice as slow, to form and dissolve */
        prog_bars = (uint8_t)(prog_bars * 2);
    prog_i = 0;
    prog_bar = 0;
    chop_mask = CHOPS[home ? 0 : irand(NCHOP)];
    chop_pat[0] = (uint8_t)(home ? 0 : irand(8));
    chop_pat[1] = (uint8_t)(home || frand() < 0.6f ? chop_pat[0] : irand(8));
    rec_dirty = 1;                              /* the record: this loop's */
    rec_detune = home ? 0.0f : (frand() - 0.5f) * 0.012f * (float)par[P_WOBBLE];
}

static void chord_change(void)                  /* the flip: another loop, from its first chord */
{
    int was = deg;
    prog_roll(0);
    if (frand() < 0.5f)                         /* and, as often as not, another hook */
        hk_grow();
    if (rec_have()) {
        prog_i = 0;                             /* the record's bar starts on its first chord */
    } else if (prog[0] % nsteps == was && prog_n > 1) {   /* heard at once: not the chord it left */
        prog_i = 1;
        prog_bar = 0;
    }
    chord_to(prog[prog_i]);
    drift_reset();
}

static void prog_bar_line(void)                 /* each bar: the loop's next chord, when its bars are up */
{
    if (rec_have()) {                           /* the record: a bar of two chords, the second on beat three (tick) */
        if (prog[0] % nsteps != deg)
            chord_to(prog[0]);
        return;
    }
    if (++prog_bar < prog_bars)
        return;
    prog_bar = 0;
    prog_i = (uint8_t)((prog_i + 1) % prog_n);
    if (prog[prog_i] % nsteps != deg)
        chord_to(prog[prog_i]);
}

/* ----------------------------------------------------------- the acid line --- */
static int pat_now;
static void acid_strike(float note)             /* the bass's note struck: the upright's, or (Filtered) the keys' lowest */
{
    const int osc = ACID_SOUND[(unsigned)par[P_AC_WAVE] < EN_NSOUND ? par[P_AC_WAVE] : 0].osc;
    if (osc != AO_SMP && osc != AO_FILT) {
        acid.smp.z = 0;
        return;
    }
    smp_strike(&acid.smp, osc == AO_SMP ? ACID_SOUND[(unsigned)par[P_AC_WAVE] < EN_NSOUND ? par[P_AC_WAVE] : 0].ins : PAD_SOUND[pad_snd()].ins,
               osc == AO_SMP ? note : 0.0f);
    acid.sk = acid.smp.z->rate * EN_SR / mtof((float)acid.smp.z->root);
}

static uint32_t bars;
static uint8_t hk_tease, hk_alt;                /* the hook: two bars of it before it comes in; on the other instrument */
static uint8_t line_quiet, line_st;             /* this step: the bass rests with the beat; the step of two bars (0..31) */
/* A boom bap bass line sits on the kick: a step is a note mostly where the playing pattern has a kick,
 * now and then on a pickup (the sixteenth before a beat, the "and"), seldom elsewhere; Density moves
 * all of it. The note: the root, mostly (and nearly always under a kick); else the fifth, the seventh,
 * the third or, rarely, any note of the scale; Range lets some go up an octave. */
static void ac_roll(int st)                     /* a step made anew */
{
    const float dens = 0.4f + 1.2f * (float)par[P_AC_DENS] * 0.01f;
    const int kick = (int)(en_pats[pat_now][0] >> st & 1u);
    const float w = st == 0 ? 1.0f : (st & 7) == 4 ? (kick ? 0.2f : 0.03f)   /* the backbeat: left to the snare */
                    : kick ? 0.85f : (st & 3) == 3 ? 0.26f : (st & 3) == 2 ? 0.22f : (st & 3) == 0 ? 0.1f : 0.07f;
    uint16_t m = (uint16_t)(1u << st);
    float r = frand();
    if (frand() < fm_minf(w * dens, 1.0f))
        ac_gate |= m;
    else
        ac_gate &= (uint16_t)~m;
    if (st == 0 || (kick && r < 0.8f) || r < 0.5f)
        ac_off[st] = 0;
    else if (r < 0.72f)
        ac_off[st] = 4;                         /* the fifth */
    else if (r < 0.85f)
        ac_off[st] = (int8_t)(chord_nt > 3 ? 6 : 4);   /* the seventh */
    else if (r < 0.94f)
        ac_off[st] = 2;                         /* the third */
    else
        ac_off[st] = (int8_t)irand(nsteps);
    ac_oct[st] = (int8_t)(par[P_AC_RANGE] > 1 && st && frand() < 0.2f ? irand(par[P_AC_RANGE]) : 0);
    if (st && !kick && !ac_off[st] && frand() < 0.16f)   /* a pickup now and then the root an octave up: a pop */
        ac_oct[st] = 1;
    if (frand() < (kick ? 0.5f : 0.15f))
        ac_accent |= m;
    else
        ac_accent &= (uint16_t)~m;
    if (frand() < (float)par[P_AC_SLIDE] * 0.007f)
        ac_slide |= m;
    else
        ac_slide &= (uint16_t)~m;
}

static void ac_publish(void)
{
    int k;
    for (k = 0; k < 16; k++) {
        en_acid_off[k] = ac_off[k];
        en_acid_oct[k] = ac_oct[k];
    }
    en_acid_slide = ac_slide;
    en_acid_gate = ac_gate;
    en_acid_acc = ac_accent;
    en_acid_len = (uint8_t)par[P_AC_LEN];
}

static void ac_regrow(void)                     /* (PATTERN 1..8: that line, the same each time for a kick and a density) */
{
    int st;
    const uint32_t keep = rng;
    if (par[P_AC_PAT] == EN_AC_USER) {           /* written by hand: the steps as they are set */
        ac_gate = ac_accent = ac_slide = 0;
        for (st = 0; st < EN_NSTEP; st++) {
            const int v = EN_BS_NOTE(par, st), f = EN_BS_ACC(par, st);
            const uint16_t m = (uint16_t)(1u << st);
            if (v > 0) {
                ac_gate |= m;
                ac_off[st] = (int8_t)((v - 1) % 7 < nsteps ? (v - 1) % 7 : nsteps - 1);
                ac_oct[st] = (int8_t)((v - 1) / 7 - 1);
            }
            if (f & 1)
                ac_accent |= m;
            if (f & 2)
                ac_slide |= m;
        }
        ac_publish();
        return;
    }
    if (par[P_AC_PAT] > 0)
        rng = 0x9E3779B9u * (uint32_t)par[P_AC_PAT] + 0x2545F491u;
    for (st = 0; st < EN_NSTEP; st++)
        ac_roll(st);
    if (par[P_AC_PAT] > 0)
        rng = keep;
    ac_publish();
}

static void ac_mutate(void)                     /* the loop's end: Mutate re-rolls a few steps */
{
    float m = (float)par[P_AC_MUT] * 0.0025f + 0.05f * evolve;
    int st;
    if (par[P_AC_PAT] > 0)                      /* a line chosen by hand stays as it is */
        return;
    for (st = 0; st < par[P_AC_LEN]; st++)
        if (frand() < m)
            ac_roll(st);
    ac_publish();
}

static void acid_step(void)                     /* a sixteenth of the acid line */
{
    int st = ac_pos, len = par[P_AC_LEN], prev = (st + len - 1) % len;
    uint16_t m = (uint16_t)(1u << st);
    const int fill = !line_quiet && len == 16 && st >= 14 && !(bars & 3u) && par[P_AC_PAT] != EN_AC_USER;   /* every fourth bar: two notes up into the one */
    const int8_t so = ac_off[st], sc = ac_oct[st];
    const uint32_t nb = par[P_AC_BARS] == 1 ? 3u : par[P_AC_BARS] == 2 ? 7u : 1u;
    const int var = nb > 1u && (bars - 1u) % nb == nb - 1u && par[P_AC_PAT] != EN_AC_USER;   /* BASS LOOP 3 or 7: its last bar moved over two steps, the one left out */
    en_acid_pos = (uint8_t)st;
    if (fill) {
        ac_off[st] = (int8_t)(st == 14 ? 4 : chord_nt > 3 ? 6 : 4);
        ac_oct[st] = (int8_t)(st == 15 && chord_nt <= 3);
    }
    if (acid.play || par[P_AC_MAN]) {           /* the keys have it: the line steps on, unheard */
    } else if (line_quiet) {                    /* the beat is out (an intro, a drop, a break): so is the bass */
        acid.gate_left = 0;
        acid.amp_t = 0.0f;
    } else if (((var ? (uint16_t)((ac_gate << 2 | ac_gate >> 14) & 0xFFFEu) : ac_gate) & m) || fill) {
        int n = acid_note(st), slid = (ac_slide >> prev & 1u) && (ac_gate >> prev & 1u) && acid.amp_t > 0.0f;
        float dec = 0.06f * fm_exp2f((float)par[P_AC_DEC] * 0.05f);   /* 0.06 .. 1.9 s */
        acid.inc_t = mtof((float)n) * (1.0f / EN_SR);
        if (!slid) {                            /* a new note: the envelope again */
            acid.inc = acid.inc_t;
            acid.env = 1.0f;
            acid.acc = (ac_accent & m) ? 1.0f : 0.0f;
            acid.thump = 1.0f;
            acid_strike((float)n);
            if (lk_hat && links_on())            /* the links: a hat here accents it */
                acid.acc = fm_maxf(acid.acc, (float)par[P_LK_HAT] * 0.012f);
            acid.amp_t = 1.0f;
            acid.edec = fm_expf(-6.9f * 32.0f / (dec * (acid.acc > 0.0f ? 0.6f : 1.0f) * EN_SR));
            if (acid.note)
                midi(0x83, acid.note, 0);
            midi(0x93, (uint32_t)n, acid.acc > 0.0f ? 120u : 90u);
            acid.note = (uint8_t)n;
        }
        acid.sliding = (uint8_t)slid;
        {   /* held to the next note, at most a beat and a half; Decay under 50 plays it shorter */
            int h = 1;
            while (h < 6 && !(ac_gate >> ((st + h) % len) & 1u) && ((st + h) & 7) != 4)   /* (and let go for the snare) */
                h++;
            acid.gate_left = (ac_slide & m) ? -1
                : (int32_t)(((float)h - 0.1f) * step_len * fm_minf(0.35f + 0.012f * (float)par[P_AC_DEC], 0.95f));
        }
        en_acid_glow = 1.0f;
    } else if (acid.gate_left < 0) {            /* a slide into a rest: let go */
        acid.gate_left = 0;
        acid.amp_t = 0.0f;
    }
    ac_off[st] = so;
    ac_oct[st] = sc;
    if (++ac_pos >= len) {
        ac_pos = 0;
        ac_mutate();
    }
}

/* ---------------------------------------------------------------- drums --- */
/* The sequencer: six lanes of sixteen steps, six patterns (en_pats, the UI's to edit). A new pattern
 * (Pattern) waits for the end of the bar, so turning through several on the way plays none of them.
 * SWING delays the off sixteenths.
 *
 * The sections are the player's (en_section, SAVE on the FM-1): a breakdown on the next bar, the drums
 * gone, the drone's filter closing and the pad rising, for as long as it is left; then a build of four
 * bars, the hats back and a snare roll quickening (quarters, eighths, sixteenths), the filter opening;
 * or the drop at once. The drop often brings a new chord. */
enum { L_KICK, L_SNARE, L_CLAP, L_HAT, L_OHAT, L_PERC };
enum { SEC_GROOVE = EN_SEC_GROOVE, SEC_BREAK = EN_SEC_BREAK, SEC_BUILD = EN_SEC_BUILD };
static int sec, sec_bars, sec_req, pat_next;   /* sec_bars: a build's bars left; sec_req: cmd + 1 */
static uint32_t bars;                           /* bars played (the drone's envelope counts them) */
static uint8_t fill_hold;
volatile uint8_t en_sec, en_sec_req;

/* DRUM DRIFT, as GRAV-1's Drift and LOF-1's: at each bar, a count to the next change; the bar before it a
 * fill (the snare and hats rolling in its second half); then the next pattern, or another from 1..Pool.
 * Mutate, at the same moments: Shift moves a hit or two a step (never the kick's: the floor stays), Morph
 * also adds or takes one. What it changes stays in the pattern (the UI saves en_pats). With Every on Chord,
 * a chord change starts the count: the fill next bar, the change the bar after. */
static int8_t dd_in = -1;                        /* bar lines to the change, -1 none */
static uint8_t dd_fill;                          /* this bar ends in a fill */
static uint32_t dd_bars;
volatile int8_t en_dd_left = -1;
volatile uint32_t en_dd_changes, en_dd_mutations;
static int dd_len(void) { static const uint8_t L[6] = {0, 4, 8, 16, 32, 64}; return L[(unsigned)par[P_DD_EVERY] < 6u ? par[P_DD_EVERY] : 0]; }
static int bits16(uint32_t b) { int n = 0; while (b) { n += (int)(b & 1u); b >>= 1; } return n; }

static void dd_mutate(int p)
{
    static const uint8_t LN[4] = {L_SNARE, L_HAT, L_OHAT, L_PERC};   /* the kick and the clap stay as written */
    int c;
    for (c = 0; c < 2; c++) {                   /* a hit or two, a step either way */
        int l = LN[irand(4)], on[16], m = 0, st;
        uint32_t b = en_pats[p][l];
        for (st = 0; st < 16; st++)
            if (b >> st & 1u)
                on[m++] = st;
        if (m) {
            int k = on[irand(m)], to = (k + (frand() < 0.5f ? 15 : 1)) & 15;
            if (!(b >> to & 1u))
                en_pats[p][l] = (uint16_t)((b & ~(1u << k)) | 1u << to);
        }
    }
    if (par[P_DD_MUTATE] == 2) {                /* Morph: one more, or one fewer */
        int l = LN[irand(4)], st;
        uint32_t b = en_pats[p][l];
        int h = bits16(b);
        if ((frand() < 0.5f && h > 1) || h >= 10) {
            for (st = irand(16); !(b >> st & 1u); st = (st + 1) & 15)
                ;
            b &= ~(1u << st);
        } else if (h < 10) {
            for (st = irand(16); b >> st & 1u; st = (st + 1) & 15)
                ;
            b |= 1u << st;
        }
        en_pats[p][l] = (uint16_t)b;
    }
    en_dd_mutations++;
}

static void dd_bar(void)                        /* at each bar line, before the new pattern is taken */
{
    int len = dd_len();
    if ((!par[P_DD_CHANGE] && !par[P_DD_MUTATE]) || par[P_SONG]) {   /* (a song picks its own patterns) */
        dd_in = en_dd_left = -1;
        dd_fill = 0;
        dd_bars = 0;
        return;
    }
    if (dd_in > 0)
        dd_in--;
    if (dd_in == 0) {
        int pool = par[P_DD_POOL] < 2 ? 2 : par[P_DD_POOL] > EN_NPAT ? EN_NPAT : par[P_DD_POOL], nb = pat_now;
        if (par[P_DD_CHANGE] == 1)
            nb = pat_now + 1 >= pool ? 0 : pat_now + 1;
        else if (par[P_DD_CHANGE] == 2)
            do
                nb = irand(pool);
            while (nb == pat_now);
        if (par[P_DD_CHANGE]) {
            pat_next = nb;
            par[P_PATTERN] = (int16_t)nb;
            en_dd_changes++;
        }
        if (par[P_DD_MUTATE])
            dd_mutate(pat_next);
        dd_in = -1;
        dd_bars = 0;
    } else if (len && dd_in < 0 && ++dd_bars >= (uint32_t)len - 1u) {
        dd_in = 1;
    }
    dd_fill = dd_in == 1 && par[P_DD_CHANGE];
    en_dd_left = (int8_t)(dd_in >= 0 ? dd_in : len ? len - (int)dd_bars : -1);
}

static void drum_publish(void)
{
    en_pulse_rest = (uint8_t)(sec == SEC_BREAK);
    en_sec = (uint8_t)sec;
    en_sec_req = (uint8_t)sec_req;
    en_pat_now = (uint8_t)pat_now;
    en_pat_next = (uint8_t)pat_next;
}

static void section_cmd(int c)                  /* the player's: on the bar */
{
    if (c == EN_CMD_BREAK) {
        sec = SEC_BREAK;
    } else if (c == EN_CMD_BUILD) {
        if (sec == SEC_BREAK) {
            sec = SEC_BUILD;
            sec_bars = 2;
        }
    } else if (sec != SEC_GROOVE) {             /* the drop */
        sec = SEC_GROOVE;
        if (frand() < 0.4f + 0.5f * evolve)
            change_pending = 1;
    }
}

static int kick_note(void) { return 28 + (par[P_ROOT] + 8) % 12; }   /* E1 .. Eb2, on the piece's root */

static void swing_set(void)                     /* the off sixteenths up to half a step late; Auto swing: more of it
                                                 * under 92 BPM, less over (a fast beat swung hard trips over itself) */
{
    aswing = par[P_ASWING] ? fm_clampf(1.0f + (92.0f - (float)par[P_TEMPO]) * 0.012f, 0.55f, 1.35f) : 1.0f;
    swing = (float)par[P_SWING] * 0.005f * aswing;
}

static void drum_fire(int d, float vel)
{
    if (d == 0)                                 /* the kick: the sidechain's envelope */
        side_env = 1.0f;
    drum_t *v = &drum[d];
    const float dec = lane_dec[d], tf = fm_exp2f(lane_tune[d] * (1.0f / 12.0f));
    v->on = 1;
    v->amp = vel;
    v->att = 0.0f;
    v->t = 0.0f;
    v->note = DRUM_GM[d];
    v->sd = 0;
    if (d != L_CLAP) {                          /* a sampled drum: the kit's hit, at its speed and the lane's tune */
        const ksmp_t *m = &KSMP[(d == L_KICK ? KK : d == L_SNARE ? KS : d == L_PERC ? KP : KH) - KITS];
        const int si = d == L_KICK ? m->k : d == L_SNARE ? m->s : d == L_HAT ? m->h : d == L_OHAT ? m->o : m->p;
        if (si >= 0) {
            v->sd = &DRS_DATA[DRS[si].off];
            v->slen = DRS[si].len;
            v->spos = 0.0f;
            v->sinc = 0.5f * tf * (d == L_KICK ? m->rk : d == L_SNARE ? m->rs : d == L_PERC ? m->rp : m->rh);
            v->adec = fm_expf(-6.9f / ((d == L_OHAT ? 0.1f + 1.2f * dec : 0.06f + 1.6f * dec) * EN_SR));   /* Decay: cut short */
            if (d == L_KICK) {                  /* its sub: a sine falling to the piece's low root */
                const float f = mtof((float)kick_note() + lane_tune[0]);
                v->ph = 0.0f;
                v->inc = f * 2.4f * (1.0f / EN_SR);
                v->inc_end = f * (1.0f / EN_SR);
                v->kn = vel * m->sub * (float)par[P_KK_SUB] * (1.0f / 60.0f);
                if (lane_g[L_KICK] > 0.0f)
                    duck_env = 1.0f;
            }
            if (d == L_HAT)                     /* closed: it chokes the open one */
                drum[L_OHAT].adec = fm_expf(-6.9f / (0.02f * EN_SR));
        }
    }
    if (!v->sd) switch (d) {
    case L_KICK: {                              /* a sine dropping fast from (five) times its note */
        float f = mtof((float)kick_note() + lane_tune[0]);
        v->inc = f * KK->k_start * (1.0f / EN_SR);
        v->inc_end = f * (1.0f / EN_SR);
        v->adec = fm_expf(-6.9f / ((KK->k_dec0 + KK->k_dec1 * dec) * EN_SR));
        v->ph = 0.0f;
        v->idx = 1.0f;                          /* the click */
        v->x1 = KK->k_rumble;                    /* the rumble: a slow envelope less a fast one */
        v->x2 = KK->k_rumble;
        v->kn = 1.0f;                            /* the knock: a thud from well above the note, gone in ~20 ms */
        v->kph = 0.0f;
        v->kinc = f * 3.4f * (1.0f / EN_SR);
        if (lane_g[L_KICK] > 0.0f)
            duck_env = 1.0f;
        break;
    }
    case L_SNARE:                               /* two tuned sines and noise */
        v->inc_end = KS->sn_f1 * tf * (1.0f / EN_SR);   /* the head: struck sharp, falling to its note */
        v->inc2_end = KS->sn_f2 * tf * (1.0f / EN_SR);
        v->inc = v->inc_end * 1.6f;
        v->inc2 = v->inc2_end * 1.6f;
        v->crk = 1.0f;                           /* the crack: bright noise, ~4 ms */
        v->ph = v->ph2 = 0.0f;
        v->adec = fm_expf(-6.9f / ((0.08f + 0.3f * dec) * KS->sn_dec * EN_SR));
        v->hp = fm_clampf(0.42f * tf, 0.15f, 0.9f);   /* its noise's band */
        break;
    case L_CLAP:                                /* three bursts of noise, then its tail */
        v->inc = 185.0f * tf * (1.0f / EN_SR);
        v->ph = 0.0f;
        v->adec = fm_expf(-6.9f / ((0.1f + 0.4f * dec) * KS->cl_dec * EN_SR));
        v->inc_end = fm_expf(-6.9f / (0.012f * EN_SR));   /* the bursts' decay */
        v->pend = vel;
        v->hp = fm_clampf(0.18f * tf, 0.08f, 0.5f);
        break;
    case L_HAT:                                 /* closed: it chokes the open one */
        v->adec = fm_expf(-6.9f / ((0.015f + 0.1f * dec) * KH->h_dec * EN_SR));
        v->hp = fm_clampf(0.72f * tf, 0.4f, 1.1f);
        drum[L_OHAT].adec = fm_expf(-6.9f / (0.02f * EN_SR));
        break;
    case L_OHAT:
        v->adec = fm_expf(-6.9f / ((0.08f + 0.6f * dec) * KH->oh_dec * EN_SR));
        v->hp = fm_clampf(0.72f * tf, 0.4f, 1.1f);
        break;
    default: {                                  /* perc: an FM blip, falling into its note */
        float f = KP->p_freq * tf;
        v->inc = f * 2.0f * (1.0f / EN_SR);
        v->inc_end = f * (1.0f / EN_SR);
        v->inc2 = KP->p_ratio;                   /* the modulator's ratio */
        v->idx = KP->p_idx;
        v->ph = v->ph2 = 0.0f;
        v->adec = fm_expf(-6.9f / ((0.04f + 0.35f * dec) * EN_SR));
        break;
    }
    }
    if (links_on()) {                           /* the links: the hits into the voices */
        if (d == L_KICK)
            lk_kick = fm_maxf(lk_kick, vel);
        else if (d == L_SNARE || d == L_CLAP)
            lk_snare = fm_maxf(lk_snare, vel);
    }
    en_drum_glow[d] = 1.0f;
    midi(0x99, v->note, (uint32_t)(vel * 100.0f));
    midi(0x89, v->note, 0);
}

static void drum_hit(int d, float vel, int32_t wait)   /* wait: a swung sixteenth's delay */
{
    if (wait > 0) {
        drum[d].wait = wait;
        drum[d].pend = vel;
    } else {
        drum_fire(d, vel);
    }
}

/* the bass's step and the keys' chop swing too: they wait as the drums' hits do */
static int32_t ac_wait, stab_wait;
static float stab_pend;
static uint8_t stab_inv, stab_rpt, stab_hold, line_due;              /* the waiting chop: an inversion; the lines' step: bit 0 the hook, 1 the bass */
static void stab_fire(float vel, int inv);
static void lines_step(void);

static int32_t drums_wait(void)                 /* samples to the next hit that waits; 0: none */
{
    int32_t m = 0;
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        if (drum[d].wait > 0 && (!m || drum[d].wait < m))
            m = drum[d].wait;
    if (ac_wait > 0 && (!m || ac_wait < m))
        m = ac_wait;
    if (stab_wait > 0 && (!m || stab_wait < m))
        m = stab_wait;
    return m;
}

static void drums_wait_step(int32_t k)          /* k samples went by: hits whose wait is over */
{
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        if (drum[d].wait > 0 && (drum[d].wait -= k) <= 0) {
            drum[d].wait = 0;
            drum_fire(d, drum[d].pend);
        }
    if (ac_wait > 0 && (ac_wait -= k) <= 0) {
        ac_wait = 0;
        lines_step();
    }
    if (stab_wait > 0 && (stab_wait -= k) <= 0) {
        stab_wait = 0;
        stab_fire(stab_pend, stab_inv);
        if (stab_rpt) {                         /* a stutter: again a 32nd on, softer */
            stab_rpt = 0;
            stab_wait = (int32_t)(0.5f * step_len);
            stab_pend *= 0.6f;
            stab_inv = 0;
        }
    }
}

static void waits_clear(void)
{
    int d;
    for (d = 0; d < EN_NDRUM; d++)
        drum[d].wait = 0;
    if (ac_wait > 0) {                          /* the bass's step is not lost: the line stays with the bar */
        ac_wait = 0;
        lines_step();
    }
    stab_wait = 0;
    stab_rpt = 0;
}

/* ------------------------------------------------------------ the record --- */
/* How a beat's sample was made, and what it does to a sound. The loop's two chords (and, as often as not, a few
 * notes of the hook's instrument over them) are played once, a bar long, a few semitones too high and that much
 * too fast, as an LP at 45 into a sampler short of seconds, into 48 kB of memory: 8 bits, 14.7 kHz or less.
 * Played back slowed to its pitch, it is darker, grainier and longer in the attack than the instrument was.
 * It is recorded in the background, twice as fast as heard and well ahead of where it is read, so a new loop
 * plays from its first step. The chops (CHOP_PAT) strike it in eight slices, an eighth each: Soul lets it run,
 * Chop re-orders its slices and cuts them short, Loose leaves holes. */
#define REC_N 48000
static uint8_t rec_buf[REC_N] EN_POOL;
static uint32_t rec_len = 8, rec_w = 0, rec_next;   /* a bar of it, samples; how far it is recorded; its next sixteenth */
static float rec_inc = 0.25f, rec_k = 3.0f, rec_step;   /* its speed heard; the instruments' into it; the tempo it was made at */
static uint32_t rec_sig;
typedef struct { uint8_t st, v, note, vel; } rec_ev_t;
#define REC_EV 48
static rec_ev_t rec_ev[REC_EV];
static uint8_t rec_evn, rec_evi, rec_st, rec_ins[2];
static smp_t rec_v[6];                          /* the keys' four notes, the lead, the left hand */
static float rec_g[6];
static int hk_note(int idx);

static void rec_add(int st, int v, int note, float vel)
{
    int k = rec_evn;
    if (k >= REC_EV)
        return;
    while (k > 0 && rec_ev[k - 1].st > st) {    /* in the order they sound */
        rec_ev[k] = rec_ev[k - 1];
        k--;
    }
    rec_ev[k].st = (uint8_t)st;
    rec_ev[k].v = (uint8_t)v;
    rec_ev[k].note = (uint8_t)note;
    rec_ev[k].vel = (uint8_t)(vel * 100.0f);
    rec_evn++;
}

static uint32_t rec_sign(void)                  /* what it was recorded of: when it differs, again */
{
    return (uint32_t)pool ^ (uint32_t)par[P_ROOT] << 12 ^ (uint32_t)par[P_PADTONE] << 16 ^ (uint32_t)par[P_CHORD] << 19 ^
           (uint32_t)par[P_VOICING] << 22 ^ (uint32_t)(par[P_PAD_OCT] + par[P_OCT] + 8) << 23 ^ (uint32_t)par[P_SLOW] << 27 ^
           (uint32_t)par[P_DR_INST] << 30;
}

static void rec_begin(void)
{
    const float s = fm_exp2f((float)par[P_SLOW] * (1.0f / 12.0f)), secs = 16.0f * step_len * (1.0f / EN_SR) / s;
    float rate = 14700.0f;
    int from[4], to[4], pcs[12], h, i, nt, top;
    int sh = 12 * (par[P_PAD_OCT] + par[P_OCT]), lo = 48 + sh, hi = 77 + sh;
    const int tpl = irand(4), lead = frand() < 0.8f;
    if (secs * rate > (float)(REC_N - 8))       /* a slow bar: fewer samples a second, to fit */
        rate = (float)(REC_N - 8) / secs;
    rec_len = (uint32_t)(secs * rate);
    rec_inc = rate / (EN_SR * s);
    rec_k = EN_SR / rate;
    rec_step = step_len;
    rec_sig = rec_sign();
    rec_ins[0] = PAD_SOUND[pad_snd()].ins;
    rec_ins[1] = DRONE_SOUND[(unsigned)par[P_DR_INST] < EN_NSOUND ? par[P_DR_INST] : 0].ins;
    while (lo < 24)
        lo += 12, hi += 12;
    while (hi > 108)
        lo -= 12, hi -= 12;
    for (i = 0; i < 4; i++)
        from[i] = lo + 4 + 5 * i;
    rec_evn = 0;
    for (h = 0; h < 2; h++) {                   /* a chord each half of the bar, and its rhythm */
        const int b = 8 * h;
        nt = en_chord_kind(pool, par[P_ROOT], prog[h] % nsteps, par[P_CHORD], pcs);
        en_voice_lead(from, pcs, nt, to, lo, hi);
        for (i = 0, top = 0; i < 4; i++) {
            if (to[i] > to[top])
                top = i;
            rec_add(b, i, to[i], 1.0f);
        }
        {   /* the left hand: the chord's root an octave under it, and again on the "and" of the second beat */
            int low = lo - 12 + (pcs[0] - lo % 12 + 12) % 12;
            rec_add(b, 5, low, 0.9f);
            rec_add(b + 5, 5, low, 0.6f);
        }
        switch (tpl) {
        case 0:                                 /* struck, again before the beat, the top note alone after */
            for (i = 0; i < 4; i++)
                rec_add(b + 3, i, to[i], 0.6f);
            rec_add(b + 6, top, to[top], 0.75f);
            break;
        case 1:                                 /* on the beats, and a pickup */
            for (i = 0; i < 4; i++) {
                rec_add(b + 4, i, to[i], 0.7f);
                if (i != top)
                    rec_add(b + 7, i, to[i], 0.5f);
            }
            break;
        case 2:                                 /* struck, then up through its notes */
            for (i = 0; i < 4; i++)
                rec_add(b + 2 + i + (i == 3), i, to[i], 0.7f);
            break;
        default:                                /* struck, and again softly on the beat */
            for (i = 0; i < 4; i++)
                if (i != top)
                    rec_add(b + 4, i, to[i], 0.55f);
            rec_add(b + 6, top, to[top], 0.6f);
            break;
        }
        if (lead) {                             /* the other instrument on the record: two notes of the key's pentatonic */
            rec_add(b + (h ? 2 : 5), 4, hk_note(irand(5)), 0.8f);
            rec_add(b + (h ? 5 : 7), 4, hk_note(h ? 0 : irand(4)), 0.7f);
        }
        for (i = 0; i < 4; i++)
            from[i] = to[i];
    }
    for (i = 0; i < 6; i++)
        rec_v[i].z = 0;
    rec_w = 0;
    rec_evi = 0;
    rec_st = 0;
    rec_next = 0;
    rec_dirty = 0;
}

static void rec_work(uint32_t n)                /* each chunk: a little more of it */
{
    uint32_t k = 2u * n;
    if (!rec_have())
        return;
    if (rec_dirty || rec_sig != rec_sign() || fm_fabsf(step_len - rec_step) > 0.06f * rec_step)
        rec_begin();
    while (k-- && rec_w < rec_len) {
        float x;
        int m;
        if (rec_w >= rec_next) {                /* a sixteenth of it: its notes struck */
            for (; rec_evi < rec_evn && rec_ev[rec_evi].st <= rec_st; rec_evi++) {
                const rec_ev_t *e = &rec_ev[rec_evi];
                const float note = (float)e->note + (float)par[P_SLOW];
                smp_t *v = &rec_v[e->v];
                smp_strike(v, rec_ins[e->v == 4], note);
                smp_pitch(v, note);
                v->inc *= rec_k;
                rec_g[e->v] = (float)e->vel * (e->v == 4 ? 0.0045f : 0.0034f);
            }
            rec_st++;
            rec_next = rec_len * rec_st >> 4;
        }
        x = rec_g[0] * smp_read(&rec_v[0]) + rec_g[1] * smp_read(&rec_v[1]) + rec_g[2] * smp_read(&rec_v[2]) +
            rec_g[3] * smp_read(&rec_v[3]) + rec_g[4] * smp_read(&rec_v[4]) + rec_g[5] * smp_read(&rec_v[5]);
        x = fm_tanhf(x);
        m = (int)(fm_log2f(1.0f + 255.0f * fm_fabsf(x)) * (127.0f / 8.0f) + 0.5f);   /* mu-law, 8 bits (as drums.h) */
        rec_buf[rec_w++] = (uint8_t)(x < 0.0f ? 128 - m : 128 + m);
    }
}

/* the chops: each sixteenth of a bar, a slice struck (0 .. 7), the sound left to run (-1) or cut (-2). The first
 * half's are of the first chord, the second's of the second: the bass is under either. */
#define CC -1
#define XX -2
static const int8_t CHOP_PAT[EN_NSTYLE][8][16] = {
    {{0, CC, XX, 0, CC, XX, 2, CC, 4, CC, XX, 4, CC, XX, 6, XX},        /* Chop */
     {0, CC, CC, XX, 1, CC, XX, 0, 4, CC, CC, XX, 5, CC, XX, XX},
     {2, CC, XX, XX, 0, CC, 0, CC, 6, CC, XX, XX, 4, CC, CC, XX},
     {0, XX, 0, XX, 0, CC, CC, XX, 4, XX, 4, XX, 5, CC, CC, XX},
     {0, XX, XX, 0, CC, XX, 1, CC, 4, XX, XX, 4, CC, XX, 5, XX},
     {0, CC, 1, CC, XX, XX, 0, CC, 4, CC, 5, CC, XX, XX, 4, XX},
     {XX, XX, 0, CC, 2, CC, XX, 0, 4, CC, XX, XX, 6, CC, XX, XX},
     {0, CC, XX, 3, CC, XX, 0, XX, 4, CC, XX, 7, CC, XX, 4, XX}},
    {{0, CC, CC, CC, CC, CC, CC, CC, 4, CC, CC, CC, CC, CC, CC, CC},    /* Soul: the loop, as it is */
     {0, CC, CC, CC, CC, CC, CC, CC, 4, CC, CC, CC, CC, CC, 4, CC},
     {0, CC, CC, CC, CC, CC, 0, CC, 4, CC, CC, CC, CC, CC, CC, CC},
     {0, CC, CC, CC, CC, CC, CC, XX, 4, CC, CC, CC, CC, CC, XX, XX},
     {0, CC, CC, CC, 2, CC, CC, CC, 4, CC, CC, CC, 6, CC, CC, CC},
     {0, CC, CC, CC, CC, CC, CC, CC, 4, CC, CC, CC, 4, CC, CC, CC},
     {0, CC, CC, 0, CC, CC, CC, CC, 4, CC, CC, CC, CC, CC, CC, XX},
     {0, CC, CC, CC, CC, CC, XX, XX, 4, CC, CC, CC, CC, CC, CC, CC}},
    {{0, CC, CC, CC, CC, CC, XX, XX, 4, CC, CC, CC, CC, XX, XX, XX},    /* Loose: holes in it */
     {0, CC, CC, CC, CC, CC, CC, 3, 4, CC, CC, CC, CC, CC, XX, XX},
     {XX, XX, 0, CC, CC, CC, CC, CC, 4, CC, CC, CC, CC, CC, CC, XX},
     {0, CC, CC, CC, XX, XX, 1, CC, 4, CC, CC, CC, CC, CC, CC, CC},
     {0, CC, CC, CC, XX, XX, XX, XX, 4, CC, CC, CC, XX, XX, XX, XX},
     {XX, 0, CC, CC, CC, CC, CC, CC, XX, 4, CC, CC, CC, CC, XX, XX},
     {0, CC, CC, CC, CC, CC, CC, CC, XX, XX, 5, CC, CC, CC, CC, XX},
     {0, CC, CC, XX, XX, 1, CC, CC, 4, CC, CC, XX, XX, XX, XX, XX}},
};
typedef struct { float pos, g, gt, rate; } chv_t;
static chv_t chv[2];                            /* two voices: the one struck, the one before it fading under */
static uint8_t ch_cur;
static int8_t chop_next;                        /* the slice a waiting chop is to strike */

static void chop_fire(int k, float vel)
{
    chv_t *v;
    chv[ch_cur].gt = 0.0f;
    ch_cur ^= 1u;
    v = &chv[ch_cur];
    static const float ALT[5] = {1.0f, 0.7492f, 0.7937f, 0.8409f, 1.0595f};
    v->rate = k & 16 ? 2.0f : 1.0f;             /* bit 4: an octave up, twice as fast */
    if (k & 32)                                 /* bit 5: the other pitch (slower: lower and longer) */
        v->rate *= ALT[(unsigned)par[P_CH_ALT] < 5u ? par[P_CH_ALT] : 0];
    if (k & 8) {                                /* bit 3: backwards, from the slice's end */
        v->pos = (float)(rec_len * (uint32_t)((k & 7) + 1) >> 3) - 3.0f;
        v->rate = -v->rate;
    } else {
        v->pos = (float)(rec_len * (uint32_t)(k & 7) >> 3);
    }
    v->g = 0.0f;
    v->gt = vel;
}

static void chop_cut(void) { chv[0].gt = chv[1].gt = 0.0f; }

int en_chop_step(int st)                        /* (the page's: to start a pattern by hand from the one playing) */
{
    const int sty = par[P_STYLE] < EN_NSTYLE ? par[P_STYLE] : 0;
    const int c = CHOP_PAT[sty][(par[P_CH_PAT] > 0 && par[P_CH_PAT] < EN_CH_USER ? par[P_CH_PAT] - 1 : chop_pat[0]) & 7u][st & 15];
    return c == CC ? 0 : c == XX ? 9 : c + 1;
}

static void stab_fire(float vel, int inv)       /* the keys' chop: the chord struck, all four voices (inv: one of
                                                 * them an octave off, another inversion, as another slice of the record) */
{
    int i, iv = inv ? irand(EN_NPAD) : -1;
    if (rec_on()) {                             /* off the record */
        chop_fire(chop_next, vel);
        return;
    }
    stab_env = vel;
    stab_k = fm_expf(-6.9f * 32.0f / (0.25f * fm_exp2f((float)par[P_PE_REL] * 0.04f) * EN_SR));   /* 0.25 .. 4 s */
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        if (v->play)                            /* played from the keys: not stabbed */
            continue;
        if (v->midi_note)
            midi(0x80, v->midi_note, 0);
        v->note = v->target;
        if (i == iv)
            v->note += v->target + 12.0f <= 84.0f && (frand() < 0.6f || v->target - 12.0f < 43.0f) ? 12.0f : -12.0f;
        v->hand = 0;
        v->hf = 1.0f;
        v->voices = (uint8_t)pad_osc();
        smp_strike(&v->smp, PAD_SOUND[pad_snd()].ins, v->note);
        smp_pitch(&v->smp, v->note + wow_st);
        v->midi_note = (uint8_t)v->note;
        midi(0x90, v->midi_note, (uint32_t)(60.0f + 40.0f * fm_minf(stab_env, 1.0f)));
    }
}

/* ------------------------------------------------------------- the hook --- */
/* What was the drone is the hook: a lick of two bars, a few notes of the key's pentatonic, that comes round
 * and round as a horn stab or a flute line lifted off a record would (its sound, filter, envelope and LFO
 * are the drone's pages). Bar one asks (a rhythm of HK_RHY), bar two answers: the same again, another, or
 * nothing; the last note goes home. It stays in the key whatever the chord. */
#define HK_N 32
static int8_t hk_idx[HK_N];                     /* each step's note: a step of the pentatonic, 0 the tonic */
static uint8_t hk_dur[HK_N];                    /* and its length, sixteenths */
static uint32_t hk_gate;                        /* bit s: step s plays */
static uint8_t hk_left;                         /* sixteenths until the note lets go */
static float hk_g;                              /* the hook's gate: 1 a note sounding */
static uint8_t arr_hook = 1;                    /* the arrangement: the hook is in */

static int hk_note(int idx)                     /* a step of the pentatonic (any sign) as a MIDI note */
{
    static const int8_t PMIN[5] = {0, 2, 3, 4, 6}, PMAJ[5] = {0, 1, 2, 4, 5};
    int o = idx >= 0 ? idx / 5 : -((4 - idx) / 5), k = idx - 5 * o, d, n;
    d = nsteps == 7 ? ((pool >> 3 & 1u) ? PMIN[k] : PMAJ[k]) : k % nsteps;
    n = 60 + par[P_ROOT] + steps[d] - steps[0];  /* the tonic: E4 .. Eb5, over the keys */
    if (60 + par[P_ROOT] < 64)
        n += 12;
    n += 12 * (o + par[P_BASSOCT] + par[P_OCT]);
    while (n > 96)
        n -= 12;
    while (n < 36)
        n += 12;
    return n;
}

/* The licks: written, as a player's phrases are, in steps of the key's pentatonic (0 the tonic, 5 its octave,
 * below 0 under it): {the sixteenth of two bars, the note, its length}. A hook is one of them, round and round. */
typedef struct { uint8_t st; int8_t idx; uint8_t dur; } lick_note_t;
#define LK_END 255
#define NLICK 12
static const lick_note_t LICKS[NLICK][10] = {
    {{0, 5, 2}, {3, 4, 1}, {4, 3, 2}, {7, 1, 1}, {8, 0, 4}, {LK_END, 0, 0}},
    {{2, 3, 2}, {4, 4, 2}, {6, 5, 4}, {18, 3, 2}, {20, 4, 2}, {22, 3, 2}, {24, 1, 4}, {LK_END, 0, 0}},
    {{0, 0, 1}, {2, 0, 1}, {3, 1, 2}, {6, 3, 3}, {16, 4, 2}, {19, 3, 1}, {20, 1, 2}, {24, 0, 4}, {LK_END, 0, 0}},
    {{0, 5, 1}, {6, 5, 1}, {7, 4, 1}, {10, 3, 3}, {16, 5, 1}, {22, 3, 1}, {23, 1, 1}, {26, 0, 4}, {LK_END, 0, 0}},
    {{0, 3, 6}, {8, 4, 6}, {16, 5, 6}, {24, 3, 4}, {LK_END, 0, 0}},
    {{14, 3, 1}, {15, 4, 1}, {16, 5, 4}, {22, 4, 2}, {24, 3, 4}, {LK_END, 0, 0}},
    {{0, 1, 2}, {2, 0, 2}, {8, 1, 2}, {10, 3, 4}, {LK_END, 0, 0}},
    {{4, 5, 2}, {6, 6, 1}, {7, 5, 1}, {8, 3, 4}, {20, 5, 2}, {22, 4, 1}, {23, 3, 1}, {24, 0, 4}, {LK_END, 0, 0}},
    {{0, 3, 1}, {3, 3, 1}, {6, 4, 2}, {8, 5, 4}, {16, 3, 1}, {19, 3, 1}, {22, 1, 2}, {24, 0, 4}, {LK_END, 0, 0}},
    {{0, 0, 3}, {4, -1, 2}, {6, 0, 2}, {10, 1, 4}, {16, 0, 3}, {20, -1, 2}, {22, -2, 2}, {24, 0, 4}, {LK_END, 0, 0}},
    {{8, 5, 1}, {10, 4, 1}, {12, 3, 2}, {14, 1, 2}, {16, 0, 6}, {LK_END, 0, 0}},
    {{0, 7, 2}, {2, 5, 2}, {4, 4, 2}, {6, 3, 4}, {12, 1, 2}, {14, 0, 6}, {LK_END, 0, 0}},
};
static uint8_t hk_lick = 255;

static void hs_grow(void);
static void hk_grow(void)                       /* another lick (and other places for the stabs) */
{
    int k, id = irand(NLICK);
    if (id == hk_lick)
        id = (id + 1 + irand(NLICK - 1)) % NLICK;
    if (par[P_HK_PAT] > 0)                      /* LICK 1..12: that one */
        id = (par[P_HK_PAT] - 1) % NLICK;
    hk_lick = (uint8_t)id;
    hk_gate = 0;
    for (k = 0; k < HK_N; k++)
        hk_idx[k] = 0, hk_dur[k] = 0;
    if (par[P_HK_PAT] == EN_HK_USER) {          /* the player's own: sixteen steps, both bars */
        static const uint8_t LEN[4] = {1, 2, 4, 6};
        for (k = 0; k < HK_N; k++) {
            const int v = EN_HS_NOTE(par, k & 15);
            if (!v)
                continue;
            hk_gate |= 1u << k;
            hk_idx[k] = (int8_t)(v - 3);         /* 1..12: from two under the tonic to past its octave */
            hk_dur[k] = LEN[EN_HS_LEN(par, k & 15)];
        }
        hs_grow();
        return;
    }
    for (k = 0; k < 10 && LICKS[id][k].st != LK_END; k++) {
        const lick_note_t *n = &LICKS[id][k];
        hk_gate |= 1u << n->st;
        hk_idx[n->st] = n->idx;
        hk_dur[n->st] = n->dur;
    }
    hs_grow();
}

int en_hook_note(int st) { return (hk_gate >> (st & 31) & 1u) ? (hk_idx[st & 31] + 3 < 1 ? 1 : hk_idx[st & 31] + 3 > 12 ? 12 : hk_idx[st & 31] + 3) : 0; }
int en_hook_len(int st) { const int d = hk_dur[st & 31]; return d <= 1 ? 0 : d == 2 ? 1 : d <= 4 ? 2 : 3; }

static void hook_step(void)                     /* a sixteenth of the hook */
{
    const int st = line_st & (HK_N - 1);
    if (bass.play || par[P_DR_MAN])              /* the keys have it */
        return;
    if (hk_left && --hk_left == 0)
        hk_g = 0.0f;
    if ((!arr_hook && !hk_tease) || !(hk_gate >> st & 1u))
        return;
    {
        const int n = hk_note(hk_idx[st]);
        bass.target = (float)n;
        if (hk_g <= 0.0f)                        /* from silence: no glide into it */
            bass.note = (float)n;
        bass.env *= 0.35f;                       /* its envelope again: the stab */
        bass.env_up = 1;
        bass.note = (float)n;
        smp_strike(&bass.smp, DRONE_SOUND[((unsigned)par[P_DR_INST] < EN_NSOUND ? par[P_DR_INST] : 0) ^ (hk_alt && par[P_HK_ANS])].ins, (float)n);
        hk_g = 1.0f;
        hk_left = (uint8_t)(hk_dur[st] ? hk_dur[st] : 1);
        if (bass.midi_note)
            midi(0x82, bass.midi_note, 0);
        midi(0x92, (uint32_t)n, 90);
        bass.midi_note = (uint8_t)n;
    }
}

/* THE STABS: a horn section's hit, the chord's root, its third or fifth and its top note together, short
 * and bright, once or twice in two bars (HS_RHY: bit s of 32), as the horn hits a beat is punctuated with.
 * Apart from the hook's line: they come in with the beat and stay through verse and hook. */
static struct {
    smp_t smp[3];
    float env, edec, s[4], c[4];
} hs;
static uint32_t hs_mask = 1u;
static float stabs_vol;
static const uint32_t HS_RHY[8] = {
    0x00000001u,                                /* the one, every other bar */
    1u << 16 | 1u,                              /* the one, every bar */
    0x40000001u,                                /* the one, and a pickup into it */
    0x00000009u,                                /* the one and its echo */
    0x04000000u,                                /* the second bar's "and" of three */
    0x04000400u,                                /* and each bar's */
    0x00090000u,                                /* the second bar's one, twice */
    0x80000081u,                                /* the one, the and of two, the last sixteenth */
};

static void hs_grow(void) { hs_mask = HS_RHY[irand(8)]; }

static void hs_step(void)
{
    const int st = line_st & 31;
    int k;
    if (stabs_vol <= 0.0f || line_quiet || !(hs_mask >> st & 1u))
        return;
    for (k = 0; k < 3; k++) {                   /* C4 .. B4: the root, the next tone, the chord's top */
        const int pc = chord_pcs[k == 0 ? 0 : k == 1 ? 1 : chord_nt - 1];
        int n = 60 + ((pc - 60) % 12 + 12) % 12 + 12 * par[P_OCT];
        smp_strike(&hs.smp[k], INS_HORN, (float)n);
        smp_pitch(&hs.smp[k], (float)n + (k == 1 ? 0.07f : k == 2 ? -0.06f : 0.0f));
        midi(0x94, (uint32_t)n, 100);
        midi(0x84, (uint32_t)n, 0);
    }
    hs.env = (st & 15) == 0 ? 1.0f : 0.8f;
    hs.edec = fm_expf(-6.9f * 32.0f / (0.45f * EN_SR));
}

static void lines_step(void)                    /* the lines' sixteenth (swung with the drums): the bass, the hook, the stabs */
{
    if (line_due & 2u)
        acid_step();
    hook_step();
    hs_step();
    line_due = 0;
}

/* ------------------------------------------------------ the arrangement --- */
/* A beat, not a loop (Motion above 0): four bars in with the kick and the snare held back, a turnaround, then
 * blocks of eight bars, a verse (no hook) and a hook, turn about; and at the end of a block, often, the
 * beat drops out for the bar's second half, or for the whole bar with a pickup back in, as a DJ's hand on
 * the fader. */
static uint32_t song_bar;                        /* bars since the piece began */
static uint8_t arr_intro, arr_drop, arr_turn;    /* this bar: the intro; a drop (1: its second half, 2: all of it); a turnaround */
static uint32_t arr_mute;                       /* a part muted by hand, this bar (the FX menu's mute bits) */
static float intro_open = 1.0f;                 /* the intro: the record's filter, opening */
static int sg_slot, sg_bar, sg_len = 1, sg_type, sg_none = 1;   /* the song: its slot, the bar of it, its bars, its section */
enum { SG_NONE, SG_INTRO, SG_VERSE, SG_HOOK, SG_BREAK, SG_DROP, SG_OUTRO };
static int song_bar_line(uint32_t b)            /* SONG: the arrangement as written, eight slots round and round. A slot
                                                 * is a section, a drum pattern and a length: an Intro (hats and keys,
                                                 * the filter opening), a Verse (no hook; its last two bars lead in a
                                                 * Hook that follows), a Hook, a Break (no kick or snare), a Drop (no
                                                 * keys or hook: drums and bass), an Outro (an intro backwards). The
                                                 * last bar of each turns around. */
{
    static const uint8_t BARS[4] = {1, 2, 4, 8};
    int i, next;
    if (b == 0u) {
        sg_slot = (en_song_from + EN_NSLOT - 1) % EN_NSLOT;   /* (the slot before the one to start from) */
        sg_bar = sg_len;
    } else {
        sg_bar++;
    }
    if (sg_bar >= sg_len) {                      /* the next slot that holds anything */
        for (i = 0; i < EN_NSLOT; i++) {
            sg_slot = (sg_slot + 1) % EN_NSLOT;
            if (EN_SG_TYPE(par, sg_slot) != SG_NONE)
                break;
        }
        if (i == EN_NSLOT) {
            sg_none = 1;
            return 0;                           /* an empty song: Motion's arrangement */
        }
        sg_none = 0;
        sg_bar = 0;
        sg_type = EN_SG_TYPE(par, sg_slot);
        sg_len = BARS[EN_SG_LEN(par, sg_slot) & 3];
        pat_next = EN_SG_PAT(par, sg_slot) % EN_NPAT;
        en_pat_next = (uint8_t)pat_next;
    }
    for (i = 1, next = sg_type; i <= EN_NSLOT; i++)
        if (EN_SG_TYPE(par, (sg_slot + i) % EN_NSLOT) != SG_NONE) {
            next = EN_SG_TYPE(par, (sg_slot + i) % EN_NSLOT);
            break;
        }
    arr_intro = (uint8_t)(sg_type == SG_INTRO || sg_type == SG_OUTRO);
    arr_hook = (uint8_t)(sg_type == SG_HOOK);
    hk_tease = (uint8_t)(sg_type == SG_VERSE && next == SG_HOOK && sg_len >= 4 && sg_bar >= sg_len - 2);
    hk_alt = (uint8_t)(hk_tease || (sg_type == SG_HOOK && sg_len >= 2 && 2 * sg_bar >= sg_len));
    arr_turn = (uint8_t)(sg_bar == sg_len - 1 && sg_type != SG_OUTRO);
    if (sg_type == SG_BREAK)
        arr_mute = 1u << (FX_MUTE0 + 0) | 1u << (FX_MUTE0 + 2);   /* TR_KICK, TR_SNARE */
    else if (sg_type == SG_DROP)
        arr_mute = 1u << (FX_MUTE0 + 5) | 1u << (FX_MUTE0 + 3);   /* TR_PAD, TR_DRONE */
    if (arr_turn && sg_type == SG_VERSE && next == SG_HOOK && frand() < 0.4f)
        arr_drop = 1;                           /* the beat out for half a bar before the hook */
    en_song_slot = (uint8_t)sg_slot;
    en_song_bar = (uint8_t)sg_bar;
    return 1;
}

static float arr_open(int st)                   /* the record's filter: opening through an intro, closing through an outro */
{
    if (!arr_intro)
        return 1.0f;
    if (par[P_SONG] && (sg_type == SG_INTRO || sg_type == SG_OUTRO)) {
        const float t = (float)(sg_bar * 16 + st) / (float)(sg_len * 16);
        return 0.12f + 0.88f * (sg_type == SG_OUTRO ? 1.0f - t : t);
    }
    return 0.12f + 0.88f * (float)((song_bar - 1u) * 16u + (uint32_t)st) * (1.0f / 64.0f);
}

static int32_t shk_wait;
static float shk_env;
static void arr_bar(void)
{
    const uint32_t b = song_bar++;
    arr_drop = arr_turn = 0;
    hk_tease = hk_alt = 0;
    arr_mute = 0;
    if (par[P_SONG] && song_bar_line(b))
        return;
    if (motion > 0.0f && b >= 4u && frand() < 0.06f + 0.14f * motion) {   /* now and then a part is out for a bar, as a hand
                                                 * on a mute button: the hats, the bass or the keys; never two */
        static const uint8_t T[3] = {1, 4, 5};  /* TR_HATS, TR_ACID, TR_PAD */
        arr_mute = 1u << (FX_MUTE0 + T[irand(3)]);
    }
    if (motion <= 0.0f) {
        arr_intro = 0;
        arr_hook = 1;
        return;
    }
    arr_intro = (uint8_t)(b < 4u);
    if (arr_intro) {
        arr_hook = 0;
        arr_turn = (uint8_t)(b == 3u);
        return;
    }
    {
        const uint32_t k = b - 4u;
        const uint8_t was = arr_hook;
        arr_hook = (uint8_t)(k >> 3 & 1u);
        hk_tease = (uint8_t)(!arr_hook && (k & 7u) >= 6u);   /* a verse's last two bars: the hook's lick, from the other
                                                 * instrument (a flute for the horn); and the hook's own second half */
        hk_alt = (uint8_t)(hk_tease || (arr_hook && (k & 4u)));
        if ((k & 7u) == 0u && k && frand() < 0.5f)   /* a new block, as often as not the record played another way */
            rec_dirty = 1;
        if (arr_hook && !was && frand() < 0.5f * evolve)   /* now and then a hook comes back as another */
            hk_grow();
        if ((k & 7u) == 7u && sec == SEC_GROOVE && frand() < 0.3f + 0.5f * motion)
            arr_drop = (uint8_t)(frand() < 0.3f ? 2 : 1);
    }
}

/* the grid: one call a sixteenth (MIDI clock: 6 ticks) */
static uint32_t sixteenth;
static int32_t step_t;                          /* samples into this sixteenth (the gate's clock) */
static uint8_t rpt_arm;                         /* a beat repeat waiting for the next sixteenth: its rate + 1 */
static void rpt_engage(int r);
static void tick(void)
{
    static const uint8_t TRIG_BARS[6] = {0, 1, 2, 4, 8, 0};
    int l, st = (int)(sixteenth & 15u);
    const float pa = fm_clampf(1.0f + 0.4f * arcm, 0.6f, 1.1f);   /* the arc: the hats a little softer */
    const int32_t sw = (st & 1) ? (int32_t)(fm_minf(swing, 0.5f) * step_len) : 0;
    const int32_t lag = (int32_t)(0.11f * fm_minf(swing, 0.5f) * step_len);   /* the backbeat a touch late, with the swing */
    const float chop = KK->chop * (0.4f + 0.6f * evolve);   /* a chopped break: ghosts, hits rolled */
    const float lz = (float)par[P_LOOSE] * 0.01f * 0.3f * step_len;   /* Loose: not dice but a shift a part, the same every
                                                 * bar (a groove is heard because it repeats): the snare and clap on the
                                                 * grid and all else behind them, up to 0.3 of a step, so the backbeat
                                                 * rushes; the kick a little later still; the bass later again (LATE) */
    const int32_t swh = (st & 1) ? (int32_t)(fm_minf((float)par[P_SW_HAT] * 0.005f * aswing, 0.5f) * step_len) : 0;   /* the hats' own swing */
    const int style = par[P_STYLE];
    int groove, dq, turn, perc_hit = 0;
    step_t = 0;
    if (stab_hold && --stab_hold == 0 && stab_k < 1.0f)   /* Chop: the chord cut off, air until the next */
        stab_k = fm_expf(-6.9f * 32.0f / (0.05f * EN_SR));
    if (rpt_arm) {                              /* the beat repeat starts on the sixteenth */
        rpt_engage(rpt_arm - 1);
        rpt_arm = 0;
    }
    if (st == 0) {                              /* a bar */
        int tb = TRIG_BARS[(unsigned)par[P_DE_TRIG] < 6u ? par[P_DE_TRIG] : 0];
        if (sec == SEC_BUILD && --sec_bars <= 0)
            section_cmd(EN_CMD_DROP);           /* the build's end: the drop */
        if (sec_req) {
            section_cmd(sec_req - 1);
            sec_req = 0;
        }
        arr_bar();                              /* the arrangement: the intro, verse or hook, a drop */
        dd_bar();                               /* drum drift: a fill coming, or a change now */
        if (pat_now != pat_next) {              /* a new pattern: on the bar; the bass moves with the kicks that moved */
            const uint16_t moved = (uint16_t)(en_pats[pat_now][L_KICK] ^ en_pats[pat_next][L_KICK]);
            int k;
            pat_now = pat_next;
            if (par[P_AC_PAT] > 0) {
                ac_regrow();
            } else {
                for (k = 1; k < EN_NSTEP; k++)
                    if (moved >> k & 1u)
                        ac_roll(k);
                ac_publish();
            }
        }
        if (tb && bars % (uint32_t)tb == 0u)
            bass.env_up = 1;                    /* the hook's envelope: also every 1 .. 8 bars */
        bars++;
    }
    groove = sec == SEC_GROOVE && !fill_hold;
    dq = groove && ((arr_drop == 1 && st >= 8) || arr_drop == 2);   /* the beat is dropped out */
    turn = st >= 12 && (sec == SEC_GROOVE ? ((dd_fill && !arr_drop) || arr_turn) : sec == SEC_BUILD && sec_bars == 1);
    line_quiet = (uint8_t)(sec != SEC_GROOVE || arr_intro || dq);
    line_st = (uint8_t)(st + 16 * (int)((bars - 1u) & 1u));
    drum_publish();
    lk_hat = 0;
    for (l = 0; l < EN_NDRUM; l++) {
        int hit = (int)(en_pats[pat_now][l] >> st & 1u);
        float vel = 0.9f;
        const int soft = hit && (en_soft[pat_now][l] >> st & 1u);
        {   /* Chance: how often a written hit of this drum plays */
            const int c = par[P_CHANCE + (l == L_KICK ? 0 : l == L_SNARE || l == L_CLAP ? 1 : l == L_HAT || l == L_OHAT ? 2 : 3)];
            if (hit && c < 100 && (int)(frand() * 100.0f) >= c)
                hit = 0;
        }
        if (sec == SEC_BREAK)                   /* a break: the beat muted, the keys and the hook on their own */
            hit = 0;
        else if (sec == SEC_BUILD && l != L_HAT && l != L_OHAT)   /* the way back: two bars of the hats alone */
            hit = 0;
        if (groove && hit) {                    /* a drummer's hand: the hats' strong and weak strokes, a written
                                                 * snare off the backbeat a ghost, the kick's pickups softer */
            const float h = 0.12f * (frand() - 0.5f);
            if (l == L_HAT)
                vel = ((st & 3) == 0 ? 0.92f : (st & 3) == 2 ? 0.64f : 0.42f) + h;
            else if (l == L_SNARE)
                vel = (st & 7) == 4 ? 0.96f + 0.3f * h : 0.32f + h;
            else if (l == L_KICK)
                vel = (st & 3) == 0 ? 0.95f + 0.3f * h : 0.8f + h;
            else
                vel = 0.82f + h;
        }
        if (soft)                               /* a soft hit, written so: a ghost note wherever it is */
            vel = fm_minf(vel, 0.9f) * 0.42f;
        if (groove && !hit && !turn && !dq && !arr_intro) {   /* and what was not written: a ghost before or after
                                                 * the backbeat, a kick's pickup, more with Evolve */
            if (l == L_SNARE && (st == 7 || st == 9 || st == 15 || st == 2) && frand() < 0.02f + 0.12f * evolve) {
                hit = 1;
                vel = 0.2f + 0.14f * frand();
            } else if (l == L_KICK && (st == 7 || st == 10 || st == 15) && frand() < 0.06f * evolve &&
                       !(en_pats[pat_now][L_SNARE] >> st & 1u)) {
                hit = 1;
                vel = 0.72f;
            }
        }
        if (fill_hold && (l == L_SNARE || l == L_HAT)) {   /* FILL, held: the snare and the hats rolling */
            hit = 1;
            vel = l == L_SNARE ? 0.35f + 0.04f * (float)st : 0.5f;
        } else if (turn) {                      /* the bar's last beat, a turnaround: drift's, the intro's, a build's */
            hit = l == L_SNARE ? st != 13 : l == L_KICK ? st == 13 : 0;
            vel = l == L_SNARE ? (st == 12 ? 0.95f : 0.25f + 0.17f * (float)(st - 12)) : 0.85f;
        } else if (dq) {                        /* dropped out: silence (a whole bar's: a pickup back in) */
            hit = arr_drop == 2 && l == L_SNARE && st >= 14;
            vel = st == 14 ? 0.45f : 0.8f;
        } else if (groove && arr_intro && (l == L_KICK || l == L_SNARE || l == L_CLAP)) {
            hit = 0;                            /* the intro: the hats and the keys, the beat still to come */
        } else if (chop > 0.0f && groove) {     /* a chopped break: ghosts, and some hits rolled */
            if (!hit && l == L_SNARE && frand() < 0.16f * chop) {
                hit = 1;
                vel = 0.25f + 0.25f * frand();
            } else if (!hit && l == L_KICK && (st & 1) && frand() < 0.1f * chop) {
                hit = 1;
                vel = 0.7f;
            } else if (l == L_HAT && frand() < 0.25f * chop) {
                hit = !hit;
                vel = 0.5f;
            }
        }
        if (groove && !turn && !dq && !arr_intro && !fill_hold) {   /* what every beat of the kind has: an open hat on
                                                 * the last "and" of every second bar, the hats doubled into every
                                                 * fourth, a clap stacked on the backbeat (the kit's) */
            const float clap = par[P_SN_CLAP] <= 60 ? KSMP[KS - KITS].lay * (float)par[P_SN_CLAP] * (1.0f / 60.0f)   /* CLAP: the kit's
                                                 * own, down to none; past 60, on every kit */
                                                    : fm_maxf(KSMP[KS - KITS].lay, (float)(par[P_SN_CLAP] - 60) * 0.02f);
            if (par[P_HAT_FILL] < 60 && (l == L_HAT || l == L_OHAT) && frand() >= (float)par[P_HAT_FILL] * (1.0f / 60.0f)) {
                /* HAT FILLS under 60: fewer of them */
            } else if (l == L_OHAT && st == 14 && !(bars & 1u)) {
                hit = 1;
                vel = 0.62f;
            } else if (l == L_HAT && st == 14 && !(bars & 1u)) {
                hit = 0;
            } else if (l == L_HAT && !hit && !(bars & 3u) && (st == 9 || st == 11)) {
                hit = 1;
                vel = 0.36f;
            } else if (l == L_CLAP && !hit && (st & 7) == 4 && (en_pats[pat_now][L_SNARE] >> st & 1u) && clap > 0.0f) {
                hit = 1;
                vel = 0.75f * clap;
            }
        }
        if (l == L_KICK && st == 0 && par[P_KK_SKIP] && !(bars & 1u) && groove && !arr_intro)
            hit = 0;                            /* SKIP ONE: every second bar starts without its kick */
        if (hit && (l == L_HAT || l == L_OHAT))
            lk_hat = 1;
        if (hit && l == L_PERC)
            perc_hit = 1;
        if (hit) {
            int32_t off = 0;
            const int hat = l == L_HAT || l == L_OHAT;
            if (lz > 0.0f && !fill_hold)
                off = l == L_SNARE || l == L_CLAP ? 0 : (int32_t)(lz * (l == L_KICK ? 1.27f : 1.0f));
            vel *= l == L_HAT || l == L_OHAT ? pa : 1.0f;
            if (chop > 0.0f && !sw && groove && !dq && !turn && (l == L_SNARE || l == L_KICK || l == L_HAT) && frand() < 0.2f * chop) {
                drum_fire(l, vel);              /* a 32nd roll: the hit, and again half a step on */
                drum[l].wait = (int32_t)(0.5f * step_len);
                drum[l].pend = vel * 0.7f;
            } else {
                drum_hit(l, vel, (hat ? (style == ST_SOUL && !par[P_PRODUCER] ? 0 : swh) : sw) + off +   /* the hats: their own swing (Soul: straight) */
                                     (groove && style != ST_LOOSE && (l == L_SNARE || l == L_CLAP) ? lag : 0));
            }
        }
    }
    if (st == 0 && !en_frozen && sixteenth) {   /* chords move on the bar: the loop's next, or a new loop */
        if (change_pending) {
            change_pending = 0;
            chord_change();
            if (!par[P_DD_EVERY] && (par[P_DD_CHANGE] || par[P_DD_MUTATE]) && dd_in < 0)
                dd_in = 2;                      /* drum drift with the chords: a fill next bar, the change after */
        } else {
            prog_bar_line();
        }
    }
    if (st == (par[P_PUSH] ? 7 : 8) && rec_have() && !en_frozen && sixteenth > 8u && prog[1] % nsteps != deg)
        chord_to(prog[1]);                      /* the record's second chord: beat three */
    if (rec_on() && en_playing) {               /* the chops off the record: the style's pattern; with Evolve, now and
                                                 * then one more, another slice, a stutter */
        const int user = par[P_CH_PAT] == EN_CH_USER;
        int c = user ? (EN_CS(par, st) <= 0 ? CC : EN_CS(par, st) >= 9 ? XX : EN_CS(par, st) - 1)
                     : CHOP_PAT[style < EN_NSTYLE ? style : 0][(par[P_CH_PAT] > 0 ? par[P_CH_PAT] - 1 : chop_pat[(bars - 1u) & 1u]) & 7u][st];
        if (par[P_PUSH] && !user) {             /* PUSH: the second half's first slice a sixteenth early, with its chord */
            const int8_t *pt = CHOP_PAT[style < EN_NSTYLE ? style : 0][(par[P_CH_PAT] > 0 ? par[P_CH_PAT] - 1 : chop_pat[(bars - 1u) & 1u]) & 7u];
            if (st == 7 && pt[8] >= 0)
                c = pt[8];
            else if (st == 8 && pt[8] >= 0)
                c = CC;
        }
        if (!user && c == CC && (st == 6 || st == 14) && frand() < 0.1f * evolve)
            c = st & 8;
        if (c != XX && (st == 6 || st == 14) && frand() < (float)par[P_CH_REV] * 0.008f)
            c = ((st & 8) >> 1 | 3) | 8;        /* the half's last slice backwards, into the next */
        if (c == XX) {
            chop_cut();
        } else if (c >= 0) {
            const float sv = (st & 7) == 0 ? 1.0f : 0.85f;
            const int32_t w = sw + (int32_t)lz;
            if (!user && style == ST_CHOP && (st & 7) && frand() < 0.2f * evolve)
                c = (c & 4) | irand(4);
            if ((st & 7) && frand() < (float)par[P_CH_OCT] * 0.004f)
                c |= 16;                        /* an octave up */
            if (par[P_CH_ALT] && ((bars - 1u) & 3u) == 3u)
                c |= 32;                        /* three bars the same, the fourth at the other pitch */
            chop_next = (int8_t)c;
            stab_rpt = (uint8_t)(!(st & 1) && frand() < 0.02f + 0.1f * evolve);   /* a stutter: again a 32nd on */
            if (w > 0) {
                stab_wait = w;
                stab_pend = sv;
                stab_inv = 0;
            } else {
                stab_fire(sv, 0);
                if (stab_rpt) {
                    stab_rpt = 0;
                    stab_wait = (int32_t)(0.5f * step_len);
                    stab_pend = 0.7f * sv;
                    stab_inv = 0;
                }
            }
        }
    } else if (pad_stabs() && !par[P_PAD_MAN] && en_playing) {   /* the keys' chop: its rhythm, and now and then one more
                                                 * with Evolve; some another inversion, some stuttered, as slices of a record */
        if (((par[P_CH_PAT] > 0 ? CHOPS[par[P_CH_PAT] - 1] : chop_mask) >> st & 1u) || ((st == 6 || st == 14) && frand() < 0.12f * evolve)) {
            const float sv = st == 0 ? 1.0f : (st & 1) ? 0.66f : 0.8f;
            const int32_t w = sw + (int32_t)lz;
            const int inv = st != 0 && frand() < (style == ST_CHOP ? 0.12f : 0.35f);
            if (style == ST_CHOP)
                stab_hold = (uint8_t)(st == 0 ? 3 : 2);
            stab_rpt = (uint8_t)(frand() < 0.03f + 0.14f * evolve);   /* a stutter: again a 32nd on */
            if (w > 0) {
                stab_wait = w;
                stab_pend = sv;
                stab_inv = (uint8_t)inv;
            } else {
                stab_fire(sv, inv);
                if (stab_rpt) {
                    stab_rpt = 0;
                    stab_wait = (int32_t)(0.5f * step_len);
                    stab_pend = 0.6f * sv;
                    stab_inv = 0;
                }
            }
        } else if (style != ST_CHOP && st == 14 && (chop_mask & 1u) && !(chop_mask & 0xC000u) && stab_wait <= 0 &&
                   frand() < 0.05f + 0.2f * evolve) {   /* a reverse: the chord swelling backwards into the bar line */
            stab_fire(0.03f, 0);
            stab_k = fm_expf(3.28f * 32.0f / (2.0f * step_len));
        }
    }
    intro_open = arr_open(st);
    if (par[P_SHAKER] > 0 && (st & 3) == 2 && groove && !dq)   /* the shaker: the off-beats, a quarter of a step late */
        shk_wait = (int32_t)(0.25f * step_len + lz) + 1;
    en_drum_pos = (uint8_t)st;
    line_due = (uint8_t)(1u | ((!(links_on() && par[P_LK_PERC] && sec == SEC_GROOVE) || perc_hit) ? 2u : 0u));   /* the links:
                                                 * the perc lane can be the bass's clock */
    {
        const int32_t w = (int32_t)fm_minf((float)sw + lz + (float)par[P_AC_LATE] * 0.005f * step_len, 0.94f * step_len);
        if (w > 0)
            ac_wait = w;
        else
            lines_step();
    }
    sixteenth++;
    en_bars = sixteenth;
}

/* ------------------------------------------------- reverb: Dattorro's plate --- */
/* J. Dattorro, "Effect Design, Part 1", JAES 1997 (as in FoMni): a predelay, four input diffusers,
 * then a figure-eight tank of two halves, each a modulated allpass, a delay, a damping lowpass, an
 * allpass and a delay, feeding the other half. Stereo out from seven taps a side. The paper's lengths
 * are for 29761 Hz; DS() scales them to 44.1 kHz. */
#define DS(n) (((n) * 14818 + 5000) / 10000)          /* 44100 / 29761 */
#define PRE_N 1323                                   /* 30 ms */
#define EXC DS(16)
enum { L_PRE, L_IN1, L_IN2, L_IN3, L_IN4, L_APL, L_D1L, L_AP2L, L_D2L, L_APR, L_D1R, L_AP2R, L_D2R, L_N };
static const int DL_LEN[L_N] = {PRE_N, DS(142), DS(107), DS(379), DS(277), DS(672) + EXC + 2, DS(4453), DS(1800),
                                DS(3720), DS(908) + EXC + 2, DS(4217), DS(2656), DS(3163)};
#define DL_TOTAL (PRE_N + DS(142) + DS(107) + DS(379) + DS(277) + DS(672) + DS(4453) + DS(1800) + DS(3720) + DS(908) + \
                  DS(4217) + DS(2656) + DS(3163) + 2 * (EXC + 2))
/* The lines are kept as 16-bit words, not floats: half the memory (69 kB of the FM-1's pool, which BAP-1's record
 * needs). The lines run far under full level (a tenth of it, loud), so PL_Q is the whole word for +-1, clipped
 * beyond; a word's step is 90 dB under full level, and a value is cut towards
 * zero as it is stored, so a tail dies to silence. */
#define PL_Q 32768.0f
static int16_t pl_buf[DL_TOTAL] EN_POOL;
typedef struct {
    int16_t *b;
    int n, i;
} dl_t;
static dl_t dl[L_N];
static float pl_bw, pl_damp_l, pl_damp_r, pl_decay = 0.5f, pl_decay_t = 0.5f, pl_dd2 = 0.5f, lfo_s, lfo_c = 1.0f;

static inline float tap(const dl_t *d, int k)
{
    int j = d->i - k;
    return (float)d->b[j < 0 ? j + d->n : j] * (1.0f / PL_Q);
}
static inline void push(dl_t *d, float x)
{
    const float q = x * PL_Q;
    d->b[d->i] = (int16_t)(q > 32767.0f ? 32767 : q < -32767.0f ? -32767 : (int32_t)q);
    if (++d->i >= d->n)
        d->i = 0;
}
static inline float allpass(dl_t *d, int len, float x, float g)
{
    float z = tap(d, len), v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}
static inline float allpass_mod(dl_t *d, float len, float x, float g)
{
    int k = (int)len;
    float f = len - (float)k, z = tap(d, k) + (tap(d, k + 1) - tap(d, k)) * f, v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}

static inline void reverb(float in, float *ol, float *or_)
{
    float x, a, b, fb_l = tap(&dl[L_D2R], DS(3163)), fb_r = tap(&dl[L_D2L], DS(3720));
    push(&dl[L_PRE], in);
    x = tap(&dl[L_PRE], PRE_N);
    pl_bw += 0.6f * (x - pl_bw);
    x = allpass(&dl[L_IN1], DS(142), pl_bw, 0.75f);
    x = allpass(&dl[L_IN2], DS(107), x, 0.75f);
    x = allpass(&dl[L_IN3], DS(379), x, 0.625f);
    x = allpass(&dl[L_IN4], DS(277), x, 0.625f);
    {
        float s = lfo_s + 0.0001f * lfo_c, c = lfo_c - 0.0001f * s;
        lfo_s = s;
        lfo_c = c;
    }
    a = allpass_mod(&dl[L_APL], (float)DS(672) + (float)EXC * lfo_s, x + pl_decay * fb_l, -0.7f);
    push(&dl[L_D1L], a);
    b = tap(&dl[L_D1L], DS(4453));
    pl_damp_l += 0.45f * (b - pl_damp_l);
    b = allpass(&dl[L_AP2L], DS(1800), pl_damp_l * pl_decay, pl_dd2);
    push(&dl[L_D2L], b);
    a = allpass_mod(&dl[L_APR], (float)DS(908) + (float)EXC * lfo_c, x + pl_decay * fb_r, -0.7f);
    push(&dl[L_D1R], a);
    b = tap(&dl[L_D1R], DS(4217));
    pl_damp_r += 0.45f * (b - pl_damp_r);
    b = allpass(&dl[L_AP2R], DS(2656), pl_damp_r * pl_decay, pl_dd2);
    push(&dl[L_D2R], b);
    *ol = 0.6f * (tap(&dl[L_D1R], DS(266)) + tap(&dl[L_D1R], DS(2974)) - tap(&dl[L_AP2R], DS(1913)) +
                  tap(&dl[L_D2R], DS(1996)) - tap(&dl[L_D1L], DS(1990)) - tap(&dl[L_AP2L], DS(187)) -
                  tap(&dl[L_D2L], DS(1066)));
    *or_ = 0.6f * (tap(&dl[L_D1L], DS(353)) + tap(&dl[L_D1L], DS(3627)) - tap(&dl[L_AP2L], DS(1228)) +
                   tap(&dl[L_D2L], DS(2673)) - tap(&dl[L_D1R], DS(2111)) - tap(&dl[L_AP2R], DS(335)) -
                   tap(&dl[L_D2R], DS(121)));
}

static void plate_init(void)
{
    int16_t *p = pl_buf;
    int k, i;
    for (k = 0; k < L_N; k++) {
        dl[k].b = p;
        dl[k].n = DL_LEN[k];
        dl[k].i = 0;
        p += DL_LEN[k];
    }
    for (i = 0; i < DL_TOTAL; i++)
        pl_buf[i] = 0;
    pl_bw = pl_damp_l = pl_damp_r = 0.0f;
    lfo_s = 0.0f;
    lfo_c = 1.0f;
}

/* ------------------------------------------------- echo: tape and Echoplex --- */
/* After Discreet Music's chain: an Echoplex (a short, smearing echo, ~160 ms, fed back) and a tape loop
 * (up to a bar, synced to the tempo), each repeat a little darker and thinner, with a little
 * wow. The tape runs at a quarter rate (11 kHz, 16-bit, mono): it loses its highs anyway. Two heads:
 * the first plays the loop's length, the second a part of it (3/4 at first). With Motion the echo
 * evolves: each head wanders across the field, the feedback leans now on one head, now on the other
 * (the repeats fall in changing patterns, left and right), and now and then the second head slides to
 * another part of the loop, as a head moved by hand (the repeats bend a little in pitch on the way).
 * The Echoplex has a second tap, for the right. */
#define TAPE_N 21800                             /* 2.0 s at 11.025 kHz: a bar at 122 BPM, the longest echo */
#define TAPE_SR 11025.0f
static int16_t tape[TAPE_N] EN_POOL;
static int tape_w, tape_ph;
static float tape_acc, tape_lp, tape_hp, tape_p1, tape_p2, tape_c1, tape_c2;
static const float HEAD2[5] = {0.75f, 0.6667f, 0.625f, 0.5f, 0.375f};   /* the second head's parts */
static float head2 = 0.75f, head2_t = 0.75f, head2_v;   /* its place (of the loop), target, speed */
static float fb_lean;                            /* 0..1: how much of the feedback is the second head's */
static float hg[4] = {1.0f, 0.0f, 0.0f, 1.0f};   /* the heads' pan gains: 1 left, 1 right, 2 left, 2 right */
static uint32_t head_left;                       /* samples until the second head may move */
#define PLEX_N 7100                              /* 160 ms at 44.1 kHz */
#define PLEX_TAP 2700                            /* the right's tap: ~100 ms */
static int16_t plex[PLEX_N];
static int plex_w;
static float plex_lp, plex_lp2;

static inline float tape_read(float d)           /* d quarter-rate samples ago */
{
    int k = (int)d, i0, i1;
    float f = d - (float)k, a, c;
    i0 = tape_w - k;
    i1 = i0 - 1;
    if (i0 < 0)
        i0 += TAPE_N;
    if (i1 < 0)
        i1 += TAPE_N;
    a = (float)tape[i0];
    c = (float)tape[i1];
    return (a + (c - a) * f) * (1.0f / 12000.0f);
}
static inline int16_t s16(float x)
{
    x *= 12000.0f;
    return (int16_t)(x > 32767.0f ? 32767.0f : x < -32767.0f ? -32767.0f : x);
}

static void echo_time(void)
{
    int i = par[P_ETIME];
    float beat, t;
    if (par[P_TEMPO] <= 0)
        return;                                  /* not yet (en_init applies in order) */
    beat = 60.0f / (float)par[P_TEMPO];
    t = ETIME_BEATS[i] * beat;
    while (t * TAPE_SR > (float)(TAPE_N - 8) && i > 0)
        t = ETIME_BEATS[--i] * beat;             /* too long for the tape: the next shorter */
    if (t * TAPE_SR > (float)(TAPE_N - 8))
        t = (float)(TAPE_N - 8) / TAPE_SR;
    echo_len_t = t * TAPE_SR;
    if (echo_len <= 0.0f)
        echo_len = echo_len_t;
}

/* once a chunk: where the heads sit in the field, how the feedback leans, the second head's slide */
static void heads_step(uint32_t n)
{
    float p, want, vmax;
    int i;
    for (i = 0; i < 2; i++) {
        p = fm_clampf((i ? 0.7f : -0.7f) + 0.9f * motion * mod[6 + i].v, -1.0f, 1.0f);
        p = (p + 1.0f) * (FM_PI / 4.0f);
        hg[2 * i] = fm_cosf(p);
        hg[2 * i + 1] = fm_sinf(p);
    }
    fb_lean = 0.25f * motion * (1.0f + mod[8].v);
    if (head_left <= n) {
        head_left = (uint32_t)((20.0f + 40.0f * frand()) * EN_SR);
        if (en_playing && !en_frozen && frand() < motion)
            head2_t = HEAD2[(int)(frand() * 4.999f)];
    } else {
        head_left -= n;
    }
    /* its speed (a part of the loop per tape sample): at most a bend of ~14 cents, easing in and out */
    vmax = 0.008f / fm_maxf(echo_len, 100.0f);
    want = fm_clampf((head2_t - head2) * (1.0f / (2.0f * TAPE_SR)), -vmax, vmax);
    head2_v += (want - head2_v) * fm_minf((float)n * (1.0f / EN_SR), 1.0f);
}

/* one sample of both: the input (a mono send) to the tape's heads (el, er) and the Echoplex (xl, xr) */
static inline void echoes(float in, float *el, float *er, float *xl, float *xr)
{
    float y = (float)plex[plex_w] * (1.0f / 12000.0f);         /* the Echoplex: 160 ms, fed back, darker */
    int t = plex_w - PLEX_TAP;
    plex_lp += 0.35f * (y - plex_lp);
    plex_lp2 += 0.35f * ((float)plex[t < 0 ? t + PLEX_N : t] * (1.0f / 12000.0f) - plex_lp2);
    plex[plex_w] = s16(in + 0.55f * plex_lp);
    if (++plex_w >= PLEX_N)
        plex_w = 0;
    *xl = plex_lp;
    *xr = plex_lp2;
    tape_acc += in + 0.3f * plex_lp;
    if (++tape_ph >= 4) {                        /* the tape, a quarter of the time */
        float d, h1, h2, fb;
        tape_ph = 0;
        echo_len += (echo_len_t - echo_len) * 0.001f;
        head2 += head2_v;
        d = echo_len * (1.0f + 0.003f * motion * mod[5].v);   /* wow */
        if (d > (float)(TAPE_N - 4))
            d = (float)(TAPE_N - 4);
        h1 = tape_read(d);
        h2 = tape_read(d * head2);
        tape_lp += 0.55f * (h1 + fb_lean * (h2 - h1) - tape_lp);   /* each time round: darker, thinner */
        tape_hp += 0.03f * (tape_lp - tape_hp);
        fb = tape_lp - tape_hp;
        if (++tape_w >= TAPE_N)
            tape_w = 0;
        tape[tape_w] = s16(tape_acc * 0.25f + echo_fbx * fb);
        tape_acc = 0.0f;
        tape_p1 = tape_c1;
        tape_p2 = tape_c2;
        tape_c1 = h1;
        tape_c2 = h2;
    }
    {   /* between the tape's samples: a line from the last to the next; then to the field */
        float f = (float)tape_ph * 0.25f;
        float h1 = tape_p1 + (tape_c1 - tape_p1) * f, h2 = tape_p2 + (tape_c2 - tape_p2) * f;
        *el = hg[0] * h1 + hg[2] * h2;
        *er = hg[1] * h1 + hg[3] * h2;
    }
}

/* ------------------------------------------------------------ parameters --- */
static int pulse;
static uint32_t ext_age;

static void dust_set(void);
static void tempo_set(void)
{
    step_len = EN_SR * 60.0f / ((float)par[P_TEMPO] * 4.0f);
    duck_dec = fm_expf(-4.0f / (step_len * 3.0f));   /* the duck: back up in about three sixteenths */
}

static void apply(int p, int v)
{
    const en_param_t *pi = &PARAMS[p];
    if (v < pi->lo)
        v = pi->lo;
    if (v > pi->hi)
        v = pi->hi;
    par[p] = (int16_t)v;
    if (p >= P_LANE && p < P_ECHO) {             /* a drum lane's level, tune or decay */
        int l = (p - P_LANE) / 3, k = (p - P_LANE) % 3;
        if (k == 0)
            lane_g[l] = (float)(v * v) * 0.0001f;
        else if (k == 1)
            lane_tune[l] = (float)v * 0.24f;     /* semitones: an octave either way */
        else
            lane_dec[l] = (float)v * 0.01f;
        return;
    }
    if (p >= P_HS && p <= P_HS_LAST) {           /* a step of the hook written: heard at once */
        if (nsteps && par[P_HK_PAT] == EN_HK_USER)
            hk_grow();
        return;
    }
    if (p >= P_BS && p <= P_BS_LAST) {           /* a step of the bass written: heard at once */
        if (par[P_AC_PAT] == EN_AC_USER && nsteps)
            ac_regrow();
        return;
    }
    switch (p) {
    case P_PAD: pad_vol = (float)(v * v) * 0.0001f; break;
    case P_ACID: acid_vol = (float)(v * v) * 0.0001f; break;
    case P_BASS: bass_vol = (float)(v * v) * 0.0001f; break;
    case P_PULSE: pulse_vol = (float)(v * v) * 0.0001f; break;
    case P_NOISE: noise_vol = (float)(v * v) * 0.0001f; break;
    case P_DETUNE: detune = 0.00144f * fm_exp2f((float)v * 0.0332f); break;   /* 2.5 .. 25 cents */
    case P_NZ_COLOR: nz_crk = v > 0 ? 1.0f - 0.0089f * (float)(v * v) * 0.0001f : 2.0f; break;   /* Crackle: none .. thick */
    case P_NZ_TONE: nz_lp_k = 1.0f - fm_expf(-FM_TWO_PI * 300.0f * fm_exp2f((float)v * 0.06f) * (1.0f / EN_SR)); break;
    case P_NZ_PUMP: nz_hiss = (float)v * 0.01f; break;   /* Hiss (and the rumble under it) */
    case P_BASSOCT:
        if (nsteps)
            bass_to(bass.midi_note % 12);
        break;
    case P_OCT: case P_PAD_OCT:                  /* the pad's voices cross over as for a new key */
        if (nsteps) {
            int i;
            for (i = 0; i < EN_NPAD; i++)       /* a voice's next note: from its register's middle */
                pad[i].target = (float)(55 + 12 * (par[P_PAD_OCT] + par[P_OCT]));
            pad_retarget();
            pad_handoff();
            if (p == P_OCT)
                bass_to(bass.midi_note % 12);
        }
        break;
    case P_DR_RES: reso_k = 1.5f - 0.0138f * (float)v; break;   /* none .. near singing (k 1.5 .. 0.12) */
    case P_PAD_MAN: chop_cut(); break;           /* the record changes hands: silence first */
    case P_AC_LEN:
        if (ac_pos >= v)
            ac_pos = 0;
        en_acid_len = (uint8_t)v;
        break;
    case P_AC_DENS: case P_AC_RANGE: case P_AC_PAT:   /* heard at once: the line made again */
        if (nsteps)
            ac_regrow();
        break;
    case P_HK_PAT:
        if (nsteps)
            hk_grow();
        break;

    case P_PROG: case P_UCH: case P_UCH + 1: change_pending = 1; break;      /* the loop chosen: from the next bar */
    case P_SONG: song_bar = 0; break;            /* the song, from its first slot at the next bar */
    case P_DRIVE: drive_k = 1.0f + 0.04f * (float)v; break;
    case P_SWING: case P_ASWING: swing_set(); break;
    case P_PATTERN:                              /* waits for the bar (now, while stopped) */
        pat_next = v;
        if (!en_playing)
            pat_now = v;
        drum_publish();
        break;
    case P_DRIFT:
        if (drift_total > 0.0f) {                /* keep the progress, at the new pace */
            float frac = drift_left / drift_total;
            drift_total = drift_secs(v) * EN_SR;
            drift_left = frac * drift_total;
        }
        break;
    case P_ECHO: echo_send = (float)(v * v) * 0.0001f; break;
    case P_ETIME: echo_time(); break;
    case P_REVERB: rev_send = (float)(v * v) * 0.0001f; break;
    case P_SIZE:
        pl_decay_t = 0.6f + 0.375f * (float)v * 0.01f;     /* to 0.975: a long hall */
        echo_fb = 0.5f + 0.32f * (float)v * 0.01f;
        break;
    case P_BRIGHT: bright = (float)v; break;
    case P_EVOLVE: evolve = (float)v * 0.01f; break;
    case P_PADTONE:                              /* the voices cross over as they did for a new key */
        if (stabs_were && !pad_stabs()) {        /* out of the stabs: the breaths start over, overlapping */
            int k;
            for (k = 0; k < EN_NPAD; k++) {
                pad[k].t = START_T[k];
                pad_breathe(&pad[k], k);
            }
        }
        stabs_were = (uint8_t)pad_stabs();
        pad_handoff();
        break;
    case P_MOTION: motion = (float)v * 0.01f; break;
    case P_LOFI: case P_GLUE: dust_set(); break;
    case P_STABS: stabs_vol = (float)(v * v) * 0.0001f; break;
    case P_AC_MAN:                               /* the acid off the algorithm: the line's note let go */
        if (v && !acid.play) {
            acid.amp_t = 0.0f;
            acid.gate_left = 0;
        }
        break;
    case P_DR_MAN:                               /* the drone back: to the chord's root */
        if (!v && !bass.play)
            bass_to(chord_pcs[0]);
        break;
    case P_KIT_KICK: KK = &KITS[(unsigned)v < EN_NKIT ? v : 0]; break;   /* the kit: at each drum's next hit */
    case P_KIT_SNARE: KS = &KITS[(unsigned)v < EN_NKIT ? v : 0]; break;
    case P_KIT_PERC: KP = &KITS[(unsigned)v < EN_NKIT ? v : 0]; break;
    case P_KIT_HAT: {
        int k;
        KH = &KITS[(unsigned)v < EN_NKIT ? v : 0];
        for (k = 0; k < 4; k++)
            hat_inc[k] = HAT_INC[k] * KH->h_metal;
        break;
    }    case P_TUNE: tunefac = fm_exp2f((float)v * (1.0f / 1200.0f)); break;
    case P_TEMPO:
        swing_set();
        tempo_set();
        echo_time();
        break;
    case P_ROOT: case P_CHORD: case P_VOICING:   /* the chord again: each voice moves at its next breath */
        if (nsteps) {
            pad_retarget();
            pad_handoff();
            bass_to(chord_pcs[0]);
        }
        break;
    case P_MIDI:
        if (!v)
            en_midi_out(0xB0, 123, 0);
        break;
    default: break;
    }
}

static void pool_set(uint32_t p)
{
    pool = (p | 1u) & 0xFFFu;
    scale_set();
    if (deg >= nsteps)
        deg = 0;
    pad_retarget();
    pad_handoff();
    bass_to(chord_pcs[0]);
}

static void regrow(void)                        /* a new piece: a fresh bass line and hook, the first loop, the home chord */
{
    prog_roll(1);
    hk_grow();
    song_bar = 0;
    deg = 0;
    pad_retarget();
    pad_handoff();
    bass_to(chord_pcs[0]);
    bass.rest = 0;
    ac_regrow();
    ac_pos = 0;
    sec = SEC_GROOVE;
    sec_req = 0;
    drum_publish();
    drift_reset();
    change_pending = 0;
}

static void notes_off(void)
{
    int i;
    for (i = 0; i < 4; i++)
        en_midi_out(0xB0 | (uint32_t)i, 123, 0);
    en_midi_out(0xB9, 123, 0);
    chop_cut();                                 /* the record's slices */
    shk_wait = 0;
    arr_mute = 0;
}

/* KEYS PLAYED ON A VOICE'S PAGE (en_note, from the UI): the pad takes up to four at once, each on one of its
 * voices, which breathes again when let go; the drone and the acid take the last key held (the drone
 * two octaves down, the acid one; a second key while one is held slides to it), the drone's root and the
 * acid's line waiting meanwhile. The voice's octaves and the song's move them, as the generative notes. */
static uint8_t held[3][8], nheld[3];
static uint32_t play_seq;
static int fold_note(int n, int lo, int hi)
{
    while (n < lo)
        n += 12;
    while (n > hi)
        n -= 12;
    return n;
}
static void pad_play(int key, int on)
{
    int i, best = -1;
    float bv = 1e9f;
    if (!on) {
        for (i = 0; i < EN_NPAD; i++)
            if (pad[i].play == 1 && pad[i].pnote == key) {
                pad[i].play = 2;
                midi(0x80, pad[i].midi_note, 0);
            }
        return;
    }
    for (i = 0; i < EN_NPAD; i++)               /* a free voice, the quietest; else one ringing out; else the oldest */
        if (pad[i].play == 0 && pad[i].amp < bv)
            bv = pad[i].amp, best = i;
    if (best < 0)
        for (i = 0, bv = 1e9f; i < EN_NPAD; i++)
            if (pad[i].play == 2 && pad[i].pamp < bv)
                bv = pad[i].pamp, best = i;
    if (best < 0)
        for (i = 0, bv = 4e9f; i < EN_NPAD; i++)
            if ((float)pad[i].pord < bv)
                bv = (float)pad[i].pord, best = i;
    {
        pad_t *v = &pad[best];
        if (v->midi_note)
            midi(0x80, v->midi_note, 0);
        v->play = 1;
        v->pnote = (uint8_t)key;
        v->pord = ++play_seq;
        v->note = (float)fold_note(key + 12 * (par[P_PAD_OCT] + par[P_OCT]), 24, 108);
        v->pamp = fm_minf(v->amp / 0.8f, 1.0f);
        v->hand = 0;
        v->hf = 1.0f;
        v->voices = (uint8_t)pad_osc();
        smp_strike(&v->smp, PAD_SOUND[pad_snd()].ins, v->note);
        smp_pitch(&v->smp, v->note);
        v->midi_note = (uint8_t)v->note;
        midi(0x90, v->midi_note, 100);
    }
}
static void note_cmd(int voice, int key, int on)
{
    int k, t, legato;
    if (voice == EN_V_DRUMS) {                  /* the pads: a drum struck by hand */
        if (on)
            drum_fire(key % EN_NDRUM, 0.95f);
        return;
    }
    if (voice == EN_V_CHOPS) {                  /* and a slice of the record */
        if (!rec_have())
            return;
        if (on)
            chop_fire(key & 7, 1.0f);
        else
            chop_cut();
        return;
    }
    if (voice < 0 || voice > 2)
        return;
    for (k = 0; k < nheld[voice]; k++)          /* the held keys: this one out of the list, and in at the top */
        if (held[voice][k] == key) {
            for (; k + 1 < nheld[voice]; k++)
                held[voice][k] = held[voice][k + 1];
            nheld[voice]--;
            break;
        }
    legato = nheld[voice] > 0;
    if (on) {
        if (nheld[voice] == 8) {
            for (k = 0; k < 7; k++)
                held[voice][k] = held[voice][k + 1];
            nheld[voice] = 7;
        }
        held[voice][nheld[voice]++] = (uint8_t)key;
    }
    t = nheld[voice] ? held[voice][nheld[voice] - 1] : -1;
    en_held = (uint8_t)(nheld[0] + nheld[1] + nheld[2]);
    if (voice == EN_V_PAD && rec_have()) {      /* the record by hand: eight white keys from a C, its eight slices */
        static const uint8_t WH[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
        if (on)
            chop_fire((WH[key % 12] + 7 * (key / 12)) & 7, 1.0f);
        else {
            pad_play(key, 0);                   /* (a note struck before the record was there, on a synthesized
                                                 * sound: let go of too, or it would ring for ever) */
            if (!nheld[voice])
                chop_cut();
        }
    } else if (voice == EN_V_PAD) {
        pad_play(key, on);
    } else if (voice == EN_V_DRONE) {
        if (t >= 0) {
            int m = fold_note(t - 24 + 12 * (par[P_BASSOCT] + par[P_OCT]), 24, 83);
            if (on && !legato)
                bass.env_up = 1;                /* a new press: the envelope again */
            if (on) {                           /* (and the note struck) */
                bass.note = (float)m;
                smp_strike(&bass.smp, DRONE_SOUND[(unsigned)par[P_DR_INST] < EN_NSOUND ? par[P_DR_INST] : 0].ins, (float)m);
            }
            if (bass.amp < 0.02f)
                bass.note = (float)m;           /* from silence: straight there, no glide */
            if (bass.midi_note != m) {
                midi(0x82, bass.midi_note, 0);
                midi(0x92, (uint32_t)m, 100);
            }
            bass.play = 1;
            bass.target = (float)m;
            bass.midi_note = (uint8_t)m;
        } else if (bass.play) {                 /* let go: back to the chord's root */
            bass.play = 0;
            bass_to((int)bass.gtarget % 12);
        }
    } else if (t >= 0) {                        /* the acid */
        int m = fold_note(t - 12 + 12 * (par[P_AC_OCT] + par[P_OCT]), 28, 96);
        acid.inc_t = mtof((float)m) * (1.0f / EN_SR);
        if (legato && acid.play && acid.amp_t > 0.0f) {
            acid.sliding = 1;                   /* legato: a slide, no new attack */
        } else {
            float dec = 0.06f * fm_exp2f((float)par[P_AC_DEC] * 0.05f);
            acid.inc = acid.inc_t;
            acid_strike((float)m);
            acid.env = 1.0f;
            acid.acc = 0.6f;
            acid.edec = fm_expf(-6.9f * 32.0f / (dec * EN_SR));
            acid.sliding = 0;
        }
        if (acid.note)
            midi(0x83, acid.note, 0);
        midi(0x93, (uint32_t)m, 110);
        acid.note = (uint8_t)m;
        acid.amp_t = 1.0f;
        acid.gate_left = -1;                    /* held while the key is */
        acid.play = 1;
        en_acid_glow = 1.0f;
    } else if (acid.play) {
        acid.play = 0;
        acid.amp_t = 0.0f;
        acid.gate_left = 0;
        acid.sliding = 0;
        if (acid.note)
            midi(0x83, acid.note, 0);
    }
}

static void quiet(void)
{
    int i;
    nheld[0] = nheld[1] = nheld[2] = 0;
    en_held = 0;
    for (i = 0; i < EN_NPAD; i++)
        pad[i].play = 0, pad[i].pamp = 0.0f;
    bass.play = 0;
    acid.play = 0;
    for (i = 0; i < EN_NDRUM; i++)
        drum[i].on = 0, drum[i].wait = 0;
    ac_wait = stab_wait = 0;
    hk_g = 0.0f;
    hk_left = 0;
    for (i = 0; i < EN_NPAD; i++)
        pad[i].amp = 0.0f;
    bass.amp = 0.0f;
    acid.amp = acid.amp_t = 0.0f;
    notes_off();
}

void en_init(void)
{
    int i, l;
    for (i = 0; i <= SN; i++)
        sint[i] = fm_sinf((float)i * (FM_TWO_PI / (float)SN));
    plate_init();
    for (i = 0; i < TAPE_N; i++)
        tape[i] = 0;
    for (i = 0; i < PLEX_N; i++)
        plex[i] = 0;
    tape_w = plex_w = tape_ph = 0;
    head2 = head2_t = 0.75f;
    head2_v = 0.0f;
    echo_len = 0.0f;
    q_r = q_w = 0;
    for (i = 0; i < NMOD; i++) {
        mod[i].v = mod[i].tgt = 0.0f;
        mod[i].left = 0;
    }
    for (i = 0; i < EN_NPAD; i++) {
        pad[i].note = pad[i].target = (float)(50 + 7 * i);
        pad[i].pan = PAD_PAN[i];
        pad[i].amp = 0.0f;
        pad[i].play = 0;
        pad[i].ph[0] = 0.0f;
        pad[i].ph[1] = 0.37f;
        pad[i].vib = 0.3f * (float)i;
        pad[i].midi_note = 0;
        pad[i].hf = 1.0f;
        pad[i].hand = 0;
        pad[i].fa = 0.4f;
        pad[i].fh = 0.15f;
        pad[i].fr = 0.35f;
    }
    for (i = 0; i < EN_NPAT; i++)               /* the factory patterns (the app loads the player's after) */
        for (l = 0; l < EN_NLANE; l++)
            en_pats[i][l] = EN_PIECE_PATS[0][i][l];
    arcm = 0.0f;
    pad_gain = 0.0f;
    for (i = 0; i < P_NPARAMS; i++)
        apply(i, PARAMS[i].def);
    pool_set(EN_MODE_POOL[par[P_MODE]]);
    for (i = 0; i < EN_NPAD; i++)
        pad[i].note = pad[i].target;
    bass.note = bass.target;
    ac_regrow();
    hk_grow();
    song_bar = 0;
    ac_pos = 0;
    sec = SEC_GROOVE;
    sec_req = 0;
    pat_now = pat_next = 0;
    drum_publish();
    drift_reset();
    pl_decay = pl_decay_t;
}

/* ------------------------------------------------------------ transport --- */
static void clock_pulse(void)
{
    if (pulse == 0)
        tick();
    if (!en_ext)
        midi(0xF8, 0, 0);
    if (++pulse >= 6)
        pulse = 0;
}

static void play_start(int from_top)
{
    int i;
    if (from_top) {
        pulse = 0;
        sixteenth = 0;
        bars = 0;
        ac_pos = 0;
        pat_now = pat_next;
        pad_lfo.ph = drone_lfo.ph = 0.0f;
    }
    pulse_left = 0.0f;
    en_playing = 1;
    pad_gate = 1.0f;
    for (i = 0; i < EN_NPAD; i++)               /* from silence: the breaths start over, overlapping */
        if (pad[i].amp < 1e-4f) {
            pad[i].t = START_T[i];
            pad[i].midi_note = 0;
            pad_breathe(&pad[i], i);
        }
    if (bass.amp < 1e-4f)
        bass.note = bass.target;
    if (from_top)
        song_bar = 0;
    hk_g = 0.0f;
    hk_left = 0;
    if (!en_ext)
        midi(from_top ? 0xFA : 0xFB, 0, 0);
}

static void play_stop(void)
{
    waits_clear();                              /* a swung hit still waiting stays unplayed */
    en_playing = 0;
    pad_gate = 0.0f;
    acid.amp_t = 0.0f;
    acid.gate_left = 0;
    hk_g = 0.0f;
    hk_left = 0;
    if (!en_ext)
        midi(0xFC, 0, 0);
    notes_off();
}

/* --------------------------------------------------------- performance FX --- */
/* Held effects (en_fx). The master is recorded, always, into a ring of 0.95 s (22.05 kHz, stereo:
 * a half note at 126 BPM; the pool holds no more beside the reverb, the tape and the screen's canvas), which three of them play back instead of the live mix while the engine
 * runs on underneath, in time:
 *   beat repeat   from the next sixteenth, the last 1/2 .. 1/32 note looped (the shortest held wins;
 *                 the ring stops recording while it loops);
 *   reverse       the ring played backwards from now (stopped recording);
 *   tape stop     the live mix slowing to a stop over a beat (still recording, read behind).
 * The rest shape the live mix: mute and solo for six tracks (5 ms ramps), a low-pass and a high-pass
 * closing in over half a second, a trance gate on the synths (1/16, 1/8), an echo throw (everything
 * into the tape echo, its feedback up), a crusher (5.5 kHz, 5 bits), and a drum fill (the pulse's). */
#define RB_N 21000
static int16_t rb[RB_N * 2] EN_POOL;
static uint32_t rb_w;                            /* frames written (they wrap: an index is taken mod RB_N) */
static uint8_t rb_odd;
static float rb_hl, rb_hr;                       /* the first sample of each pair, waiting for the second */
static uint32_t fx_req, fx_on;
enum { BM_LIVE, BM_RPT, BM_REV, BM_STOP, BM_SCR };
static int bmode, brate = -1;                    /* the ring's mode; the repeat's rate (FX_RPT2 ..) */
static uint32_t bm_start;                        /* the frame the reading counts from */
static float bm_off, bm_len, bm_speed, bm_mix, bm_tgt;   /* samples from bm_start; the slice; 0 live .. 1 ring */
static float bm_dec;                             /* the tape stop: its slowing, a sample */
static float trk_g[EN_NTRACK] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f}, trk_g1[EN_NTRACK] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
static float tg_inv = 1.0f / 256.0f;             /* 1 / the chunk: the tracks' gains ramp across it */
#define TG(t, j) (trk_g[t] + (trk_g1[t] - trk_g[t]) * (float)(j) * tg_inv)
enum { TR_KICK, TR_HATS, TR_SNARE, TR_DRONE, TR_ACID, TR_PAD };   /* TR_SNARE: snare, clap, perc; TR_PAD: pad, noise */
static float lp_amt, hp_amt, lp_s[4], hp_s[4], lp_c[4], hp_c[4], throw_amt, crush_amt, crush_l, crush_r, gate_g = 1.0f;
static int crush_n;
static const float RPT_BEATS[6] = {2.0f, 1.0f, 2.0f / 3.0f, 0.5f, 0.25f, 0.125f};
const char *const EN_FX_NAME[EN_NFX] = {
    "Rpt 1/2", "Rpt 1/4", "Rpt 1/6", "Rpt 1/8", "Rpt 1/16", "Rpt 1/32", "Reverse", "Tape stop",
    "Mute kick", "Mute hats", "Mute snare", "Mute hook", "Mute bass", "Mute keys", "Low-pass", "High-pass",
    "Scratch", "Cuts", "Echo throw", "Crush", "Fill",
    "Solo kick", "Solo hats", "Solo snare", "Solo hook", "Solo bass", "Solo keys"};

static void rpt_engage(int r)                   /* the slice that just ended, looped from its start */
{
    float len = RPT_BEATS[r] * 4.0f * step_len;
    while (len > (float)(RB_N - 8) * 2.0f && r < 5)   /* too long for the ring: the next shorter, in time */
        len = RPT_BEATS[++r] * 4.0f * step_len;
    if (len > (float)(RB_N - 8) * 2.0f)
        len = (float)(RB_N - 8) * 2.0f;
    bmode = BM_RPT;
    brate = r;
    bm_len = len;
    bm_start = rb_w - (uint32_t)(len * 0.5f + 0.5f);
    bm_off = 0.0f;
    bm_tgt = 1.0f;
}

static inline void rb_read(float off, float *l, float *r)   /* off samples (44.1 kHz) after bm_start */
{
    float f = off * 0.5f, t;
    uint32_t k = (uint32_t)f, i0, i1;
    t = f - (float)k;
    i0 = (bm_start + k) % RB_N;
    i1 = (i0 + 1u) % RB_N;
    *l = ((float)rb[2 * i0] + ((float)rb[2 * i1] - (float)rb[2 * i0]) * t) * (1.0f / 12000.0f);
    *r = ((float)rb[2 * i0 + 1] + ((float)rb[2 * i1 + 1] - (float)rb[2 * i0 + 1]) * t) * (1.0f / 12000.0f);
}

static inline void rb_write(float l, float r)
{
    if (!rb_odd) {
        rb_hl = l;
        rb_hr = r;
        rb_odd = 1;
        return;
    }
    rb_odd = 0;
    {
        uint32_t i = rb_w % RB_N;
        rb[2 * i] = s16(0.5f * (rb_hl + l));
        rb[2 * i + 1] = s16(0.5f * (rb_hr + r));
        rb_w++;
    }
}

static void fx_control(uint32_t n)              /* once a chunk: what the held effects ask for */
{
    uint32_t m = fx_req | arr_mute | (par[P_SONG] && !sg_none ? (uint32_t)(par[P_SGM + sg_slot] & 63) << FX_MUTE0 : 0u),
             solo = m >> FX_SOLO0 & 63u;
    float dt = (float)n * (1.0f / EN_SR);
    side_env *= fm_exp2f(-dt * (1.0f / 0.11f));  /* the sidechain: down at the kick, back within a beat */
    side_duck = 1.0f - fm_minf((float)par[P_SIDE] * 0.0085f, 0.85f) * side_env;
    int t, want = -1;
    fx_on = m;
    for (t = 0; t < EN_NTRACK; t++) {           /* mute and solo: 5 ms ramps */
        float tgt = (!(m >> (FX_MUTE0 + t) & 1u) && (!solo || (solo >> t & 1u))) ? 1.0f : 0.0f, d = (float)n * (1.0f / 220.0f);
        trk_g[t] = trk_g1[t];
        trk_g1[t] = trk_g[t] + fm_clampf(tgt - trk_g[t], -d, d);
    }
    tg_inv = 1.0f / (float)n;
    lp_amt = fm_clampf(lp_amt + (m >> FX_LP & 1u ? dt * 2.0f : -dt * 3.5f), 0.0f, 1.0f);   /* in 0.5 s, out in 0.3 */
    hp_amt = fm_clampf(hp_amt + (m >> FX_HP & 1u ? dt * 2.0f : -dt * 6.0f), 0.0f, 1.0f);
    throw_amt = fm_clampf(throw_amt + (m >> FX_THROW & 1u ? dt * 60.0f : -dt * 60.0f), 0.0f, 1.0f);
    crush_amt = fm_clampf(crush_amt + (m >> FX_CRUSH & 1u ? dt * 100.0f : -dt * 100.0f), 0.0f, 1.0f);
    echo_fbx = echo_fb + (0.86f - echo_fb) * throw_amt;
    if (fill_hold != (uint8_t)(m >> FX_FILL & 1u)) {
        fill_hold = (uint8_t)(m >> FX_FILL & 1u);
        drum_publish();
    }
    if (lp_amt > 0.0f)                          /* 16 kHz down to ~250 Hz */
        svf_coefs(lp_c, 16000.0f * fm_exp2f(-6.0f * lp_amt), 0.5f);   /* a DJ mixer's: a little resonant */
    if (hp_amt > 0.0f)                          /* 20 Hz up to ~1.6 kHz */
        svf_coefs(hp_c, 20.0f * fm_exp2f(6.3f * hp_amt), 0.8f);
    for (t = 0; t < 4; t++) {
        lp_s[t] = fm_flush(lp_s[t]);
        hp_s[t] = fm_flush(hp_s[t]);
    }
    for (t = FX_RPT32; t >= FX_RPT2; t--)       /* the ring: the shortest repeat held */
        if (m >> t & 1u) {
            want = t;
            break;
        }
    if (m >> FX_SCRATCH & 1u) {                 /* the scratch: the last beat and a bit, under the hand */
        rpt_arm = 0;
        if (bmode != BM_SCR || bm_tgt < 1.0f) {
            bmode = BM_SCR;
            bm_len = fm_minf(2.4f * step_len, (float)(RB_N - 8) * 2.0f);
            bm_start = rb_w - (uint32_t)(bm_len * 0.5f) - 2u;
            bm_off = 0.0f;                       /* the hand's place in its stroke, in turns */
            bm_tgt = 1.0f;
        }
    } else if (m >> FX_STOP & 1u) {
        rpt_arm = 0;
        if (bmode != BM_STOP || bm_tgt < 1.0f) {
            /* the tape runs down to land on a line: the bar's if it is within two beats, else the half bar's
             * (never in less than half a sixteenth), so letting go on that line is a turnaround */
            const int at = (int)((sixteenth - 1u) & 15u);
            float t = (float)((at < 8 ? 8 : 16) - at) * step_len - (float)step_t;
            if (!en_playing || en_ext)
                t = 4.0f * step_len;
            bmode = BM_STOP;
            bm_start = rb_w - 2u;
            bm_off = 0.0f;
            bm_speed = 1.0f;
            bm_dec = 1.0f / fm_maxf(t, 0.5f * step_len);
            bm_tgt = 1.0f;
        }
    } else if (m >> FX_REV & 1u) {
        rpt_arm = 0;
        if (bmode != BM_REV || bm_tgt < 1.0f) {
            bmode = BM_REV;
            bm_len = (float)(RB_N - 8) * 2.0f;
            bm_start = rb_w - (RB_N - 8);
            bm_off = bm_len - 1.0f;
            bm_tgt = 1.0f;
        }
    } else if (want >= 0) {
        if (bmode != BM_RPT || brate != want || bm_tgt < 1.0f) {
            if (!en_playing || en_ext)
                rpt_engage(want);               /* no grid to wait for */
            else
                rpt_arm = (uint8_t)(want + 1);
        }
    } else {
        rpt_arm = 0;
        bm_tgt = 0.0f;                          /* back to the live mix (the ring fades out) */
    }
}

static inline void fx_master(float *pl, float *pr)   /* one sample of the master, before the gain */
{
    float l = *pl, r = *pr;
    if (bmode == BM_LIVE || bmode == BM_STOP)
        rb_write(l, r);
    if (bmode != BM_LIVE) {
        float bl = 0.0f, br = 0.0f, w = 1.0f;
        if (bmode == BM_RPT) {
            rb_read(bm_off, &bl, &br);
            w = fm_minf(fm_minf(bm_off, bm_len - bm_off) * (1.0f / 64.0f), 1.0f);   /* 1.5 ms edges */
            if ((bm_off += 1.0f) >= bm_len)
                bm_off -= bm_len;
        } else if (bmode == BM_REV) {
            rb_read(bm_off, &bl, &br);
            w = fm_minf(fm_minf(bm_off, bm_len - bm_off) * (1.0f / 64.0f), 1.0f);
            if ((bm_off -= 1.0f) < 0.0f)
                bm_off += bm_len;
        } else if (bmode == BM_SCR) {           /* the scratch: back over the slice and forward again, a stroke
                                                 * each way an eighth note; silent where the hand turns */
            const float c = sine(bm_off + 0.25f), sn = sine(bm_off);
            rb_read(fm_clampf(bm_len * (0.5f + 0.5f * c), 0.0f, bm_len - 2.0f), &bl, &br);
            w = fm_minf(3.0f * fm_fabsf(sn), 1.0f);
            if ((bm_off += 1.0f / (4.0f * step_len)) >= 1.0f)
                bm_off -= 1.0f;
        } else if (bm_speed > 0.0f) {          /* the tape slowing to a stop */
            rb_read(bm_off, &bl, &br);
            w = fm_minf(bm_speed * 3.0f, 1.0f);
            bm_off += bm_speed;
            bm_speed -= bm_dec;
        } else {
            w = 0.0f;
        }
        bm_mix += (bm_tgt - bm_mix) * 0.02f;    /* ~1 ms */
        l += (bl * w - l) * bm_mix;
        r += (br * w - r) * bm_mix;
        if (bm_tgt <= 0.0f && bm_mix < 0.0005f) {
            bm_mix = 0.0f;
            bmode = BM_LIVE;
            brate = -1;
        }
    }
    if (lp_amt > 0.0f) {
        l = svf_lp(l, lp_c, &lp_s[0]);
        r = svf_lp(r, lp_c, &lp_s[2]);
    }
    if (hp_amt > 0.0f) {                        /* the high-pass: what the low-pass leaves out */
        l -= svf_lp(l, hp_c, &hp_s[0]);
        r -= svf_lp(r, hp_c, &hp_s[2]);
    }
    if (crush_amt > 0.0f) {
        if (++crush_n >= 8) {                   /* 5.5 kHz, 5 bits */
            crush_n = 0;
            crush_l = (float)(int32_t)(l * 16.0f + (l < 0.0f ? -0.5f : 0.5f)) * (1.0f / 16.0f);
            crush_r = (float)(int32_t)(r * 16.0f + (r < 0.0f ? -0.5f : 0.5f)) * (1.0f / 16.0f);
        }
        l += (crush_l - l) * crush_amt;
        r += (crush_r - r) * crush_amt;
    }
    *pl = l;
    *pr = r;
}

static void drain(void)
{
    while (q_r != q_w) {
        uint32_t c = q[q_r % QN];
        int a = (int)(c >> 16 & 0xFFu), b = (int)(int16_t)(c & 0xFFFFu);
        BARRIER();
        q_r++;
        switch (c >> 24) {
        case C_SET:
            if (a < P_NPARAMS)
                apply(a, b);
            break;
        case C_POOL: pool_set((uint32_t)b & 0xFFFu); break;
        case C_PLAY:
            if (a && !en_playing)
                play_start(1);
            else if (!a && en_playing)
                play_stop();
            break;
        case C_NEXT:
            if (en_playing)
                change_pending = 1;
            else
                chord_change();
            break;
        case C_FREEZE: en_frozen = (uint8_t)(a != 0); break;
        case C_SEED:
            rng ^= (uint32_t)(b & 0xFFFF) * 2654435761u;
            if (!rng)
                rng = 1u;
            break;
        case C_CLOCK:
            en_ext = 1;
            ext_age = 0;
            if (a == EN_CLK_TICK) {
                if (en_playing)
                    clock_pulse();
            } else if (a == EN_CLK_START) {
                play_start(1);
            } else if (a == EN_CLK_CONTINUE) {
                if (!en_playing)
                    play_start(0);
            } else if (en_playing) {
                play_stop();
            }
            break;
        case C_PANIC: quiet(); break;
        case C_MUTE: muted = (uint8_t)(a != 0); break;
        case C_HUSH: hush = (uint8_t)(a != 0); break;
        case C_NOTE: note_cmd(a, b & 0x7F, b >> 8); break;
        case C_REGROW: regrow(); break;
        case C_SECTION:
            if (a == EN_CMD_BREAK && sec != SEC_GROOVE && sec != SEC_BUILD)
                break;                          /* already down */
            sec_req = a + 1;
            en_sec_req = (uint8_t)sec_req;
            if (!en_playing) {                  /* resting: now */
                section_cmd(a);
                sec_req = 0;
                drum_publish();
            }
            break;
        case C_FX:
            fx_req = a ? (fx_req & 0xFFFFu) | (uint32_t)(b & 0xFFFF) << 16 : (fx_req & 0xFFFF0000u) | (uint32_t)(b & 0xFFFF);
            break;
        }
    }
}

/* --------------------------------------------------------------- render --- */
#define BLK 256
static float mixl[BLK], mixr[BLK], rsend[BLK], esend[BLK];

/* the pad's bus: a 12 dB low-pass, darker than it sounds on paper (Brian Eno darkened everything: the
 * Synthi's filter below half, then tape). No chorus: a modulated delay against pure tones beats (on
 * the FM-1's speaker above all), and that read as pulsing. The width comes from the voices' places,
 * the echo's two heads and the plate. */
static float padl[BLK], padr[BLK];
static float plp[4];

static void pad_bus(uint32_t n)
{
    const float fc = fm_clampf(700.0f * PAD_SOUND[pad_snd()].fc * fm_exp2f(bright * 0.03f + 0.6f * arcm + 1.5f * pad_filt +
                                                         3.0f * (float)par[P_LK_SNARE] * 0.01f * lk_snare +
                                                         (pad_stabs() ? 1.5f * fm_minf(stab_env, 1.0f) - 0.7f : 0.0f)),   /* a chop: struck bright, ringing dark */
                               200.0f, 12000.0f);
    const float c = 1.0f - fm_expf(-FM_TWO_PI * fc * (1.0f / EN_SR));
    uint32_t j;
    for (j = 0; j < n; j++) {
        float l, r;
        plp[0] += c * (padl[j] - plp[0]);
        plp[1] += c * (plp[0] - plp[1]);
        plp[2] += c * (padr[j] - plp[2]);
        plp[3] += c * (plp[2] - plp[3]);
        l = plp[1] * TG(TR_PAD, j);
        r = plp[3] * TG(TR_PAD, j);
        mixl[j] += l * 0.8f;
        mixr[j] += r * 0.8f;
        rsend[j] += (l + r) * 0.6f;
        esend[j] += (l + r) * 0.2f;
    }
    for (j = 0; j < 4; j++)
        plp[j] = fm_flush(plp[j]);
}

static void render_pad(uint32_t n)
{
    int i;
    float lvl = 0.0f;
    uint32_t j0;
    for (j0 = 0; j0 < n; j0++)
        padl[j0] = padr[j0] = 0.0f;
    const float g = side_duck * pad_vol * 0.5f * pad_lvl * (1.0f + 0.9f * fm_maxf(brk, 0.0f)) * PAD_SOUND[pad_snd()].g *   /* the pad rises in a breakdown */
                    (1.0f + 0.35f * (float)par[P_LK_SNARE] * 0.01f * lk_snare);                  /* and swells with the links */
    uint32_t nb = (n + 31u) >> 5;
    pad_gain += (pad_gate - pad_gain) * fm_minf((float)n / ((pad_gate > 0.0f ? 2.0f : 5.0f) * EN_SR), 1.0f);
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        float p0 = v->ph[0], p1 = v->ph[1], amp = v->amp, s0 = v->ic[0], s1 = v->ic[1], s2 = v->ic[2], s3 = v->ic[3],
              gl, gr, pn, tgt = 0.0f, idx = 0.0f, se = stab_env, ar = 0.01f, brv = 0.0f;
        uint32_t j;
        if (amp < 1e-5f && pad_gain < 1e-4f && !v->play) {
            v->amp = 0.0f;
            continue;
        }
        pn = fm_clampf(v->pan + 0.35f * motion * mod[(i + 3) % NMOD_PAD].v + pad_pan * (i & 1 ? 1.0f : -1.0f), -1.0f, 1.0f);
        gl = fm_cosf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        gr = fm_sinf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        for (j = 0; j < n; j++) {
            float x, v1, v2, v3, b1, l1, b2;
            if (!(j & 31u)) {
                float br;
                pad_coefs(v, i);
                ar = 0.01f;
                if (v->play) {                   /* played from the keys */
                    br = v->pamp;
                    tgt = br * 0.8f;
                } else if (par[P_PAD_MAN]) {     /* off the algorithm: quiet (fading, not cut) */
                    br = 0.0f;
                    tgt = 0.0f;
                    ar = 0.0004f;
                } else if (pad_stabs()) {        /* a stab: the shared envelope */
                    br = se;
                    se *= stab_k;
                    if (stab_k > 1.0f && se > 0.8f)   /* a reverse: rising into the next chop */
                        se = 0.8f;
                    tgt = br * 0.85f * pad_gain;
                } else {
                    br = breath(v, v->t);
                    tgt = br * v->peak * pad_gain * v->hf;
                }
                /* the Rhodes blooms: more overtones as the breath swells (index in turns) */
                idx = (0.04f + 0.1f * bright * 0.01f + 0.1f * br) * (1.0f + 0.4f * arcm);
                brv = fm_minf(br, 1.0f);
            }
            amp += (tgt - amp) * ar;
            switch (v->voices) {
            case PO_SMP:                         /* the instrument's note, as it was recorded */
                x = smp_read(&v->smp) * 1.5f;
                break;
            case PO_RHODES: {                    /* FM, the modulator at the carrier's pitch: a Rhodes */
                float m = sine(p0) * idx;
                x = (sine(p0 + m + 1.0f) + 0.12f * sine(2.0f * p0)) * 1.2f;   /* one carrier: no beating */
                break;
            }
            case PO_STRINGS:                     /* two saws, detuned (Detune) */
                x = 0.62f * (blep_saw(p0, v->inc[0]) + blep_saw(p1, v->inc[1]));
                break;
            case PO_GLASS: {                     /* FM at 3.5: a bell, glassy, brighter as it swells */
                float m = sine(p1) * (0.25f + 4.0f * idx);
                x = (sine_any(p0 + m) + 0.25f * sine(2.0f * p0)) * 1.1f;
                break;
            }
            case PO_ORGAN:                       /* drawbars: 8', 4', 2 2/3', 2' */
                x = (0.62f * sine(p0) + 0.38f * sine(2.0f * p0) + 0.26f * sine(3.0f * p0) + 0.16f * sine(4.0f * p0) +
                     0.2f * sine(p1)) * 1.05f;
                break;
            case PO_WARM:                        /* two triangles, detuned, and a sine: soft and round */
                x = ((p0 < 0.5f ? 4.0f * p0 - 1.0f : 3.0f - 4.0f * p0) + (p1 < 0.5f ? 4.0f * p1 - 1.0f : 3.0f - 4.0f * p1)) *
                    0.7f + 0.5f * sine(p0);
                break;
            case PO_SUPER: {                     /* two saws detuned and one an octave up: a supersaw */
                float p2 = 2.0f * p0;
                p2 -= (float)(int)p2;
                x = 0.5f * (blep_saw(p0, v->inc[0]) + blep_saw(p1, v->inc[1])) + 0.3f * blep_saw(p2, 2.0f * v->inc[0]);
                break;
            }
            case PO_PWM: {                       /* a saw less another, detuned: a pulse whose width drifts */
                float q = p1 + 0.5f;
                if (q >= 1.0f)
                    q -= 1.0f;
                x = 0.55f * (blep_saw(p0, v->inc[0]) - blep_saw(q, v->inc[1])) + 0.3f * sine(p0);
                break;
            }
            case PO_HOLLOW:                      /* odd harmonics: hollow, as a clarinet */
                x = (sine(p0) + 0.33f * sine(3.0f * p0) + 0.2f * sine(5.0f * p0) + 0.14f * sine(7.0f * p0)) * 1.15f;
                break;
            case PO_PIANO: {                     /* two strings a few cents apart, FM from the octave: bright as the
                                                  * hammer lands, round as it rings */
                const float m = sine(2.0f * p0) * (0.03f + 0.3f * brv * brv);
                x = (sine_any(p0 + m) + 0.5f * sine_any(p1 + 0.6f * m)) * 0.95f;
                break;
            }
            case PO_VIBES:                       /* a bar: its note and, as it is struck, two octaves up; the tremolo */
                x = (sine(p0) + 0.35f * brv * sine(4.0f * p0)) * (0.85f + 0.25f * sine(v->vib)) * 1.25f;
                break;
            case PO_GUITAR:                      /* a plucked string: overtones that go as it rings */
                x = (sine(p0) + (0.2f + 0.8f * brv) * (0.55f * sine(2.0f * p0) + 0.3f * sine(3.0f * p0) + 0.16f * sine(5.0f * p0))) * 0.95f;
                break;
            case PO_SINE:                        /* a sine and a little of its octave */
                x = (sine(p0) + 0.18f * sine(2.0f * p0)) * 1.3f;
                break;
            default:                             /* Voices: as Discreet Music's Synthi, through two formants */
                x = (p0 < 0.5f ? 4.0f * p0 - 1.0f : 3.0f - 4.0f * p0) * 1.4f + 0.45f * blep_saw(p0, v->inc[0]) + 0.6f * sine(p0);
                v3 = x - s1;                     /* the first formant: TPT SVF (Zavalishin), bp and lp */
                v1 = v->c1[0] * s0 + v->c1[1] * v3;
                v2 = s1 + v->c1[1] * s0 + v->c1[2] * v3;
                s0 = 2.0f * v1 - s0;
                s1 = 2.0f * v2 - s1;
                b1 = v1 * v->c1[3];
                l1 = v2;
                v3 = x - s3;                     /* the second */
                v1 = v->c2[0] * s2 + v->c2[1] * v3;
                v2 = s3 + v->c2[1] * s2 + v->c2[2] * v3;
                s2 = 2.0f * v1 - s2;
                s3 = 2.0f * v2 - s3;
                b2 = v1 * v->c2[3];
                x = b1 + 0.5f * b2 + 0.45f * l1;
                break;
            }
            p0 += v->inc[0];
            if (p0 >= 1.0f)
                p0 -= 1.0f;
            p1 += v->voices == PO_GLASS ? v->inc[0] * 3.5f : v->inc[1];
            if (p1 >= 1.0f)
                p1 -= (float)(int)p1;
            x *= amp;
            padl[j] += x * gl;                   /* to the pad's bus: smoothed below */
            padr[j] += x * gr;
        }
        v->ic[0] = fm_flush(s0);
        v->ic[1] = fm_flush(s1);
        v->ic[2] = fm_flush(s2);
        v->ic[3] = fm_flush(s3);
        v->amp = amp;
        v->ph[0] = p0;
        v->ph[1] = p1;
        en_pad_note[i] = (uint8_t)v->note;
        en_pad_amp[i] = amp;
        lvl = fm_maxf(lvl, amp);
    }
    en_pad_level = lvl;
    while (nb--)
        stab_env *= stab_k;
    if (stab_k > 1.0f && stab_env > 0.8f)
        stab_env = 0.8f;
    stab_env = fm_flush(stab_env);
    pad_bus(n);
}

#ifndef REC_BASS
#define REC_BASS 7.0f
#endif
#ifndef CH_G
#define CH_G 2.0f
#endif
static void render_chop(uint32_t n)             /* the record's slices: read slowed, the lows off (the bass has them);
                                                 * the right side a little behind the left and the two swaying against
                                                 * each other (an electric piano's tremolo): wide, and not still */
{
    static float hp[2], l1[2], l2[2], open = 1.0f, tph, ch_meter, lb;
    const float lowg = par[P_AC_WAVE] == 1 ? side_duck * acid_vol * REC_BASS : 0.0f;
    const float cb = 1.0f - fm_expf(-FM_TWO_PI * 60.0f * fm_exp2f((float)par[P_AC_CUT] * 0.035f) * (1.0f / EN_SR));
    static float lb2;
    const float g = side_duck * pad_vol * 0.5f * pad_lvl * (1.0f + 0.9f * fm_maxf(brk, 0.0f)) * CH_G,
                inc = rec_inc * (1.0f + 0.0578f * (wow_st + rec_detune)), end = (float)rec_len - 2.0f, lag = 620.0f * rec_inc;   /* ~14 ms */
    float fc, c, tl, tr;
    uint32_t j;
    int k;
    if (!rec_have() || (chv[0].g < 1e-4f && chv[1].g < 1e-4f && chv[0].gt <= 0.0f && chv[1].gt <= 0.0f && fm_fabsf(l2[0]) < 1e-5f &&
                        fm_fabsf(l2[1]) < 1e-5f)) {
        ch_meter = fm_maxf(ch_meter - (float)n * (1.0f / (0.8f * EN_SR)), 0.0f);
        en_pad_level = fm_maxf(en_pad_level, ch_meter);
        return;
    }
    open += (intro_open - open) * 0.02f;
    fc = fm_clampf(700.0f * PAD_SOUND[pad_snd()].fc * fm_exp2f(bright * 0.03f + 0.6f * arcm + 1.5f * pad_filt) * open * open, 180.0f, 9000.0f);
    c = 1.0f - fm_expf(-FM_TWO_PI * fc * (1.0f / EN_SR));
    tph += (float)n * (5.3f / EN_SR);
    if (tph >= 1.0f)
        tph -= 1.0f;
    tl = 1.0f + 0.0026f * (float)par[P_CH_TREM] * sine(tph);
    tr = 2.0f - tl;
    for (j = 0; j < n; j++) {
        float xl = 0.0f, xr = 0.0f, y;
        for (k = 0; k < 2; k++) {
            chv_t *v = &chv[k];
            v->g += (v->gt - v->g) * 0.012f;    /* ~2 ms edges */
            if (v->g > 1e-4f) {
                const uint32_t i = (uint32_t)v->pos;
                const float pr = v->pos - lag;
                if (i + 1u < rec_w) {           /* (not yet recorded: silence) */
                    const float a = DRS_MU[rec_buf[i]];
                    xl += (a + (DRS_MU[rec_buf[i + 1u]] - a) * (v->pos - (float)i)) * v->g;
                    if (pr >= 0.0f) {
                        const uint32_t q = (uint32_t)pr;
                        const float e = DRS_MU[rec_buf[q]];
                        xr += (e + (DRS_MU[rec_buf[q + 1u]] - e) * (pr - (float)q)) * v->g;
                    }
                }
                v->pos += inc * v->rate;
                if (v->pos >= end || (v->rate < 0.0f && v->pos < 1.0f))   /* the record's end (backwards: its start) */
                    v->g = v->gt = 0.0f;
            }
        }
        xr = 0.45f * xl + 0.7f * xr;
        hp[0] += 0.024f * (xl - hp[0]);         /* ~170 Hz */
        hp[1] += 0.024f * (xr - hp[1]);
        l1[0] += c * (xl - hp[0] - l1[0]);
        l2[0] += c * (l1[0] - l2[0]);
        l1[1] += c * (xr - hp[1] - l1[1]);
        l2[1] += c * (l1[1] - l2[1]);
        if (lowg > 0.0f) {                      /* FILTERED bass: the record's own lows, as a low-pass on the sample was the bass */
            lb += cb * (xl - lb);               /* (its cutoff: the bass's own knob, 60 to 700 Hz) */
            lb2 += cb * (lb - lb2);
            y = fm_tanhf(lb2 * lowg) * TG(TR_ACID, j);
            mixl[j] += y;
            mixr[j] += y;
        }
        y = g * TG(TR_PAD, j);
        mixl[j] += l2[0] * y * tl;
        mixr[j] += l2[1] * y * tr;
        rsend[j] += (l2[0] + l2[1]) * y * 0.55f;
        esend[j] += (l2[0] + l2[1]) * y * 0.18f;
    }
    for (k = 0; k < 2; k++) {
        hp[k] = fm_flush(hp[k]);
        l1[k] = fm_flush(l1[k]);
        l2[k] = fm_flush(l2[k]);
    }
    ch_meter = fm_maxf(fm_maxf(chv[0].g, chv[1].g), ch_meter - (float)n * (1.0f / (0.8f * EN_SR)));   /* the screen's level: held a moment */
    en_pad_level = fm_maxf(en_pad_level, ch_meter);
}

static void render_bass(uint32_t n)
{
    uint32_t j;
    const drone_snd_t *DS = &DRONE_SOUND[(unsigned)par[P_DR_INST] < EN_NSOUND ? par[P_DR_INST] : 0];
    const int dest = par[P_DL_DEST], osc = DS->osc;
    const float depth = (float)par[P_DL_DEPTH] * 0.01f, lv = dest == 2 ? 1.0f - 0.8f * depth * (0.5f - 0.5f * drone_lfo.v) : 1.0f,
                drv = 1.4f * DS->drive * (dest == 3 ? 1.0f + 2.5f * depth * (0.5f + 0.5f * drone_lfo.v) : 1.0f),
                g = side_duck * bass_vol * 0.36f * lv * DS->g / fm_minf(1.0f + 0.15f * (DS->drive - 1.0f), 1.3f),
                dsaw = DS->saw, dsub = DS->sub,
                tgt = (en_playing && !par[P_DR_MAN] && hk_g > 0.0f) || bass.play ? 1.0f : 0.0f,   /* a note of the hook, or a key */
                rate = tgt > 0.0f ? 1.0f / ((bass.play ? 0.03f : 0.012f) * EN_SR) : 1.0f / (0.11f * EN_SR),
                fmi = 0.5f + 2.2f * bass.env + 0.3f * arcm, pw = 0.5f + 0.3f * mod[9].v;
    float p0 = bass.ph[0], p1 = bass.ph[1], p2 = bass.ph[2], sp = bass.sph, mp = bass.mph, amp = bass.amp, f, i0, i1, i2, mi;
    if (amp < 1e-4f && tgt <= 0.0f) {           /* between its phrases: nothing to do */
        bass.amp = 0.0f;
        en_bass_level = 0.0f;
        return;
    }
    bass.note += (bass.target - bass.note) * fm_minf((float)n * GLIDE_K * 14.0f, 1.0f);   /* a note into the next: ~40 ms */
    bass.vib += (float)n * (5.3f / EN_SR);
    if (bass.vib >= 1.0f)
        bass.vib -= 1.0f;
    smp_pitch(&bass.smp, bass.note + (dest == 1 ? depth * drone_lfo.v : 0.0f));
    f = mtof(bass.note + (dest == 1 ? depth * drone_lfo.v : 0.0f) +   /* the LFO on the pitch: a semitone at most */
             (osc == DO_FLUTE || osc == DO_SINE || osc == DO_SAX ? 0.16f * sine(bass.vib) * (1.0f - bass.env) : 0.0f));   /* a player's vibrato, once the note is on */
    i0 = f * (osc == DO_FIFTHS ? 1.49831f : osc == DO_REESE || osc == DO_HOOVER ? 0.9862f : 0.99481f) *
         (1.0f / EN_SR);                        /* -9, 0, +9 cents (Reese and Hoover: 24; Fifths: a fifth) */
    i1 = f * (1.0f / EN_SR);
    i2 = f * (osc == DO_REESE || osc == DO_HOOVER ? 1.0140f : 1.00521f) * (1.0f / EN_SR);
    mi = osc == DO_METAL ? i1 * 1.4142f : i1 * (1.5f + 2.5f * bass.env);   /* Metal's modulator; Sync's slave */
    for (j = 0; j < n; j++) {
        float x;
        if (!(j & 31u)) {                       /* the filter, every 32 samples */
            float oct, fc;
            oct = (float)par[P_DR_CUT] * 0.075f - 1.5f + DS->cut + (dest == 0 ? 2.5f * depth * drone_lfo.v : 0.0f) +
                  4.0f * (float)par[P_DE_AMT] * 0.01f * bass.env + 0.8f * motion * mod[9].v + 0.8f * arcm -
                  2.0f * fm_maxf(brk, 0.0f) - 1.6f * fm_minf(brk, 0.0f) - 0.35f * duck_env * pulse_vol +
                  4.0f * (float)par[P_LK_KICK] * 0.01f * lk_kick;   /* the links: the kick opens it */
            fc = fm_clampf(f * 2.0f * fm_exp2f(oct), 45.0f, 9000.0f);
            svf_coefs(bass.c1, fc, reso_k);
            svf_coefs(bass.c2, fc * 1.3f, 1.4f);
        }
        switch (osc) {
        case DO_REESE:                          /* two saws far apart: a slow phasing growl */
            x = (blep_saw(p0, i0) + blep_saw(p2, i2)) * dsaw * 1.35f;
            break;
        case DO_PULSE: {                        /* a pulse, its width wandering */
            float q = p1 + pw;
            if (q >= 1.0f)
                q -= 1.0f;
            x = (blep_saw(p1, i1) - blep_saw(q, i1)) * dsaw * 1.4f;
            break;
        }
        case DO_FM:                             /* two-operator FM, the envelope opening the index */
            x = sine_any(p1 + fmi * sine(p0)) * dsaw * 2.2f;
            break;
        case DO_ORGAN:
            x = (sine(p1) + 0.5f * sine(2.0f * p1) + 0.33f * sine(3.0f * p1) + 0.2f * sine(4.0f * p1)) * dsaw * 1.5f;
            break;
        case DO_SINE:
            x = (sine(p1) + 0.15f * sine(2.0f * p1)) * dsaw * 1.8f;
            break;
        case DO_SMP:                            /* the instrument's note */
            x = smp_read(&bass.smp) * 2.2f;
            break;
        case DO_SAX: {                          /* a reed: a saw and a square, and breath */
            float q = p1 + 0.5f;
            if (q >= 1.0f)
                q -= 1.0f;
            noise = noise * 1664525u + 1013904223u;
            x = (0.7f * blep_saw(p1, i1) + 0.5f * (blep_saw(p1, i1) - blep_saw(q, i1)) +
                 (0.03f + 0.25f * bass.env) * (float)(int32_t)noise * (1.0f / 2147483648.0f)) * dsaw * 1.3f;
            break;
        }
        case DO_VIBES:                          /* a bar and its fourth harmonic as it is struck, the motor's tremolo */
            x = (sine(p1) + 0.4f * bass.env * sine(4.0f * p1)) * (0.85f + 0.25f * sine(bass.vib)) * dsaw * 1.9f;
            break;
        case DO_FLUTE:                          /* a sine, its octave faintly, and the breath: noise, most as the note starts */
            noise = noise * 1664525u + 1013904223u;
            x = (sine(p1) + 0.1f * sine(2.0f * p1) + (0.05f + 0.3f * bass.env) * (float)(int32_t)noise * (1.0f / 2147483648.0f)) *
                dsaw * 1.8f;
            break;
        case DO_SQUARE: {                       /* a square: the saw less itself half a turn on */
            float q = p1 + 0.5f;
            if (q >= 1.0f)
                q -= 1.0f;
            x = (blep_saw(p1, i1) - blep_saw(q, i1)) * dsaw * 1.2f;
            break;
        }
        case DO_HOOVER: {                       /* two pulses (a third wide), far apart, and the saw's octave down */
            float q0 = p0 + 0.3f, q2 = p2 + 0.3f;
            if (q0 >= 1.0f)
                q0 -= 1.0f;
            if (q2 >= 1.0f)
                q2 -= 1.0f;
            x = (blep_saw(p0, i0) - blep_saw(q0, i0) + blep_saw(p2, i2) - blep_saw(q2, i2)) * dsaw * 0.9f +
                0.5f * dsaw * (2.0f * sp - 1.0f);
            break;
        }
        case DO_FIFTHS:                         /* the root and the fifth (p0 runs at 3/2) */
            x = (blep_saw(p1, i1) + 0.75f * blep_saw(p0, i0)) * dsaw * 1.1f;
            break;
        case DO_METAL:                          /* FM, the modulator at 1.41: off the harmonics */
            x = sine_any(p1 + (0.3f + 1.6f * bass.env) * sine(mp)) * dsaw * 2.0f;
            break;
        case DO_SYNC:                           /* a saw synced to the note, the envelope sweeping it */
            x = blep_saw(mp, mi) * dsaw * 1.3f;
            break;
        default:                                /* three saws a few cents apart */
            x = (blep_saw(p0, i0) + blep_saw(p1, i1) + blep_saw(p2, i2)) * dsaw;
            break;
        }
        x += dsub * sine(sp);
        p0 += i0;
        p1 += i1;
        p2 += i2;
        sp += i1 * 0.5f;                        /* the sub: an octave down */
        mp += mi;
        if (mp >= 1.0f)
            mp -= (float)(int)mp;
        if (osc == DO_SYNC && p1 >= 1.0f)
            mp = (p1 - 1.0f) * (mi / i1);       /* the sync: the slave starts again with the note */
        if (p0 >= 1.0f)
            p0 -= 1.0f;
        if (p1 >= 1.0f)
            p1 -= 1.0f;
        if (p2 >= 1.0f)
            p2 -= 1.0f;
        if (sp >= 1.0f)
            sp -= 1.0f;
        x = svf_lp(x, bass.c1, &bass.s[0]);
        x = svf_lp(x, bass.c2, &bass.s[2]);
        amp += (tgt - amp) * rate;
        x = fm_tanhf(x * drv) * amp * g * TG(TR_DRONE, j);
        mixl[j] += x;
        mixr[j] += x;
        rsend[j] += x * 0.06f;
        esend[j] += x * 0.04f;
    }
    for (j = 0; j < 4; j++)
        bass.s[j] = fm_flush(bass.s[j]);
    bass.ph[0] = p0;
    bass.ph[1] = p1;
    bass.ph[2] = p2;
    bass.sph = sp;
    bass.mph = mp;
    bass.amp = amp;
    en_bass_level = amp;
}

static void render_stabs(uint32_t n)             /* three trumpets on the chord, through a low-pass their envelope opens */
{
    uint32_t j;
    const float g = stabs_vol * 0.75f;
    float env = hs.env;
    if (env < 0.0005f) {
        hs.env = 0.0f;
        return;
    }
    for (j = 0; j < n; j++) {
        float x;
        if (!(j & 31u)) {
            svf_coefs(hs.c, 1200.0f * fm_exp2f(2.6f * env), 1.2f);
            env *= hs.edec;
        }
        x = smp_read(&hs.smp[0]) + smp_read(&hs.smp[1]) + smp_read(&hs.smp[2]);
        x = svf_lp(x, hs.c, &hs.s[0]);
        x = fm_tanhf(x * 1.2f) * fm_minf(env * 4.0f, 1.0f) * g * TG(TR_DRONE, j);
        mixl[j] += x * 0.9f;
        mixr[j] += x;
        rsend[j] += x * 0.3f;
        esend[j] += x * 0.25f;
    }
    hs.s[0] = fm_flush(hs.s[0]);
    hs.s[1] = fm_flush(hs.s[1]);
    hs.env = env;
}

static void render_acid(uint32_t n)
{
    uint32_t j;
    const acid_snd_t *AS = &ACID_SOUND[(unsigned)par[P_AC_WAVE] < EN_NSOUND ? par[P_AC_WAVE] : 0];
    const int osc = AS->osc;
    const int filt = osc == AO_FILT || osc == AO_SMP;   /* a sampled bass: no envelope's sweep, no knock on the filter */
    const float g = par[P_AC_WAVE] == 1 && rec_have() ? 0.0f : side_duck * acid_vol * 0.75f * AS->g,   /* (Filtered with a record: its lows are the bass) */
                adrv = AS->drive, res = filt ? 0.0f : (float)par[P_AC_RES] * 0.01f,
                envmod = filt ? 0.0f : (float)par[P_AC_ENV] * 0.06f,
                accamt = (float)par[P_AC_ACC] * 0.01f,
                base = (float)par[P_AC_CUT] * 0.066f, k1 = 1.45f - 1.38f * res,
                vel = 0.75f + 0.5f * accamt * acid.acc, glide = acid.sliding ? 0.0012f : 1.0f;
    float ph = acid.ph, inc = acid.inc, amp = acid.amp, lvl = 0.0f, ps = acid.ps, p3 = acid.p3, sratio = 1.0f, pw = 0.5f, lz = 1.0f;
    if (amp < 1e-5f && acid.amp_t <= 0.0f) {
        acid.amp = 0.0f;
        en_acid_level = 0.0f;
        return;
    }
    for (j = 0; j < n; j++) {
        float x, y;
        if (!(j & 31u)) {                       /* the cutoff: its knob, the envelope, an accent's push */
            float oct = base + envmod * acid.env * (1.0f + accamt * acid.acc) + 1.2f * accamt * acid.acc * acid.env +
                        (filt ? 0.0f : 1.7f * acid.thump);
            acid.thump *= 0.971f;
            float fc = fm_clampf(60.0f * fm_exp2f(oct), 50.0f, 14000.0f);
            svf_coefs(acid.c1, fc, k1);
            svf_coefs(acid.c2, fc * 1.15f, 1.2f);
            sratio = 1.6f + 2.6f * acid.env;    /* Sync: the slave's pitch, swept by the envelope */
            acid.lph += 32.0f * 0.35f / EN_SR;  /* PWM: its width, 0.35 Hz */
            if (acid.lph >= 1.0f)
                acid.lph -= 1.0f;
            pw = 0.5f + 0.38f * sine(acid.lph);
            lz = 1.0f + 7.0f * acid.env * acid.env;   /* Laser: its pitch, falling as the envelope does */
            acid.env *= acid.edec;
        }
        if (acid.gate_left > 0 && --acid.gate_left == 0)
            acid.amp_t = 0.0f;                  /* the gate closes */
        inc += (acid.inc_t - inc) * glide;      /* a slide: ~50 ms */
        switch (osc) {
        case AO_SQUARE: case AO_PWM: {          /* a square (or a pulse): a saw less itself, part a turn on */
            float p2 = ph + (osc == AO_PWM ? pw : 0.5f);
            if (p2 >= 1.0f)
                p2 -= 1.0f;
            x = 0.7f * (blep_saw(ph, inc) - blep_saw(p2, inc));
            break;
        }
        case AO_SYNC:                           /* a saw hard-synced to the note, swept up by the envelope */
            x = blep_saw(ps, inc * sratio);
            ps += inc * sratio;
            if (ps >= 1.0f)
                ps -= (float)(int)ps;
            break;
        case AO_PLUCK:                          /* FM, the index falling with the envelope */
            x = sine_any(ph + (0.2f + 2.2f * acid.env) * sine(2.0f * ph)) * 1.2f;
            break;
        case AO_CHIP:                           /* a raw square, as an 8-bit game's */
            x = ph < 0.5f ? 0.75f : -0.75f;
            break;
        case AO_SUB:                            /* the saw and a square an octave down */
            x = blep_saw(ph, inc) + 0.7f * (ps < 0.5f ? 1.0f : -1.0f);
            ps += inc * 0.5f;
            if (ps >= 1.0f)
                ps -= 1.0f;
            break;
        case AO_TRANCE:                         /* three saws, -15, 0, +15 cents */
            x = 0.5f * (blep_saw(ph, inc) + blep_saw(ps, inc * 1.0087f) + blep_saw(p3, inc * 0.9913f));
            ps += inc * 1.0087f;
            p3 += inc * 0.9913f;
            if (ps >= 1.0f)
                ps -= (float)(int)ps;
            if (p3 >= 1.0f)
                p3 -= (float)(int)p3;
            break;
        case AO_BLEEP:
            x = sine(ph) * 1.3f;
            break;
        case AO_FIFTH:                          /* the saw and its fifth */
            x = 0.75f * (blep_saw(ph, inc) + 0.75f * blep_saw(ps, inc * 1.49831f));
            ps += inc * 1.49831f;
            if (ps >= 1.0f)
                ps -= (float)(int)ps;
            break;
        case AO_BELL:                           /* FM, the modulator at 3.5 */
            x = sine_any(ph + (0.15f + 1.8f * acid.env) * sine(ps)) * 1.2f;
            ps += inc * 3.5f;
            if (ps >= 1.0f)
                ps -= (float)(int)ps;
            break;
        case AO_ORGAN:
            x = (sine(ph) + 0.5f * sine(2.0f * ph) + 0.3f * sine(3.0f * ph) + 0.2f * sine(4.0f * ph)) * 0.95f;
            break;
        case AO_LASER:                          /* a sine, up to three octaves above the note as it starts, falling */
            x = sine(ps) * 1.25f;
            ps += inc * lz;
            if (ps >= 1.0f)
                ps -= (float)(int)ps;
            break;
        case AO_FOLD:                           /* a sine through a sine: it folds over as the envelope opens */
            x = sine_any((0.3f + 1.2f * acid.env) * sine(ph)) * 1.1f;
            break;
        case AO_SOFT:                           /* a triangle */
            x = (ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph) * 1.2f;
            break;
        case AO_SMP:                            /* the upright's note */
            acid.smp.inc = inc * acid.sk;
            x = smp_read(&acid.smp) * 2.4f + 0.01f * (float)par[P_AC_SUB] * sine(ph);   /* and a sine under it: the low end a record's bass lacks */
            break;
        case AO_FILT:                           /* the keys' note at the bass's pitch: a third of its speed and less */
            acid.smp.inc = inc * acid.sk;
            x = smp_read(&acid.smp) * 3.2f;
            break;
        case AO_UPRIGHT:                        /* a plucked string: FM at the note's own pitch, the index and the
                                                 * level falling with the envelope */
            x = sine_any(ph + (0.05f + 0.55f * acid.env * acid.env) * sine(ph)) * (0.55f + 0.85f * acid.env);
            break;
        default:
            x = blep_saw(ph, inc);
            break;
        }
        ph += inc;
        if (ph >= 1.0f) {
            ph -= 1.0f;
            if (osc == AO_SYNC)
                ps = ph * sratio;               /* the sync: the slave starts again with the note */
        }
        y = svf_lp(x, acid.c1, &acid.s[0]);
        y = fm_tanhf(y * (1.6f + 1.5f * res) * adrv) / fm_minf(adrv, 1.3f);   /* the squelch: driven between the two */
        y = svf_lp(y, acid.c2, &acid.s[2]);
        amp += (acid.amp_t - amp) * (filt ? 0.002f : 0.006f);   /* ~4 ms edges (Filtered: 12) */
        y *= amp * vel * g * TG(TR_ACID, j);
        mixl[j] += y;
        mixr[j] += y;
        rsend[j] += y * 0.15f;
        esend[j] += y * 0.35f;
        lvl = fm_maxf(lvl, amp);
    }
    for (j = 0; j < 4; j++)
        acid.s[j] = fm_flush(acid.s[j]);
    acid.ph = ph;
    acid.ps = ps;
    acid.p3 = p3;
    acid.inc = inc;
    acid.amp = amp;
    en_acid_level = lvl * (0.6f + 0.4f * acid.env);
}

/* the noise: one sample of a colour from a generator */
static inline float nz_white(nz_t *z)
{
    z->rng = z->rng * 1664525u + 1013904223u;
    return (float)(int32_t)z->rng * (1.0f / 2147483648.0f);
}
static inline float nz_sample(nz_t *z)          /* a record's surface: crackle (dust), over hiss and rumble */
{
    float w = nz_white(z), pk, o;
    z->b0 = 0.99765f * z->b0 + w * 0.0990460f;  /* pink: Paul Kellet's economy filter */
    z->b1 = 0.96300f * z->b1 + w * 0.2965164f;
    z->b2 = 0.57000f * z->b2 + w * 1.0526913f;
    pk = (z->b0 + z->b1 + z->b2 + w * 0.1848f) * 0.22f;
    if (w > nz_crk || w < -nz_crk)
        z->crack = w * 1.6f;
    z->br = (z->br + 0.02f * w) * (1.0f / 1.02f);
    o = z->crack + nz_hiss * (0.25f * pk + 1.25f * z->br);
    z->crack *= 0.86f;
    return o;
}

static float nzl[BLK], nzr[BLK];
static void render_noise(uint32_t n)            /* into its own buffer: the pump ducks it on its own */
{
    uint32_t j;
    const float g = noise_vol * 1.1f, k = nz_lp_k;
    if (noise_vol <= 0.0f)                       /* (the vinyl is gone: its level is always 0) */
        return;
    float lvl = 0.0f;
    if (g <= 0.0f || !en_playing) {
        for (j = 0; j < n; j++)
            nzl[j] = nzr[j] = 0.0f;
        en_noise_level *= 0.9f;
        return;
    }
    for (j = 0; j < n; j++) {
        float l = nz_sample(&nz[0]), r = nz_sample(&nz[1]), tg = TG(TR_PAD, j) * g;
        nz[0].lp += k * (l - nz[0].lp);         /* Tone: a low-pass, 300 Hz .. 19 kHz */
        nz[1].lp += k * (r - nz[1].lp);
        nzl[j] = nz[0].lp * tg;
        nzr[j] = nz[1].lp * tg;
        lvl = fm_maxf(lvl, fm_fabsf(nzl[j]));
    }
    nz[0].lp = fm_flush(nz[0].lp);
    nz[1].lp = fm_flush(nz[1].lp);
    nz[0].br = fm_flush(nz[0].br);
    nz[1].br = fm_flush(nz[1].br);
    en_noise_level = fm_maxf(lvl * 6.0f, en_noise_level * 0.9f);
}

/* a hat: the metal and noise, high-passed (Chamberlin SVF, its corner the lane's tune); little echo */
static void render_hat(drum_t *v, uint32_t n, float g, float pl, float pr)
{
    uint32_t j;
    int k;
    float x1, x2, amp, att;
    if (!v->on)
        return;
    x1 = v->x1, x2 = v->x2, amp = v->amp, att = v->att;
    for (j = 0; j < n; j++) {
        float in = 0.0f, hp, x;
        for (k = 0; k < 4; k++) {
            v->mph[k] += hat_inc[k];
            if (v->mph[k] >= 1.0f)
                v->mph[k] -= 1.0f;
            in += v->mph[k] < 0.5f ? 0.25f : -0.25f;
        }
        noise = noise * 1664525u + 1013904223u;
        in = 0.5f * in + KH->h_noise * (float)(int32_t)noise * (1.0f / 2147483648.0f);
        hp = in - x2 - 0.8f * x1;
        x1 += v->hp * hp;
        x2 += v->hp * x1;
        x = hp * amp * att * g * TG(TR_HATS, j);
        mixl[j] += x * pl;
        mixr[j] += x * pr;
        rsend[j] += x * 0.2f;
        esend[j] += x * 0.08f;
        amp *= v->adec;
        att += (1.0f - att) * 0.3f;
    }
    v->x1 = fm_flush(x1);
    v->x2 = fm_flush(x2);
    v->amp = amp;
    v->att = att;
    v->on = amp > 0.0005f;
}

/* the clap: noise through a band-pass, three bursts 8 ms apart, the last with a tail */
static void render_clap(drum_t *v, uint32_t n, float g)
{
    uint32_t j;
    float s1 = v->x1, s2 = v->x2, amp = v->amp, t = v->t, ph = v->ph;
    const float gap = KS->cl_gap;
    if (!v->on)
        return;
    for (j = 0; j < n; j++) {
        float in, bp, x;
        if (t == gap || t == 2.0f * gap)
            amp = v->pend;                      /* the next burst */
        noise = noise * 1664525u + 1013904223u;
        in = (float)(int32_t)noise * (1.0f / 2147483648.0f);
        bp = in - s2 - 0.7f * s1;               /* Chamberlin SVF: the band-pass is s1 */
        s1 += v->hp * bp;
        s2 += v->hp * s1;
        x = (s1 * 1.6f + 0.35f * sine(ph) * fm_maxf(1.0f - t * (1.0f / 2500.0f), 0.0f)) * amp * g * TG(TR_SNARE, j);
        ph += v->inc;
        if (ph >= 1.0f)
            ph -= 1.0f;
        mixl[j] += x * 0.95f;
        mixr[j] += x;
        rsend[j] += x * 0.45f;
        esend[j] += x * 0.12f;
        amp *= t < 2.0f * gap ? v->inc_end : v->adec;
        t += 1.0f;
    }
    v->x1 = fm_flush(s1);
    v->x2 = fm_flush(s2);
    v->amp = amp;
    v->t = t;
    v->ph = ph;
    v->on = t < 2.0f * gap || amp > 0.0005f;
}

/* the snare: two tuned sines falling quickly, and noise through a band-pass decaying more slowly */
static void render_snare(drum_t *v, uint32_t n, float g)
{
    uint32_t j;
    float s1 = v->x1, s2 = v->x2, amp = v->amp, ph = v->ph, ph2 = v->ph2, att = v->att, body = v->idx, crk = v->crk,
          cl = v->mph[0];
    const float crack = KS->sn_crack;
    if (!v->on)
        return;
    if (v->t == 0.0f)
        body = 1.0f;
    for (j = 0; j < n; j++) {
        float in, bp, x;
        noise = noise * 1664525u + 1013904223u;
        in = (float)(int32_t)noise * (1.0f / 2147483648.0f);
        bp = in - s2 - 0.5f * s1;
        s1 += v->hp * bp;
        s2 += v->hp * s1;
        cl += 0.3f * (in - cl);                 /* the crack: the noise's highs, for an instant */
        x = ((sine(ph) + 0.6f * sine(ph2)) * body * KS->sn_body + s1 * KS->sn_noise + (in - cl) * crk * crack * 1.3f) *
            amp * att * g * TG(TR_SNARE, j);
        crk *= 0.9945f;
        ph += v->inc;
        ph2 += v->inc2;
        v->inc += (v->inc_end - v->inc) * 0.004f;
        v->inc2 += (v->inc2_end - v->inc2) * 0.004f;
        if (ph >= 1.0f)
            ph -= 1.0f;
        if (ph2 >= 1.0f)
            ph2 -= 1.0f;
        mixl[j] += x;
        mixr[j] += x * 0.95f;
        rsend[j] += x * 0.35f;
        esend[j] += x * 0.1f;
        amp *= v->adec;
        body *= 0.9992f;                        /* the body: ~20 ms */
        att += (1.0f - att) * 0.4f;
    }
    v->x1 = fm_flush(s1);
    v->x2 = fm_flush(s2);
    v->amp = amp;
    v->ph = ph;
    v->ph2 = ph2;
    v->att = att;
    v->idx = body;
    v->crk = fm_flush(crk);
    v->mph[0] = fm_flush(cl);
    v->t = 1.0f;
    v->on = amp > 0.0005f;
}

/* the perc: an FM blip (the modulator at 1.48 times, its index falling), the pitch falling into place */
static void render_perc(drum_t *v, uint32_t n, float g)
{
    uint32_t j;
    float ph = v->ph, ph2 = v->ph2, inc = v->inc, amp = v->amp, idx = v->idx, att = v->att;
    if (!v->on)
        return;
    for (j = 0; j < n; j++) {
        float m = sine(ph2) * idx, x = sine(ph + m + 4.0f) * amp * att * g * TG(TR_SNARE, j);
        ph += inc;
        ph2 += inc * v->inc2;
        if (ph >= 1.0f)
            ph -= 1.0f;
        if (ph2 >= 1.0f)
            ph2 -= 1.0f;
        inc += (v->inc_end - inc) * 0.004f;
        mixl[j] += x * 0.8f;
        mixr[j] += x;
        rsend[j] += x * 0.3f;
        esend[j] += x * 0.25f;
        amp *= v->adec;
        idx *= 0.9995f;
        att += (1.0f - att) * 0.3f;
    }
    v->ph = ph;
    v->ph2 = ph2;
    v->inc = inc;
    v->amp = amp;
    v->idx = idx;
    v->att = att;
    v->on = amp > 0.0005f;
}

/* a sampled drum: its hit read from the flash (mu-law, 22.05 kHz), between two samples by a line; drv > 0
 * drives it, as a kick into a sampler's input */
static void render_smp(drum_t *v, uint32_t n, float g, int tr, float pl, float pr, float rs, float es, float drv)
{
    uint32_t j;
    const uint8_t *d = v->sd;
    const float end = (float)v->slen - 1.0f, inc = v->sinc, nrm = drv > 0.0f ? 1.0f / fm_minf(1.0f + 0.3f * (drv - 1.0f), 1.5f) : 1.0f;
    float pos = v->spos, amp = v->amp;
    if (!v->on)
        return;
    for (j = 0; j < n && pos < end; j++) {
        const uint32_t i = (uint32_t)pos;
        const float a = DRS_MU[d[i]];
        float x = (a + (DRS_MU[d[i + 1]] - a) * (pos - (float)i)) * amp;
        if (drv > 0.0f)
            x = fm_tanhf(x * drv) * nrm;
        x *= g * TG(tr, j);
        mixl[j] += x * pl;
        mixr[j] += x * pr;
        rsend[j] += x * rs;
        esend[j] += x * es;
        pos += inc;
        amp *= v->adec;
    }
    v->spos = pos;
    v->amp = amp;
    v->on = pos < end && amp > 0.0005f;
}

static void render_drums(uint32_t n)
{
    uint32_t j;
    const float g = pulse_vol * 1.1f;
    drum_t *v;
    if (shk_wait > 0 || shk_env > 1e-4f) {      /* the shaker: noise in a band, a soft front, ~60 ms */
        static uint32_t sr = 0x1234567u;
        static float a1, a2, at;
        const float gs = g * (float)par[P_SHAKER] * 0.01f * 0.5f;
        for (j = 0; j < n; j++) {
            float x;
            if (shk_wait > 0 && --shk_wait == 0) {
                shk_env = 1.0f;
                at = 0.0f;
            }
            sr = sr * 1664525u + 1013904223u;
            x = (float)(int32_t)sr * (1.0f / 2147483648.0f);
            a1 += 0.45f * (x - a1);
            a2 += 0.16f * (a1 - a2);
            at += 0.004f * (1.0f - at);
            x = (a1 - a2) * shk_env * at * gs * TG(TR_HATS, j);
            mixl[j] += x * 0.7f;
            mixr[j] += x;
            shk_env *= 0.99955f;
        }
        shk_env = fm_flush(shk_env);
        a1 = fm_flush(a1);
        a2 = fm_flush(a2);
    }
    v = &drum[L_KICK];                           /* kick: a sine falling fast to its note, a click, driven */
    if (v->sd) {
        render_smp(v, n, g * lane_g[L_KICK] * 1.9f, TR_KICK, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f + 0.3f * (drive_k * KK->k_drive - 1.0f));
        if (v->kn > 0.001f) {                    /* the sub under it: ~0.25 s */
            float ph = v->ph, inc = v->inc, kn = v->kn;
            const float gs = g * lane_g[L_KICK] * 0.8f;
            for (j = 0; j < n; j++) {
                const float x = sine(ph) * kn * gs * TG(TR_KICK, j);
                mixl[j] += x;
                mixr[j] += x;
                ph += inc;
                if (ph >= 1.0f)
                    ph -= 1.0f;
                inc += (v->inc_end - inc) * 0.0016f;
                kn *= 0.99937f;
            }
            v->ph = ph;
            v->inc = inc;
            v->kn = fm_flush(kn);
            v->on = 1;
        }
    } else if (v->on) {
        float ph = v->ph, inc = v->inc, amp = v->amp, att = v->att, ck = v->idx, gk = g * lane_g[L_KICK] * 1.15f;
        float r1 = v->x1, r2 = v->x2, rl1 = v->mph[0], rl2 = v->mph[1], rp = v->ph2, kn = v->kn, kph = v->kph, kinc = v->kinc,
              kl = v->mph[2];
        const float knk = KK->k_knock;
        const float dk = drive_k * KK->k_drive, drop = KK->k_drop, cka = KK->k_click, rum = KK->k_rumble;
        const float norm = 0.85f / fm_minf(1.0f + 0.25f * (dk - 1.0f), 1.6f);
        for (j = 0; j < n; j++) {
            float x, nz;
            noise = noise * 1664525u + 1013904223u;
            nz = (float)(int32_t)noise * (1.0f / 2147483648.0f);
            x = sine(ph) * amp * att + ck * cka * nz;
            kl += 0.07f * (nz - kl);                  /* the knock: a falling thud and a puff of low noise */
            x += knk * kn * amp * (0.75f * sine(kph) + 1.6f * kl);
            kph += kinc;
            if (kph >= 1.0f)
                kph -= 1.0f;
            kinc += (v->inc_end * 1.6f - kinc) * 0.0025f;
            kn *= 0.9989f;
            if (rum > 0.0f) {                         /* the rumble: low noise and the note, swelling after */
                rl1 += 0.012f * (nz - rl1);           /* the hit and dying slowly, as a reverb's low end */
                rl2 += 0.012f * (rl1 - rl2);
                x += (r1 - r2) * (3.0f * rl2 + 0.5f * sine(rp));
                rp += v->inc_end;
                if (rp >= 1.0f)
                    rp -= 1.0f;
                r1 *= 0.99985f;                       /* ~0.35 s */
                r2 *= 0.9985f;                        /* ~35 ms */
            }
            x = fm_tanhf(x * 1.3f * dk) * norm * gk * TG(TR_KICK, j);
            mixl[j] += x;
            mixr[j] += x;
            ph += inc;
            if (ph >= 1.0f)
                ph -= 1.0f;
            inc += (v->inc_end - inc) * drop;        /* the drop: ~14 ms */
            amp *= v->adec;
            att += (1.0f - att) * 0.25f;
            ck *= 0.985f;                            /* the click: ~2 ms */
        }
        v->ph = ph;
        v->inc = inc;
        v->amp = amp;
        v->att = att;
        v->idx = ck;
        v->x1 = r1;
        v->x2 = r2;
        v->mph[0] = fm_flush(rl1);
        v->mph[1] = fm_flush(rl2);
        v->mph[2] = fm_flush(kl);
        v->kn = fm_flush(kn);
        v->kph = kph;
        v->kinc = kinc;
        v->ph2 = rp;
        v->on = amp > 0.0005f || r1 - r2 > 0.002f;
    }
    if (drum[L_SNARE].sd)
        render_smp(&drum[L_SNARE], n, g * 1.5f * lane_g[L_SNARE], TR_SNARE, 1.0f, 0.95f, 0.42f, 0.08f, 1.3f);
    else
        render_snare(&drum[L_SNARE], n, g * 0.5f * lane_g[L_SNARE]);
    render_clap(&drum[L_CLAP], n, g * 0.42f * lane_g[L_CLAP]);
    if (drum[L_HAT].sd)
        render_smp(&drum[L_HAT], n, g * 0.9f * lane_g[L_HAT], TR_HATS, 0.75f, 1.0f, 0.15f, 0.06f, 0.0f);
    else
        render_hat(&drum[L_HAT], n, g * 0.27f * lane_g[L_HAT], 0.75f, 1.0f);    /* a little right */
    if (drum[L_OHAT].sd)
        render_smp(&drum[L_OHAT], n, g * 0.75f * lane_g[L_OHAT], TR_HATS, 1.0f, 0.75f, 0.15f, 0.06f, 0.0f);
    else
        render_hat(&drum[L_OHAT], n, g * 0.2f * lane_g[L_OHAT], 1.0f, 0.75f);   /* a little left */
    if (drum[L_PERC].sd)
        render_smp(&drum[L_PERC], n, g * 1.0f * lane_g[L_PERC], TR_SNARE, 0.8f, 1.0f, 0.25f, 0.2f, 0.0f);
    else
        render_perc(&drum[L_PERC], n, g * 0.3f * lane_g[L_PERC]);
}

/* ------------------------------------------------------------------ dust --- */
/* The whole mix as off an old sampler and onto tape. GLUE: a compressor (fast up, ~150 ms down: the kick
 * pulls the rest with it) and tape saturation. SAMPLER: a sampler's converters (a sample held for more than
 * one of ours, 12 bits) and its output filter: dust_set. */
static float du_a, du_step = 1.0f, du_q = 2048.0f, du_ph, du_hl, du_hr, du_c[4], du_s[4];
static float du_g, du_drive = 1.0f, du_norm = 1.0f, du_env, du_make = 1.0f;
static void dust_set(void)
{
    /* SAMPLER: whose converters and output filter the mix goes through. The SP-1200: 26.04 kHz, 12 bits, a
     * plain filter (the aliasing is its grit). The S950: 12 bits, its low-pass lower and a little resonant
     * (warm, thick). The MPC60: 40 kHz, 12 bits, open (punchy, clean). Clean: none. */
    static const struct { float step, fc, k; } SMP[EN_NSAMPLER] = {
        {44100.0f / 26040.0f, 9500.0f, 1.3f}, {1.15f, 6000.0f, 0.75f}, {44100.0f / 40000.0f, 14000.0f, 1.3f}, {1.0f, 0.0f, 0.0f}};
    const int k = (unsigned)par[P_LOFI] < EN_NSAMPLER ? par[P_LOFI] : 0;
    du_a = SMP[k].fc > 0.0f ? 1.0f : 0.0f;
    du_step = SMP[k].step;
    du_q = 2048.0f;
    if (du_a > 0.0f)
        svf_coefs(du_c, SMP[k].fc, SMP[k].k);
    du_g = (float)par[P_GLUE] * 0.01f;
    du_drive = 1.0f + 1.6f * du_g;
    du_norm = 0.85f / (1.0f + 0.55f * (du_drive - 1.0f));
    du_make = 1.0f + 0.45f * du_g;
}

static inline void dust(float *pl, float *pr)
{
    float l = *pl, r = *pr;
    if (du_g > 0.0f) {
        const float a = fm_maxf(fm_fabsf(l), fm_fabsf(r));
        float gr;
        du_env += (a > du_env ? 0.02f : 0.00015f) * (a - du_env);
        gr = du_env > 0.22f ? du_make / (1.0f + 0.6f * du_g * (du_env * (1.0f / 0.22f) - 1.0f)) : du_make;
        l = fm_tanhf(l * gr * du_drive) * du_norm;
        r = fm_tanhf(r * gr * du_drive) * du_norm;
    }
    if (du_a > 0.0f) {
        if ((du_ph += 1.0f) >= du_step) {
            du_ph -= du_step;
            du_hl = (float)(int32_t)(l * du_q + (l < 0.0f ? -0.5f : 0.5f)) / du_q;
            du_hr = (float)(int32_t)(r * du_q + (r < 0.0f ? -0.5f : 0.5f)) / du_q;
        }
        l = svf_lp(du_hl, du_c, &du_s[0]);
        r = svf_lp(du_hr, du_c, &du_s[2]);
    }
    *pl = l;
    *pr = r;
}

#ifndef DB_THR
#define DB_THR 0.5f
#define DB_RATIO 1.0f
#define DB_MAKE 2.4f
#define DB_DRV 0.8f
#endif
static void render_chunk(int32_t *out, uint32_t n, float gain)
{
    uint32_t j;
    const float rg = rev_send * rev_in_gain * (1.0f - 0.25f * arcm) * (1.0f + 0.7f * fm_maxf(brk, 0.0f)), eg = echo_send;
    float dk[BLK], de = duck_env, gg = gate_g;
    const float depth = fm_minf(0.55f * KK->duck, 0.85f) * fm_minf(pulse_vol * 1.5f, 1.0f) * trk_g1[TR_KICK];   /* a muted kick ducks nothing */
    const int gate = fx_on >> FX_CUT & 1u ? 1 : 0;      /* the fader's cuts: the first half of each sixteenth */
    const int odd = (int)((sixteenth - 1u) & 1u);         /* the sixteenth playing now: the second of an eighth? */
    const int tgt = par[P_FX_TGT];
    static float tl[BLK], tr[BLK], sl[BLK], sr[BLK];
    for (j = 0; j < n; j++)
        mixl[j] = mixr[j] = rsend[j] = esend[j] = 0.0f;
    /* FX ON one instrument (P_FX_TGT): its sound is taken out of the mix as it is made (tl, tr), goes through the
     * FX menu's effects alone, and is put back; the rest plays on untouched. */
#define TGT_OPEN(k) \
    if (tgt == (k)) \
        for (j = 0; j < n; j++) \
            sl[j] = mixl[j], sr[j] = mixr[j];
#define TGT_SHUT(k) \
    if (tgt == (k)) \
        for (j = 0; j < n; j++) { \
            tl[j] += mixl[j] - sl[j], tr[j] += mixr[j] - sr[j]; \
            mixl[j] = sl[j], mixr[j] = sr[j]; \
        }
    if (tgt)
        for (j = 0; j < n; j++)
            tl[j] = tr[j] = 0.0f;
    rec_work(n);
    TGT_OPEN(2)
    render_pad(n);
    render_chop(n);
    TGT_SHUT(2)
    TGT_OPEN(4)
    render_bass(n);
    render_stabs(n);
    TGT_SHUT(4)
    TGT_OPEN(3)
    render_acid(n);
    TGT_SHUT(3)
    render_noise(n);
    for (j = 0; j < n; j++) {                   /* the sidechain: the kick pushes the rest down, briefly */
        float gt = 1.0f;
        if (gate == 1)                          /* the gate: the first half of each sixteenth */
            gt = (float)(step_t + (int32_t)j) < 0.5f * step_len ? 1.0f : 0.0f;
        else if (gate == 2)                     /* or of each eighth */
            gt = odd ? 0.0f : 1.0f;
        gg += (gt - gg) * 0.04f;
        dk[j] = 1.0f - depth * de;
        de *= duck_dec;
        if (tgt) {                              /* (the fader's cuts: on the one instrument) */
            mixl[j] *= dk[j];
            mixr[j] *= dk[j];
            tl[j] *= dk[j] * gg;
            tr[j] *= dk[j] * gg;
        } else {
            mixl[j] *= dk[j] * gg;
            mixr[j] *= dk[j] * gg;
            rsend[j] *= gg;
            esend[j] *= gg;
        }
        {   /* the noise: its own pump, from none to deep */
            float pk = 1.0f - nz_pump * 0.95f * de * trk_g1[TR_KICK];
            mixl[j] += nzl[j] * pk;
            mixr[j] += nzr[j] * pk;
            rsend[j] += (nzl[j] + nzr[j]) * pk * 0.15f;
        }
    }
    gate_g = gg;
    {   /* the drums, as a group: squeezed (the hit through, ~6 ms, then held down, ~120 ms back: the room and the
         * tails come up between the hits) and driven, as a break off a record through a sampler's input turned up */
        static float hl, hr, env;
        static uint32_t hc;
        const uint32_t hold = 2u + (uint32_t)(KK->crush * 4.0f);
        const float c = KK->crush, q = 24.0f, pu = (float)par[P_DB_PUNCH] * (1.0f / 60.0f), ratio = DB_RATIO * pu,
                    make = 1.0f + (DB_MAKE - 1.0f) * fm_minf(pu, 1.3f);   /* PUNCH: how hard the group is squeezed */
        static float bl[BLK], br[BLK];      /* static: the audio interrupt's stack is small (and this never re-enters) */
        float e = env;
        for (j = 0; j < n; j++) {
            bl[j] = mixl[j];
            br[j] = mixr[j];
        }
        render_drums(n);                        /* (the kick sets duck_env for the next chunk) */
        for (j = 0; j < n; j++) {
            float dl = mixl[j] - bl[j], dr = mixr[j] - br[j];
            const float a = fm_maxf(fm_fabsf(dl), fm_fabsf(dr));
            float gr;
            e += (a > e ? 0.004f : 0.0002f) * (a - e);
            gr = make / (e > DB_THR ? 1.0f + ratio * (e * (1.0f / DB_THR) - 1.0f) : 1.0f);
            dl = fm_tanhf(dl * gr * DB_DRV) * (1.0f / DB_DRV);
            dr = fm_tanhf(dr * gr * DB_DRV) * (1.0f / DB_DRV);
            if (c > 0.0f) {                     /* breakcore: crushed too (held and stepped) */
                if (++hc >= hold) {
                    hc = 0;
                    hl = (float)(int32_t)(dl * q + (dl < 0.0f ? -0.5f : 0.5f)) * (1.0f / q);
                    hr = (float)(int32_t)(dr * q + (dr < 0.0f ? -0.5f : 0.5f)) * (1.0f / q);
                }
                dl += (hl - dl) * c;
                dr += (hr - dr) * c;
            }
            if (tgt == 1) {                     /* FX on the drums */
                tl[j] = dl, tr[j] = dr;
                mixl[j] = bl[j], mixr[j] = br[j];
            } else {
                mixl[j] = bl[j] + dl;
                mixr[j] = br[j] + dr;
            }
        }
        env = fm_flush(e);
    }
    duck_env = fm_flush(de);
    du_env = fm_flush(du_env);
    for (j = 0; j < 4; j++)
        du_s[j] = fm_flush(du_s[j]);
    for (j = 0; j < n; j++) {
        float wl, wr, l, r, el, er, xl, xr;
        echoes(esend[j] * eg + throw_amt * 0.5f * (tgt ? tl[j] + tr[j] : mixl[j] + mixr[j]), &el, &er, &xl, &xr);
        reverb((rsend[j] * rg + (el + er + xl + xr) * 0.35f * rev_send) * 0.8f, &wl, &wr);
        l = (mixl[j] + (0.75f * el + 0.15f * xl + 1.3f * wl) * dk[j]) * 0.36f;
        r = (mixr[j] + (0.75f * er + 0.15f * xr + 1.3f * wr) * dk[j]) * 0.36f;
        if (tgt) {                              /* the one instrument through the effects, then the sampler on it all */
            float fl = tl[j] * 0.36f, fr = tr[j] * 0.36f;
            fx_master(&fl, &fr);
            l += fl;
            r += fr;
            dust(&l, &r);
        } else {
            dust(&l, &r);
            fx_master(&l, &r);
        }
        out[2 * j] = (int32_t)(fm_tanhf(l * gain) * 8300000.0f);
        out[2 * j + 1] = (int32_t)(fm_tanhf(r * gain) * 8300000.0f);
    }
    step_t += (int32_t)n;
}

/* the arc: a slow tide, minutes long, between sparse (-1) and full (+1); Motion sets how far it goes */
static float arc, arc_tgt;
static uint32_t arc_left;

static void control(uint32_t n)                 /* once a chunk: the slow things */
{
    int i;
    mods_step(n);
    heads_step(n);
    fx_control(n);
    en_hook_gate = (uint16_t)hk_gate;
    if (arc_left <= n) {
        float r = frand() * 2.0f - 1.0f;
        arc_tgt = r * (0.6f + 0.4f * frand()) + (r > 0.0f ? 0.25f : -0.25f);   /* away from the middle */
        arc_left = (uint32_t)((50.0f + 100.0f * frand()) * EN_SR);
    } else {
        arc_left -= n;
    }
    if (en_playing)
        arc += (fm_clampf(arc_tgt, -1.0f, 1.0f) - arc) * (float)n * (1.0f / (35.0f * EN_SR));
    arcm = arc * motion;
    en_arc = arcm;
    {   /* the sections, smoothed: a breakdown falls in over ~2 s, a build rises through its four bars */
        float bt = sec == SEC_BREAK ? 1.0f : sec == SEC_BUILD ? -0.6f : 0.0f;
        brk += (bt - brk) * fm_minf((float)n / ((sec == SEC_BUILD ? 4.0f : 2.0f) * EN_SR), 1.0f);
    }
    pl_decay += ((en_frozen ? 0.9995f : pl_decay_t) - pl_decay) * 0.002f;
    pl_dd2 = fm_clampf(pl_decay + 0.15f, 0.25f, 0.5f);
    rev_in_gain += ((en_frozen ? 0.0f : 1.0f) - rev_in_gain) * 0.01f;
    if (en_playing && !en_frozen && !change_pending) {
        drift_left -= (float)n;
        if (drift_left <= 0.0f)
            change_pending = 1;
    }
    en_drift = drift_total > 0.0f ? 1.0f - fm_clampf(drift_left / drift_total, 0.0f, 1.0f) : 0.0f;
    {   /* Wobble: a warped record's wow (0.6 Hz) and a little flutter (6.3 Hz) on the keys, up to +-30 cents */
        const float wb = (float)par[P_WOBBLE] * 0.01f;
        wow_ph += (float)n * (0.6f / EN_SR);
        flt_ph += (float)n * (6.3f / EN_SR);
        if (wow_ph >= 1.0f)
            wow_ph -= 1.0f;
        if (flt_ph >= 1.0f)
            flt_ph -= 1.0f;
        wow_st = wb * (0.26f * sine(wow_ph) + 0.04f * sine(flt_ph));
    }
    en_acid_glow *= 0.93f;
    {   /* the links' envelopes: the amount sets how far and how long (kick 40 .. 160 ms, snare 80 .. 280 ms) */
        float ak = (float)par[P_LK_KICK] * 0.01f, as = (float)par[P_LK_SNARE] * 0.01f;
        lk_kick *= fm_expf(-(float)n / ((0.04f + 0.12f * ak) * EN_SR));
        lk_snare *= fm_expf(-(float)n / ((0.08f + 0.2f * as) * EN_SR));
    }
    if (!links_on())
        lk_kick = lk_snare = 0.0f;
    for (i = 0; i < EN_NDRUM; i++)
        en_drum_glow[i] *= 0.95f;
    {   /* the LFOs, and where the pad's goes */
        float d = (float)par[P_PL_DEPTH] * 0.01f;
        lfo_step(&pad_lfo, par[P_PL_RATE], par[P_PL_SHAPE], (float)n, step_len);
        lfo_step(&drone_lfo, par[P_DL_RATE], par[P_DL_SHAPE], (float)n, step_len);
        pad_filt = par[P_PL_DEST] == 0 ? d * pad_lfo.v : 0.0f;
        pad_lvl = par[P_PL_DEST] == 1 ? 1.0f - 0.85f * d * (0.5f - 0.5f * pad_lfo.v) : 1.0f;
        pad_pan = par[P_PL_DEST] == 2 ? 0.9f * d * pad_lfo.v : 0.0f;
        pad_pitch = par[P_PL_DEST] == 3 ? 0.5f * d * pad_lfo.v : 0.0f;
    }
    {   /* the drone's envelope: attack (a line), then decay */
        if (bass.env_up) {
            bass.env += (float)n / (de_atk_s(par[P_DE_ATK]) * EN_SR);
            if (bass.env >= 1.0f) {
                bass.env = 1.0f;
                bass.env_up = 0;
            }
        } else {
            bass.env *= fm_expf(-6.9f * (float)n / (de_dec_s(par[P_DE_DEC]) * EN_SR));
        }
    }
}

void en_render(int32_t *out, uint32_t n, uint32_t gain_q12)
{
    float gain;
    int32_t *const out0 = out;
    const uint32_t n0 = n;
    drain();
    if (hush && hush_g <= 0.0f) {               /* hushed: the music holds still (the song resumes where it was) */
        for (n = 0; n < 2 * n0; n++)
            out0[n] = 0;
        en_hushed = 1;
        return;
    }
    gain = muted ? 0.0f : (float)gain_q12 * (1.0f / 4096.0f) * 2.0f;
    if (en_ext && ++ext_age > 100u)
        en_ext = 0;
    while (n) {
        uint32_t k = n > BLK ? BLK : n;
        int timed = en_playing && !en_ext;
        if (timed) {
            if (pulse_left <= 0.0f) {
                clock_pulse();
                pulse_left += step_len * (1.0f / 6.0f);
            }
            if ((float)k > pulse_left)
                k = (uint32_t)pulse_left + 1u;
        }
        if (k > n)
            k = n;
        {
            int32_t w = drums_wait();            /* a swung hit lands on its sample */
            if (w > 0 && (uint32_t)w < k)
                k = (uint32_t)w;
        }
        if (timed)
            pulse_left -= (float)k;
        control(k);
        render_chunk(out, k, gain);
        drums_wait_step((int32_t)k);
        out += 2 * k;
        n -= k;
    }
    if (hush || hush_g < 1.0f) {                /* the hush: ~6 ms each way */
        const float step = 1.0f / (0.006f * EN_SR), tgt = hush ? 0.0f : 1.0f;
        uint32_t j;
        for (j = 0; j < n0; j++) {
            hush_g = tgt > hush_g ? fm_minf(hush_g + step, 1.0f) : fm_maxf(hush_g - step, 0.0f);
            out0[2 * j] = (int32_t)((float)out0[2 * j] * hush_g);
            out0[2 * j + 1] = (int32_t)((float)out0[2 * j + 1] * hush_g);
        }
    }
    en_hushed = (uint8_t)(hush && hush_g <= 0.0f);
}
