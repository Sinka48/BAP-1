/* SPDX-License-Identifier: GPL-3.0-only */
/* HYP-1 project. Part of the unity build, after app.h.
 *
 * Twenty pieces, each its settings (all but Tune, MIDI out and the theme, which are the player's) and its
 * six drum patterns. While the power is on, each piece keeps its changes as you leave it (proj.slot).
 * The banks are what is saved: two flash objects of ten pieces each (OBJ_PROJ, OBJ_PROJ2) holding the
 * pieces saved with Global > SAVE, the first the player's three too. A flash write silences the audio a moment, so the bank is written while
 * stopped (project_flush, the UI's to call). */
project_t proj;

#define BANK_MAGIC 0x33504142u               /* "BAP2": HYP-1's stored pieces, and BAP-1's first drafts', are not these */
#define BANK_FORMAT 2u                       /* 2: packed (a byte for a setting that fits one), the soft hits, MIDI in */
#define BANK_N 10                           /* pieces to a bank: what one flash object holds */
#define NBANK (NPIECES / BANK_N)
typedef struct {
    uint32_t magic, format;
    uint16_t npar, saved;                    /* P_NPARAMS when written; bit i: piece i saved */
    int16_t tune, midi, theme, midi_in;
    slot_t slot[BANK_N];
} bank_t;                                    /* in RAM; in flash it is packed (bank_pack) */
typedef char bank_all[NPIECES == NBANK * BANK_N && NBANK == 2 ? 1 : -1];
static const uint8_t BANK_OBJ[NBANK] = {OBJ_PROJ, OBJ_PROJ2};   /* pieces 1 to 10 (and the player's three); 11 to 20 */
static bank_t bank[NBANK];
static int16_t glob_disk[4];                 /* the player's own as they are in flash */
static uint8_t pending, pending_glob;        /* bit b: bank b's pieces; the player's three (theme, Tune, MIDI out) */
#define SLOT(i) bank[(i) / BANK_N].slot[(i) % BANK_N]
#define SAVED(i) (bank[(i) / BANK_N].saved >> ((i) % BANK_N) & 1u)
#define SAVED_BIT(i) ((uint16_t)(1u << ((i) % BANK_N)))

#define OLD_KIT_MAGIC 0x31505948u            /* "HYP1": the kit before the bank (its theme carried over) */
typedef struct {
    uint32_t magic, format;
    uint16_t pats[EN_NPAT][EN_NLANE];
    int16_t lanes[3 * EN_NLANE];
    uint8_t theme, rsv[15];
} old_kit_t;
#define OLD_KIT_THEME (8 + 2 * EN_NPAT * EN_NLANE + 2 * 3 * EN_NLANE)   /* its theme's byte */

const char *piece_name(int i) { return en_piece_name(i); }

static void recipe(int i, slot_t *s)
{
    en_piece(i, s->par, &s->pool);
    en_piece_pats(i, s->pats);
    memset(s->soft, 0, sizeof s->soft);
}

static int16_t clamp_par(int p, int v)
{
    const en_param_t *pi = en_param_info(p);
    return (int16_t)(v < pi->lo ? pi->lo : v > pi->hi ? pi->hi : v);
}

static int pool_ok(uint32_t p)               /* the root and at least two more notes */
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return (p & 1u) && !(p >> 12) && n >= 3;
}

static void take(int i)                      /* piece i's slot into play (its patterns too), the globals kept */
{
    const slot_t *s = &proj.slot[i];
    int p, l;
    for (p = 0; p < P_NPARAMS; p++)
        if (!en_par_global(p))
            proj.par[p] = s->par[p];
    proj.pool = s->pool;
    for (p = 0; p < EN_NPAT; p++)
        for (l = 0; l < EN_NLANE; l++)
            en_pats[p][l] = s->pats[p][l], en_soft[p][l] = s->soft[p][l];
}

static void keep(void)                       /* the piece playing, into its slot */
{
    slot_t *s = &proj.slot[proj.piece];
    int p, l;
    for (p = 0; p < P_NPARAMS; p++)
        s->par[p] = proj.par[p];
    s->pool = proj.pool;
    for (p = 0; p < EN_NPAT; p++)
        for (l = 0; l < EN_NLANE; l++)
            s->pats[p][l] = en_pats[p][l], s->soft[p][l] = en_soft[p][l];
}

static void bank_globals(void)
{
    bank[0].tune = proj.par[P_TUNE];
    bank[0].midi = proj.par[P_MIDI];
    bank[0].theme = proj.par[P_THEME];
    bank[0].midi_in = proj.par[P_MIDI_IN];
}

