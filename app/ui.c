/* SPDX-License-Identifier: GPL-3.0-only */
/* HYP-1 UI: the panel and the screen. Part of the unity build (after gfx.c and project.c); the host
 * simulator includes it too.
 *
 *   SELECT         the pages, in order (with HOME held: the tempo)
 *   HOME           Tempo (tempo, evolve, motion, drift)
 *   ENV            Pad, then Pad env, Pad LFO (each press the next)
 *   LFO            Drone, then Drone env, Drone LFO
 *   ARP            Acid, then Acid env, Acid line
 *   SEQ            Drums, then Links; held, the sequencer (six lanes, sixteen steps); with SEL held, the
 *                  links (the drums into the voices) on and off
 *   GLO            Global (root, theme, tune, MIDI out); Noise and Space are on the SELECT dial only.
 *                  On Global, SAVE stores the piece as it is (patterns and all); held, the piece goes
 *                  back to its factory settings and out of the store
 *   KNOB 1-4       the page's four values (in the sequencer: the lane's level, tune, decay; the pattern)
 *   FX             the effects menu, on and off: while it is on, each key is an effect while held.
 *                  SAVE held is lock mode: each key tapped locks its effect on (or, locked, off again),
 *                  one at a time or together; keys held as SAVE goes down lock too. A locked effect's
 *                  key tapped (no SAVE) turns that one off; closing FX lets them all go. SAVE tapped
 *                  alone is still the breakdown
 *   SAVE           the breakdown on the next bar; again, a four-bar build and the drop; held, the drop
 *                  (on Global: the piece stored, above)
 *   OCT- / OCT+    the octave (3 down .. 3 up) of the voice whose page it is (pad, drone, acid); on any
 *                  other page, the whole song's; in the sequencer, the lane
 *   keys           the scale (each adds or removes its note); in the sequencer, the sixteen white keys
 *                  (the lower row) are the lane's steps: lit where it hits, tapped to turn a hit on or off
 *   SEL            shift, held: white keys 1-6 the pattern (on the bar); PRESETS the piece, on the next
 *                  bar; ALGORITHM the sound of the voice on screen (pad, drone, acid; on the drums' pages the kit); in the sequencer, black keys 1-6 copy the pattern there, OCT- clears the drum's
 *                  lane, OCT+ puts back the piece's own
 *   PLAY           play / stop         REC  FREEZE       EDIT  the next chord
 *   ALGORITHM      the mode            PRESETS  the piece (01 .. 10)
 *
 * Each piece has its own settings and six drum patterns. Power-on starts on a piece at random, as it was
 * stored, or its factory settings nudged a little if it never was (project_start). A store is written
 * at once (store_now: playing, the music hushes around the write); the theme, Tune and MIDI out two
 * seconds after a change. */
#include "fastmath.h"

/* --------------------------------------------------------------- pages --- */
enum { V_TEMPO, V_SONG, V_SCENE, V_PAD, V_CHORDS, V_SAMPLE, V_DRONE, V_DRENV, V_ACID, V_ACLINE, V_ACTONE, V_DRUMS, V_KIT, V_DDRIFT,
       V_DMIX, V_CHANCE, V_SPACE, V_GLOBAL,
       V_DUST, V_FEEL, V_TRICKS, V_EXTRA, NDIAL, V_SEQ = NDIAL, V_BSEQ, V_CSEQ, V_HSEQ, NVIEWS };
static const char *const VIEW_NAME[NVIEWS] = {"Tempo", "Song", "Scenes", "Keys", "Chords", "Sample", "Hook", "Hook env", "Bass", "Bass line",
                                              "Bass tone", "Drums", "Kit", "Drum drift", "Drum mix", "Chance", "Space", "Global", "Dust", "Feel", "Tricks", "Mix", "Sequencer", "Bass seq", "Chop seq", "Hook seq"};
/* the knobs of each page: a parameter, or one of these (the sequencer's: the lane's) */
enum { K_LVL = 200, K_TUNE, K_DEC, K_SG_TYPE, K_SG_PAT, K_SG_LEN, K_BS_NOTE, K_BS_ACC, K_CS, K_HS_NOTE, K_HS_LEN, K_NONE };
static const uint8_t VIEW_KNOB[NVIEWS][4] = {
    {P_TEMPO, P_STYLE, P_EVOLVE, P_MOTION},        /* (Drift is on Chords) */
    {P_SONG, K_SG_TYPE, K_SG_PAT, K_SG_LEN},       /* the song: on; the slot's section, pattern, bars (OCT- / OCT+: the slot) */
    {P_SCENE, P_SCENE + 1, P_SCENE + 2, P_SCENE + 3},   /* the four mute scenes */
    {P_PAD, P_PADTONE, P_BRIGHT, P_SLOW},          /* the keys: the chops' level, sound, brightness; the record slowed */
    {P_CHORD, P_VOICING, P_DRIFT, P_PROG},         /* the harmony: the chords' kind, and which loop of them */
    {P_CH_PAT, P_CH_REV, P_CH_OCT, P_CH_TREM},     /* the sample: the chops' pattern, backwards, an octave up; the tremolo */
    {P_BASS, P_DR_INST, P_STABS, P_DR_CUT},        /* the hook's line, and the horn stabs */
    {P_HK_PAT, P_DE_DEC, P_DE_AMT, P_HK_ANS},      /* the hook's lick, its envelope, the other instrument's answer */
    {P_ACID, P_AC_WAVE, P_AC_CUT, P_AC_DEC},
    {P_AC_DENS, P_AC_LEN, P_AC_RANGE, P_AC_PAT},
    {P_AC_SUB, P_AC_SLIDE, P_AC_LATE, P_AC_ACC},
    {P_PULSE, P_DRIVE, P_SWING, P_PATTERN},
    {P_KIT_KICK, P_KIT_SNARE, P_KIT_HAT, P_KIT_PERC},
    {P_DD_CHANGE, P_DD_EVERY, P_DD_POOL, P_DD_MUTATE},
    {P_DB_PUNCH, P_KK_SUB, P_SN_CLAP, P_HAT_FILL},
    {P_CHANCE, P_CHANCE + 1, P_CHANCE + 2, P_CHANCE + 3},   /* how often each drum's written hits play */
    {P_ECHO, P_ETIME, P_REVERB, P_SIZE},
    {P_ROOT, P_THEME, P_TUNE, P_MIDI},
    {P_LOFI, P_GLUE, P_WOBBLE, P_LOOSE},           /* the sampler, the tape, the record's wow, the hands */
    {P_PRODUCER, P_SW_HAT, P_LOOSE, P_PUSH},       /* the feel: a producer's habits; the hats' swing, the lag, the push */
    {P_KK_SKIP, P_SHAKER, P_CH_ALT, P_AC_BARS},    /* tricks: the kick left out, a shaker, the chops' other pitch, the bass's long loop */
    {P_SIDE, P_ASWING, P_MIDI_IN, K_NONE},         /* the mix's extras: the sidechain, the swing with the tempo, what MIDI in plays */
    {K_LVL, K_TUNE, K_DEC, P_PATTERN},
    {K_BS_NOTE, K_BS_ACC, P_AC_LEN, P_AC_PAT},     /* the bass by hand: the step's note and mark; the line's length; Pattern (User) */
    {K_CS, P_CH_PAT, P_CH_REV, P_CH_OCT},          /* the chops by hand: the step's slice; Chops (User) */
    {K_HS_NOTE, K_HS_LEN, P_DE_DEC, P_HK_PAT},     /* the hook by hand: the step's note and length; Lick (User) */
};
static const char *const KNOB_LABEL[NVIEWS][4] = {
    {"Tempo", "Style", "Evolve", "Motion"},
    {"Song", "Section", "Pattern", "Bars"},
    {"Scene 1", "Scene 2", "Scene 3", "Scene 4"},
    {"Level", "Sound", "Bright", "Slowed"},
    {"Chord", "Voicing", "Drift", "Loop"},
    {"Chops", "Reverse", "Octave", "Tremolo"},
    {"Level", "Sound", "Stabs", "Cutoff"},
    {"Lick", "Decay", "Amount", "Answer"},
    {"Level", "Sound", "Cutoff", "Decay"},
    {"Density", "Length", "Range", "Pattern"},
    {"Sub", "Slide", "Late", "Accent"},
    {"Level", "Drive", "Swing", "Pattern"},
    {"Kick", "Snare", "Hats", "Perc"},
    {"Change", "Every", "Pool", "Mutate"},
    {"Punch", "Kick sub", "Clap", "Hat fills"},
    {"Kick", "Snare", "Hats", "Perc"},
    {"Echo", "Echo time", "Reverb", "Size"},
    {"Root", "Theme", "Tune", "MIDI out"},
    {"Sampler", "Glue", "Wobble", "Loose"},
    {"Producer", "Hat swing", "Loose", "Push"},
    {"Skip one", "Shaker", "Alt pitch", "Bass loop"},
    {"Sidechain", "Auto swing", "MIDI in", ""},
    {"Level", "Tune", "Decay", "Pattern"},
    {"Note", "Mark", "Length", "Pattern"},
    {"Slice", "Chops", "Reverse", "Octave"},
    {"Note", "Length", "Decay", "Lick"},
};
/* the buttons that lead to pages: each to a group, pressed again the next page in it */
static const struct {
    uint8_t btn, first, n;
} GROUP[] = {
    {B_HOME, V_TEMPO, 3}, {B_ENV, V_PAD, 3}, {B_LFO, V_DRONE, 2}, {B_ARP, V_ACID, 3}, {B_SEQ, V_DRUMS, 5}, {B_GLO, V_GLOBAL, 5},
};
#define NGROUP (int)(sizeof GROUP / sizeof GROUP[0])

static const char *const LANE_SHORT[EN_NLANE] = {"KICK", "SNARE", "CLAP", "HAT", "OPEN", "PERC"};

/* the FX menu (FX on): each key an effect while it is held. White keys: the beat repeats, reverse,
 * tape stop, the mutes, the filters; black keys: the gates, the throw, the crusher, the fill, the solos
 * (each solo the black key beside its track's mute). */
static const uint8_t KEY_FX[NKEYS] = {
    FX_RPT2, FX_SCRATCH, FX_RPT4, FX_CUT, FX_RPT6, FX_THROW, FX_RPT8,                /* F3 F#3 G3 G#3 A3 A#3 B3 */
    FX_RPT16, FX_CRUSH, FX_RPT32, FX_FILL, FX_REV,                                    /* C4 C#4 D4 D#4 E4 */
    FX_STOP, FX_SOLO0, FX_MUTE0, FX_SOLO1, FX_MUTE1, FX_SOLO2, FX_MUTE2,              /* F4 F#4 G4 G#4 A4 A#4 B4 */
    FX_MUTE3, FX_SOLO3, FX_MUTE4, FX_SOLO4, FX_MUTE5,                                 /* C5 C#5 D5 D#5 E5 */
    FX_LP, FX_SOLO5, FX_HP};                                                          /* F5 F#5 G5 */
static const char *const FX_LABEL[EN_NFX] = {      /* M: mute, S: solo (the menu's title says so) */
    "RPT 1/2", "RPT 1/4", "RPT 1/6", "RPT 1/8", "RPT1/16", "RPT1/32", "REVERSE", "TAPESTP",
    "M:KICK", "M:HATS", "M:SNARE", "M:HOOK", "M:BASS", "M:KEYS", "LOWPASS", "HIPASS",
    "SCRATCH", "CUTS", "THROW", "CRUSH", "FILL",
    "S:KICK", "S:HATS", "S:SNARE", "S:HOOK", "S:BASS", "S:KEYS"};
