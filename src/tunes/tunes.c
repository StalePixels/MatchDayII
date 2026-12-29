/* The sounds of the 128K version, from the data in the player's file.
 *
 * A sound is a row of bytes for one voice. Its first byte is what to add to
 * each note, and to the volume. Then comes an instrument, then notes: bits 3
 * to 7 the note, bits 0 to 2 its length. 0xFF ends it, 0xFF and 0 plays it
 * again, and 0xFF with something else brings another instrument. */
#include "tunes.h"

#define AT(a)       (tune_data + ((a) - TUNE_BASE))
#define PERIODS     AT(0xC02A)          /* an octave and one note, in words */
#define WAVERS      AT(0xC53D)
#define LENGTHS     AT(0xC540)
#define NOISES      AT(0xC548)
#define SOUNDS      AT(0xC550)
#define SHAPES      AT(0xC560)
#define LISTS       AT(0xC590)
#define SONGS       AT(0xC596)

#define V_DOWN      0x01                /* a glide goes to a lower period */
#define V_NEW       0x02
#define V_AGAIN     0x04                /* the second time at the end of a shape */
#define V_NOISE     0x08
#define V_THERE     0x10                /* the glide is over */
#define V_REST      0x20
#define V_GLIDE     0x40
#define V_WAVER     0x80

typedef struct {
    uint8_t flags;
    const uint8_t *shape;
    uint8_t at, wait, rate;             /* in the shape */
    uint16_t to, period;
    uint8_t base, loud;
    int8_t waver;
    uint8_t length;
    uint8_t sway;
    int8_t swing;
    uint8_t pattern;
    int16_t slide;
    const uint8_t *start, *next;
} voice_t;

uint8_t tune_data[TUNE_BYTES];
uint8_t ay_reg[11];
uint8_t tune_on = 1;
static uint8_t idle = 7;                /* a bit for each voice */
static uint8_t playing[3] = { 0xFF, 0xFF, 0xFF };
static voice_t voices[3];
static struct {
    uint8_t flags;
    const uint8_t *shape;
    uint8_t at, wait, rate, base, value;
} hiss;

static uint16_t word(const uint8_t *p)
{
    return p[0] | (uint16_t)p[1] << 8;
}

static const uint8_t *shape_of(uint8_t n)
{
    const uint8_t *p = SHAPES + n;

    return p + *p;
}

/* The next step of a shape. Returns 0 at its end. */
static uint8_t shape_step(uint8_t *flags, const uint8_t *shape, uint8_t *at, uint8_t *wait, uint8_t rate)
{
    uint8_t b = shape[*at];

    if (b & 0x80) {
        *wait = 0;
        return 0;
    }
    if (!(b & 0x40))
        ++*at;
    else if (*flags & V_AGAIN) {
        *flags &= ~V_AGAIN;
        *at = 0;
    } else
        *flags |= V_AGAIN;
    *wait = rate;
    return rate;
}

static void hiss_step(void)
{
    const uint8_t *p = hiss.shape + hiss.at;
    uint8_t v;

    if (!shape_step(&hiss.flags, hiss.shape, &hiss.at, &hiss.wait, hiss.rate) && hiss.at)
        return;
    v = *p & 0x0F;
    hiss.value = hiss.base + (hiss.flags & 0x80 ? -v : v);
}

/* An instrument at p. Returns the last byte that it has. */
static const uint8_t *instrument(voice_t *v, const uint8_t *p, uint8_t first)
{
    uint8_t b = *p, n, hi, lo, a, c, k;

    v->flags &= V_NEW;
    if (b & 0x40)
        v->flags |= V_GLIDE;
    n = (b >> 4) & 3;
    if (n) {
        b = WAVERS[n - 1];
        hi = b >> 4;
        lo = b & 0x0F;
        v->waver = lo;
        a = 0;
        if (hi != lo) {
            c = hi < lo;
            if (c) {
                k = hi;
                hi = lo;
                lo = k;
                a = 0x80;
            }
            for (;;) {
                k = lo & 1;
                lo = lo >> 1 | (c ? 0x80 : 0);
                if (k)
                    break;
                c = hi & 1;
                hi = hi >> 1 | hi << 7;
            }
            a |= hi;
        }
        v->pattern = a;
        v->flags |= V_WAVER;
    }
    b = SOUNDS[*p & 0x0F];
    v->rate = v->wait = b >> 4;
    v->shape = shape_of(b & 0x0F);
    if (!(*p & 0x80))
        return p;
    b = *++p;
    if (first) {
        v->flags |= V_NOISE;
        hiss.flags = (b & 0x80 ? 1 : 0) | (b & 0x40 ? 0x80 : 0);
        b = (b & 0x0F) << 1;
        hiss.wait = hiss.rate = NOISES[b] >> 4;
        hiss.shape = shape_of(NOISES[b] & 0x0F);
        hiss.base = NOISES[b + 1];
        hiss.value = hiss.base + *hiss.shape;
        hiss.at = 0;
    }
    return p;
}