/* the bank from flash; a fresh one if there is none. Read field by field, so a bank written with fewer
 * settings (an older firmware's) still loads: the settings it lacks take their defaults. */
static uint8_t raw[PLAT_STORE_MAX];
static uint16_t rd16(const uint8_t *b) { return (uint16_t)(b[0] | b[1] << 8); }
static uint32_t rd32(const uint8_t *b) { return (uint32_t)rd16(b) | (uint32_t)rd16(b + 2) << 16; }
/* Flash format 2: a header of 24 bytes (magic, format, npar, saved, tune, midi, theme, midi in, the bytes a slot
 * has after its patterns, 0), then a bit for each setting (1: it is kept in two bytes, 0: in one), then the
 * slots, each: the settings, the scale, the patterns, the soft hits. Format 1 (two bytes a setting, no soft
 * hits) still loads. */
#define HDR1 20u
#define HDR2 24u
static int par_wide(int p)                   /* a setting that does not fit a byte */
{
    const en_param_t *pi = en_param_info(p);
    return pi->lo < 0 || pi->hi > 255;
}
static void wr16(uint8_t *b, uint32_t v) { b[0] = (uint8_t)v; b[1] = (uint8_t)(v >> 8); }
static uint32_t bank_pack(int b)             /* bank b into raw: its length (0: it does not fit) */
{
    const bank_t *k = &bank[b];
    const uint32_t nb = (P_NPARAMS + 7u) / 8u;
    uint8_t *q = raw + HDR2 + nb;
    int i, p, l;
    memset(raw, 0, HDR2 + nb);
    wr16(raw, BANK_MAGIC), wr16(raw + 2, BANK_MAGIC >> 16);
    wr16(raw + 4, BANK_FORMAT);
    wr16(raw + 8, P_NPARAMS);
    wr16(raw + 10, k->saved);
    wr16(raw + 12, (uint16_t)k->tune), wr16(raw + 14, (uint16_t)k->midi), wr16(raw + 16, (uint16_t)k->theme);
    wr16(raw + 18, (uint16_t)k->midi_in);
    wr16(raw + 20, 2u * EN_NPAT * EN_NLANE);
    for (p = 0; p < P_NPARAMS; p++)
        if (par_wide(p))
            raw[HDR2 + p / 8] |= (uint8_t)(1u << p % 8);
    for (i = 0; i < BANK_N; i++) {
        const slot_t *s = &k->slot[i];
        if ((uint32_t)(q - raw) + 2u * P_NPARAMS + 2u + 4u * EN_NPAT * EN_NLANE > sizeof raw)
            return 0;
        for (p = 0; p < P_NPARAMS; p++) {
            if (par_wide(p))
                wr16(q, (uint16_t)s->par[p]), q += 2;
            else
                *q++ = (uint8_t)s->par[p];
        }
        wr16(q, s->pool), q += 2;
        for (p = 0; p < EN_NPAT; p++)
            for (l = 0; l < EN_NLANE; l++)
                wr16(q, s->pats[p][l]), q += 2;
        for (p = 0; p < EN_NPAT; p++)
            for (l = 0; l < EN_NLANE; l++)
                wr16(q, s->soft[p][l]), q += 2;
    }
    return (uint32_t)(q - raw);
}
uint32_t project_bank_bytes(void) { return bank_pack(1); }   /* (the tests': what a bank takes in flash) */