/* the white keys, in order: the sequencer's steps; the black keys, in order */
static const uint8_t WHITE_KEY[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t BLACK_KEY[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
#define SEQ_HOLD 400u                  /* SEQ held this long: the sequencer */
#define DROP_HOLD 500u                 /* SAVE held this long: the drop, on the next bar */
#define HELP_HOLD 900u
#define KIT_QUIET 3000u                /* anything left unwritten: this long after a change, while stopped */
#define GLOB_QUIET 2000u               /* the theme, Tune, MIDI out: written this long after a change */
#define FACTORY_HOLD 1500u             /* SAVE held this long on Global: the piece to its factory settings */

/* ---------------------------------------------------------------- themes --- */
/* five looks for the screen (Global > Theme): a ground, its panel and lines, the text, an accent for what is
 * happening now, a primary for the music in three shades (the pad and the chord; the acid; the drone),
 * the drums' colour, and a colour for the sections and freeze. Each layer has a dark tint for shapes at rest. */
typedef struct {
    uint16_t bg, panel, line, dim, text, acc, pad, pad_t, acid, acid_t, bass, bass_t, pulse, pulse_t, frost;
} theme_t;
/* The first is BAP-1's own, the pad machine: a warm grey panel, ink, cream and one red, as an MPC's face. It has
 * its own drawing too (PADS below): a dark bar for a header, sixteen pads for the bar's steps, knobs as dark caps
 * with a pointer. The five after it are HYP-1's looks, drawn HYP-1's way. */
#define PADS (ui.theme == 0)
#define K_CREAM RGB(243, 239, 230)
static const theme_t THEMES[EN_NTHEME] = {
    {RGB(217, 214, 207), RGB(191, 187, 178), RGB(168, 164, 156), RGB(85, 82, 76), RGB(28, 27, 25), RGB(200, 50, 31),
     RGB(28, 27, 25), RGB(191, 187, 178), RGB(200, 50, 31), RGB(222, 170, 160), RGB(60, 58, 54), RGB(168, 164, 156),
     RGB(200, 50, 31), RGB(222, 170, 160), RGB(40, 96, 150)},
    /* Synth: charcoal, a cyberpunk purple, orange */
    {RGB(22, 21, 27), RGB(40, 36, 50), RGB(62, 56, 76), RGB(142, 134, 162), RGB(238, 234, 246), RGB(255, 128, 32),
     RGB(164, 76, 255), RGB(68, 40, 104), RGB(214, 128, 255), RGB(78, 50, 104), RGB(118, 70, 214), RGB(52, 36, 88),
     RGB(206, 196, 226), RGB(66, 60, 82), RGB(255, 150, 64)},
    /* Acid: black, a 303's yellow-green, hot pink */
    {RGB(12, 13, 10), RGB(30, 34, 24), RGB(52, 60, 40), RGB(140, 152, 118), RGB(236, 242, 222), RGB(255, 60, 160),
     RGB(196, 255, 40), RGB(54, 72, 16), RGB(240, 255, 120), RGB(70, 80, 30), RGB(120, 200, 30), RGB(40, 62, 14),
     RGB(210, 220, 190), RGB(56, 62, 46), RGB(255, 90, 180)},
    /* Ice: deep navy, cyan, a cold pink */
    {RGB(10, 16, 28), RGB(22, 34, 54), RGB(38, 56, 84), RGB(120, 150, 186), RGB(226, 240, 255), RGB(255, 84, 130),
     RGB(0, 200, 255), RGB(10, 56, 84), RGB(120, 228, 255), RGB(26, 70, 96), RGB(40, 130, 230), RGB(16, 44, 82),
     RGB(196, 216, 236), RGB(48, 64, 86), RGB(255, 120, 160)},
    /* Ember: black-brown, red, amber */
    {RGB(20, 12, 10), RGB(40, 24, 20), RGB(70, 40, 34), RGB(170, 130, 116), RGB(250, 232, 220), RGB(255, 176, 32),
     RGB(255, 46, 66), RGB(92, 20, 26), RGB(255, 110, 90), RGB(96, 38, 32), RGB(200, 40, 40), RGB(72, 18, 18),
     RGB(230, 200, 186), RGB(82, 56, 50), RGB(255, 200, 80)},
    /* Phosphor: a green screen's black, its green, a brighter green */
    {RGB(6, 14, 8), RGB(14, 32, 18), RGB(26, 58, 32), RGB(80, 160, 96), RGB(170, 255, 190), RGB(220, 255, 120),
     RGB(60, 255, 120), RGB(14, 70, 30), RGB(150, 255, 170), RGB(24, 76, 40), RGB(30, 190, 90), RGB(10, 56, 26),
     RGB(120, 220, 140), RGB(20, 52, 28), RGB(240, 255, 140)},
};
static const theme_t *th = &THEMES[0];
#define K_BG (th->bg)
#define K_PANEL (th->panel)
#define K_LINE (th->line)
#define K_DIM (th->dim)
#define K_TEXT (th->text)
#define K_ACC (th->acc)
#define K_PAD (th->pad)
#define K_PAD_T (th->pad_t)
#define K_ACID (th->acid)
#define K_ACID_T (th->acid_t)
#define K_BASS (th->bass)
#define K_BASS_T (th->bass_t)
#define K_PULSE (th->pulse)
#define K_PULSE_T (th->pulse_t)
#define K_FROST (th->frost)

uint32_t ui_splash_ms = 3200u;           /* the boot cards: RedtailWorks, then HYP-1 (the host's tests set 0) */

static struct {
    uint8_t view, last_dial;
    uint32_t btn, keys, btn_used;
    uint32_t enc_t[NE];
    uint8_t enc_run[NE];               /* detents in the current quick run, per knob (accel) */
    uint32_t down_t[NB];               /* when each button went down */
    uint32_t turn_t;                   /* the last knob turn */
    uint8_t help;                      /* a button's card is up: the button + 1 */
    uint8_t save_held;                 /* SAVE held long enough: the drop was asked for this hold */
    uint8_t seq_held;                  /* SEQ held long enough: the sequencer opened this hold */
    uint8_t fx_menu;                   /* the FX menu is on: the keys are effects */
    uint32_t fx_mask;                  /* the effects held (and locked), as last sent */
    uint32_t fx_lock;                  /* the effects locked on (lock mode: SAVE held in FX) */
    uint8_t lock_mode;                 /* SAVE held in the FX menu: keys tapped lock and unlock */
    uint32_t lock_keys;                /* keys pressed in lock mode: not effects while they're held */
    uint8_t lane;                      /* the sequencer's lane (OCT- / OCT+) */
    uint8_t slot;                      /* the song page's slot (OCT- / OCT+) */
    uint8_t step;                      /* the bass's or the chops' step being written (its white key) */
    uint8_t line_held;                 /* ARP, ENV or LFO held long enough: its sequencer opened this hold */
    uint8_t scene, scene_on;           /* the Scenes page's scene (OCT- / OCT+); the scene on (1..4), 0 none */
    uint8_t pads, rec;                 /* pad mode (SEL + SEQ): the keys strike drums and slices; REC: what is struck is written */
    uint8_t key_pad[NKEYS];            /* a key held as a pad: 1 + its slice (0: not one) */
    uint32_t tap_t;                    /* tap tempo (HOME held, REC tapped): the last tap */
    uint32_t undo_t;                   /* the last edit a sequencer's undo remembers a state before */
    uint8_t save_global;               /* SAVE went down on Global: the piece is stored when it comes up */
    uint8_t store_wait;                /* a store while playing: the music fading out to write it (store_tick) */
    uint32_t store_t;
    char store_msg[12];
    uint8_t factory_done;              /* SAVE held on Global: the piece went back to its factory settings */
    uint32_t shift_keys;               /* keys pressed while SEL (shift) was held: not notes, not effects */
    uint8_t piece_q;                   /* a piece waiting for the bar (SEL + PRESETS): its number + 1 */
    uint8_t shift_hint;                /* SEL held alone: its hint shown this hold */
    uint8_t key_voice[NKEYS];          /* a key playing a voice: its EN_V_* + 1 (the note-off goes there) */
    uint8_t splash, theme;             /* the boot cards are up (2: the HYP-1 card); the theme drawn */
    uint8_t splash_step;               /* the HYP-1 card's steps lit */
    uint32_t boot_t, act_t;
    char msg[2][24];
    uint32_t msg_until;
    int8_t touched;                    /* the knob turned last (0..3), shown bright for a moment */
    uint32_t touch_until;
    uint32_t frame;
    uint32_t sig[3];                   /* what each band shows: redrawn when it changes */
} ui;

static void say(const char *a, const char *b)
{
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
}
void ui_say(const char *a, const char *b) { say(a, b); }

static void itoa_u(uint32_t v, char *b)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

int ui_dirty(void) { return project_pending(); }

static void edited(void) { proj.edited |= 1u << proj.piece; }   /* the piece changed */

static int pool_count(uint32_t p)
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return n;
}
static uint32_t pool_abs(void)                 /* the pool as absolute pitch classes */
{
    uint32_t p = proj.pool, r = (uint32_t)proj.par[P_ROOT];
    return ((p << r) | (p >> (12u - r))) & 0xFFFu;
}
static const char *mode_name(void)
{
    return proj.pool == EN_MODE_POOL[proj.par[P_MODE]] ? EN_MODE_NAME[proj.par[P_MODE]] : "Custom";
}

/* ------------------------------------------------------------ values --- */
static int line_note(int s);
static int line_mark(int s);
static int line_chop(int s);
static int line_hook(int s);
static int line_hlen(int s);
static void undo_mark(void);
static int knob_field(int k, int *p, int *sh, int *mask, int *hi, int *kind)   /* a knob on a packed field (amb.h) */
{
    switch (k) {
    case K_SG_TYPE: *p = P_SG + ui.slot, *sh = 0, *mask = 7, *hi = 6, *kind = 0; return 1;
    case K_SG_PAT: *p = P_SG + ui.slot, *sh = 3, *mask = 7, *hi = EN_NPAT - 1, *kind = 1; return 1;
    case K_SG_LEN: *p = P_SG + ui.slot, *sh = 6, *mask = 3, *hi = 3, *kind = 2; return 1;
    case K_BS_NOTE: *p = P_BS + ui.step / 2, *sh = 7 * (ui.step & 1), *mask = 31, *hi = 21, *kind = 3; return 1;
    case K_BS_ACC: *p = P_BS + ui.step / 2, *sh = 7 * (ui.step & 1) + 5, *mask = 3, *hi = 3, *kind = 4; return 1;
    case K_CS: *p = P_CS + ui.step / 3, *sh = 4 * (ui.step % 3), *mask = 15, *hi = 9, *kind = 5; return 1;
    case K_HS_NOTE: *p = P_HS + ui.step / 2, *sh = 7 * (ui.step & 1), *mask = 31, *hi = 12, *kind = 6; return 1;
    case K_HS_LEN: *p = P_HS + ui.step / 2, *sh = 7 * (ui.step & 1) + 5, *mask = 3, *hi = 3, *kind = 7; return 1;
    }
    return 0;
}
static int knob_par(int k)                     /* a knob's parameter (the sequencer's: its lane's) */
{
    int p, sh, mask, hi, kind;
    if (k == K_LVL)
        return P_LANE_LVL(ui.lane);
    if (k == K_TUNE)
        return P_LANE_TUNE(ui.lane);
    if (k == K_DEC)
        return P_LANE_DEC(ui.lane);
    if (knob_field(k, &p, &sh, &mask, &hi, &kind))
        return p;
    return k < P_NPARAMS ? k : -1;
}
static int knob_get(int k)
{
    int p, sh, mask, hi, kind;
    if (k == K_BS_NOTE)
        return line_note(ui.step);
    if (k == K_BS_ACC)
        return line_mark(ui.step);
    if (k == K_CS)
        return line_chop(ui.step);
    if (k == K_HS_NOTE)
        return line_hook(ui.step);
    if (k == K_HS_LEN)
        return line_hlen(ui.step);
    if (knob_field(k, &p, &sh, &mask, &hi, &kind))
        return proj.par[p] >> sh & mask;
    p = knob_par(k);
    return p >= 0 ? proj.par[p] : 0;
}
static void knob_range(int k, int *lo, int *hi)
{
    int p, sh, mask, kind;
    if (knob_field(k, &p, &sh, &mask, hi, &kind)) {
        *lo = 0;
        return;
    }
    p = knob_par(k);
    *lo = p >= 0 ? en_param_info(p)->lo : 0;
    *hi = p >= 0 ? en_param_info(p)->hi : 0;
}
static void knob_text(int k, char *b)
{
    int p, sh, mask, hi, kind;
    if (knob_field(k, &p, &sh, &mask, &hi, &kind)) {
        en_field_text(kind, knob_get(k), b);
        return;
    }
    p = knob_par(k);
    if (p >= 0)
        en_param_text(p, proj.par[p], b);
    else
        b[0] = 0;
}

static void line_adopt(int v);
static void knob_set(int k, int v)
{
    int lo, hi, p = knob_par(k);
    if (k == K_BS_NOTE || k == K_BS_ACC)         /* a step written over the algorithm's line: the line is yours from here */
        line_adopt(V_BSEQ);
    else if (k == K_CS)
        line_adopt(V_CSEQ);
    else if (k == K_HS_NOTE || k == K_HS_LEN)
        line_adopt(V_HSEQ);
    if (k >= K_BS_NOTE && k <= K_HS_LEN)
        undo_mark();
    if (p < 0)
        return;
    knob_range(k, &lo, &hi);
    v = v < lo ? lo : v > hi ? hi : v;
    if (v == knob_get(k))
        return;
    {
        int fp, sh, mask, fh, kind;
        if (knob_field(k, &fp, &sh, &mask, &fh, &kind))
            v = (proj.par[p] & ~(mask << sh)) | v << sh;
    }
    proj.par[p] = (int16_t)v;
    en_set(p, v);
    if (p == P_PRODUCER && v > 0) {              /* a producer: his habits, set on the other pages' knobs */
        static const int16_t PRO[5][32] = {
            /* Dilla: straight hats, the snare rushed, the bass well behind, a played sine bass, chords pushed */
            {P_STYLE, 2, P_SWING, 30, P_SW_HAT, 0, P_LOOSE, 90, P_AC_LATE, 70, P_PUSH, 1, P_AC_WAVE, 2, P_LOFI, 2, P_SLOW, 3, P_CH_REV, 10, P_CH_OCT, 10, P_KK_SKIP, 1, P_SHAKER, 40, P_AC_BARS, 2, P_CH_ALT, 0, -1, 0},
            /* Premier: stabs re-struck, tight, an MPC60 */
            {P_STYLE, 0, P_SWING, 36, P_SW_HAT, 36, P_LOOSE, 20, P_AC_LATE, 0, P_PUSH, 0, P_AC_WAVE, 0, P_LOFI, 2, P_SLOW, 4, P_CH_REV, 0, P_CH_OCT, 0, P_KK_SKIP, 0, P_SHAKER, 0, P_AC_BARS, 0, P_CH_ALT, 3, -1, 0},
            /* Pete Rock: the loop, horns, the bass filtered off the record, an SP-1200, hats straight */
            {P_STYLE, 1, P_SWING, 56, P_SW_HAT, 0, P_LOOSE, 15, P_AC_LATE, 0, P_PUSH, 0, P_AC_WAVE, 1, P_LOFI, 0, P_SLOW, 5, P_DR_INST, 0, P_STABS, 50, -1, 0},
            /* RZA: slowed far, off pitch, a piano, loose */
            {P_STYLE, 2, P_SWING, 20, P_SW_HAT, 20, P_LOOSE, 60, P_AC_LATE, 30, P_PUSH, 0, P_AC_WAVE, 2, P_LOFI, 1, P_SLOW, 7, P_PADTONE, 1, P_WOBBLE, 45, -1, 0},
            /* Madlib: the loop barely touched, dusty */
            {P_STYLE, 1, P_SWING, 40, P_SW_HAT, 40, P_LOOSE, 50, P_AC_LATE, 20, P_PUSH, 0, P_AC_WAVE, 1, P_LOFI, 0, P_SLOW, 5, P_CH_REV, 0, P_CH_OCT, 0, -1, 0},
        };
        const int16_t *q = PRO[(v - 1) % 5];
        for (; q[0] >= 0; q += 2) {
            proj.par[q[0]] = q[1];
            en_set(q[0], q[1]);
        }
    }
    if (en_par_global(p))
        project_globals();                       /* the player's: stored at once */
    else
        edited();
}

/* knob acceleration by speed (X0X's): a few clicks are one step each however quick, so small
 * corrections stay exact; a longer quick turn speeds up to 8 a detent, so half a turn sweeps 0-100.
 * Small ranges never accelerate. */
static uint8_t accel_off;              /* the host simulator's "spin": exact steps */
static int32_t accel(int role, int32_t s, int range)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (!a)
        return s;
    if (a > 1)
        dt /= a;                                      /* per detent */
    ui.enc_run[role] = (uint8_t)(dt < 60u ? (ui.enc_run[role] + a > 255u ? 255u : ui.enc_run[role] + a) : a);
    if (range <= 24 || accel_off || ui.enc_run[role] < 4u)
        return s;
    m = dt < 12u ? 8u : dt < 25u ? 5u : dt < 45u ? 3u : 1u;
    if (range < 100 && m > 3u)
        m = 3u;
    return s * (int32_t)m;
}

static void turn(int role, int k, int32_t e)
{
    int lo, hi;
    if (!e || k == K_NONE)
        return;
    knob_range(k, &lo, &hi);
    knob_set(k, knob_get(k) + accel(role, e, hi - lo));
}

/* ------------------------------------------------------------- the pool --- */
static void toggle_note(int pc)                 /* a key: its note in or out of the scale */
{
    int rel = (pc - proj.par[P_ROOT] + 12) % 12;
    uint32_t p = proj.pool ^ (1u << rel);
    if (rel == 0) {
        say("THE ROOT STAYS", "(GLOBAL)");
        return;
    }
    if (pool_count(p) < 3) {
        say("3 NOTES", "AT LEAST");
        return;
    }
    proj.pool = (uint16_t)p;
    en_pool(p);
    edited();
    say(p >> rel & 1u ? "ADDED" : "REMOVED", EN_NOTE_NAME[pc]);
}

static void set_mode(int m)
{
    m = (m % EN_NMODES + EN_NMODES) % EN_NMODES;
    proj.par[P_MODE] = (int16_t)m;
    proj.pool = EN_MODE_POOL[m];
    en_set(P_MODE, m);
    en_pool(proj.pool);
    edited();
    say("MODE", EN_MODE_NAME[m]);
}

static void caps(char *d, const char *s, int n);

static void set_piece(int i)                    /* the piece playing kept as it is; piece i as it was left */
{
    project_piece(i);
    project_apply();
    en_seed(plat_ms());
    en_regrow();
    {
        char t[12] = "PIECE ";
        caps(t + 6, piece_name(proj.piece), 4);
        say(t, project_saved(proj.piece) ? "STORED" : "FACTORY");
    }
}

/* into flash now. Writing it stops the chip a moment (it runs from the same flash), so while the music
 * plays it fades out (en_hush), holds still while the store is written, and fades back in where it was:
 * a short pause, not a cut. Stopped: at once. */
static void store_now(const char *done)
{
    int i;
    for (i = 0; done[i] && i < (int)sizeof ui.store_msg - 1; i++)
        ui.store_msg[i] = done[i];
    ui.store_msg[i] = 0;
    if (en_playing) {
        en_hush(1);
        ui.store_wait = 1;
        ui.store_t = plat_ms();
        say("STORING", 0);
    } else {
        say(ui.store_msg, project_flush() == 0 ? 0 : "NOT WRITTEN");
    }
}
static void store_tick(void)                    /* the music faded out (or long enough): write, then back in */
{
    if (!ui.store_wait || (!en_hushed && plat_ms() - ui.store_t < 150u))
        return;
    ui.store_wait = 0;
    say(ui.store_msg, project_flush() == 0 ? 0 : "NOT WRITTEN");
    en_hush(0);
}

static void piece_store(void)                   /* Global, SAVE: the piece as it is, stored */
{
    char t[12] = "STORED ";
    project_piece_save();
    caps(t + 7, piece_name(proj.piece), 4);
    store_now(t);
}

static void piece_factory(void)                 /* Global, SAVE held: back to the factory settings */
{
    char t[12] = "FACTORY ";
    project_piece_factory();
    project_apply();
    en_regrow();
    caps(t + 8, piece_name(proj.piece), 4);
    store_now(t);
}

/* ------------------------------------------------------------ the kit --- */
static int seq_pat(void) { return proj.par[P_PATTERN]; }   /* the pattern the sequencer edits: the one chosen */

static void step_toggle(int s)                  /* a hit on or off: the lane's step s (its white key) */
{
    volatile uint16_t *p = &en_pats[seq_pat()][ui.lane];
    undo_mark();
    *p = (uint16_t)(*p ^ (1u << s));
    en_soft[seq_pat()][ui.lane] = (uint16_t)(en_soft[seq_pat()][ui.lane] & ~(1u << s));
    edited();
}
static void step_soft(int s)                    /* EDIT held, a step's key: a soft hit there (a ghost note), or a full one again */
{
    volatile uint16_t *p = &en_pats[seq_pat()][ui.lane], *q = &en_soft[seq_pat()][ui.lane];
    undo_mark();
    if (!(*p >> s & 1u))
        *p = (uint16_t)(*p | 1u << s), *q = (uint16_t)(*q | 1u << s);
    else
        *q = (uint16_t)(*q ^ (1u << s));
    edited();
    say(*q >> s & 1u ? "SOFT HIT" : "FULL HIT", 0);
}

/* ------------------------------------------------------------- shift --- */
static void pat_name(int i, char *t)            /* "PATTERN 3" */
{
    const char *p = "PATTERN ";
    while (*p)
        *t++ = *p++;
    *t++ = (char)('1' + i);
    *t = 0;
}

static void say_mutes(const char *a, int m);
static void undo_mark(void);
static void shift_key(int key)                  /* a key pressed with SEL held */
{
    char t[16];
    int i;
    for (i = 0; i < EN_NPAT; i++)
        if (WHITE_KEY[i] == key) {               /* white 1-6: the pattern */
            knob_set(P_PATTERN, i);
            pat_name(i, t);
            say(t, en_playing && en_pat_now != i ? "NEXT BAR" : 0);
            return;
        }
    if (ui.view != V_SEQ) {
        for (i = 0; i < 4; i++)
            if (BLACK_KEY[i] == key) {           /* black 1-4: that mute scene on, or off again */
                static const char *const N[4] = {"SCENE 1", "SCENE 2", "SCENE 3", "SCENE 4"};
                ui.scene_on = (uint8_t)(ui.scene_on == i + 1 ? 0 : i + 1);
                if (ui.scene_on)
                    say_mutes(N[i], proj.par[P_SCENE + i]);
                else
                    say(N[i], "OFF");
            }
        return;
    }
    for (i = 0; i < EN_NPAT; i++)
        if (BLACK_KEY[i] == key) {               /* the sequencer, black 1-6: the pattern copied there */
            int from = seq_pat(), l;
            if (i == from) {
                say("THAT'S THIS", "PATTERN");
                return;
            }
            undo_mark();
            for (l = 0; l < EN_NLANE; l++)
                en_pats[i][l] = en_pats[from][l], en_soft[i][l] = en_soft[from][l];
            edited();
            pat_name(i, t);
            say("COPIED TO", t);
            return;
        }
}

static void shift_lane(int restore)             /* the sequencer: SEL + OCT-, the lane cleared; OCT+, the piece's own */
{
    static uint16_t f[EN_NPAT][EN_NLANE];
    char t[16];
    uint16_t v = 0;
    if (restore) {
        en_piece_pats(proj.piece, f);
        v = f[seq_pat()][ui.lane];
    }
    en_pats[seq_pat()][ui.lane] = v;
    edited();
    caps(t, EN_LANE_NAME[ui.lane], sizeof t);
    say(t, restore ? "FACTORY" : "CLEARED");
}

/* ------------------------------------------------------------ buttons --- */
static void set_view(int v)
{
    ui.view = (uint8_t)v;
    if (v < NDIAL)
        ui.last_dial = (uint8_t)v;
    ui.touched = -1;
}

static int dial_of(int v)                       /* a sequencer's own page among the dials */
{
    return v == V_SEQ ? V_DRUMS : v == V_BSEQ ? V_ACLINE : v == V_CSEQ ? V_SAMPLE : v == V_HSEQ ? V_DRENV : v;
}

static void par_put(int p, int v)               /* a parameter set, off any knob */
{
    proj.par[p] = (int16_t)v;
    en_set(p, v);
}

/* The bass and the chops written by hand, as the drums are in the sequencer: ARP held opens the bass's steps,
 * ENV held the chops'. What was playing is copied in to start from (and Pattern or Chops goes to User); a white
 * key picks a step, the same key again turns it off or on, and the knobs set the step picked. */
