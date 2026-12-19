#include "dsp.h"

#include <string.h>

#define TAU 6.283185307f

const uint32_t dsp_hz = 16000U;

void dspinit(Dsp* dsp) {
    float t;
    float rc;
    memset(dsp, 0, sizeof(*dsp));
    dsp->on = true;

    t = 1.0f / dsp_hz;
    rc = 1.0f / (TAU * 150U);
    dsp->ha = rc / (rc + t);
    rc = 1.0f / (TAU * 3600U);
    dsp->la = t / (rc + t);
}

void dsprst(Dsp* dsp) {
    dsp->x1 = 0.0f;
    dsp->x2 = 0.0f;
    dsp->h1 = 0.0f;
    dsp->h2 = 0.0f;
    dsp->l1 = 0.0f;
    dsp->l2 = 0.0f;
    dsp->comp = 0.0f;
    dsp->px = 0.0f;
    dsp->was = dsp->on;
}

bool dspon(const Dsp* dsp) {
    return dsp && dsp->on;
}

bool dsptoggle(Dsp* dsp) {
    if(!dsp) return false;
    dsp->on = !dsp->on;
    return dsp->on;
}

float comphard(Dsp* d, float x) {
    float a = x < 0.0f ? -x : x;
    float want;
    float g;

    if(a > d->comp)
        d->comp += (a - d->comp) * 0.041f;
    else
        d->comp += (a - d->comp) * 0.0004f;

    // Soft noise gate below 160 (~-46 dBFS) so silent pauses stay clean
    if(d->comp < 160.0f) {
        return x * (d->comp / 160.0f);
    }
    if(d->comp <= 8000.0f) return x * 1.45f;
    want = 8000.0f + (d->comp - 8000.0f) / 4.0f;
    g = want / d->comp;

    return x * g * 1.45f;
}

int16_t dspsample(Dsp* dsp, int16_t s) {
    float in;
    float pre;
    int32_t out;
    if(!dsp) return s;
    if(dsp->on != dsp->was) dsprst(dsp);
    if(!dsp->on) return s;

    in = s;
    // Two high-pass stages (250 Hz) to remove sub-bass mud.
    dsp->h1 = dsp->ha * (dsp->h1 + in - dsp->x1);
    dsp->x1 = in;
    dsp->h2 = dsp->ha * (dsp->h2 + dsp->h1 - dsp->x2);
    dsp->x2 = dsp->h1;
    // Gentle FM pre-emphasis to restore treble dimmed by receiver de-emphasis.
    pre = (dsp->h2 - 0.55f * dsp->px) * 1.4f;
    dsp->px = dsp->h2;
    // Two low-pass stages (3400 Hz).
    dsp->l1 += dsp->la * (pre - dsp->l1);
    dsp->l2 += dsp->la * (dsp->l1 - dsp->l2);
    out = (int32_t)comphard(dsp, dsp->l2);
    if(out > 30000) out = 30000;
    if(out < -30000) out = -30000;
    return (int16_t)out;
}