static void bank_load(int b)
{
#define bank bank[b]
    int n, i, p, l, ok = 0;
    uint32_t npar, fmt, nb = 0, extra = 0;
    memset(&bank, 0, sizeof bank);
    n = plat_store_load(BANK_OBJ[b], raw, sizeof raw);
    npar = n >= (int)HDR1 ? rd16(raw + 8) : 0u;
    fmt = n >= (int)HDR1 ? rd32(raw + 4) : 0u;
    if (n >= (int)HDR1 && rd32(raw) == BANK_MAGIC && npar >= 1u && npar <= P_NPARAMS) {
        if (fmt == 1u)
            ok = (uint32_t)n >= HDR1 + BANK_N * (npar * 2u + 2u + 2u * EN_NPAT * EN_NLANE);
        else if (fmt == 2u && n >= (int)HDR2) {
            nb = (npar + 7u) / 8u;
            extra = rd16(raw + 20);
            ok = (uint32_t)n >= HDR2 + nb;   /* (each slot is checked as it is read) */
        }
    }
    if (ok) {
        const uint8_t *q = raw + (fmt == 1u ? HDR1 : HDR2 + nb), *end = raw + n;
        bank.saved = rd16(raw + 10);
        bank.tune = (int16_t)rd16(raw + 12);
        bank.midi = (int16_t)rd16(raw + 14);
        bank.theme = (int16_t)rd16(raw + 16);
        bank.midi_in = fmt == 1u ? en_param_info(P_MIDI_IN)->def : (int16_t)rd16(raw + 18);
        for (i = 0; i < BANK_N; i++) {
            slot_t *s = &bank.slot[i];
            int bad = 0;
            for (p = 0; p < P_NPARAMS; p++) {
                int v = en_param_info(p)->def;
                if ((uint32_t)p < npar) {
                    const int wide = fmt == 1u || (raw[HDR2 + p / 8] >> p % 8 & 1u);
                    if (q + (wide ? 2 : 1) > end) {
                        bad = 1;
                        break;
                    }
                    v = wide ? (int16_t)rd16(q) : *q;
                    q += wide ? 2 : 1;
                }
                bad |= (bank.saved >> i & 1u) && v != clamp_par(p, v);
                s->par[p] = (int16_t)v;
            }
            if (bad || q + 2 + 2 * EN_NPAT * EN_NLANE + (int)extra > end) {
                bank.saved &= (uint16_t)~((1u << BANK_N) - (1u << i));   /* cut short: this one and the rest are not saved */
                break;
            }
            en_style_sounds(s->par);         /* stored with a style (before 1.0.27): its sounds and kit */
            s->pool = rd16(q);
            q += 2;
            for (p = 0; p < EN_NPAT; p++)
                for (l = 0; l < EN_NLANE; l++)
                    s->pats[p][l] = rd16(q), q += 2;
            if (extra >= 2u * EN_NPAT * EN_NLANE)
                for (p = 0; p < EN_NPAT; p++)
                    for (l = 0; l < EN_NLANE; l++)
                        s->soft[p][l] = rd16(q + 2 * (p * EN_NLANE + l));
            q += extra;
            if (!pool_ok(s->pool))
                bank.saved &= (uint16_t)~(1u << i);   /* out of range: not saved */
            if (!(bank.saved >> i & 1u))
                memset(s, 0, sizeof *s);
        }
    } else {
        int16_t theme = en_param_info(P_THEME)->def;
        if (b == 0 && n >= (int)sizeof(old_kit_t) && rd32(raw) == OLD_KIT_MAGIC)
            theme = clamp_par(P_THEME, raw[OLD_KIT_THEME]);
        bank.tune = en_param_info(P_TUNE)->def;
        bank.midi = en_param_info(P_MIDI)->def;
        bank.theme = theme;
        bank.midi_in = en_param_info(P_MIDI_IN)->def;
    }
    bank.magic = BANK_MAGIC;
    bank.format = BANK_FORMAT;
    bank.npar = P_NPARAMS;
    if (b == 0)
        glob_disk[0] = bank.tune, glob_disk[1] = bank.midi, glob_disk[2] = bank.theme, glob_disk[3] = bank.midi_in;
#undef bank
}

/* power-on: each piece as saved, or its recipe; a piece at random. One never saved is nudged: the
 * levels and the sound a few points either way, the tempo a little (the key, the mode and the switches
 * stay). A saved one starts as it was saved. Seed 0 (the tests'): the first piece, exact. */
void project_start(uint32_t seed)
{
    static const uint8_t NUDGE[] = {P_PAD, P_ACID, P_BASS, P_PULSE, P_NOISE, P_EVOLVE, P_DRIFT, P_MOTION, P_BRIGHT,
                                    P_DETUNE, P_NZ_TONE, P_DR_CUT, P_DR_RES, P_DE_AMT, P_DL_DEPTH, P_AC_CUT, P_AC_RES,
                                    P_AC_ENV, P_AC_DEC, P_AC_DENS, P_AC_MUT, P_ECHO, P_REVERB, P_SIZE, P_DRIVE};
    uint32_t r = seed, i;
    memset(&proj, 0, sizeof proj);
    for (i = 0; i < NBANK; i++)
        bank_load((int)i);
    for (i = 0; i < NPIECES; i++) {
        if (SAVED(i))
            proj.slot[i] = SLOT(i);
        else
            recipe((int)i, &proj.slot[i]);
    }
    for (i = 0; i < P_NPARAMS; i++)
        proj.par[i] = en_param_info((int)i)->def;
    proj.par[P_TUNE] = clamp_par(P_TUNE, bank[0].tune);
    proj.par[P_MIDI] = clamp_par(P_MIDI, bank[0].midi);
    proj.par[P_THEME] = clamp_par(P_THEME, bank[0].theme);
    proj.par[P_MIDI_IN] = clamp_par(P_MIDI_IN, bank[0].midi_in);
    proj.leds = 1;
#define NEXT() (r ^= r << 13, r ^= r >> 17, r ^= r << 5, r)
    proj.piece = seed ? (uint8_t)(NEXT() % NPIECES) : 0u;
    take(proj.piece);
    if (seed && !SAVED(proj.piece)) {
        for (i = 0; i < sizeof NUDGE; i++) {
            int p = NUDGE[i], v = proj.par[p];
            if (v == 0 && p <= P_NOISE)
                continue;                    /* a layer the piece leaves out stays out */
            proj.par[p] = clamp_par(p, v + (int)(NEXT() % 17u) - 8);
        }
        proj.par[P_TEMPO] = clamp_par(P_TEMPO, proj.par[P_TEMPO] + (int)(NEXT() % 7u) - 3);
        keep();
    }
#undef NEXT
    if (seed)
        en_seed(seed ^ seed >> 16);
}