static void line_adopt(int v)                   /* what is playing becomes the steps written (and Pattern, or Chops, User) */
{
    int s;
    if (v == V_BSEQ && proj.par[P_AC_PAT] != EN_AC_USER) {
        for (s = 0; s < 16; s++) {
            const int on = (int)(en_acid_gate >> s & 1u), o = en_acid_oct[s] < -1 ? -1 : en_acid_oct[s] > 1 ? 1 : en_acid_oct[s];
            const int n = (on ? 1 + en_acid_off[s] % 7 + 7 * (o + 1) : 0) | ((int)(en_acid_acc >> s & 1u) | (int)(en_acid_slide >> s & 1u) << 1) << 5;
            const int p = P_BS + s / 2, sh = 7 * (s & 1);
            proj.par[p] = (int16_t)((proj.par[p] & ~(127 << sh)) | n << sh);
        }
        for (s = 0; s < 8; s++)
            en_set(P_BS + s, proj.par[P_BS + s]);
        par_put(P_AC_PAT, EN_AC_USER);
        edited();
    } else if (v == V_CSEQ && proj.par[P_CH_PAT] != EN_CH_USER) {
        for (s = 0; s < 16; s++) {
            const int p = P_CS + s / 3, sh = 4 * (s % 3);
            proj.par[p] = (int16_t)((proj.par[p] & ~(15 << sh)) | en_chop_step(s) << sh);
        }
        for (s = 0; s < 6; s++)
            en_set(P_CS + s, proj.par[P_CS + s]);
        par_put(P_CH_PAT, EN_CH_USER);
        edited();
    } else if (v == V_HSEQ && proj.par[P_HK_PAT] != EN_HK_USER) {
        for (s = 0; s < 16; s++) {
            const int p = P_HS + s / 2, sh = 7 * (s & 1);
            proj.par[p] = (int16_t)((proj.par[p] & ~(127 << sh)) | (en_hook_note(s) | en_hook_len(s) << 5) << sh);
        }
        for (s = 0; s < 8; s++)
            en_set(P_HS + s, proj.par[P_HS + s]);
        par_put(P_HK_PAT, EN_HK_USER);
        edited();
    }
}

/* a step as the page shows it: the one written (User), else the one the algorithm is playing, so the page is
 * always the line heard; turning Pattern (or Chops) shows the new line at once, and the first edit adopts it */
static int line_note(int s)
{
    int o;
    if (proj.par[P_AC_PAT] == EN_AC_USER)
        return EN_BS_NOTE(proj.par, s);
    if (!(en_acid_gate >> s & 1u))
        return 0;
    o = en_acid_oct[s] < -1 ? -1 : en_acid_oct[s] > 1 ? 1 : en_acid_oct[s];
    return 1 + en_acid_off[s] % 7 + 7 * (o + 1);
}
static int line_mark(int s)
{
    return proj.par[P_AC_PAT] == EN_AC_USER ? EN_BS_ACC(proj.par, s) : (int)(en_acid_acc >> s & 1u) | (int)(en_acid_slide >> s & 1u) << 1;
}
static int line_chop(int s) { return proj.par[P_CH_PAT] == EN_CH_USER ? EN_CS(proj.par, s) : en_chop_step(s); }
static int line_hook(int s) { return proj.par[P_HK_PAT] == EN_HK_USER ? EN_HS_NOTE(proj.par, s) : en_hook_note(s); }
static int line_hlen(int s) { return proj.par[P_HK_PAT] == EN_HK_USER ? EN_HS_LEN(proj.par, s) : en_hook_len(s); }
static int is_seq(int v) { return v == V_SEQ || v == V_BSEQ || v == V_CSEQ || v == V_HSEQ; }

/* a sequencer's undo and its clipboard (SEL + REC: back to before the last edits; SEL + FX: the pattern or
 * the line copied; SEL + SAVE: it written here). One state back: the drums' patterns and soft hits, the
 * three lines and which of them are the player's. */
typedef struct {
    uint16_t pats[EN_NPAT][EN_NLANE], soft[EN_NPAT][EN_NLANE];
    int16_t bs[8], cs[6], hs[8], which[3];
    uint8_t have;
} seq_state_t;
static seq_state_t undo_st;
static struct { uint16_t pat[EN_NLANE], soft[EN_NLANE]; int16_t line[8]; uint8_t kind; } clip;   /* kind: 0 none, else 1 + the page */
static void seq_get(seq_state_t *u)
{
    int p, l;
    for (p = 0; p < EN_NPAT; p++)
        for (l = 0; l < EN_NLANE; l++)
            u->pats[p][l] = en_pats[p][l], u->soft[p][l] = en_soft[p][l];
    for (p = 0; p < 8; p++)
        u->bs[p] = proj.par[P_BS + p], u->hs[p] = proj.par[P_HS + p];
    for (p = 0; p < 6; p++)
        u->cs[p] = proj.par[P_CS + p];
    u->which[0] = proj.par[P_AC_PAT], u->which[1] = proj.par[P_CH_PAT], u->which[2] = proj.par[P_HK_PAT];
    u->have = 1;
}
static void seq_put(const seq_state_t *u)
{
    int p, l;
    for (p = 0; p < EN_NPAT; p++)
        for (l = 0; l < EN_NLANE; l++)
            en_pats[p][l] = u->pats[p][l], en_soft[p][l] = u->soft[p][l];
    for (p = 0; p < 8; p++)
        par_put(P_BS + p, u->bs[p]), par_put(P_HS + p, u->hs[p]);
    for (p = 0; p < 6; p++)
        par_put(P_CS + p, u->cs[p]);
    par_put(P_AC_PAT, u->which[0]), par_put(P_CH_PAT, u->which[1]), par_put(P_HK_PAT, u->which[2]);
    edited();
}
static void undo_mark(void)                     /* before an edit: the state to go back to (a run of edits is one) */
{
    if (!undo_st.have || plat_ms() - ui.undo_t > 1500u)
        seq_get(&undo_st);
    ui.undo_t = plat_ms();
}
static void seq_clip(int b)                     /* SEL + REC, FX or SAVE in a sequencer */
{
    int i;
    if (b == B_REC) {
        if (!undo_st.have) {
            say("UNDO", "NOTHING YET");
            return;
        }
        {
            static seq_state_t now;
            seq_get(&now);
            seq_put(&undo_st);
            undo_st = now;                       /* (and again: forward) */
        }
        ui.undo_t = 0;
        say("UNDO", "AGAIN: REDO");
    } else if (b == B_FX) {
        clip.kind = (uint8_t)(1 + ui.view);
        if (ui.view == V_SEQ)
            for (i = 0; i < EN_NLANE; i++)
                clip.pat[i] = en_pats[seq_pat()][i], clip.soft[i] = en_soft[seq_pat()][i];
        else {
            const int from = ui.view == V_BSEQ ? V_BSEQ : ui.view == V_CSEQ ? V_CSEQ : V_HSEQ;
            line_adopt(from);                    /* (what is heard, as steps) */
            for (i = 0; i < 8; i++)
                clip.line[i] = proj.par[(from == V_BSEQ ? P_BS : from == V_CSEQ ? P_CS : P_HS) + (from == V_CSEQ && i > 5 ? 5 : i)];
        }
        say("COPIED", ui.view == V_SEQ ? "THE PATTERN" : "THE LINE");
    } else {
        if (clip.kind != 1 + ui.view) {
            say("PASTE", clip.kind ? "NOT THIS KIND" : "NOTHING COPIED");
            return;
        }
        undo_mark();
        if (ui.view == V_SEQ) {
            for (i = 0; i < EN_NLANE; i++)
                en_pats[seq_pat()][i] = clip.pat[i], en_soft[seq_pat()][i] = clip.soft[i];
        } else {
            const int base = ui.view == V_BSEQ ? P_BS : ui.view == V_CSEQ ? P_CS : P_HS, n = ui.view == V_CSEQ ? 6 : 8;
            line_adopt(ui.view);
            for (i = 0; i < n; i++)
                par_put(base + i, clip.line[i]);
        }
        edited();
        say("PASTED", 0);
    }
}

/* the mutes of a scene or a song slot, said: KICK HATS ... */
static void say_mutes(const char *a, int m)
{
    char t[12];
    en_param_text(P_SCENE, m, t);
    say(a, t);
}
static void cs_put(int st, int v)               /* a chop's step written */
{
    const int p = P_CS + st / 3, sh = 4 * (st % 3);
    par_put(p, (proj.par[p] & ~(15 << sh)) | v << sh);
}
/* PAD MODE (SEL + SEQ): white keys 1 to 6 strike the kick, the snare, the clap, the hat, the open hat and the
 * perc; white keys 9 to 16 the record's eight slices. With REC on (REC, in pad mode) and the music playing,
 * what is struck is written at the step playing: a drum into the pattern playing, a slice into the chops. */
static void pad_key(int key, int on)
{
    int s, w = -1;
    for (s = 0; s < 16; s++)
        if (WHITE_KEY[s] == key)
            w = s;
    if (w < 0 || (w >= EN_NLANE && w < 8))
        return;
    if (!on) {
        if (ui.key_pad[key] > 1)
            en_note(EN_V_CHOPS, ui.key_pad[key] - 2, 0);
        ui.key_pad[key] = 0;
        return;
    }
    if (w < EN_NLANE) {
        en_note(EN_V_DRUMS, w, 1);
        ui.key_pad[key] = 1;
        if (ui.rec && en_playing) {
            undo_mark();
            en_pats[en_pat_now][w] = (uint16_t)(en_pats[en_pat_now][w] | 1u << (en_drum_pos & 15));
            en_soft[en_pat_now][w] = (uint16_t)(en_soft[en_pat_now][w] & ~(1u << (en_drum_pos & 15)));
            edited();
        }
    } else {
        en_note(EN_V_CHOPS, w - 8, 1);
        ui.key_pad[key] = (uint8_t)(2 + w - 8);
        if (ui.rec && en_playing) {
            undo_mark();
            line_adopt(V_CSEQ);
            cs_put(en_drum_pos & 15, 1 + w - 8);
            edited();
        }
    }
}
static void tap_tempo(void)
{
    const uint32_t now = plat_ms(), dt = now - ui.tap_t;
    char t[8];
    ui.tap_t = now;
    if (dt < 250u || dt > 1500u) {
        say("TAP", "AGAIN");
        return;
    }
    {
        const int bpm = (int)((60000u + dt / 2u) / dt), was = proj.par[P_TEMPO];
        knob_set(P_TEMPO, dt > 0 && fm_fabsf((float)(bpm - was)) < 12.0f ? (was + bpm + 1) / 2 : bpm);   /* near: eased toward */
    }
    itoa_u((uint32_t)proj.par[P_TEMPO], t);
    say("TAP TEMPO", t);
}

static void line_open(int v)
{
    set_view(v);
}

static void line_key(int s)                     /* a white key in one of them */
{
    if (s != ui.step) {
        ui.step = (uint8_t)s;
    } else if (ui.view == V_BSEQ) {
        knob_set(K_BS_NOTE, knob_get(K_BS_NOTE) ? 0 : 8);   /* off, or on at the chord's root */
    } else if (ui.view == V_HSEQ) {
        knob_set(K_HS_NOTE, knob_get(K_HS_NOTE) ? 0 : 3);   /* off, or on at the tonic */
    } else {
        knob_set(K_CS, knob_get(K_CS) ? 0 : 1 + (s >> 1));   /* runs on, or the slice that belongs there */
    }
    ui.touched = -1;
}

static int voice_of(int v)                      /* the voice page v belongs to (EN_V_*), or -1 */
{
    if (v >= V_PAD && v <= V_SAMPLE)
        return EN_V_PAD;
    if (v >= V_DRONE && v <= V_DRENV)
        return EN_V_DRONE;
    if (v >= V_ACID && v <= V_ACTONE)
        return EN_V_ACID;
    return -1;
}
static const int SOUND_PAR[3] = {P_PADTONE, P_DR_INST, P_AC_WAVE};
static const int HAND_PAR[3] = {P_PAD_MAN, P_DR_MAN, P_AC_MAN};   /* off the algorithm: played by hand */
static int by_hand(int vc) { return vc >= 0 && proj.par[HAND_PAR[vc]] != 0; }
static int kit_view(int v) { return v == V_DRUMS || v == V_KIT || v == V_SEQ; }

static void shift_sound(int d)                  /* SEL + ALGORITHM: the voice's next sound, or the whole kit's */
{
    char a[16], b[16];
    int vc = voice_of(ui.view);
    if (vc >= 0) {
        static const char *const WHO[3] = {"KEYS", "HOOK", "BASS"};
        int p = SOUND_PAR[vc];
        {
            const int ns = en_param_info(p)->hi + 1;   /* as many sounds as the voice has */
            knob_set(p, (proj.par[p] + d + ns) % ns);
        }
        en_param_text(p, proj.par[p], b);
        caps(a, b, sizeof a);
        say(WHO[vc], a);
    } else if (kit_view(ui.view)) {             /* the drums: all four to the next kit */
        int k = (proj.par[P_KIT_KICK] + d + EN_NKIT) % EN_NKIT;
        knob_set(P_KIT_KICK, k);
        knob_set(P_KIT_SNARE, k);
        knob_set(P_KIT_HAT, k);
        knob_set(P_KIT_PERC, k);
        caps(a, EN_KIT_NAME[k], sizeof a);
        say("KIT", a);
    } else {
        say("SOUND", "ON A VOICE'S PAGE");
    }
}

static int oct_par(int v)                       /* what OCT moves on page v */
{
    if (v >= V_PAD && v <= V_SAMPLE)
        return P_PAD_OCT;
    if (v >= V_DRONE && v <= V_DRENV)
        return P_BASSOCT;
    if (v >= V_ACID && v <= V_ACTONE)
        return P_AC_OCT;
    return P_OCT;
}

static int group_of(int v)
{
    int g;
    for (g = 0; g < NGROUP; g++)
        if (v >= GROUP[g].first && v < GROUP[g].first + GROUP[g].n)
            return g;
    return -1;
}

static void button(int b)
{
    int g;
    for (g = 0; g < NGROUP; g++)                 /* a page's button: its page, or the next in its group */
        if (GROUP[g].btn == b) {
            int v = ui.view;
            if (group_of(v) == g && GROUP[g].n > 1)
                set_view(GROUP[g].first + (v - GROUP[g].first + 1) % GROUP[g].n);
            else
                set_view(GROUP[g].first);
            return;
        }
    switch (b) {
    case B_FX:
        ui.fx_menu = (uint8_t)!ui.fx_menu;
        say("FX", ui.fx_menu ? "HOLD A KEY" : ui.fx_lock ? "LOCKED ONES STAY ON" : "OFF");
        break;
    case B_EDIT:
        en_next();
        say("NEXT CHORD", en_playing ? "ON THE BAR" : 0);
        break;
    case B_PLAY:
        if (en_playing) {
            en_play(0);
            say("STOPPED", 0);
        } else {
            en_seed(plat_ms());
            en_play(1);
            say("PLAYING", 0);
        }
        break;
    case B_REC:
        say("FREEZE", en_frozen ? "OFF" : "ON");
        en_freeze(!en_frozen);                   /* the engine takes it at its next block */
        break;
    case B_OCTDN: case B_OCTUP:
        if (ui.fx_menu) {                        /* the FX menu: what the effects are on */
            char t[12];
            par_put(P_FX_TGT, (proj.par[P_FX_TGT] + (b == B_OCTUP ? 1 : 4)) % 5);
            edited();
            en_param_text(P_FX_TGT, proj.par[P_FX_TGT], t);
            say("FX ON", t);
        } else if (ui.view == V_SEQ) {                  /* the sequencer: the lane */
            ui.lane = (uint8_t)((ui.lane + (b == B_OCTUP ? 1 : EN_NLANE - 1)) % EN_NLANE);
            ui.touched = -1;
        } else if (ui.view == V_SCENE) {         /* the scenes: which one the keys write */
            static const char *const N[4] = {"SCENE 1", "SCENE 2", "SCENE 3", "SCENE 4"};
            ui.scene = (uint8_t)((ui.scene + (b == B_OCTUP ? 1 : 3)) % 4);
            say_mutes(N[ui.scene], proj.par[P_SCENE + ui.scene]);
        } else if (ui.view == V_SONG) {          /* the song: the slot */
            ui.slot = (uint8_t)((ui.slot + (b == B_OCTUP ? 1 : EN_NSLOT - 1)) % EN_NSLOT);
            ui.touched = -1;
        } else {                                 /* the page's voice's octave, or the song's */
            int p = oct_par(ui.view);
            char t[8];
            knob_set(p, proj.par[p] + (b == B_OCTUP ? 1 : -1));
            en_param_text(p, proj.par[p], t);
            say(p == P_PAD_OCT ? "KEYS OCTAVE" : p == P_BASSOCT ? "HOOK OCTAVE" : p == P_AC_OCT ? "BASS OCTAVE" : "SONG OCTAVE", t);
        }
        break;
    case B_SAVE:                                 /* nothing is saved by it: SAVE is the breakdown (and the build) */
        if (en_sec == EN_SEC_GROOVE && en_sec_req == EN_CMD_BREAK + 1) {
            en_section(EN_CMD_DROP);             /* asked twice before the bar: never mind */
            say("BREAKDOWN", "OFF");
        } else if (en_sec == EN_SEC_GROOVE) {
            en_section(EN_CMD_BREAK);
            say("BREAKDOWN", en_playing ? "NEXT BAR" : 0);
        } else if (en_sec == EN_SEC_BREAK) {
            en_section(EN_CMD_BUILD);
            say("BUILD", "4 BARS, DROP");
        } else {
            en_section(EN_CMD_DROP);
            say("DROP", "NEXT BAR");
        }
        break;
    default: break;
    }
}

/* MIDI in (USB and the TRS jack): channel 1 notes add or remove their note from the scale; clock and
 * start / stop drive the grid */
static void midi_in(void)
{
    uint32_t pkt;
    while (plat_midi_in(&pkt, 0)) {
        uint32_t st = (pkt >> 8) & 0xFFu, n = (pkt >> 16) & 0x7Fu, v = pkt >> 24;
        if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu)
            en_clock(st == 0xF8u ? EN_CLK_TICK : st == 0xFAu ? EN_CLK_START : st == 0xFBu ? EN_CLK_CONTINUE : EN_CLK_STOP);
        else if ((st & 0xF0u) == 0x90u || (st & 0xF0u) == 0x80u) {
            const int on = (st & 0xF0u) == 0x90u && v, mode = proj.par[P_MIDI_IN];
            if (mode == 0) {                     /* the scale, as ever (channel 1) */
                if (on && st == 0x90u)
                    toggle_note((int)(n % 12u));
            } else if (mode <= 3) {              /* a voice played: the keys, the bass, the hook */
                static const uint8_t V[3] = {EN_V_PAD, EN_V_ACID, EN_V_DRONE};
                en_note(V[mode - 1], (int)n, on);
            } else if (on) {                     /* the drums, by their General MIDI notes */
                const int l = n == 36u || n == 35u ? 0 : n == 38u || n == 40u ? 1 : n == 39u ? 2 : n == 42u || n == 44u ? 3 : n == 46u ? 4 : 5;
                en_note(EN_V_DRUMS, l, 1);
            }
        }
    }
}