static void note(voice_t *v, uint8_t n)
{
    uint8_t octave = 0, l, k;
    uint16_t period, below;
    int16_t d;

    v->flags &= ~V_REST;
    for (n += v->base; n >= 12; n -= 12)
        ++octave;
    period = word(PERIODS + (n << 1)) >> octave;
    below = word(PERIODS + (n << 1) + 2) >> octave;
    if ((v->flags & (V_GLIDE | V_NEW)) == V_GLIDE)
        v->to = period;
    else
        v->period = period;
    if (v->flags & V_WAVER) {
        l = (uint8_t)(period - below) >> 2;
        k = v->pattern;
        if (k & 0x80) {
            while (!(k & 1)) {
                k >>= 1;
                l >>= 1;
            }
        } else if (k)
            while (!(k & 1)) {
                k >>= 1;
                l <<= 1;
            }
        v->sway = l;
        v->swing = 0;
    }
    if (v->flags & V_GLIDE) {
        if (v->flags & V_NEW)
            v->flags |= V_THERE;
        else {
            d = v->to - v->period;
            v->flags = (v->flags & ~(V_DOWN | V_THERE)) | (v->to < v->period ? V_DOWN : 0);
            for (k = v->length; k > 1; k >>= 1)
                d >>= 1;
            v->slide = d;
        }
    }
    v->at = 0;
    v->wait = v->rate;
}

static void next_note(voice_t *v, uint8_t n)
{
    const uint8_t *p = v->next;
    uint8_t b;

    if (v->flags & V_NEW) {
        p = v->start;
        v->base = *p >> 2;
        v->loud = *p & 3;
        p = instrument(v, p + 1, n == 0) + 1;
    }
    for (;;) {
        v->flags &= ~V_THERE;
        if (*p != 0xFF)
            break;
        ++p;
        if (*p == 0xFF) {
            playing[n] = 0xFF;
            idle |= 1 << n;
            return;
        }
        if (!*p)
            p = v->start + 1;
        p = instrument(v, p, n == 0) + 1;
    }
    b = *p;
    v->length = LENGTHS[b & 7];
    if (b >> 3)
        note(v, b >> 3);
    else
        v->flags |= V_REST;
    v->flags &= ~V_NEW;
    v->next = p + 1;
}

static void voice_step(voice_t *v, uint8_t n)
{
    int8_t w;

    if (v->flags & V_NEW) {
        next_note(v, n);
        return;
    }
    if (!--v->length) {
        next_note(v, n);
        if (v->flags & V_NOISE) {
            hiss.at = 0;
            hiss_step();
        }
        return;
    }
    if (!--v->wait)
        shape_step(&v->flags, v->shape, &v->at, &v->wait, v->rate);
    if (v->flags & V_WAVER) {
        w = v->waver;
        v->swing += w < 0 ? -1 : 1;
        if (v->swing == w)
            v->waver = -w;
        v->period += w < 0 ? v->sway : -v->sway;
    }
    if ((v->flags & (V_GLIDE | V_THERE)) == V_GLIDE) {
        v->period += v->slide;
        if ((v->period < v->to) == (v->flags & V_DOWN)) {
            v->flags |= V_THERE;
            v->swing = 0;
            v->period = v->to;
        }
    }
    if ((v->flags & V_NOISE) && !--hiss.wait)
        hiss_step();
}

void tune_step(void)
{
    uint8_t n, m, a;
    voice_t *v;

    if (!tune_on)
        return;
    for (n = 0, m = 1, v = voices; n < 3; ++n, m <<= 1, ++v)
        if (!(idle & m))
            voice_step(v, n);
    ay_reg[7] = 0xFF;
    for (n = 0, m = 1, v = voices; n < 3; ++n, m <<= 1, ++v) {
        if ((idle & m) || (v->flags & V_REST))
            continue;
        ay_reg[n << 1] = v->period;
        ay_reg[(n << 1) + 1] = v->period >> 8;
        a = v->shape[v->at] & 0x0F;
        if (a) {
            a += v->loud;
            if (a > 15)
                a = 15;
        }
        ay_reg[8 + n] = a;
        ay_reg[7] &= ~m;
    }
    if ((voices[0].flags & (V_NOISE | V_REST)) == V_NOISE && !(idle & 1)) {
        ay_reg[6] = hiss.value;
        ay_reg[7] = (ay_reg[7] | (hiss.flags & 1)) & 0xF7;
    }
}

void tune_ask(uint8_t n)
{
    uint8_t c = n & 0x3F, i;
    const uint8_t *p;

    if (c == 0x3F)
        c = 0xFF;
    n >>= 6;
    if (n == 3) {
        p = SONGS + c * 6;
        for (i = 3; i; ) {
            --i;
            voices[i].start = AT(word(p));
            voices[i].flags |= V_NEW;
            playing[i] = 0x80;
            p += 2;
        }
        idle = 0;
        return;
    }
    if (playing[n] == c || playing[n] == 0x80)
        return;
    playing[n] = c;
    if (c == 0xFF) {
        idle |= 1 << n;
        return;
    }
    p = AT(word(LISTS + (n << 1)));
    voices[n].start = AT(word(p + (c << 1)));
    voices[n].flags |= V_NEW;
    idle &= ~(1 << n);
}

void tune_silence(void)
{
    uint8_t i;

    idle = 7;
    for (i = 0; i < 3; ++i) {
        playing[i] = 0xFF;
        ay_reg[8 + i] = 0;
    }
    ay_reg[7] = 0xFF;
}
