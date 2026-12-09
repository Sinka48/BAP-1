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
#define BANK_FORMAT 1u
#define BANK_N 10                           /* pieces to a bank: what one flash object holds */
#define NBANK (NPIECES / BANK_N)
typedef struct {
    uint32_t magic, format;
    uint16_t npar, saved;                    /* P_NPARAMS when written; bit i: piece i saved */
    int16_t tune, midi, theme, rsv0;
    slot_t slot[BANK_N];
    uint8_t rsv[16];
} bank_t;
typedef char bank_fits[sizeof(bank_t) <= PLAT_STORE_MAX ? 1 : -1];
typedef char bank_all[NPIECES == NBANK * BANK_N && NBANK == 2 ? 1 : -1];
static const uint8_t BANK_OBJ[NBANK] = {OBJ_PROJ, OBJ_PROJ2};   /* pieces 1 to 10 (and the player's three); 11 to 20 */
static bank_t bank[NBANK];
static bank_t disk[NBANK];                   /* the banks as they are in flash */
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
            en_pats[p][l] = s->pats[p][l];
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
            s->pats[p][l] = en_pats[p][l];
}

static void bank_globals(void)
{
    bank[0].tune = proj.par[P_TUNE];
    bank[0].midi = proj.par[P_MIDI];
    bank[0].theme = proj.par[P_THEME];
}

/* the bank from flash; a fresh one if there is none. Read field by field, so a bank written with fewer
 * settings (an older firmware's) still loads: the settings it lacks take their defaults. */
static uint8_t raw[PLAT_STORE_MAX];
static uint16_t rd16(const uint8_t *b) { return (uint16_t)(b[0] | b[1] << 8); }
static uint32_t rd32(const uint8_t *b) { return (uint32_t)rd16(b) | (uint32_t)rd16(b + 2) << 16; }
static void bank_load(int b)
{
#define bank bank[b]
    const uint32_t HDR = 20u;
    int n, i, p, l;
    uint32_t npar, stride;
    memset(&bank, 0, sizeof bank);
    n = plat_store_load(BANK_OBJ[b], raw, sizeof raw);
    npar = n >= (int)HDR ? rd16(raw + 8) : 0u;
    stride = npar * 2u + 2u + 2u * EN_NPAT * EN_NLANE;
    if (n >= (int)HDR && rd32(raw) == BANK_MAGIC && rd32(raw + 4) == BANK_FORMAT && npar >= 1u && npar <= P_NPARAMS &&
        (uint32_t)n >= HDR + BANK_N * stride) {
        bank.saved = rd16(raw + 10);
        bank.tune = (int16_t)rd16(raw + 12);
        bank.midi = (int16_t)rd16(raw + 14);
        bank.theme = (int16_t)rd16(raw + 16);
        for (i = 0; i < BANK_N; i++) {
            const uint8_t *q = raw + HDR + (uint32_t)i * stride;
            slot_t *s = &bank.slot[i];
            int bad = 0;
            if (!(bank.saved >> i & 1u))
                continue;
            for (p = 0; p < P_NPARAMS; p++) {
                int v = (uint32_t)p < npar ? (int16_t)rd16(q + 2 * p) : en_param_info(p)->def;
                bad |= v != clamp_par(p, v);
                s->par[p] = (int16_t)v;
            }
            en_style_sounds(s->par);         /* stored with a style (before 1.0.27): its sounds and kit */
            q += 2u * npar;
            s->pool = rd16(q);
            q += 2;
            for (p = 0; p < EN_NPAT; p++)
                for (l = 0; l < EN_NLANE; l++)
                    s->pats[p][l] = rd16(q + 2 * (p * EN_NLANE + l));
            if (bad || !pool_ok(s->pool))
                bank.saved &= (uint16_t)~(1u << i);   /* out of range: not saved */
        }
    } else {
        int16_t theme = en_param_info(P_THEME)->def;
        if (b == 0 && n >= (int)sizeof(old_kit_t) && rd32(raw) == OLD_KIT_MAGIC)
            theme = clamp_par(P_THEME, raw[OLD_KIT_THEME]);
        bank.tune = en_param_info(P_TUNE)->def;
        bank.midi = en_param_info(P_MIDI)->def;
        bank.theme = theme;
    }
    bank.magic = BANK_MAGIC;
    bank.format = BANK_FORMAT;
    bank.npar = P_NPARAMS;
    disk[b] = bank;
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
    if (bank[0].tune != disk[0].tune || bank[0].midi != disk[0].midi || bank[0].theme != disk[0].theme)
        pending |= 1u;                       /* the player's three go with a stored piece, as ever */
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
    if (!pending && !pending_glob)
        return 0;
    if (pending_glob)
        pending |= 1u;
    pending_glob = 0;
    for (b = 0; b < NBANK; b++) {
        if (!(pending >> b & 1u))
            continue;
        if (plat_store_save(BANK_OBJ[b], &bank[b], sizeof bank[b]) != 0)
            return -1;
        disk[b] = bank[b];
        pending &= (uint8_t)~(1u << b);
    }
    return 0;
}

/* the player's three alone, into flash as it is (a piece stored but not yet written stays waiting):
 * the music plays from power-on, so these are written without waiting for it to stop */
int project_flush_globals(void)
{
    if (!pending_glob)
        return 0;
    disk[0].tune = bank[0].tune;
    disk[0].midi = bank[0].midi;
    disk[0].theme = bank[0].theme;
    if (plat_store_save(OBJ_PROJ, &disk[0], sizeof disk[0]) != 0)
        return -1;
    pending_glob = 0;
    return 0;
}