/* HELP CARDS (X0X's): hold one button alone for HELP_HOLD and a card says what it does. A key, a
 * turn or another button puts it away; letting go after its card does nothing else. The buttons whose
 * hold means something else (PLAY, SEL, SEQ, SAVE, FX) have no card. */
static void help_tick(uint32_t btn, uint32_t keys)
{
    uint32_t now = plat_ms();
    int i;
    if (ui.help) {
        uint32_t m = 1u << (ui.help - 1);
        if (btn != m || keys || (int32_t)(ui.turn_t - ui.down_t[ui.help - 1]) > 0)
            ui.help = 0;
        return;
    }
    if (!btn || (btn & (btn - 1u)) || keys)
        return;
    for (i = 0; i < NB; i++)
        if (btn == 1u << i && i != B_PLAY && i != B_SEL && i != B_FX && i != B_SAVE && i != B_SEQ &&
            !(ui.btn_used & btn) && now - ui.down_t[i] >= HELP_HOLD && (int32_t)(ui.turn_t - ui.down_t[i]) <= 0) {
            ui.help = (uint8_t)(i + 1);
            ui.btn_used |= btn;                  /* its release now does nothing */
        }
}

/* REMOTE (SEL + GLO): the panel plays HYP-1 in the browser over USB MIDI, and the FM-1 goes quiet. On
 * channel 16: the keys are notes 48 + k, the buttons CC 102 + b (127 down, 0 up), the knobs CC 85 + role
 * (64 + detents), MASTER CC 7, and CC 116 says hello every second. The browser answers with its lights
 * the same way (notes and CC 102 + b) and CC 117, so the panel lights as the emulator's does. SEL + GLO
 * again: back, stopped. Not in the browser's own build (it has no USB). */
#define RM_ST_NOTE 0x9Fu
#define RM_ST_OFF 0x8Fu
#define RM_ST_CC 0xBFu
#define RM_KEY0 48u
#define RM_BTN0 102u
#define RM_ENC0 85u
#define RM_MASTER 7u
#define RM_HELLO 116u
#define RM_ACK 117u
static struct {
    uint8_t on, link, drawn;
    uint32_t btn, keys, ign_b, ign_k;            /* sent as down; held at the start, not sent till let go */
    uint32_t lit_b, lit_k;                       /* the browser's lights */
    uint32_t hello_t, rx_t;
    int master;
} rm;
int ui_remote(void) { return rm.on; }

static void rm_out(uint32_t st, uint32_t d1, uint32_t d2) { plat_midi_out(st >> 4 | st << 8 | d1 << 16 | d2 << 24); }

static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c);

static void rm_draw(void)
{
    lcd_fill(0, 0, 240, 240, K_BG);
    cv_begin(240, 120, K_BG);
    text_c(120, 4, &FONT_L, "REMOTE", K_ACC);
    text_c(120, 44, &FONT_S, rm.link ? "PLAYING THE BROWSER" : "WAITING FOR THE BROWSER", rm.link ? K_PAD : K_DIM);
    text_c(120, 66, &FONT_XS, "USB MIDI  //  CHANNEL 16", K_DIM);
    text_c(120, 96, &FONT_S, "SEL + GLO: BACK", K_TEXT);
    cv_blit(0, 56);
    rm.drawn = (uint8_t)(1u + rm.link);
}

#if !defined EN_WEB && !defined PLAT_WEB
static void rm_enter(void)
{
    int e;
    memset(&rm, 0, sizeof rm);
    rm.on = 1;
    rm.ign_b = plat_buttons();
    rm.ign_k = plat_keys();
    rm.hello_t = plat_ms() - 1000u;
    rm.master = -1;
    for (e = 0; e < NE; e++)
        (void)plat_enc(e);
    en_play(0);
    en_mute(1);                                  /* after the stop's note-offs */
    plat_leds(0, 0);
    rm_draw();
}
#endif

static void rm_leave(void)
{
    uint32_t i;
    for (i = 0; i < NB; i++)                     /* the browser lets go of what was down */
        if (rm.btn >> i & 1u)
            rm_out(RM_ST_CC, RM_BTN0 + i, 0);
    for (i = 0; i < NKEYS; i++)
        if (rm.keys >> i & 1u)
            rm_out(RM_ST_OFF, RM_KEY0 + i, 0);
    rm_out(RM_ST_CC, RM_HELLO, 0);               /* goodbye */
    rm.on = 0;
    en_mute(0);
    ui.btn = plat_buttons();                     /* what's held now does nothing when let go */
    ui.keys = plat_keys();
    ui.btn_used = ui.btn;
    ui.shift_keys = ui.keys;
    ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;       /* everything drawn again */
    lcd_fill(0, 0, 240, 240, K_BG);
    say("REMOTE", "OFF");
}

static void rm_tick(void)
{
    uint32_t b = plat_buttons(), k = plat_keys(), now = plat_ms(), ch, i, pkt;
    int e;
    while (plat_midi_in(&pkt, 0)) {                 /* the browser's lights (channel 16); the rest, ignored */
        uint32_t st = (pkt >> 8) & 0xFFu, n = (pkt >> 16) & 0x7Fu, v = pkt >> 24;
        if (st == RM_ST_NOTE || st == RM_ST_OFF) {
            if (n >= RM_KEY0 && n < RM_KEY0 + NKEYS) {
                uint32_t m = 1u << (n - RM_KEY0);
                rm.lit_k = st == RM_ST_NOTE && v ? rm.lit_k | m : rm.lit_k & ~m;
            }
        } else if (st == RM_ST_CC) {
            if (n >= RM_BTN0 && n < RM_BTN0 + NB) {
                uint32_t m = 1u << (n - RM_BTN0);
                rm.lit_b = v ? rm.lit_b | m : rm.lit_b & ~m;
            } else if (n == RM_ACK) {
                rm.rx_t = now;
                if (!rm.link) {
                    rm.link = 1;
                    rm_draw();
                }
                if (!v)
                    rm.lit_b = rm.lit_k = 0;
            }
        }
    }
    if (rm.link && now - rm.rx_t > 3000u) {      /* the browser's gone quiet */
        rm.link = 0;
        rm.lit_b = rm.lit_k = 0;
        rm_draw();
    }
    if ((b >> B_SEL & 1u) && (b >> B_GLO & 1u) && !((rm.ign_b | rm.btn) >> B_GLO & 1u)) {
        rm_leave();                              /* SEL + GLO: back (GLO never sent) */
        return;
    }
    rm.ign_b &= b;
    rm.ign_k &= k;
    b &= ~rm.ign_b;
    k &= ~rm.ign_k;
    if (b >> B_GLO & 1u && b >> B_SEL & 1u)
        b &= ~(1u << B_GLO);
    ch = b ^ rm.btn;
    for (i = 0; i < NB; i++)
        if (ch >> i & 1u)
            rm_out(RM_ST_CC, RM_BTN0 + i, b >> i & 1u ? 127u : 0u);
    rm.btn = b;
    ch = k ^ rm.keys;
    for (i = 0; i < NKEYS; i++)
        if (ch >> i & 1u) {
            if (k >> i & 1u)
                rm_out(RM_ST_NOTE, RM_KEY0 + i, 100u);
            else
                rm_out(RM_ST_OFF, RM_KEY0 + i, 0u);
        }
    rm.keys = k;
    for (e = 0; e < NE; e++) {
        int32_t d = plat_enc(e);
        if (d)
            rm_out(RM_ST_CC, RM_ENC0 + (uint32_t)e, (uint32_t)(64 + (d > 63 ? 63 : d < -63 ? -63 : d)));
    }
    {
        int m = (int)(plat_master() >> 5);       /* 0 .. 127, sent when it moves by two (the pot's noise) */
        if (m > 127)
            m = 127;
        if (rm.master < 0 || m - rm.master > 1 || rm.master - m > 1 || ((m == 0 || m == 127) && m != rm.master)) {
            rm.master = m;
            rm_out(RM_ST_CC, RM_MASTER, (uint32_t)m);
        }
    }
    if (now - rm.hello_t >= 1000u) {
        rm.hello_t = now;
        rm_out(RM_ST_CC, RM_HELLO, 127u);
    }
    if (b || k)
        ui.act_t = now;
}

static int runner_on(void);
static void runner_input(uint32_t btn, uint32_t keys);
static void runner_start(void);

static void input(void)
{
    uint32_t btn = plat_buttons(), keys = plat_keys(), ch, i;
    int32_t e;
    if (runner_on()) {                           /* the secret: the game has the panel */
        runner_input(btn, keys);
        return;
    }
    ch = btn ^ ui.btn;
    ui.btn = btn;
    for (i = 0; i < NB; i++) {
        uint32_t m = 1u << i;
        if (!(ch & m))
            continue;
        if (btn & m) {
            ui.btn_used &= ~m;
            ui.down_t[i] = plat_ms();
            if (i == B_SAVE) {
                ui.save_held = 0;
                ui.save_global = 0;
            }
            if (i == B_SAVE && ui.view == V_GLOBAL && !ui.fx_menu) {   /* Global: store the piece */
                ui.save_global = 1;
                ui.factory_done = 0;
                ui.btn_used |= m;              /* not a breakdown */
                ui.save_held = 1;              /* nor a drop */
            } else if (i == B_SAVE && ui.fx_menu) {   /* FX: SAVE held is lock mode */
                uint32_t k, held = keys & ~ui.shift_keys;
                ui.lock_mode = 1;
                ui.save_held = 1;              /* no drop while it's held */
                for (k = 0; k < NKEYS; k++)    /* keys already held: locked */
                    if (held >> k & 1u)
                        ui.fx_lock |= 1u << KEY_FX[k];
                if (held) {
                    ui.lock_keys |= held;
                    ui.btn_used |= m;          /* not a breakdown */
                }
                say("LOCK MODE", "TAP EFFECTS");
            }
            if (i == B_SEQ)
                ui.seq_held = 0;
            if ((btn >> B_SEL & 1u) && is_seq(ui.view) && (i == B_FX || i == B_SAVE || i == B_REC)) {
                seq_clip((int)i);              /* shift, in a sequencer: copy, paste, undo */
                ui.btn_used |= m | 1u << B_SEL;
                ui.save_held = 1;
                continue;
            }
            if (i == B_SEQ && (btn >> B_SEL & 1u)) {   /* shift: pad mode */
                uint32_t k;
                ui.pads = (uint8_t)!ui.pads;
                ui.rec = 0;
                for (k = 0; k < NKEYS; k++)
                    if (ui.key_pad[k])
                        pad_key((int)k, 0);
                say("PADS", ui.pads ? "KEYS 1-6 DRUMS, 9-16 CHOPS" : "OFF");
                ui.btn_used |= m | 1u << B_SEL;
                ui.seq_held = 1;
            }
            if (i == B_REC && (btn >> B_HOME & 1u)) {   /* HOME held: REC taps the tempo */
                tap_tempo();
                ui.btn_used |= m | 1u << B_HOME;
            }
#if !defined EN_WEB && !defined PLAT_WEB
            if (i == B_GLO && (btn >> B_SEL & 1u)) {   /* shift: remote, the panel plays the browser */
                rm_enter();
                return;
            }
#endif
            if (i == B_EDIT && (btn >> B_SEL & 1u)) {   /* shift: the secret */
                ui.btn_used |= m | 1u << B_SEL;
                ui.btn = btn;
                ui.keys = keys;
                runner_start();
                return;
            }
            if (i == B_ENV && (btn >> B_SEL & 1u)) {
                /* shift: the voice whose page is on screen off the algorithm (silent but for the keys on its
                 * pages), or back on it */
                static const char *const WHO[3] = {"KEYS", "HOOK", "BASS"};
                int vc = voice_of(ui.view), k;
                if (vc < 0) {
                    say("BY HAND", "ON A VOICE'S PAGE");
                } else {
                    knob_set(HAND_PAR[vc], !proj.par[HAND_PAR[vc]]);
                    if (!proj.par[HAND_PAR[vc]]) /* back on the algorithm: any of its keys let go */
                        for (k = 0; k < NKEYS; k++)
                            if (ui.key_voice[k] == vc + 1) {
                                en_note(vc, 53 + k, 0);
                                ui.key_voice[k] = 0;
                            }
                    say(WHO[vc], proj.par[HAND_PAR[vc]] ? "BY HAND: PLAY THE KEYS" : "BACK WITH THE MUSIC");
                }
                ui.btn_used |= m | 1u << B_SEL;
            }
            if (i == B_SEL)
                ui.shift_hint = 0;
            if ((i == B_OCTDN || i == B_OCTUP) && (btn >> B_SEL & 1u) && ui.view == V_SEQ) {
                shift_lane(i == B_OCTUP);      /* shift: the lane cleared, or the piece's own */
                ui.btn_used |= m | 1u << B_SEL;
            }
            if (i == B_PLAY)                   /* transport on the press */
                button((int)i);
        } else if (i == B_SAVE && ui.lock_mode) {
            ui.lock_mode = 0;                  /* lock mode over; SAVE tapped alone: the breakdown, as ever */
            if (!(ui.btn_used & m))
                button((int)i);
            else
                say("FX", ui.fx_lock ? "LOCKED" : "NONE LOCKED");
        } else if (i == B_SAVE && ui.save_global) {
            ui.save_global = 0;                /* Global: SAVE let go, the piece stored (unless held to factory) */
            if (!ui.factory_done)
                piece_store();
        } else if (!(ui.btn_used & m) && i == B_REC && ui.pads) {
            ui.rec = (uint8_t)!ui.rec;         /* pad mode: REC is record (not freeze) */
            say("RECORD", ui.rec ? (en_playing ? "PLAY THE PADS" : "PRESS PLAY") : "OFF");
        } else if (!(ui.btn_used & m) && i != B_PLAY) {
            if (i == B_SEQ && ui.view == V_SEQ)
                set_view(V_DRUMS);             /* SEQ tapped in the sequencer: back to Drums */
            else
                button((int)i);
        }
    }
    ch = keys ^ ui.keys;
    ui.keys = keys;
    ui.shift_keys &= keys;                     /* let go: no longer the shift's */
    if ((btn >> B_SEL & 1u) && (ch & keys)) {  /* SEL held: the keys pressed are the shift's */
        ui.shift_keys |= ch & keys;
        ui.btn_used |= 1u << B_SEL;
        for (i = 0; i < NKEYS; i++)
            if ((ch & keys) >> i & 1u)
                shift_key((int)i);
    }
    ui.lock_keys &= keys;
    if (ui.fx_menu && ui.lock_mode && (ch & keys & ~ui.shift_keys)) {   /* lock mode: a key tapped, its effect */
        uint32_t p = ch & keys & ~ui.shift_keys;                         /* locked, or unlocked */
        for (i = 0; i < NKEYS; i++)
            if (p >> i & 1u)
                ui.fx_lock ^= 1u << KEY_FX[i];
        ui.lock_keys |= p;
        ui.btn_used |= 1u << B_SAVE;
    }
    if (ui.fx_menu && !ui.lock_mode && (ch & keys & ~ui.shift_keys)) {   /* a locked effect's key tapped: that */
        uint32_t p = ch & keys & ~ui.shift_keys;                         /* one off, the others stay locked */
        for (i = 0; i < NKEYS; i++)
            if ((p >> i & 1u) && (ui.fx_lock >> KEY_FX[i] & 1u)) {
                ui.fx_lock &= ~(1u << KEY_FX[i]);
                ui.lock_keys |= 1u << i;       /* and not played while it's held */
            }
    }
    {   /* the effects: each key held while the FX menu is on, and those locked */
        uint32_t m = 0;
        if (!ui.fx_menu)
            ui.lock_mode = 0;                  /* FX closed: the locks play on (FX again, a key: that one off) */
        m = ui.fx_lock;
        if (ui.scene_on)                       /* a mute scene on */
            m |= (uint32_t)(proj.par[P_SCENE + ui.scene_on - 1] & 63) << FX_MUTE0;
        if (ui.fx_menu) {
            for (i = 0; i < NKEYS; i++)
                if ((keys & ~ui.shift_keys & ~ui.lock_keys) >> i & 1u)
                    m |= 1u << KEY_FX[i];
        }
        if (m != ui.fx_mask) {
            ui.fx_mask = m;
            en_fx(m);
        }
    }
    if (!ui.fx_menu)
        for (i = 0; i < NKEYS; i++)
            if ((ch & keys & ~ui.shift_keys) >> i & 1u) {
                int w = -1, bk = -1, s;
                for (s = 0; s < 16; s++)
                    if (WHITE_KEY[s] == i)
                        w = s;
                for (s = 0; s < 11; s++)
                    if (BLACK_KEY[s] == i)
                        bk = s;
                if (ui.pads) {                   /* pad mode: the keys are pads, on any page */
                    pad_key((int)i, 1);
                } else if (ui.view == V_SCENE && (w >= 0 && w < 6)) {   /* the scenes: a part in or out of this one's mutes */
                    static const char *const N[4] = {"SCENE 1", "SCENE 2", "SCENE 3", "SCENE 4"};
                    knob_set(P_SCENE + ui.scene, proj.par[P_SCENE + ui.scene] ^ 1 << w);
                    say_mutes(N[ui.scene], proj.par[P_SCENE + ui.scene]);
                } else if (ui.view == V_SCENE && bk >= 0 && bk < 4) {
                    shift_key((int)i);           /* (its black key: on or off, as with SEL anywhere) */
                } else if (ui.view == V_SCENE) {
                } else if (ui.view == V_SONG && w >= 0 && w < 6) {      /* the song: the slot's mutes */
                    knob_set(P_SGM + ui.slot, proj.par[P_SGM + ui.slot] ^ 1 << w);
                    say_mutes("SLOT MUTES", proj.par[P_SGM + ui.slot]);
                } else if (ui.view == V_CHORDS && proj.par[P_PROG] == EN_PROG_USER && w >= 0 && w != 7 && w != 15) {
                    static const char *const D[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};   /* Loop: User: the two chords */
                    knob_set(P_UCH + (w > 7), w & 7);
                    say(w > 7 ? "CHORD 2" : "CHORD 1", D[w & 7]);
                } else if (ui.view == V_SEQ) {   /* the sequencer: a white key is a step */
                    if (w >= 0 && (btn >> B_EDIT & 1u)) {
                        step_soft(w);
                        ui.btn_used |= 1u << B_EDIT;
                    } else if (w >= 0)
                        step_toggle(w);
                } else if (ui.view == V_BSEQ || ui.view == V_CSEQ || ui.view == V_HSEQ) {
                    int s;
                    for (s = 0; s < 16; s++)
                        if (WHITE_KEY[s] == i)
                            line_key(s);
                } else if (by_hand(voice_of(ui.view))) {   /* a voice off the algorithm, its page: the key plays it */
                    ui.key_voice[i] = (uint8_t)(voice_of(ui.view) + 1);
                    en_note(voice_of(ui.view), 53 + (int)i, 1);
                } else {
                    toggle_note((int)((5u + i) % 12u));   /* key 0 is F3 */
                }
            }
    for (i = 0; i < NKEYS; i++)
        if (ui.key_pad[i] && !(keys >> i & 1u))
            pad_key((int)i, 0);
    for (i = 0; i < NKEYS; i++)                  /* let go: its note off, wherever it went */
        if (ui.key_voice[i] && !(keys >> i & 1u)) {
            en_note(ui.key_voice[i] - 1, 53 + (int)i, 0);
            ui.key_voice[i] = 0;
        }
    if (btn || keys || ch)
        ui.act_t = plat_ms();
    midi_in();
    for (i = 0; i < 3; i++) {                    /* ARP held: the bass's steps; ENV held: the chops'; LFO held: the hook's */
        const uint32_t hb = i == 0 ? B_ARP : i == 1 ? B_ENV : B_LFO;
        const int hv = i == 0 ? V_BSEQ : i == 1 ? V_CSEQ : V_HSEQ;
        if ((btn >> hb & 1u) && !(btn >> B_SEL & 1u) && !(ui.line_held >> i & 1u) && ui.view != hv && plat_ms() - ui.down_t[hb] >= SEQ_HOLD) {
            ui.line_held |= (uint8_t)(1u << i);
            ui.btn_used |= 1u << hb;
            line_open(hv);
        }
        if (!(btn >> hb & 1u))
            ui.line_held &= (uint8_t)~(1u << i);
    }
    if ((btn >> B_SEQ & 1u) && !ui.seq_held && ui.view != V_SEQ && plat_ms() - ui.down_t[B_SEQ] >= SEQ_HOLD) {
        ui.seq_held = 1;                       /* SEQ held: the sequencer */
        ui.btn_used |= 1u << B_SEQ;
        set_view(V_SEQ);
    }
    if ((e = plat_enc(EN_SELECT)) != 0) {        /* SELECT: the pages (the steps); with HOME held, the tempo */
        if (btn >> B_HOME & 1u) {
            turn(EN_SELECT, P_TEMPO, e);
            ui.btn_used |= 1u << B_HOME;
            if (ui.view == V_TEMPO) {
                ui.touched = 0;
                ui.touch_until = plat_ms() + 1200u;
            } else {
                char t[8];
                itoa_u((uint32_t)proj.par[P_TEMPO], t);
                say("TEMPO", t);
            }
        } else {
            int v = dial_of(ui.view) + (e > 0 ? 1 : -1);   /* (out of the sequencer too) */
            if (v >= 0 && v < NDIAL)
                set_view(v);
        }
        ui.turn_t = plat_ms();
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        if (btn >> B_SEL & 1u) {               /* shift: the sound of the voice on screen (drums: the kit) */
            ui.btn_used |= 1u << B_SEL;
            shift_sound(e > 0 ? 1 : -1);
        } else {
            set_mode(proj.par[P_MODE] + (e > 0 ? 1 : -1));
        }
        ui.turn_t = plat_ms();
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        if ((btn >> B_SEL & 1u) && en_playing) {   /* shift: the piece on the next bar */
            int t = ((ui.piece_q ? ui.piece_q - 1 : proj.piece) + (e > 0 ? 1 : -1) + NPIECES) % NPIECES;
            char u[12] = "PIECE ";
            ui.btn_used |= 1u << B_SEL;
            caps(u + 6, piece_name(t), 4);
            if (t == proj.piece) {
                ui.piece_q = 0;
                say(u, "STAYS");
            } else {
                ui.piece_q = (uint8_t)(t + 1);
                say(u, "NEXT BAR");
                ui.msg_until = plat_ms() + 60000u;   /* until it comes */
            }
        } else {
            if (btn >> B_SEL & 1u)
                ui.btn_used |= 1u << B_SEL;
            ui.piece_q = 0;
            set_piece(proj.piece + (e > 0 ? 1 : -1));
        }
        ui.turn_t = plat_ms();
    }
    if (ui.piece_q && (!en_playing || en_drum_pos == EN_NSTEP - 1)) {   /* the bar's last step: the piece */
        int t = ui.piece_q - 1;
        ui.piece_q = 0;
        set_piece(t);
    }
    if ((btn >> B_SEL & 1u) && !(ui.btn_used >> B_SEL & 1u) && !ui.shift_hint &&
        plat_ms() - ui.down_t[B_SEL] >= 400u) {
        ui.shift_hint = 1;                     /* SEL held alone: what the shift does */
        say("SHIFT", ui.view == V_SEQ ? "COPY / CLEAR" : "ALGO: SOUND");
    }
    if (ui.save_global && !ui.factory_done && (btn >> B_SAVE & 1u)) {
        uint32_t held = plat_ms() - ui.down_t[B_SAVE];
        if (held >= FACTORY_HOLD) {
            ui.factory_done = 1;
            piece_factory();
        } else if (held >= 400u && plat_ms() >= ui.msg_until) {
            say("HOLD:", "FACTORY");           /* what holding on does */
            ui.msg_until = ui.down_t[B_SAVE] + FACTORY_HOLD;
        }
    }
    if ((btn >> B_SAVE & 1u) && !ui.save_held && plat_ms() - ui.down_t[B_SAVE] >= DROP_HOLD) {
        ui.save_held = 1;                      /* held: straight to the drop, no build */
        ui.btn_used |= 1u << B_SAVE;
        if (en_sec != EN_SEC_GROOVE) {
            en_section(EN_CMD_DROP);
            say("DROP", "NEXT BAR");
        } else {
            button(B_SAVE);
        }
    }
    for (i = 0; i < 4; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0) {
            turn(EN_K1 + (int)i, VIEW_KNOB[ui.view][i], e);
            ui.touched = (int8_t)i;
            ui.touch_until = plat_ms() + 1200u;
            ui.act_t = ui.turn_t = plat_ms();
        }
    help_tick(btn, keys);
}