void project_apply(void)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, proj.par[i]);
    en_pool(proj.pool);
}

void project_piece(int i)
{
    keep();
    proj.piece = (uint8_t)((i % NPIECES + NPIECES) % NPIECES);
    take(proj.piece);
}

void project_piece_save(void)
{
    keep();
    SLOT(proj.piece) = proj.slot[proj.piece];
    bank[proj.piece / BANK_N].saved |= SAVED_BIT(proj.piece);
    bank_globals();
    proj.edited &= ~(1u << proj.piece);
    pending |= (uint8_t)(1u << proj.piece / BANK_N);
    if (bank[0].tune != glob_disk[0] || bank[0].midi != glob_disk[1] || bank[0].theme != glob_disk[2] || bank[0].midi_in != glob_disk[3])
        pending |= 1u;                       /* the player's own go with a stored piece, as ever */
}

void project_piece_factory(void)
{
    recipe(proj.piece, &proj.slot[proj.piece]);
    take(proj.piece);
    if (SAVED(proj.piece)) {
        bank[proj.piece / BANK_N].saved &= (uint16_t)~SAVED_BIT(proj.piece);
        memset(&SLOT(proj.piece), 0, sizeof(slot_t));
        pending |= (uint8_t)(1u << proj.piece / BANK_N);
    }
    proj.edited &= ~(1u << proj.piece);
}

void project_globals(void)
{
    bank_globals();
    pending_glob = 1;
}

int project_saved(int i) { return (unsigned)i < NPIECES && SAVED(i); }
int project_pending(void) { return pending || pending_glob; }
int project_pending_globals(void) { return pending_glob; }

int project_flush(void)
{
    int b;
    uint32_t n;
    if (!pending && !pending_glob)
        return 0;
    if (pending_glob)
        pending |= 1u;
    pending_glob = 0;
    for (b = 0; b < NBANK; b++) {
        if (!(pending >> b & 1u))
            continue;
        n = bank_pack(b);
        if (!n || plat_store_save(BANK_OBJ[b], raw, n) != 0)
            return -1;
        pending &= (uint8_t)~(1u << b);
        if (b == 0)
            glob_disk[0] = bank[0].tune, glob_disk[1] = bank[0].midi, glob_disk[2] = bank[0].theme, glob_disk[3] = bank[0].midi_in;
    }
    return 0;
}

/* the player's three alone, into flash as it is (a piece stored but not yet written stays waiting):
 * the music plays from power-on, so these are written without waiting for it to stop */
int project_flush_globals(void)
{
    int n;
    if (!pending_glob)
        return 0;
    n = plat_store_load(OBJ_PROJ, raw, sizeof raw);
    if (n >= (int)HDR2 && rd32(raw) == BANK_MAGIC && rd32(raw + 4) == BANK_FORMAT) {   /* as it is there, these alone changed */
        wr16(raw + 12, (uint16_t)bank[0].tune), wr16(raw + 14, (uint16_t)bank[0].midi);
        wr16(raw + 16, (uint16_t)bank[0].theme), wr16(raw + 18, (uint16_t)bank[0].midi_in);
        if (plat_store_save(OBJ_PROJ, raw, (uint32_t)n) != 0)
            return -1;
    } else {                                 /* none there yet, or an older one: the bank whole */
        uint32_t m = bank_pack(0);
        if (!m || plat_store_save(OBJ_PROJ, raw, m) != 0)
            return -1;
        pending &= (uint8_t)~1u;
    }
    glob_disk[0] = bank[0].tune, glob_disk[1] = bank[0].midi, glob_disk[2] = bank[0].theme, glob_disk[3] = bank[0].midi_in;
    pending_glob = 0;
    return 0;
}