/* ------------------------------------------------------------- screen --- */
/* three bands: the header (28 px), the main area (144), the knobs (68) */
#define HDR_H 28
#define MAIN_Y 28
#define MAIN_H 144
#define KNB_Y 172
#define KNB_H 68

static uint32_t hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

/* a rectangle with rounded corners (radius r, up to 6) */
static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    static const uint8_t IN[7][6] = {{0}, {1}, {1, 0}, {2, 1, 0}, {2, 1, 0, 0}, {3, 2, 1, 0, 0}, {4, 2, 1, 1, 0, 0}};
    int32_t j;
    if (r > 6)
        r = 6;
    if (r > h / 2)
        r = h / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (j = 0; j < r; j++) {
        int32_t d = IN[r][j];
        cv_rect(x + d, y + j, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - j, w - 2 * d, 1, c);
    }
}

/* a filled circle of radius r (0..6) centred on (cx, cy): HW[r][d] is the half width d rows from the middle */
static void cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    static const uint8_t HW[7][7] = {{0}, {1, 0}, {2, 1, 0}, {3, 2, 2, 0}, {4, 4, 3, 2, 0}, {5, 5, 4, 4, 3, 0},
                                     {6, 6, 5, 5, 4, 3, 0}};
    int32_t j;
    if (r <= 0) {
        cv_rect(cx, cy, 1, 1, c);
        return;
    }
    if (r > 6)
        r = 6;
    for (j = -r + 1; j < r; j++) {
        int32_t w = HW[r][j < 0 ? -j : j];
        cv_rect(cx - w, cy + j, 2 * w + 1, 1, c);
    }
}

/* an outline: a cyberpunk frame with its corners cut */
static void cv_frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x + 2, y, w - 4, 1, c);
    cv_rect(x + 2, y + h - 1, w - 4, 1, c);
    cv_rect(x, y + 2, 1, h - 4, c);
    cv_rect(x + w - 1, y + 2, 1, h - 4, c);
    cv_rect(x + 1, y + 1, 1, 1, c);
    cv_rect(x + w - 2, y + 1, 1, 1, c);
    cv_rect(x + 1, y + h - 2, 1, 1, c);
    cv_rect(x + w - 2, y + h - 2, 1, 1, c);
}

static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}

/* anti-aliased drawing (X0X's): a pixel blended over the canvas, a disc, and a knob's ring */
static void px_blend(int32_t x, int32_t y, uint16_t c, uint32_t a)
{
    uint16_t *q;
    uint32_t bg;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1 || !a)
        return;
    q = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
    if (a >= 16u) {
        *q = swap16(c);
        return;
    }
    bg = swap16(*q);
    *q = swap16((uint32_t)(((((c >> 11) * a + (bg >> 11) * (16u - a)) >> 4) << 11) |
                           (((((c >> 5) & 63u) * a + ((bg >> 5) & 63u) * (16u - a)) >> 4) << 5) |
                           (((c & 31u) * a + (bg & 31u) * (16u - a)) >> 4)));
}

static void disc(float cx, float cy, float r, uint16_t c)
{
    int32_t x0 = (int32_t)fm_floorf(cx - r - 1.0f), x1 = (int32_t)(cx + r + 1.0f);
    int32_t y0 = (int32_t)fm_floorf(cy - r - 1.0f), y1 = (int32_t)(cy + r + 1.0f), x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, d = fm_sqrtf(dx * dx + dy * dy);
            px_blend(x, y, c, (uint32_t)(fm_clampf(r - d + 0.5f, 0.0f, 1.0f) * 16.0f + 0.5f));
        }
}

/* atan2 in turns, 0..1 from +x going clockwise on screen (y down) */
static float turns(float y, float x)
{
    float ax = fm_fabsf(x), ay = fm_fabsf(y), a = ax < ay ? ax / (ay + 1e-9f) : ay / (ax + 1e-9f), s = a * a, r;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;   /* atan on [0, 1] */
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0.0f)
        r = FM_PI - r;
    if (y < 0.0f)
        r = FM_TWO_PI - r;
    return r * (1.0f / FM_TWO_PI);
}

/* a knob: a 270-degree track from 7:30 to 4:30, anti-aliased, round ends; the value filled from
 * the start (or from the top, for a centred value) and a round handle */
static void arc(int32_t cx, int32_t cy, int32_t r, float v, uint16_t track, uint16_t fill, uint16_t bg, int bipolar)
{
    const float th_ = 3.4f, a0 = 0.375f, sweep = 0.75f;
    float ro = (float)r, ri = ro - th_, rm = ro - th_ * 0.5f, fx = (float)cx + 0.5f, fy = (float)cy + 0.5f, lo, hi;
    int32_t x, y;
    v = fm_clampf(v, 0.0f, 1.0f);
    lo = bipolar ? (v < 0.5f ? v : 0.5f) : 0.0f;
    hi = bipolar ? (v < 0.5f ? 0.5f : v) : v;
    for (y = -r - 1; y <= r + 1; y++)
        for (x = -r - 1; x <= r + 1; x++) {
            float dx = (float)x, dy = (float)y, d = fm_sqrtf(dx * dx + dy * dy), t, a;
            a = fm_clampf(ro + 0.5f - d, 0.0f, 1.0f) * fm_clampf(d - ri + 0.5f, 0.0f, 1.0f);
            if (a <= 0.0f)
                continue;
            t = turns(dy, dx) - a0;
            if (t < 0.0f)
                t += 1.0f;
            t /= sweep;
            if (t > 1.0f)
                continue;
            px_blend(cx + x, cy + y, (t >= lo && t <= hi) ? fill : track, (uint32_t)(a * 16.0f + 0.5f));
        }
    {
        float e0 = a0 * FM_TWO_PI, e1 = (a0 + sweep) * FM_TWO_PI, ev = (a0 + sweep * v) * FM_TWO_PI;
        float el = (a0 + sweep * lo) * FM_TWO_PI;
        disc(fx + fm_cosf(e0) * rm - 0.5f, fy + fm_sinf(e0) * rm - 0.5f, th_ * 0.5f, lo <= 0.0f && hi > 0.0f ? fill : track);
        disc(fx + fm_cosf(e1) * rm - 0.5f, fy + fm_sinf(e1) * rm - 0.5f, th_ * 0.5f, hi >= 1.0f ? fill : track);
        if (hi > lo)
            disc(fx + fm_cosf(el) * rm - 0.5f, fy + fm_sinf(el) * rm - 0.5f, th_ * 0.5f, fill);
        disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th_ * 0.5f + 1.3f, bg);
        disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th_ * 0.5f + 0.6f, fill);
    }
}

static void caps(char *d, const char *s, int n)  /* s in capitals, at most n - 1 characters */
{
    int i;
    for (i = 0; i < n - 1 && s[i]; i++)
        d[i] = (char)(s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]);
    d[i] = 0;
}

static uint16_t mix(uint16_t a, uint16_t b, int t)   /* t 0..16: a -> b */
{
    int r, g, bl;
    if (t <= 0)
        return a;
    if (t >= 16)
        return b;
    r = ((a >> 11) * (16 - t) + (b >> 11) * t) / 16;
    g = (((a >> 5) & 63) * (16 - t) + ((b >> 5) & 63) * t) / 16;
    bl = ((a & 31) * (16 - t) + (b & 31) * t) / 16;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static int q16(float x) { return x <= 0.0f ? 0 : x >= 1.0f ? 16 : (int)(x * 16.0f + 0.5f); }

/* the header: the piece in a tag, its root and mode; on the right, the tempo with a beat light (a play
 * triangle while stopped), the section and a dot while the kit is unsaved. Messages take its place
 * for a moment. */
static void draw_header(void)
{
    char t[24];
    int msg = plat_ms() < ui.msg_until;
    uint32_t h = hash(hash(hash(2166136261u, proj.piece | (uint32_t)proj.par[P_ROOT] << 8 | (uint32_t)proj.pool << 12),
                           en_playing | (uint32_t)en_sec << 2 | (uint32_t)en_sec_req << 9 | (uint32_t)msg << 5 |
                               (uint32_t)en_ext << 6 | (uint32_t)proj.par[P_MODE] << 12 | (uint32_t)project_pending() << 16 |
                               (uint32_t)(proj.edited >> proj.piece & 1u) << 17),
                      (uint32_t)proj.par[P_TEMPO] | (uint32_t)ui.theme << 8 | (uint32_t)(ui.fx_lock != 0) << 12 |
                          (uint32_t)ui.pads << 13 | (uint32_t)ui.rec << 14 | (uint32_t)ui.scene_on << 15);
    if (msg)
        h = hash(hash(h, (uint32_t)ui.msg[0][0] << 8 | ui.msg[0][1]), ui.msg_until);
    if (en_playing)
        h = hash(h, (en_bars / 4u) & 1u);
    if (h == ui.sig[0])
        return;
    ui.sig[0] = h;
    cv_begin(240, HDR_H, K_BG);
    if (PADS) {                                  /* the pad machine: a dark bar; the name, the piece, the tempo */
        cv_round(5, 3, 230, 22, 4, K_TEXT);
        if (msg) {
            int32_t x = cv_text(12, 8, &FONT_XS, ui.msg[0], K_CREAM);
            cv_text(x + 6, 8, &FONT_XS, ui.msg[1], K_ACC);
        } else {
            int32_t x;
            cv_text(12, 8, &FONT_XS, ui.pads ? (ui.rec ? "PADS REC" : "PADS") : ui.scene_on ? "SCENE" : "BAP-1", ui.rec ? K_ACC : K_CREAM);
            if (en_sec != EN_SEC_GROOVE)
                caps(t, en_sec == EN_SEC_BREAK ? "BREAK" : "BUILD", sizeof t);
            else {
                char q[12] = "PIECE ";
                caps(q + 6, piece_name(proj.piece), 4);
                caps(t, q, sizeof t);
            }
            text_c(120, 8, &FONT_XS, t, en_sec != EN_SEC_GROOVE ? K_ACC : K_CREAM);
            x = 228 - text_w(&FONT_XS, "BPM");
            cv_text(x, 8, &FONT_XS, "BPM", K_PANEL);
            if (en_ext) {
                t[0] = 'E', t[1] = 'X', t[2] = 'T', t[3] = 0;
            } else {
                itoa_u((uint32_t)proj.par[P_TEMPO], t);
            }
            x -= text_w(&FONT_XS, t) + 4;
            cv_text(x, 8, &FONT_XS, t, K_CREAM);
            if (en_playing)                      /* the beat: a red lamp */
                cv_disc(x - 8, 13, 3, (en_bars / 4u) & 1u ? K_ACC : K_DIM);
            if (project_pending())
                cv_disc(62, 13, 2, K_PANEL);
        }
        cv_blit(0, 0);
        return;
    }
    if (msg) {
        int32_t x = cv_text(10, 6, &FONT_B, ui.msg[0], K_TEXT);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], K_ACC);
    } else {
        int32_t x = 232, w;
        if (project_pending()) {                   /* not yet in flash (the theme, Tune, MIDI out: two seconds on) */
            cv_round(x - 5, 12, 5, 5, 2, K_DIM);
            x -= 11;
        }
        if (en_sec != EN_SEC_GROOVE || en_sec_req) {   /* the section, or the one coming on the bar */
            const char *sn = en_sec == EN_SEC_BREAK ? "BREAK" : en_sec == EN_SEC_BUILD ? "BUILD" :
                             en_sec_req == EN_CMD_BREAK + 1 ? "BREAK>" : "";
            if (en_sec != EN_SEC_GROOVE && en_sec_req == EN_CMD_DROP + 1)
                sn = "DROP>";
            else if (en_sec == EN_SEC_BREAK && en_sec_req == EN_CMD_BUILD + 1)
                sn = "BUILD>";
            if (*sn) {
                x -= text_w(&FONT_XS, sn);
                cv_text(x, 8, &FONT_XS, sn, K_FROST);
                x -= 10;
            }
        }
        if (ui.fx_lock && !ui.fx_menu) {          /* effects locked on, the menu closed: they play on */
            x -= text_w(&FONT_XS, "FX");
            cv_text(x, 8, &FONT_XS, "FX", K_PAD);
            x -= 10;
        }
        if (en_ext) {
            t[0] = 'E';
            t[1] = 'X';
            t[2] = 'T';
            t[3] = 0;
        } else {
            itoa_u((uint32_t)proj.par[P_TEMPO], t);
        }
        x -= text_w(&FONT_S, t);
        cv_text(x, 6, &FONT_S, t, en_playing ? K_TEXT : K_DIM);
        x -= 16;
        if (en_playing) {                         /* the beat light */
            int on = ((en_bars / 4u) & 1u) == 0u;
            cv_round(x, 9, 10, 10, 2, on ? K_ACC : K_LINE);
        } else {
            int32_t j;                            /* stopped: a play triangle */
            for (j = 0; j < 5; j++)
                cv_rect(x + 2 + j, 9 + j, 1, 11 - 2 * j, K_DIM);
        }
        w = text_w(&FONT_B, piece_name(proj.piece)) + 12;   /* the piece, in a tag with a cut corner; a */
        if (proj.edited >> proj.piece & 1u)                   /* mark in it while it has unstored changes */
            w += 7;
        cv_rect(4, 4, w, 20, K_PAD);
        cv_rect(4 + w - 4, 4, 4, 1, K_BG);
        cv_rect(4 + w - 3, 5, 3, 1, K_BG);
        cv_rect(4 + w - 2, 6, 2, 1, K_BG);
        cv_rect(4 + w - 1, 7, 1, 1, K_BG);
        cv_text(10, 5, &FONT_B, piece_name(proj.piece), K_BG);
        if (proj.edited >> proj.piece & 1u)
            cv_round(4 + w - 10, 12, 4, 4, 1, K_BG);
        w = cv_text(w + 10, 8, &FONT_XS, EN_NOTE_NAME[proj.par[P_ROOT]], K_TEXT);
        cv_text(w + 3, 8, &FONT_XS, mode_name(), K_DIM);
    }
    cv_blit(0, 0);
}

/* the flow: the scale as a ring of twelve, the chord lit in it; the acid loop around it, its steps (the
 * notes, the accents bigger) and its playhead; the layers' levels on the left; the drum pattern on the
 * right, sixteen steps by six lanes, the playhead going across */
#define CX 112
#define CY 74
static void polar(int32_t cx, int32_t cy, float r, int i, int n, int32_t *x, int32_t *y)
{
    float a = (float)i * (FM_TWO_PI / (float)n);  /* step i of n, clockwise from the top */
    float sx = fm_sinf(a) * r, sy = fm_cosf(a) * r;
    *x = cx + (int32_t)(sx + (sx < 0.0f ? -0.5f : 0.5f));
    *y = cy - (int32_t)(sy + (sy < 0.0f ? -0.5f : 0.5f));
}

static void draw_ring(void)
{
    uint32_t abs_pool = pool_abs(), chord = 0;
    int i, len = en_acid_len ? en_acid_len : 16, s, g = q16(en_acid_glow);
    for (i = 0; i < EN_NPAD; i++)
        chord |= 1u << (en_chord[i] % 12u);
    for (s = 0; s < len; s++) {                 /* the acid loop */
        int32_t x, y;
        int cur = en_playing && s == en_acid_pos;
        polar(CX, CY, 46.0f, s, len, &x, &y);
        if (en_acid_gate >> s & 1u)
            cv_disc(x, y, (en_acid_acc >> s & 1u) ? 3 : 2, cur ? mix(K_ACID, K_ACC, g) : mix(K_ACID_T, K_ACID, 10));
        else
            cv_rect(x, y, 2, 2, cur ? K_ACC : K_LINE);
    }
    for (i = 0; i < 12; i++) {                  /* the scale: C at the top */
        int32_t x, y;
        int in = (int)(abs_pool >> i & 1u), ch = (int)(chord >> i & 1u);
        polar(CX, CY, 28.0f, i, 12, &x, &y);
        if (i == proj.par[P_ROOT])
            cv_disc(x, y, 5, K_TEXT);           /* the root: ringed */
        if (ch)
            cv_disc(x, y, 4, mix(K_PAD_T, K_PAD, 6 + q16(en_pad_level) * 10 / 16));
        else if (in)
            cv_disc(x, y, 3, mix(K_PAD_T, K_PAD, 7));
        else
            cv_disc(x, y, 1, K_LINE);
    }
    {   /* the chord's name, in the middle */
        char nm[16];
        int pcs[EN_NPAD + 1], k;
        pcs[0] = en_chord_root;
        for (k = 0; k < EN_NPAD; k++)
            pcs[k + 1] = en_chord[k] % 12;
        en_chord_name(pcs, EN_NPAD + 1, nm);
        if (text_w(&FONT_B, nm) <= 40)
            text_c(CX, CY - 8, &FONT_B, nm, en_frozen ? K_FROST : K_TEXT);
        else
            text_c(CX, CY - 6, &FONT_XS, nm, en_frozen ? K_FROST : K_TEXT);
    }
}

static void draw_meters(void)                    /* left: the five layers */
{
    static const char *const L[5] = {"K", "V", "H", "B", "D"};
    uint16_t c[5], t[5];
    float lv[5], dm = 0.0f;
    int i;
    c[0] = K_PAD, c[1] = K_DIM, c[2] = K_BASS, c[3] = K_ACID, c[4] = K_PULSE;
    t[0] = K_PAD_T, t[1] = K_LINE, t[2] = K_BASS_T, t[3] = K_ACID_T, t[4] = K_PULSE_T;
    for (i = 0; i < EN_NDRUM; i++)
        dm = fm_maxf(dm, en_drum_glow[i]);
    lv[0] = en_pad_level * (float)proj.par[P_PAD] * 0.01f;
    lv[1] = en_noise_level;
    lv[2] = en_bass_level * (float)proj.par[P_BASS] * 0.01f;
    lv[3] = en_acid_level * (float)proj.par[P_ACID] * 0.01f;
    lv[4] = dm * (float)proj.par[P_PULSE] * 0.01f;
    for (i = 0; i < 5; i++) {
        int32_t x = 6 + i * 9, h = (int32_t)(fm_clampf(lv[i], 0.0f, 1.0f) * 92.0f + 0.5f);
        cv_rect(x, 20, 5, 96, t[i]);
        if (h > 0)
            cv_rect(x, 20 + 96 - h, 5, h, c[i]);
        cv_text(x, 120, &FONT_XS, L[i], K_DIM);
    }
}

static void draw_kit(void)                       /* right: the pattern playing, small */
{
    int l, s, pos = en_drum_pos, pat = en_pat_now;
    char t[12] = "PAT ";
    for (l = 0; l < EN_NLANE; l++) {
        uint16_t bits = en_pats[pat][l];
        int g = q16(en_drum_glow[l]);
        for (s = 0; s < 16; s++) {
            int32_t x = 170 + s * 4, y = 26 + l * 9;
            int on = (int)(bits >> s & 1u), cur = en_playing && s == pos;
            if (on)
                cv_rect(x, y, 3, 6, en_pulse_rest ? K_LINE : cur ? K_ACC : mix(K_PULSE_T, K_PULSE, 8 + g / 2));
            else
                cv_rect(x + 1, y + 2, 1, 2, cur ? K_DIM : K_LINE);
        }
    }
    itoa_u((uint32_t)pat + 1u, t + 4);
    cv_text(170, 84, &FONT_XS, t, K_TEXT);
    if (en_pat_next != en_pat_now) {             /* the next, waiting for the bar */
        char u[8] = "> ";
        itoa_u((uint32_t)en_pat_next + 1u, u + 2);
        cv_text(206, 84, &FONT_XS, u, K_ACC);
    }
}

/* the sequencer: six lanes of sixteen steps, the lane the keys edit on a tinted band; the playhead a
 * tinted column; the pattern edited above, and the one playing if they differ */
static void draw_seq(void)
{
    int l, s, pat = seq_pat(), pos = en_drum_pos;
    char t[24] = "PATTERN ";
    itoa_u((uint32_t)pat + 1u, t + 8);
    cv_text(6, 1, &FONT_XS, t, K_ACC);
    if (en_pat_now != pat || en_pat_next != pat) {
        char u[24] = "PLAYING ";
        itoa_u((uint32_t)en_pat_now + 1u, u + 8);
        cv_text(120, 1, &FONT_XS, u, K_DIM);
    }
    for (l = 0; l < EN_NLANE; l++) {
        uint16_t bits = en_pats[pat][l];
        int32_t y = 18 + l * 20, sel = l == ui.lane;
        if (sel)                                /* the keys' lane */
            cv_rect(0, y + 1, 240, 17, K_PANEL);
        cv_text(4, y + 3, &FONT_XS, LANE_SHORT[l], sel ? K_TEXT : K_DIM);
        if (sel)
            cv_rect(1, y + 4, 2, 9, K_ACC);
        for (s = 0; s < 16; s++) {
            int32_t x = 44 + s * 12;
            int on = (int)(bits >> s & 1u), cur = en_playing && s == pos && en_pat_now == pat;
            if (cur)
                cv_rect(x - 1, y, 12, 18, sel ? K_LINE : K_PANEL);
            if (on && (en_soft[pat][l] >> s & 1u))   /* a soft hit: half the height */
                cv_rect(x + 1, y + 9, 9, 6, sel ? (cur ? K_ACC : K_PULSE) : mix(K_PULSE_T, K_PULSE, 9));
            else if (on)
                cv_rect(x + 1, y + 3, 9, 12, sel ? (cur ? K_ACC : K_PULSE) : mix(K_PULSE_T, K_PULSE, 9));
            else
                cv_rect(x + 4, y + 8, 3, 3, (s & 3) == 0 ? K_DIM : K_LINE);
        }
    }
    for (s = 1; s < 4; s++)                     /* the beats */
        cv_rect(44 + s * 48 - 2, 18, 1, 118, K_LINE);
}

/* a button's card (help_tick): its name, then what it does, in the main area's place */
#define HELP_LINES 4
static const char *const BTN_LABEL[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                          "PLAY", "REC", "OCT-", "OCT+"};
static int help_lines(int b, const char *l[HELP_LINES])
{
    int n = 0;
#define L(t) (l[n++] = (t))
    switch (b) {
    case B_HOME: L("TEMPO; AGAIN: THE SONG"); L("(OCT- OCT+: ITS SLOT)"); L("+ SELECT: TEMPO"); break;
    case B_ENV: L("KEYS; AGAIN: CHORDS,"); L("THEN THE SAMPLE"); L("HOLD: WRITE THE CHOPS"); L("SEL + ENV: BY HAND"); break;
    case B_ARP: L("THE BASS; AGAIN: ITS"); L("LINE, THEN ITS TONE"); L("HOLD: WRITE ITS STEPS"); L("SEL + ALGO: ITS SOUND"); break;
    case B_LFO: L("THE HOOK AND THE STABS;"); L("AGAIN: ITS ENVELOPE"); L("SEL + ENV: BY HAND"); L("SEL + ALGO: ITS SOUND"); break;
    case B_GLO: {                                /* and the audio's load, for testing on the device */
        static char cpu[24];
        uint32_t c = plat_cpu_pct(), x = plat_xruns(), j = 4;
        cpu[0] = 'C', cpu[1] = 'P', cpu[2] = 'U', cpu[3] = ' ';
        itoa_u(c, cpu + j);
        while (cpu[j])
            j++;
        cpu[j++] = '%', cpu[j++] = ' ', cpu[j++] = ' ', cpu[j++] = 'X', cpu[j++] = 'R', cpu[j++] = 'U', cpu[j++] = 'N', cpu[j++] = 'S',
        cpu[j++] = ' ';
        itoa_u(x > 9999u ? 9999u : x, cpu + j);
        L("GLOBAL, DUST, FEEL, TRICKS");
        L("ROOT, THEME, TUNE, MIDI OUT");
        L("+ SEL: REMOTE (BROWSER)");
        L(cpu);
        break;
    }
    case B_EDIT: L("THE NEXT CHORD,"); L("ON THE NEXT BAR"); break;
    case B_SEQ: L("DRUMS; AGAIN: KIT,"); L("DRIFT, THE DRUM MIX"); L("HOLD: THE SEQUENCER"); break;
    case B_REC: L("FREEZE: THE CHORD HOLDS"); L("AND THE REVERB RINGS ON"); L("AGAIN: THAW"); break;
    case B_OCTDN: L("AN OCTAVE DOWN: THIS"); L("PAGE'S VOICE, OR THE SONG"); L("SEQUENCER: THE DRUM ABOVE"); break;
    case B_OCTUP: L("AN OCTAVE UP: THIS"); L("PAGE'S VOICE, OR THE SONG"); L("SEQUENCER: THE DRUM BELOW"); break;
    default: break;
    }
#undef L
    return n;
}

static void draw_help(void)
{
    const char *l[HELP_LINES];
    int n = help_lines(ui.help - 1, l), k;
    cv_round(16, 14, 208, 116, 6, K_PANEL);
    cv_rect(16, 14, 208, 26, K_PAD);
    text_c(120, 18, &FONT_B, BTN_LABEL[ui.help - 1], K_BG);
    for (k = 0; k < n; k++)
        text_c(120, 56 + k * 20, &FONT_S, l[k], K_TEXT);
}

/* the FX menu (FX on): the 27 keys, F3 at the top left, down the columns; an effect held, lit */
static void draw_fx(void)
{
    int k;
    cv_text(4, 1, &FONT_XS, ui.lock_mode ? "LOCK: TAP KEYS" : "FX: HOLD A KEY", ui.lock_mode ? K_PAD : K_ACC);
    if (ui.lock_mode)
        cv_text(118, 1, &FONT_XS, "TAP AGAIN: OFF", K_PAD);
    else if (ui.fx_lock)
        cv_text(118, 1, &FONT_XS, "LOCKED: SAVE+KEY", K_PAD);
    else
    {                                            /* what they are on (OCT- / OCT+) */
        char t[12], u2[20] = "ON: ";
        en_param_text(P_FX_TGT, proj.par[P_FX_TGT], t);
        caps(u2 + 4, t, (int)sizeof u2 - 4);
        cv_text(118, 1, &FONT_XS, u2, proj.par[P_FX_TGT] ? K_ACC : K_DIM);
        cv_text(182, 1, &FONT_XS, "OCT-/+", K_DIM);
    }
    for (k = 0; k < NKEYS; k++) {
        int32_t x = 2 + (k / 9) * 79, y = 16 + (k % 9) * 14;
        int pc = (5 + k) % 12, oct = 3 + (5 + k) / 12, on = (int)(ui.fx_mask >> KEY_FX[k] & 1u),
            locked = (int)(ui.fx_lock >> KEY_FX[k] & 1u);
        int black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
        char t[24];
        int n = 0;
        const char *nm = EN_NOTE_NAME[pc];
        while (*nm)
            t[n++] = *nm++;
        t[n++] = (char)('0' + oct);
        t[n] = 0;
        if (on)
            cv_rect(x - 1, y - 1, 77, 14, locked ? K_PAD : K_ACC);   /* locked: the primary; held: the accent */
        cv_text(x, y, &FONT_XS, t, on ? K_BG : black ? K_DIM : K_TEXT);
        cv_text(x + 24, y, &FONT_XS, FX_LABEL[KEY_FX[k]], on ? K_BG : K_TEXT);
    }
}

#include "runner.c"
static int runner_on(void) { return kr.on; }

/* the song: its eight slots, two rows of four. A slot shows its section, its pattern and its bars; the one the
 * knobs edit is framed (OCT- / OCT+ move the frame), the one playing is filled, with how far through it is. */
static void draw_song(void)
{
    static const uint8_t BARS[4] = {1, 2, 4, 8};
    int i, total = 0;
    char t[24];
    for (i = 0; i < EN_NSLOT; i++)
        if (EN_SG_TYPE(proj.par, i))
            total += BARS[EN_SG_LEN(proj.par, i) & 3];
    cv_text(6, 1, &FONT_XS, proj.par[P_SONG] ? "SONG ON" : "SONG OFF", proj.par[P_SONG] ? K_ACC : K_DIM);
    itoa_u((uint32_t)total, t);
    cv_text(232 - text_w(&FONT_XS, t) - text_w(&FONT_XS, " BARS"), 1, &FONT_XS, t, K_TEXT);
    cv_text(232 - text_w(&FONT_XS, " BARS"), 1, &FONT_XS, " BARS", K_DIM);
    for (i = 0; i < EN_NSLOT; i++) {
        const int32_t x = 6 + (i & 3) * 58, y = 18 + (i >> 2) * 60;
        const int type = EN_SG_TYPE(proj.par, i), len = BARS[EN_SG_LEN(proj.par, i) & 3];
        const int play = proj.par[P_SONG] && en_playing && en_song_slot == i && type;
        char name[8], u[12] = "P";
        en_field_text(0, type, name);
        cv_rect(x, y, 54, 52, play ? K_PANEL : K_BG);
        cv_rect(x, y, 54, 1, i == ui.slot ? K_ACC : K_LINE);
        cv_rect(x, y + 51, 54, 1, i == ui.slot ? K_ACC : K_LINE);
        cv_rect(x, y, 1, 52, i == ui.slot ? K_ACC : K_LINE);
        cv_rect(x + 53, y, 1, 52, i == ui.slot ? K_ACC : K_LINE);
        t[0] = (char)('1' + i);
        t[1] = 0;
        cv_text(x + 4, y + 3, &FONT_XS, t, K_DIM);
        if (!type) {
            cv_text(x + 22, y + 20, &FONT_XS, "-", K_DIM);
            continue;
        }
        cv_text(x + 4, y + 16, &FONT_XS, name, play ? K_ACC : K_TEXT);
        itoa_u((uint32_t)EN_SG_PAT(proj.par, i) + 1u, u + 1);
        cv_text(x + 4, y + 30, &FONT_XS, u, K_DIM);
        itoa_u((uint32_t)len, t);
        cv_text(x + 50 - text_w(&FONT_XS, t) - text_w(&FONT_XS, "B"), y + 30, &FONT_XS, t, K_TEXT);
        cv_text(x + 50 - text_w(&FONT_XS, "B"), y + 30, &FONT_XS, "B", K_DIM);
        cv_rect(x + 4, y + 44, 46, 3, K_LINE);
        if (play)
            cv_rect(x + 4, y + 44, 46 * (en_song_bar + 1) / len, 3, K_ACC);
    }
}

/* the bass's steps: a column a step, its note as a block the higher the note (three octaves of the chord's seven
 * degrees), a dot over an accent, a tie under a slide; the chops': a cell a step with its slice, - where the sound
 * runs on, x where it is cut. The step the knobs write is framed; the playhead is a tinted column. */
static void draw_line(void)
{
    const int bass = ui.view == V_BSEQ, hook = ui.view == V_HSEQ, len = bass ? proj.par[P_AC_LEN] : 16, pos = bass ? en_acid_pos : en_drum_pos;
    const char *const nm = bass ? "BASS: STEP " : hook ? "HOOK: STEP " : "CHOPS: STEP ";
    int s;
    char t[8];
    cv_text(6, 1, &FONT_XS, nm, K_ACC);
    itoa_u((uint32_t)ui.step + 1u, t);
    cv_text(6 + text_w(&FONT_XS, nm), 1, &FONT_XS, t, K_TEXT);
    cv_text(232 - text_w(&FONT_XS, "KEY: PICK, AGAIN: ON/OFF"), 1, &FONT_XS, "KEY: PICK, AGAIN: ON/OFF", K_DIM);
    for (s = 0; s < 16; s++) {
        const int32_t x = 4 + s * 14 + (s >> 2) * 3;
        const int sel = s == ui.step, cur = en_playing && s == pos, out = s >= len;
        if (cur)
            cv_rect(x - 1, 16, 14, 124, K_PANEL);
        if (bass) {
            const int v = line_note(s), f = line_mark(s);
            cv_rect(x, 136, 12, 1, out ? K_LINE : K_DIM);
            if (v > 0) {
                const int32_t y = 126 - (v - 1) * 5;
                cv_rect(x, y, 12, 6, out ? K_LINE : sel ? K_ACC : K_ACID);
                if (f & 1)
                    cv_rect(x + 4, y - 5, 4, 3, K_TEXT);
                if (f & 2)
                    cv_rect(x, y + 7, 12, 1, K_TEXT);
            }
        } else if (hook) {
            const int v = line_hook(s), n = 1 + line_hlen(s) + (line_hlen(s) > 1) + (line_hlen(s) > 2);   /* 1, 2, 4, 6 */
            cv_rect(x, 136, 12, 1, K_DIM);
            if (v > 0) {
                const int32_t y = 126 - (v - 1) * 9;
                cv_rect(x, y, 12, 7, sel ? K_ACC : K_BASS);
                cv_rect(x + 12, y + 3, (n - 1) * 14 > 226 - x ? 226 - x : (n - 1) * 14, 2, sel ? K_ACC : K_BASS);
            }
        } else {
            const int v = line_chop(s);
            t[0] = v <= 0 ? '-' : v >= 9 ? 'x' : (char)('0' + v);
            t[1] = 0;
            cv_rect(x, 60, 12, 30, v > 0 && v < 9 ? (sel ? K_ACC : K_PAD) : K_BG);
            cv_text(x + 3, 68, &FONT_XS, t, v > 0 && v < 9 ? K_BG : v >= 9 ? K_TEXT : K_DIM);
        }
        if (sel) {
            cv_rect(x - 1, 18, 14, 1, K_ACC);
            cv_rect(x - 1, 139, 14, 1, K_ACC);
        }
    }
}

/* the pad machine's page (theme Pads), the same plan for every page: at the left the page's name, its main value
 * large (the chord on Tempo and Chords; the knob being turned, while it is), the other knobs' values under it, and a
 * lamp with the step playing; at the right sixteen pads, the bar's steps: red where the page's part sounds (the
 * chops on the keys' pages, the lick on the hook's, the line on the bass's, the kick elsewhere, with the snare in
 * ink), cream with an ink rim where the bar is now; under them, the four parts' levels. */
static void draw_pads(void)
{
    static const int8_t HERO[NDIAL] = {-1, 0, 0, 1, -1, 0, 1, 0, 1, 3, 0, 3, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0};   /* a page's main knob (-1: the chord) */
    const int v = ui.view < NDIAL ? ui.view : 0, touch = plat_ms() < ui.touch_until && ui.touched >= 0 && ui.touched < 4;
    const int vc = voice_of(v), hero = touch ? ui.touched : HERO[v];
    const int pos = vc == EN_V_ACID ? en_acid_pos : en_drum_pos;
    uint16_t hits = 0, alt = 0;
    char t[24], u2[40];
    int s, k, y;
    if (vc == EN_V_PAD) {
        for (s = 0; s < 16; s++)
            if (line_chop(s) > 0 && line_chop(s) < 9)
                hits |= (uint16_t)(1u << s);
    } else if (vc == EN_V_DRONE) {
        hits = en_hook_gate;
    } else if (vc == EN_V_ACID) {
        for (s = 0; s < 16; s++)
            if (line_note(s) > 0)
                hits |= (uint16_t)(1u << s);
    } else {
        hits = en_pats[en_pat_now][0];
        alt = (uint16_t)(en_pats[en_pat_now][1] & ~hits);
    }
    caps(t, VIEW_NAME[v], sizeof t);             /* the page, and what the large value is */
    s = cv_text(8, 4, &FONT_XS, t, K_DIM);
    if (hero >= 0) {
        caps(t, KNOB_LABEL[v][hero], sizeof t);
        cv_text(s + 6, 4, &FONT_XS, t, touch ? K_ACC : K_TEXT);
        knob_text(VIEW_KNOB[v][hero], t);
    } else {
        int pcs[EN_NPAD + 1];
        cv_text(s + 6, 4, &FONT_XS, "CHORD", K_TEXT);
        pcs[0] = en_chord_root;
        for (k = 0; k < EN_NPAD; k++)
            pcs[k + 1] = en_chord[k] % 12;
        en_chord_name(pcs, EN_NPAD + 1, t);
    }
    if (text_w(&FONT_L, t) <= 110)
        cv_text(8, 18, &FONT_L, t, K_TEXT);
    else
        cv_text(8, 28, &FONT_B, t, K_TEXT);
    y = 56;
    if (hero < 0) {                              /* (the chord's pages: the key under it) */
        char m[16];
        en_param_text(P_ROOT, proj.par[P_ROOT], t);
        en_param_text(P_MODE, proj.par[P_MODE], m);
        s = cv_text(8, y, &FONT_XS, t, K_ACC);
        cv_text(s + 4, y, &FONT_XS, m, K_ACC);
        y += 12;
    }
    for (k = 0; k < 4; k++) {                    /* the other knobs */
        int32_t x;
        if (k == hero || VIEW_KNOB[v][k] == K_NONE)
            continue;
        caps(u2, KNOB_LABEL[v][k], sizeof u2);
        x = cv_text(8, y, &FONT_XS, u2, K_DIM);
        knob_text(VIEW_KNOB[v][k], t);
        cv_text(x + 5, y, &FONT_XS, t, K_TEXT);
        y += 12;
    }
    cv_disc(13, 127, 5, en_playing ? ((pos & 3) < 2 ? K_ACC : K_PANEL) : K_DIM);   /* the lamp: on the beat */
    if (en_playing) {
        s = cv_text(24, 122, &FONT_XS, "PLAY  STEP", K_TEXT);
        t[0] = (char)('0' + (pos + 1) / 10), t[1] = (char)('0' + (pos + 1) % 10), t[2] = 0;
        cv_text(s + 5, 122, &FONT_XS, t, K_ACC);
    } else {
        cv_text(24, 122, &FONT_XS, "STOPPED", K_DIM);
    }
    for (s = 0; s < 16; s++) {                   /* the pads */
        const int32_t x = 124 + (s & 3) * 29, yy = 4 + (s >> 2) * 29;
        const int cur = en_playing && s == pos, hit = (int)(hits >> s & 1u), al = (int)(alt >> s & 1u);
        if (cur) {
            cv_round(x, yy, 26, 26, 4, K_TEXT);
            cv_round(x + 2, yy + 2, 22, 22, 3, hit ? K_ACC : K_CREAM);
        } else {
            cv_round(x, yy, 26, 26, 4, hit ? K_ACC : al ? K_TEXT : K_PANEL);
        }
        itoa_u((uint32_t)s + 1u, t);
        cv_text(x + 4, yy + 3, &FONT_XS, t, hit || (al && !cur) ? K_CREAM : K_TEXT);
        if (vc == EN_V_PAD && hit) {             /* a chop: its slice */
            t[0] = (char)('0' + line_chop(s)), t[1] = 0;
            cv_text(x + 16, yy + 13, &FONT_XS, t, K_CREAM);
        }
    }
    {   /* the four parts' levels, under the pads: keys, bass, hook, drums */
        const float lv[4] = {en_pad_level, en_acid_level, en_bass_level, en_drum_glow[0] > en_drum_glow[1] ? en_drum_glow[0] : en_drum_glow[1]};
        static const char *const LN[4] = {"KEY", "BAS", "HK", "DR"};
        for (k = 0; k < 4; k++) {
            const int32_t x = 124 + k * 29;
            int32_t w = (int32_t)(lv[k] * 26.0f);
            w = w < 0 ? 0 : w > 26 ? 26 : w;
            cv_rect(x, 122, 26, 4, K_PANEL);
            if (w)
                cv_rect(x, 122, w, 4, K_TEXT);
            cv_text(x, 129, &FONT_XS, LN[k], K_DIM);
        }
    }
}

static void draw_main(void)
{
    uint32_t h = hash(2166136261u, pool_abs() | (uint32_t)proj.par[P_ROOT] << 12 | (uint32_t)en_frozen << 16 | proj.piece << 24 |
                                        (uint32_t)en_playing << 17 | (uint32_t)proj.par[P_MODE] << 20), i;
    if (ui.frame % 2u)                           /* 30 frames a second is plenty */
        return;
    h = hash(h, ui.theme);
    if (ui.fx_menu) {
        h = hash(hash(0x46584D4Eu, ui.fx_mask ^ (uint32_t)ui.theme << 28 ^ (uint32_t)ui.lock_mode << 31), ui.fx_lock ^ (uint32_t)proj.par[P_FX_TGT] << 24);
        if (h != ui.sig[1]) {
            ui.sig[1] = h;
            cv_begin(240, MAIN_H, K_BG);
            draw_fx();
            cv_blit(0, MAIN_Y);
        }
        return;
    }
    if (ui.help) {
        h = hash(0x48454C50u, ui.help | (uint32_t)ui.theme << 8);
        if (ui.help - 1 == B_GLO)                /* the load, as it changes */
            h = hash(h, plat_cpu_pct() | plat_xruns() << 8);
        if (h != ui.sig[1]) {
            ui.sig[1] = h;
            cv_begin(240, MAIN_H, K_BG);
            draw_help();
            cv_blit(0, MAIN_Y);
        }
        return;
    }
    for (i = 0; i < EN_NLANE; i++)
        h = hash(hash(h, en_pats[ui.view == V_SEQ ? seq_pat() : en_pat_now][i] | (uint32_t)q16(en_drum_glow[i]) << 16),
                 en_soft[ui.view == V_SEQ ? seq_pat() : en_pat_now][i]);
    h = hash(h, en_drum_pos | (uint32_t)en_pat_now << 8 | (uint32_t)en_pat_next << 12 | (uint32_t)en_pulse_rest << 16 |
                    (uint32_t)ui.view << 20);
    if (ui.view == V_BSEQ || ui.view == V_CSEQ || ui.view == V_HSEQ) {
        for (i = 0; i < 16; i++)
            h = hash(h, (uint32_t)line_note((int)i) | (uint32_t)line_mark((int)i) << 8 | (uint32_t)line_chop((int)i) << 12 |
                        (uint32_t)line_hook((int)i) << 16 | (uint32_t)line_hlen((int)i) << 21);
        h = hash(h, ui.step | (uint32_t)en_acid_pos << 8 | (uint32_t)en_drum_pos << 12 | (uint32_t)proj.par[P_AC_LEN] << 16 |
                        (uint32_t)en_playing << 24);
        if (h == ui.sig[1])
            return;
        ui.sig[1] = h;
        cv_begin(240, MAIN_H, K_BG);
        draw_line();
        cv_blit(0, MAIN_Y);
        return;
    }
    if (ui.view == V_SONG) {
        for (i = 0; i < EN_NSLOT; i++)
            h = hash(h, (uint32_t)proj.par[P_SG + i]);
        h = hash(h, ui.slot | (uint32_t)en_song_slot << 8 | (uint32_t)en_song_bar << 12 | (uint32_t)proj.par[P_SONG] << 20);
        if (h == ui.sig[1])
            return;
        ui.sig[1] = h;
        cv_begin(240, MAIN_H, K_BG);
        draw_song();
        cv_blit(0, MAIN_Y);
        return;
    }
    if (ui.view == V_SEQ) {
        h = hash(h, ui.lane | (uint32_t)proj.par[P_PATTERN] << 16);
        if (h == ui.sig[1])
            return;
        ui.sig[1] = h;
        cv_begin(240, MAIN_H, K_BG);
        draw_seq();
        cv_blit(0, MAIN_Y);
        return;
    }
    for (i = 0; i < EN_NPAD; i++)
        h = hash(h, en_chord[i]);
    h = hash(h, en_acid_gate | (uint32_t)en_acid_acc << 16);
    h = hash(h, en_acid_pos | (uint32_t)en_acid_len << 8 | (uint32_t)q16(en_acid_glow) << 16);
    h = hash(h, (uint32_t)(en_drift * 40.0f) | (uint32_t)q16(en_pad_level) << 8 | (uint32_t)q16(en_bass_level) << 13 |
                    (uint32_t)q16(en_acid_level) << 18 | (uint32_t)q16(en_noise_level) << 23);
    for (i = 0; i < 5; i++)
        h = hash(h, (uint32_t)proj.par[i]);
    if (PADS) {
        for (i = 0; i < 4; i++)
            h = hash(h, (uint32_t)knob_get(VIEW_KNOB[ui.view][i]));
        for (i = 0; i < 16; i++)
            h = hash(h, (uint32_t)line_chop((int)i) | (uint32_t)line_note((int)i) << 8);
        h = hash(h, (uint32_t)en_hook_gate | (uint32_t)(plat_ms() < ui.touch_until) << 16 | (uint32_t)(ui.touched & 7) << 17 |
                        (uint32_t)en_playing << 20 | (uint32_t)ui.view << 21);
    }
    if (h == ui.sig[1])
        return;
    ui.sig[1] = h;
    cv_begin(240, MAIN_H, K_BG);
    if (PADS) {
        draw_pads();
        cv_blit(0, MAIN_Y);
        return;
    }
    if (en_frozen) {                             /* the way to the next chord, top right (held: frozen) */
        cv_text(232 - text_w(&FONT_XS, "held"), 4, &FONT_XS, "held", K_FROST);
    } else {
        int32_t w = 30, f = (int32_t)(en_drift * (float)w + 0.5f);
        cv_rect(232 - w, 8, w, 4, K_LINE);
        if (f > 0)
            cv_rect(232 - w, 8, f, 4, K_PAD);
    }
    draw_ring();
    draw_meters();
    draw_kit();
    cv_blit(0, MAIN_Y);
}

/* the knob strip (X0X's): a rule with the page's name and a dot a page at its right end; under it a
 * cell a knob: its name, a ring (or pips, for a switch of a few positions), the value. The knob being
 * turned is drawn on a tint. Only redrawn when what it shows changes. */
static void draw_knobs(void)
{
    uint32_t h = hash(2166136261u, ui.view | (uint32_t)ui.touched << 8 | (uint32_t)ui.lane << 16 | (uint32_t)ui.theme << 24), i;
    h = hash(h, (uint32_t)proj.par[P_PADTONE] | (uint32_t)proj.par[P_DR_INST] << 3 | (uint32_t)proj.par[P_AC_WAVE] << 6 |
                (uint32_t)(proj.par[P_KIT_KICK] | proj.par[P_KIT_SNARE] << 3 | proj.par[P_KIT_HAT] << 6) << 9 |
                (uint32_t)proj.par[P_KIT_PERC] << 18);
    h = hash(h, (uint32_t)(proj.par[P_PAD_MAN] | proj.par[P_DR_MAN] << 1 | proj.par[P_AC_MAN] << 2) << 24 |
                (uint32_t)proj.par[P_LINKS] << 8 |
                    (uint32_t)(proj.par[oct_par(ui.view)] + 8) << 12);
    if (ui.view == V_GLOBAL)
        h = hash(h, (uint32_t)proj.piece | (uint32_t)(proj.edited >> proj.piece & 1u) << 8 |
                        (uint32_t)project_saved(proj.piece) << 9);
    int now_touch = plat_ms() < ui.touch_until;
    for (i = 0; i < 4; i++)
        h = hash(h, (uint32_t)knob_get(VIEW_KNOB[ui.view][i]));
    h = hash(h, (uint32_t)now_touch);
    if (h == ui.sig[2])
        return;
    ui.sig[2] = h;
    cv_begin(240, KNB_H, K_BG);
    {   /* the rule; at its right end, where you are: the page, then the dots */
        char t[24];
        int k;
        int32_t xd = 237 - NDIAL * 5, xt;
        if (ui.view == V_BSEQ || ui.view == V_CSEQ || ui.view == V_HSEQ) {
            caps(t, ui.view == V_BSEQ ? "BASS SEQ" : ui.view == V_HSEQ ? "HOOK SEQ" : "CHOP SEQ", sizeof t);
        } else if (ui.view == V_SEQ) {
            char u[24] = "SEQ: ";
            caps(u + 5, EN_LANE_NAME[ui.lane], (int)sizeof u - 5);
            caps(t, u, sizeof t);
        } else {
            caps(t, VIEW_NAME[ui.view], sizeof t);
        }
        xt = xd - 5 - text_w(&FONT_XS, t);
        if (ui.view == V_GLOBAL) {               /* Global: the piece's state, and what SAVE does */
            char u[24];
            int32_t xs;
            caps(u, piece_name(proj.piece), 4);
            if (proj.edited >> proj.piece & 1u) {
                const char *q = " SAVE: STORE";
                int j = 2;
                while (*q && j < 23)
                    u[j++] = *q++;
                u[j] = 0;
            } else {
                const char *q = project_saved(proj.piece) ? " STORED" : " FACTORY";
                int j = 2;
                while (*q && j < 23)
                    u[j++] = *q++;
                u[j] = 0;
            }
            xs = cv_text(4, -1, &FONT_XS, u, proj.edited >> proj.piece & 1u ? K_TEXT : K_DIM);
            if (xt - 9 > xs + 4)
                cv_rect(xs + 4, 5, xt - 9 - xs - 4, 1, K_LINE);
        } else {                                 /* the voice's sound (the drums: the kit), then the rule */
            char u[16], t[12];
            int32_t xs;
            int vc = voice_of(ui.view);
            if (vc >= 0) {
                en_param_text(SOUND_PAR[vc], proj.par[SOUND_PAR[vc]], t);
                caps(u, t, sizeof u);
            } else if (kit_view(ui.view)) {
                int k = proj.par[P_KIT_KICK];
                int same = proj.par[P_KIT_SNARE] == k && proj.par[P_KIT_HAT] == k && proj.par[P_KIT_PERC] == k;
                caps(u, same ? EN_KIT_NAME[(unsigned)k < EN_NKIT ? k : 0] : "Mixed kit", sizeof u);
            } else {
                caps(u, "BAP-1", sizeof u);
            }
            xs = cv_text(4, -1, &FONT_XS, u, K_DIM);
            if (by_hand(vc))                     /* the voice off the algorithm: said beside its sound */
                xs = cv_text(xs + 5, -1, &FONT_XS, "BY HAND", K_ACC);
            {   /* the octave OCT moves here, if it isn't home: "OCT+1" (the song's, off a voice: "SONG-2") */
                int op = oct_par(ui.view), ov = proj.par[op];
                if (ov) {
                    char o[10];
                    const char *pre = op == P_OCT ? "SONG" : "OCT";
                    int j = 0;
                    while (*pre)
                        o[j++] = *pre++;
                    o[j++] = ov > 0 ? '+' : '-';
                    o[j++] = (char)('0' + (ov > 0 ? ov : -ov));
                    o[j] = 0;
                    if (xs + 5 + text_w(&FONT_XS, o) < xt - 8)
                        xs = cv_text(xs + 5, -1, &FONT_XS, o, K_TEXT);
                }
            }
            if (xt - 9 > xs + 4)
                cv_rect(xs + 4, 5, xt - 9 - xs - 4, 1, K_LINE);
        }
        cv_text(xt, -1, &FONT_XS, t, K_ACC);
        for (k = 0; k < NDIAL; k++) {
            int cur = k == dial_of(ui.view);
            int same = group_of(k) >= 0 && group_of(k) == group_of(dial_of(ui.view));
            cv_rect(xd + k * 5, 3, 3, 4, cur ? K_ACC : same ? K_DIM : K_LINE);
        }
    }
    for (i = 0; i < 4; i++) {
        int k = VIEW_KNOB[ui.view][i], lo, hi, v, hot = now_touch && ui.touched == (int)i;
        int32_t x = (int32_t)i * 60, cx = x + 30;
        char t[16];
        uint16_t bg = hot ? K_PANEL : K_BG, fill = hot ? K_ACC : K_PAD;
        if (k == K_NONE)
            continue;
        knob_range(k, &lo, &hi);
        v = knob_get(k);
        if (PADS) {                              /* a dark cap with a pointer (red while turned); its name; its value */
            static const int8_t PT[17][2] = {{-6, 6}, {-8, 4}, {-9, 2}, {-9, -1}, {-8, -3}, {-7, -6}, {-5, -7}, {-3, -9}, {0, -9},
                                             {3, -9}, {5, -7}, {7, -6}, {8, -3}, {9, -1}, {9, 2}, {8, 4}, {6, 6}};
            const int a = hi > lo ? ((v - lo) * 16 + (hi - lo) / 2) / (hi - lo) : 0;
            int q;
            cv_disc(cx, 23, 11, hot ? K_ACC : K_TEXT);
            for (q = 3; q <= 9; q++)
                cv_rect(cx + PT[a][0] * q / 9 - 1, 23 + PT[a][1] * q / 9 - 1, 2, 2, K_CREAM);
            caps(t, KNOB_LABEL[ui.view][i], sizeof t);
            text_c(cx, 37, &FONT_XS, t, K_DIM);
            knob_text(k, t);
            text_c(cx, 49, &FONT_B, t, hot ? K_ACC : K_TEXT);
            continue;
        }
        if (i)
            cv_rect(x, 16, 1, 46, K_LINE);
        if (hot)
            cv_round(x + 3, 11, 54, 57, 3, K_PANEL);
        caps(t, KNOB_LABEL[ui.view][i], sizeof t);
        text_c(cx, 12, &FONT_XS, t, hot ? K_TEXT : K_DIM);
        if (hi - lo < 6) {                       /* a switch: its positions as pips */
            int n = hi - lo + 1, j, pw = n > 4 ? 6 : 9, gap = 3, w0 = n * (pw + gap) - gap;
            for (j = 0; j < n; j++)
                cv_rect(cx - w0 / 2 + j * (pw + gap), 33, pw, 8, j == v - lo ? fill : K_LINE);
        } else {
            arc(cx, 37, 12, hi > lo ? (float)(v - lo) / (float)(hi - lo) : 0.0f, K_LINE, fill, bg, lo < 0);
        }
        knob_text(k, t);
        text_c(cx, 50, &FONT_B, t, hot ? K_ACC : K_TEXT);
    }
    cv_blit(0, KNB_Y);
}

static void leds(void)
{
    uint32_t b = 0, k = 0, i, ap = pool_abs();
    int g = group_of(dial_of(ui.view));
    if (g >= 0)
        b |= 1u << GROUP[g].btn;
    if (en_playing)
        b |= 1u << B_PLAY;
    if (en_frozen)
        b |= 1u << B_REC;
    if (ui.fx_lock && !ui.fx_menu && (ui.frame / 16u) & 1u)
        b |= 1u << B_FX;                         /* effects locked on, the menu closed: FX blinks */
    if (en_sec != EN_SEC_GROOVE || (en_sec_req && (ui.frame / 8u) & 1u))   /* a section; blinking: on its way */
        b |= 1u << B_SAVE;
    if (ui.btn >> B_SEL & 1u) {                  /* shift: the pattern chosen; the one playing blinks if not */
        b |= 1u << B_SEL;
        if (ui.fx_menu)
            b |= 1u << B_FX;
        k |= 1u << WHITE_KEY[proj.par[P_PATTERN] % EN_NPAT];
        if (en_pat_now != proj.par[P_PATTERN] && (ui.frame / 8u) & 1u)
            k |= 1u << WHITE_KEY[en_pat_now % EN_NPAT];
        if (ui.view == V_SEQ)                    /* and the copy's targets */
            for (i = 0; i < EN_NPAT; i++)
                if ((int)i != seq_pat())
                    k |= 1u << BLACK_KEY[i];
    } else if (ui.fx_menu) {                     /* FX: lit; the keys held */
        b |= 1u << B_FX;
        for (i = 0; i < NKEYS; i++)
            if (ui.fx_mask >> KEY_FX[i] & 1u)
                k |= 1u << i;
    } else if (ui.pads) {                        /* pad mode: the pads; the drums flash as they are struck or played */
        for (i = 0; i < 16; i++)
            if (i < EN_NLANE || i >= 8)
                k |= 1u << WHITE_KEY[i];
        if (ui.rec && (ui.frame / 8u) & 1u)
            b |= 1u << B_REC;
    } else if (ui.view == V_SCENE) {             /* the scene's mutes on white 1-6; the scene on, its black key */
        for (i = 0; i < 6; i++)
            if (proj.par[P_SCENE + ui.scene] >> i & 1)
                k |= 1u << WHITE_KEY[i];
        if (ui.scene_on)
            k |= 1u << BLACK_KEY[ui.scene_on - 1];
    } else if (ui.view == V_SONG) {              /* the slot's mutes */
        for (i = 0; i < 6; i++)
            if (proj.par[P_SGM + ui.slot] >> i & 1)
                k |= 1u << WHITE_KEY[i];
    } else if (ui.view == V_CHORDS && proj.par[P_PROG] == EN_PROG_USER) {   /* the two chords written */
        k |= 1u << WHITE_KEY[proj.par[P_UCH] % 7] | 1u << WHITE_KEY[8 + proj.par[P_UCH + 1] % 7];
    } else if (ui.view == V_BSEQ || ui.view == V_CSEQ || ui.view == V_HSEQ) {   /* a line's steps on the white keys, the playhead */
        const int pos = ui.view == V_BSEQ ? en_acid_pos : en_drum_pos;
        for (i = 0; i < 16; i++) {
            const int on = ui.view == V_BSEQ ? line_note((int)i) > 0 : ui.view == V_HSEQ ? line_hook((int)i) > 0 : (line_chop((int)i) > 0 && line_chop((int)i) < 9);
            if ((uint32_t)on ^ (uint32_t)(en_playing && (int)i == pos))
                k |= 1u << WHITE_KEY[i];
        }
    } else if (ui.view == V_SEQ) {               /* the sequencer: the lane's hits on the white keys, the playhead */
        uint16_t bits = en_pats[seq_pat()][ui.lane];
        for (i = 0; i < 16; i++)
            if ((bits >> i & 1u) ^ (uint32_t)(en_playing && i == en_drum_pos))
                k |= 1u << WHITE_KEY[i];
    } else {
        for (i = 0; i < NKEYS; i++)
            if (ap >> ((5u + i) % 12u) & 1u)
                k |= 1u << i;
    }
    plat_glow(1);
    plat_leds(b, k);
}

/* what's left waiting for flash (a store is written at once, store_now): stopped, all of it after a
 * quiet moment; playing, the player's three (theme, Tune, MIDI out), with a moment's gap */
static void autosave(void)
{
    uint32_t now = plat_ms();
    if (!project_pending() || ui.btn || ui.keys || ui.store_wait)
        return;
    if (!en_playing && now - ui.act_t >= KIT_QUIET)
        project_flush();                         /* stopped: all of it */
    else if (project_pending_globals() && now - ui.act_t >= GLOB_QUIET)
        project_flush_globals();                 /* playing: the theme, Tune, MIDI out (a moment's gap) */
}

/* THE BOOT CARDS. First RedtailWorks: a pixel red panda (3x) sitting on the name, its ringed tail
 * curled up behind it, and the rings again beneath; then HYP-1 in big pixel letters, sixteen steps
 * filling in (the white keys lighting with them) until the music starts. Any button or key: straight
 * to the music. */
#define PANDA_W 32
#define PANDA_H 25
static const char *const PANDA[PANDA_H] = {
    ".WWW..............WWW...........",
    ".WBBW............WBBW...........",
    ".WBBRRRRRRRRRRRRRRBBW...........",
    "..RRRRRRRRRRRRRRRRRR............",
    ".RRRWWWRRRRRRRRWWWRRR...........",
    ".RRRRRRRRRRRRRRRRRRRR...........",
    ".RRRRKKRRRRRRRRKKRRRR...........",
    ".RWWDKKDRRRRRRDKKDWWR...........",
    ".WWWWDDWWWWWWWWDDWWWW...........",
    ".WWWWWDDWWKKWWDDWWWWW...........",
    "..WWWWWDDWWWWDDWWWWW........DDD.",
    "...DWWWWDDWWDDWWWWD........DDDDD",
    "....DDWWWWWWWWWWDD.........TTTTT",
    "......DDDDDDDDDD...........TTTTT",
    "......DRRRRRRRRD...........RRRRR",
    ".....BRRRRRRRRRRB..........RRRRR",
    "....BBRRRRRRRRRRBB.........TTTTT",
    "....BBBRRRRRRRRBBB........TTTTTT",
    "...BBBBBRRRRRRBBBBB.......RRRRRR",
    "...BBBBBBBBBBBBBBBB......RRRRRR.",
    "...BBBBBBBBBBBBBBBBRRTTRRTTTTT..",
    "...BBBBBBBBBBBBBBBBRRTTRRTTTTT..",
    "....BBBB.BBBB.BBBBRRRTTRRRRRR...",
    "...KKBBB..BB..BBBKKDDTTDDDD.....",
    "...KKKK...KK...KKKK............."
};
static uint16_t panda_col(char c)
{
    switch (c) {
    case 'R': return RGB(200, 84, 32);           /* rust */
    case 'D': return RGB(140, 52, 20);           /* its shade */
    case 'T': return RGB(232, 156, 92);          /* the tail's pale rings */
    case 'W': return RGB(246, 236, 222);         /* the face's white */
    case 'B': return RGB(64, 30, 22);            /* the dark legs and belly, the ears inside */
    case 'K': return RGB(24, 16, 18);            /* eyes, nose, paws */
    default: return 0;
    }
}

static void draw_splash(void)
{
    int i, x, y;
    lcd_fill(0, 0, 240, 240, K_BG);
    cv_begin(240, 96, K_BG);                     /* the panda */
    for (y = 0; y < PANDA_H; y++)
        for (x = 0; PANDA[y][x]; x++)
            if (PANDA[y][x] != '.')
                cv_rect(120 - PANDA_W * 3 / 2 + x * 3, 96 - PANDA_H * 3 - 4 + y * 3, 3, 3, panda_col(PANDA[y][x]));
    cv_blit(0, 0);
    cv_begin(240, 144, K_BG);                    /* the name, the rings, and what's next */
    text_c(120, 0, &FONT_L, "REDTAIL", K_PAD);
    text_c(120, 36, &FONT_L, "WORKS", K_ACC);
    for (i = 0; i < 9; i++)
        cv_rect(48 + i * 16, 86, 12, 6, i & 1 ? K_ACC : K_PAD);
    cv_frame(40, 80, 160, 18, K_LINE);
    text_c(120, 110, &FONT_XS, "PRESENTS", K_DIM);
    cv_blit(0, 96);
}

/* BAP-1's boot card, as the pad machine's design has it: the name large in the design's own face (boot_art.h:
 * drawn by tools/gen_boot.py), a dark plate under it, who made it, sixteen pads that light one by one (the first
 * of each row red), and a ruled foot: what it is for on the left, what it is a fork of on the right */
#include "boot_art.h"
static void boot_art(int32_t x, int32_t y, const uint8_t *a, uint16_t c)
{
    const int32_t w = a[0], h = a[1], bpr = (w + 1) / 2;
    int32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) {
            const uint32_t v = a[2 + j * bpr + i / 2] >> (i & 1 ? 0 : 4) & 15u;
            px_blend(x + i, y + j, c, v == 15u ? 16u : v);
        }
}
#define SPLASH_PAD_X 67
#define SPLASH_PAD_Y 100
static void splash_pad(uint32_t i, uint16_t c)
{
    cv_begin(24, 22, K_BG);
    cv_round(0, 0, 24, 22, 3, c);
    cv_blit(SPLASH_PAD_X + (i & 3u) * 27u, SPLASH_PAD_Y + (i >> 2) * 25u);
}
static void draw_hyp(void)
{
    uint32_t i;
    lcd_fill(0, 0, 240, 240, K_BG);
    cv_begin(240, 82, K_BG);                     /* the name, the plate, who */
    boot_art(120 - BOOT_NAME[0] / 2, 4, BOOT_NAME, K_TEXT);
    cv_round(120 - (BOOT_PLATE[0] + 14) / 2, 49, BOOT_PLATE[0] + 14, 15, 3, K_TEXT);
    boot_art(120 - BOOT_PLATE[0] / 2, 53, BOOT_PLATE, PADS ? K_CREAM : K_BG);
    boot_art(120 - BOOT_MADE[0] / 2, 70, BOOT_MADE, K_ACC);
    cv_blit(0, 15);
    for (i = 0; i < 16; i++)
        splash_pad(i, K_PANEL);
    cv_begin(240, 20, K_BG);                     /* the foot */
    cv_rect(9, 0, 222, 2, K_TEXT);
    boot_art(9, 7, BOOT_FOR, K_DIM);
    boot_art(231 - BOOT_FORK[0], 7, BOOT_FORK, K_DIM);
    cv_blit(0, 211);
}

static void splash_tick(void)                    /* the card's pads, lighting in to the music */
{
    uint32_t t = plat_ms() - ui.boot_t, t1 = ui_splash_ms * 5u / 32u, n, k = 0, i;
    if (ui.splash == 1) {
        ui.splash = 2;
        draw_hyp();
    }
    n = t < t1 ? 0u : (t - t1) * 17u / (ui_splash_ms - t1 + 1u);
    if (n > 16u)
        n = 16u;
    for (; ui.splash_step < n; ui.splash_step++)
        splash_pad(ui.splash_step, ui.splash_step % 4u ? K_PAD : K_ACC);
    for (i = 0; i < n; i++)
        k |= 1u << WHITE_KEY[i];
    plat_glow(1);
    plat_leds(n ? 1u << B_PLAY : 0u, k);
}

void ui_init(void)
{
    if (rm.on)
        en_mute(0);
    memset(&rm, 0, sizeof rm);
    memset(&ui, 0, sizeof ui);
    ui.touched = -1;
    ui.boot_t = plat_ms();
    ui.theme = (uint8_t)proj.par[P_THEME];
    th = &THEMES[ui.theme < EN_NTHEME ? ui.theme : 0];
    ui.splash = ui_splash_ms > 0u ? 2 : 0;     /* a fork: its own card only (RedtailWorks' card is theirs to show) */
    (void)draw_splash;
    if (ui.splash) {
        draw_hyp();
    } else {
        lcd_fill(0, 0, 240, 240, K_BG);
        if (!en_playing)
            en_play(1);                          /* it plays from the start */
    }
}

void ui_frame(void)
{
    if (ui.splash) {
        uint32_t held = plat_buttons() | plat_keys();
        if (plat_ms() - ui.boot_t < ui_splash_ms && !held) {
            splash_tick();
            return;
        }
        ui.splash = 0;                           /* the cards' time is up (or skipped): the UI, and the music */
        ui.btn = plat_buttons();                 /* a press that skipped them does nothing more */
        ui.keys = plat_keys();
        ui.btn_used = ui.btn;
        ui.shift_keys = ui.keys;
        lcd_fill(0, 0, 240, 240, K_BG);
        if (!en_playing)
            en_play(1);
    }
    if (ui.theme != (uint8_t)proj.par[P_THEME]) {    /* a new theme: everything again */
        ui.theme = (uint8_t)proj.par[P_THEME];
        th = &THEMES[ui.theme < EN_NTHEME ? ui.theme : 0];
        ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;
        lcd_fill(0, 0, 240, 240, K_BG);
    }
    store_tick();
    {   /* drum drift changed the pattern: the knob follows, and says so */
        static uint32_t seen;
        if (en_dd_changes != seen) {
            char t[12] = "PATTERN ";
            seen = en_dd_changes;
            proj.par[P_PATTERN] = (int16_t)en_pat_next;
            t[8] = (char)('1' + en_pat_next % 10u);
            t[9] = 0;
            if (plat_ms() >= ui.msg_until)
                say("DRUM DRIFT", t);
        }
    }
    if (rm.on) {                                 /* remote: the browser's screen, the browser's lights */
        rm_tick();
        if (rm.on) {
            plat_glow(1);
            plat_leds(rm.lit_b, rm.lit_k);
            return;
        }
    }
    input();
    autosave();
    if (kr.on) {                                 /* the secret: the whole screen, twenty frames a second */
        runner_update();
        if (ui.frame % 3u == 0u) {
            runner_draw(0);
            cv_blit(0, 0);
            runner_draw(1);
            cv_blit(0, 120);
        }
        runner_leds();
        ui.frame++;
        return;
    }
    draw_header();
    draw_main();
    draw_knobs();
    leds();
    ui.frame++;
}

void ui_input_only(void)
{
    if (rm.on)
        rm_tick();
    else
        input();
}
