#ifndef FENCE_DEMOS_H
#define FENCE_DEMOS_H

#include <math.h>
#include <stdint.h>
#include <string.h>

static uint32_t fd_now_ms = 0;

// ============================================================================
// 1: Pacifica (slot 009)
// Source:  FastLED official example Pacifica.ino
//          https://github.com/FastLED/FastLED/blob/master/examples/Pacifica/Pacifica.ino
// Authors: Mark Kriegsman, Mary Corey March, Jason Coon (2019); 2D row-shift adaptation here
// License: MIT License (FastLED)
// ============================================================================
static const CRGBPalette16 fd_pacifica_p1 = {
    0x000507, 0x000409, 0x00030B, 0x00030D, 0x000210, 0x000212, 0x000114, 0x000117,
    0x000019, 0x00001C, 0x000026, 0x000031, 0x00003B, 0x000046, 0x14554B, 0x28AA50
};
static const CRGBPalette16 fd_pacifica_p2 = {
    0x000507, 0x000409, 0x00030B, 0x00030D, 0x000210, 0x000212, 0x000114, 0x000117,
    0x000019, 0x00001C, 0x000026, 0x000031, 0x00003B, 0x000046, 0x0C5F52, 0x19BE5F
};
static const CRGBPalette16 fd_pacifica_p3 = {
    0x000208, 0x00030E, 0x000514, 0x00061A, 0x000820, 0x000927, 0x000B2D, 0x000C33,
    0x000E39, 0x001040, 0x001450, 0x001860, 0x001C70, 0x002080, 0x1040BF, 0x2060FF
};

static uint16_t fd_pac_sCI1 = 0, fd_pac_sCI2 = 0, fd_pac_sCI3 = 0, fd_pac_sCI4 = 0;

static void fd_pacifica_layer(const CRGBPalette16 &p, uint16_t cistart, uint16_t wavescale, uint8_t bri, uint16_t ioff) {
    uint16_t ci = cistart;
    uint16_t waveangle = ioff;
    uint16_t wavescale_half = (wavescale >> 1) + 20;
    for (uint16_t x = 0; x < mw; x++) {
        waveangle += 250;
        uint16_t s16 = sin16(waveangle) + 32768;
        uint16_t cs = scale16(s16, wavescale_half) + wavescale_half;
        ci += cs;
        uint16_t sindex16 = sin16(ci) + 32768;
        uint8_t sindex8 = scale16(sindex16, 240);
        for (uint16_t y = 0; y < mh; y++) {
            uint8_t idx = (uint8_t)(sindex8 + y * 5);
            CRGB c = ColorFromPalette(p, idx, bri, LINEARBLEND);
            matrixleds[matrix->XY(x, y)] += c;
        }
    }
}

static void fd_pat_pacifica(uint32_t dt) {
    uint16_t speedfactor1 = beatsin16(3, 179, 269);
    uint16_t speedfactor2 = beatsin16(4, 179, 269);
    uint32_t deltams1 = (dt * speedfactor1) / 256;
    uint32_t deltams2 = (dt * speedfactor2) / 256;
    uint32_t deltams21 = (deltams1 + deltams2) / 2;

    fd_pac_sCI1 += (uint16_t)(deltams1 * beatsin88(1011, 10, 13));
    fd_pac_sCI2 -= (uint16_t)(deltams21 * beatsin88(777, 8, 11));
    fd_pac_sCI3 -= (uint16_t)(deltams1 * beatsin88(501, 5, 7));
    fd_pac_sCI4 -= (uint16_t)(deltams2 * beatsin88(257, 4, 6));

    CRGB bg(2, 6, 10);
    for (uint32_t i = 0; i < (uint32_t)mw * mh; i++) matrixleds[i] = bg;

    uint16_t basethreshold = beatsin88(9, 55, 65);
    uint8_t wave = beat8(7);

    fd_pacifica_layer(fd_pacifica_p1, fd_pac_sCI1, beatsin16(3, 11 * 256, 14 * 256), beatsin8(10, 70, 130), 0 - beat16(301));
    fd_pacifica_layer(fd_pacifica_p2, fd_pac_sCI2, beatsin16(4,  6 * 256,  9 * 256), beatsin8(17, 40,  80), beat16(401));
    fd_pacifica_layer(fd_pacifica_p3, fd_pac_sCI3, 6 * 256, beatsin8(9, 10, 38), 0 - beat16(503));
    fd_pacifica_layer(fd_pacifica_p3, fd_pac_sCI4, 5 * 256, beatsin8(8, 10, 28), beat16(601));

    // Whitecaps + deepen colors
    for (uint16_t x = 0; x < mw; x++) {
        uint8_t threshold = scale8(sin8(wave), 20) + basethreshold;
        wave += 7;
        for (uint16_t y = 0; y < mh; y++) {
            CRGB &px = matrixleds[matrix->XY(x, y)];
            uint8_t l = px.getAverageLight();
            if (l > threshold) {
                uint8_t overage = l - threshold;
                uint8_t overage2 = qadd8(overage, overage);
                px += CRGB(overage, overage2, qadd8(overage2, overage2));
            }
            px.blue  = scale8(px.blue,  145);
            px.green = scale8(px.green, 200);
            px |= CRGB(2, 5, 7);
        }
    }
}

// ============================================================================
// 2: Horizontal DNA Double Helix (slot 010)
// Source:  Clean-room implementation for 350x12 (inspired by classic LED matrix
//          DNA helix effects such as WLED 2D DNA)
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static void fd_pat_dna() {
    fadeToBlackBy(matrixleds, (uint32_t)mw * mh, 80);
    float t = (float)fd_now_ms * 0.0022f;
    float mid = ((float)mh - 1.0f) * 0.5f;
    float amp = ((float)mh - 2.0f) * 0.45f;
    const float freq = 0.16f;

    for (uint16_t x = 0; x < mw; x++) {
        float ph = (float)x * freq - t;
        float s = sinf(ph);
        float c = cosf(ph);
        float y1 = mid + amp * s;
        float y2 = mid - amp * s;
        uint8_t hue1 = (uint8_t)((x * 2 + (fd_now_ms >> 5)) & 0xFF);
        uint8_t hue2 = (uint8_t)(hue1 + 128);

        float world_x = (float)x - t / freq;
        float rung_mod = fmodf(world_x, 8.0f);
        if (rung_mod < 0.0f) rung_mod += 8.0f;
        if (rung_mod < 1.2f) {
            int iy1 = (int)roundf(y1);
            int iy2 = (int)roundf(y2);
            int lo = (iy1 < iy2) ? iy1 : iy2;
            int hi = (iy1 < iy2) ? iy2 : iy1;
            int mid_y = (lo + hi) / 2;
            uint8_t r_hue_a = (((int)floorf(world_x / 8.0f)) & 1) ? 32 : 96;
            uint8_t r_hue_b = (uint8_t)(r_hue_a + 128);
            for (int y = lo; y <= hi; y++) {
                if (y >= 0 && y < (int)mh) {
                    matrixleds[matrix->XY(x, (uint16_t)y)] = CHSV((y <= mid_y) ? r_hue_a : r_hue_b, 230, 140);
                }
            }
        }

        uint8_t b1 = (uint8_t)(155.0f + 100.0f * c);
        uint8_t b2 = (uint8_t)(155.0f - 100.0f * c);
        auto plot_aa = [&](float yf, uint8_t hue, uint8_t bri) {
            int y0 = (int)floorf(yf);
            float frac = yf - (float)y0;
            if (y0 >= 0 && y0 < (int)mh) {
                uint8_t v = (uint8_t)(bri * (1.0f - frac * 0.7f));
                matrixleds[matrix->XY(x, (uint16_t)y0)] = CHSV(hue, 255, v);
            }
            if (y0 + 1 >= 0 && y0 + 1 < (int)mh) {
                uint8_t v = (uint8_t)(bri * (0.3f + frac * 0.7f));
                matrixleds[matrix->XY(x, (uint16_t)(y0 + 1))] = CHSV(hue, 255, v);
            }
        };
        if (c >= 0.0f) {
            plot_aa(y2, hue2, b2);
            plot_aa(y1, hue1, b1);
        } else {
            plot_aa(y1, hue1, b1);
            plot_aa(y2, hue2, b2);
        }
    }
}

// ============================================================================
// 3: Aurora Borealis Curtains (slot 011)
// Source:  Clean-room implementation using FastLED inoise16 (inspired by
//          classic Aurora Borealis LED curtain effects)
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static void fd_pat_aurora_curtains() {
    uint32_t t1 = fd_now_ms * 12;
    uint32_t t2 = fd_now_ms * 7;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t x = 0; x < mw; x++) {
        uint16_t n1 = inoise16((uint32_t)x * 1800 + t1, t2, 0);
        uint16_t n2 = inoise16((uint32_t)x * 3600 - t2, t1, 50000);
        float curtain = ((float)n1 * (1.0f / 65535.0f)) * 0.65f + ((float)n2 * (1.0f / 65535.0f)) * 0.35f;
        float peak_y = 0.25f + 0.50f * ((float)n1 * (1.0f / 65535.0f));
        float intensity = (curtain - 0.32f) * 2.2f;
        if (intensity < 0.0f) intensity = 0.0f;
        if (intensity > 1.0f) intensity = 1.0f;
        for (uint16_t y = 0; y < mh; y++) {
            float fy = (float)y * inv_h;
            float dy = fy - peak_y;
            float env = (dy < 0.0f) ? expf(-dy * dy * 10.0f) : expf(-dy * dy * 28.0f);
            float v = intensity * env;
            uint8_t hue = (uint8_t)(92.0f + (1.0f - fy) * 110.0f + ((float)n2 * (1.0f / 65535.0f)) * 20.0f);
            uint8_t bri = (uint8_t)(v * v * 255.0f);
            matrixleds[matrix->XY(x, y)] = CHSV(hue, 240, bri);
        }
    }
}

// ============================================================================
// 4: Meteor Race (slot 012)
// Source:  Clean-room multi-row implementation inspired by the classic FastLED
//          MeteorRain effect (Tweaking4All / Hans Luijten concept)
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static constexpr uint8_t FD_NUM_METEORS = 16;
struct FDMeteor {
    float x;
    float vx;
    uint16_t y;
    uint8_t hue;
};
static FDMeteor fd_meteors[FD_NUM_METEORS];

static void fd_meteor_spawn(uint8_t i, bool random_x) {
    bool right = (random8() & 1) != 0;
    fd_meteors[i].vx = (right ? 1.0f : -1.0f) * (0.06f + (float)random8(120) * 0.0012f);
    fd_meteors[i].x = random_x ? (float)random16(mw) : (right ? 0.0f : (float)(mw - 1));
    fd_meteors[i].y = (mh > 0) ? (i % mh) : 0;
    fd_meteors[i].hue = random8();
}

static void fd_pat_meteor_race(float delta_ms) {
    uint32_t total = (uint32_t)mw * mh;
    for (uint32_t i = 0; i < total; i++) {
        if (random8() > 60) matrixleds[i].fadeToBlackBy(36);
    }
    for (uint8_t i = 0; i < FD_NUM_METEORS; i++) {
        float prev_x = fd_meteors[i].x;
        fd_meteors[i].x += fd_meteors[i].vx * delta_ms;
        if (fd_meteors[i].x < 0.0f || fd_meteors[i].x >= (float)mw) {
            fd_meteor_spawn(i, false);
            continue;
        }
        int x0 = (int)floorf(prev_x);
        int x1 = (int)floorf(fd_meteors[i].x);
        int step = (x0 <= x1) ? 1 : -1;
        for (int x = x0; ; x += step) {
            if (x >= 0 && x < (int)mw && fd_meteors[i].y < mh) {
                matrixleds[matrix->XY((uint16_t)x, fd_meteors[i].y)] = CHSV(fd_meteors[i].hue, 220, 255);
            }
            if (x == x1) break;
        }
    }
}

// ============================================================================
// 5: Tron Light Cycles (slot 013)
// Source:  Clean-room implementation for 350x12 (inspired by classic Tron
//          Light Cycles / LED matrix trail-avoidance demos)
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static constexpr uint8_t FD_NUM_CYCLES = 6;
struct FDCycle {
    int16_t x, y;
    int8_t dx, dy;
    uint8_t hue;
    uint8_t turn_cd;
};
static FDCycle fd_cycles[FD_NUM_CYCLES];
static float fd_tron_accum = 0.0f;

static void fd_tron_init() {
    static const uint8_t hues[FD_NUM_CYCLES] = { 136, 20, 212, 96, 48, 168 };
    matrix->clear();
    for (uint8_t i = 0; i < FD_NUM_CYCLES; i++) {
        fd_cycles[i].x = (int16_t)((uint32_t)(i + 1) * mw / (FD_NUM_CYCLES + 1));
        fd_cycles[i].y = (mh > 2) ? (int16_t)(1 + (i * 2) % (mh - 2)) : 0;
        fd_cycles[i].dx = (i & 1) ? -1 : 1;
        fd_cycles[i].dy = 0;
        fd_cycles[i].hue = hues[i];
        fd_cycles[i].turn_cd = 6 + random8(14);
    }
}

static bool fd_tron_clear(int16_t nx, int16_t ny) {
    if (ny < 0 || ny >= (int16_t)mh) return false;
    if (nx < 0) nx += (int16_t)mw;
    if (nx >= (int16_t)mw) nx -= (int16_t)mw;
    CRGB c = matrixleds[matrix->XY((uint16_t)nx, (uint16_t)ny)];
    return (c.r + c.g + c.b) < 90;
}

static void fd_pat_tron(float delta_ms) {
    fd_tron_accum += delta_ms;
    if (fd_tron_accum < 28.0f) return;
    fd_tron_accum = 0.0f;
    fadeToBlackBy(matrixleds, (uint32_t)mw * mh, 14);

    for (uint8_t i = 0; i < FD_NUM_CYCLES; i++) {
        FDCycle &c = fd_cycles[i];
        int16_t nx = c.x + c.dx;
        int16_t ny = c.y + c.dy;
        bool want_turn = (c.turn_cd == 0) || !fd_tron_clear(nx, ny);
        if (c.turn_cd > 0) c.turn_cd--;

        if (want_turn) {
            int8_t cand_dx[3], cand_dy[3];
            if (c.dx != 0) {
                int8_t d1 = (random8() & 1) ? 1 : -1;
                cand_dx[0] = 0; cand_dy[0] = d1;
                cand_dx[1] = 0; cand_dy[1] = -d1;
                cand_dx[2] = c.dx; cand_dy[2] = 0;
            } else {
                int8_t d1 = (random8() & 1) ? 1 : -1;
                cand_dx[0] = d1; cand_dy[0] = 0;
                cand_dx[1] = -d1; cand_dy[1] = 0;
                cand_dx[2] = 0; cand_dy[2] = c.dy;
            }
            bool turned = false;
            for (int k = 0; k < 3; k++) {
                if (fd_tron_clear(c.x + cand_dx[k], c.y + cand_dy[k])) {
                    c.dx = cand_dx[k];
                    c.dy = cand_dy[k];
                    c.turn_cd = (c.dx != 0) ? (8 + random8(22)) : (2 + random8(4));
                    turned = true;
                    break;
                }
            }
            if (!turned) {
                c.x = (int16_t)random16(mw);
                c.y = (mh > 0) ? (int16_t)random16(mh) : 0;
                c.dx = (random8() & 1) ? 1 : -1;
                c.dy = 0;
                c.turn_cd = 10;
            }
        }
        c.x += c.dx;
        c.y += c.dy;
        if (c.x < 0) c.x += (int16_t)mw;
        if (c.x >= (int16_t)mw) c.x -= (int16_t)mw;
        if (c.y < 0) c.y = 0;
        if (c.y >= (int16_t)mh) c.y = (int16_t)mh - 1;
        matrixleds[matrix->XY((uint16_t)c.x, (uint16_t)c.y)] = CHSV(c.hue, 255, 255);
    }
}

// ============================================================================
// 6: Neon Fish School (Boids) (slot 014)
// Source:  Clean-room implementation of Craig Reynolds' Boids flocking
//          algorithm (1986) adapted for 350x12
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static constexpr uint8_t FD_NUM_FISH = 36;
struct FDFish {
    float x, y;
    float vx, vy;
    uint8_t hue;
};
static FDFish fd_fish[FD_NUM_FISH];

static void fd_fish_init() {
    matrix->clear();
    for (uint8_t i = 0; i < FD_NUM_FISH; i++) {
        fd_fish[i].x = (float)random16(mw);
        fd_fish[i].y = 1.0f + (float)random8(200) * (1.0f / 200.0f) * ((float)mh - 2.0f);
        fd_fish[i].vx = 0.035f + (float)random8(40) * 0.0005f;
        fd_fish[i].vy = ((float)random8(100) - 50.0f) * 0.0002f;
        static const uint8_t reef[5] = { 128, 148, 12, 38, 212 };
        fd_fish[i].hue = reef[i % 5] + random8(14);
    }
}

static void fd_pat_fish_school(float delta_ms) {
    for (uint32_t i = 0; i < (uint32_t)mw * mh; i++) {
        matrixleds[i].fadeToBlackBy(64);
        if (matrixleds[i].b < 10) matrixleds[i].b = 10;
    }
    float dt = delta_ms;
    float school_dir = (sinf((float)fd_now_ms * 0.00025f) >= 0.0f) ? 1.0f : -1.0f;

    for (uint8_t i = 0; i < FD_NUM_FISH; i++) {
        float sep_x = 0.0f, sep_y = 0.0f;
        float ali_vx = 0.0f, ali_vy = 0.0f;
        float coh_x = 0.0f, coh_y = 0.0f;
        int n = 0;
        for (uint8_t j = 0; j < FD_NUM_FISH; j++) {
            if (i == j) continue;
            float dx = fd_fish[j].x - fd_fish[i].x;
            if (dx > (float)mw * 0.5f) dx -= (float)mw;
            if (dx < -(float)mw * 0.5f) dx += (float)mw;
            float dy = fd_fish[j].y - fd_fish[i].y;
            float d2 = dx * dx + dy * dy;
            if (d2 < 144.0f && d2 > 0.01f) {
                ali_vx += fd_fish[j].vx;
                ali_vy += fd_fish[j].vy;
                coh_x += dx;
                coh_y += dy;
                n++;
                if (d2 < 12.0f) {
                    sep_x -= dx / d2;
                    sep_y -= dy / d2;
                }
            }
        }
        if (n > 0) {
            float inv = 1.0f / (float)n;
            fd_fish[i].vx += (ali_vx * inv - fd_fish[i].vx) * 0.04f + coh_x * inv * 0.0005f + sep_x * 0.012f;
            fd_fish[i].vy += (ali_vy * inv - fd_fish[i].vy) * 0.04f + coh_y * inv * 0.0008f + sep_y * 0.015f;
        }
        fd_fish[i].vx += (school_dir * 0.055f - fd_fish[i].vx) * 0.015f;
        if (fd_fish[i].y < 1.5f) fd_fish[i].vy += 0.004f;
        if (fd_fish[i].y > (float)mh - 2.5f) fd_fish[i].vy -= 0.004f;
        float spd = sqrtf(fd_fish[i].vx * fd_fish[i].vx + fd_fish[i].vy * fd_fish[i].vy);
        if (spd > 0.09f) {
            fd_fish[i].vx *= 0.09f / spd;
            fd_fish[i].vy *= 0.09f / spd;
        }
        fd_fish[i].x += fd_fish[i].vx * dt;
        fd_fish[i].y += fd_fish[i].vy * dt;
        if (fd_fish[i].x < 0.0f) fd_fish[i].x += (float)mw;
        if (fd_fish[i].x >= (float)mw) fd_fish[i].x -= (float)mw;
        if (fd_fish[i].y < 0.0f) fd_fish[i].y = 0.0f;
        if (fd_fish[i].y > (float)(mh - 1)) fd_fish[i].y = (float)(mh - 1);

        int hx = (int)floorf(fd_fish[i].x);
        int hy = (int)roundf(fd_fish[i].y);
        int dir = (fd_fish[i].vx >= 0.0f) ? -1 : 1;
        if (hy >= 0 && hy < (int)mh) {
            for (int t = 0; t < 3; t++) {
                int tx = hx + dir * t;
                if (tx < 0) tx += (int)mw;
                if (tx >= (int)mw) tx -= (int)mw;
                uint8_t bri = (t == 0) ? 255 : (t == 1 ? 170 : 95);
                matrixleds[matrix->XY((uint16_t)tx, (uint16_t)hy)] = CHSV(fd_fish[i].hue, 245, bri);
            }
        }
    }
}

// ============================================================================
// Shared wrap/plot helpers for wide fence demos
// ============================================================================
static inline int fd_wrap_x(int x) {
    if (mw == 0) return 0;
    int r = x % (int)mw;
    return (r < 0) ? (r + (int)mw) : r;
}

static inline void fd_set_px(int x, int y, CRGB c) {
    if (mw == 0 || y < 0 || y >= (int)mh) return;
    matrixleds[matrix->XY((uint16_t)fd_wrap_x(x), (uint16_t)y)] = c;
}

static inline void fd_add_px(int x, int y, CRGB c) {
    if (mw == 0 || y < 0 || y >= (int)mh) return;
    matrixleds[matrix->XY((uint16_t)fd_wrap_x(x), (uint16_t)y)] += c;
}

// ============================================================================
// 0: Windy Snowflakes (slot 008)
// Source:  Clean-room 3-layer parallax windblown snow for 350x12
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static constexpr uint8_t FD_NUM_SNOW = 140;
struct FDSnowflake {
    float x, y;
    float vy;
    float phase;
    uint8_t layer; // 0 = far/dim, 1 = mid, 2 = near/bright
};
static FDSnowflake fd_snow[FD_NUM_SNOW];

static void fd_snow_spawn(uint8_t i, bool random_y) {
    uint8_t layer = (i < 55) ? 0 : ((i < 105) ? 1 : 2);
    fd_snow[i].layer = layer;
    fd_snow[i].x = (float)random16(mw) + (float)random8() * (1.0f / 256.0f);
    fd_snow[i].y = random_y ? ((float)random8() * (1.0f / 256.0f) * (float)mh) : 0.0f;
    fd_snow[i].phase = (float)random8() * (6.283185f / 256.0f);
    if (layer == 0)      fd_snow[i].vy = 0.0025f + (float)random8(15) * 0.00010f;
    else if (layer == 1) fd_snow[i].vy = 0.0045f + (float)random8(20) * 0.00010f;
    else                 fd_snow[i].vy = 0.0070f + (float)random8(25) * 0.00010f;
}

static void fd_snow_init() {
    matrix->clear();
    for (uint8_t i = 0; i < FD_NUM_SNOW; i++) fd_snow_spawn(i, true);
}

static void fd_pat_windy_snow(float delta_ms) {
    uint32_t total = (uint32_t)mw * mh;
    for (uint32_t i = 0; i < total; i++) {
        matrixleds[i].fadeToBlackBy(115);
        if (matrixleds[i].r < 1) matrixleds[i].r = 1;
        if (matrixleds[i].g < 3) matrixleds[i].g = 3;
        if (matrixleds[i].b < 9) matrixleds[i].b = 9;
    }
    // Subtle icy snow drift sheen along bottom edge
    if (mh > 0) {
        uint16_t by = mh - 1;
        for (uint16_t x = 0; x < mw; x++) {
            uint8_t shimmer = 22 + (sin8((uint8_t)(x * 9 + (fd_now_ms >> 5))) >> 4);
            CRGB &px = matrixleds[matrix->XY(x, by)];
            if (px.r < shimmer)      px.r = shimmer;
            if (px.g < shimmer + 6)  px.g = shimmer + 6;
            if (px.b < shimmer + 16) px.b = shimmer + 16;
        }
    }

    float t = (float)fd_now_ms * 0.001f;
    // Smoothly reversing left <-> right wind gusts (px/ms)
    float wind = sinf(t * 0.65f) * 0.045f + sinf(t * 1.43f + 1.1f) * 0.018f;

    static const float wind_scale[3] = { 0.45f, 0.85f, 1.30f };
    static const CRGB  layer_col[3]  = {
        CRGB(55, 85, 130),
        CRGB(145, 180, 215),
        CRGB(245, 250, 255)
    };

    for (uint8_t i = 0; i < FD_NUM_SNOW; i++) {
        FDSnowflake &f = fd_snow[i];
        float flutter = sinf(t * 2.6f + f.phase) * 0.0045f;
        float vx = wind * wind_scale[f.layer] + flutter;
        f.x += vx * delta_ms;
        f.y += f.vy * delta_ms;

        while (f.x < 0.0f)       f.x += (float)mw;
        while (f.x >= (float)mw) f.x -= (float)mw;
        if (f.y >= (float)mh) {
            fd_snow_spawn(i, false);
            continue;
        }

        // Bilinear sub-pixel plot for smooth horizontal wind motion
        int x0 = (int)floorf(f.x);
        int y0 = (int)floorf(f.y);
        float fx = f.x - (float)x0;
        float fy = f.y - (float)y0;
        CRGB base = layer_col[f.layer];

        auto plot_w = [&](int px, int py, float w) {
            if (w <= 0.02f) return;
            uint8_t sc = (uint8_t)(w * 255.0f);
            CRGB c = base;
            c.nscale8_video(sc);
            fd_add_px(px, py, c);
        };
        plot_w(x0,     y0,     (1.0f - fx) * (1.0f - fy));
        plot_w(x0 + 1, y0,     fx          * (1.0f - fy));
        plot_w(x0,     y0 + 1, (1.0f - fx) * fy);
        plot_w(x0 + 1, y0 + 1, fx          * fy);
    }
}

// ============================================================================
// 7: Santa & Reindeer over Pine Forest (slot 015)
// Source:  Clean-room 12px-tall pixel-art sleigh, galloping reindeer, Rudolph,
//          stardust wake, and parallax decorated pine forest for 350x12
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static constexpr uint8_t FD_SANTA_SNOW = 55;
static constexpr uint8_t FD_STARDUST   = 32;

struct FDSantaFlake {
    float x, y;
    float vy;
};
struct FDStardust {
    float x, y;
    float vx, vy;
    uint8_t life;
    uint8_t hue;
};
static FDSantaFlake fd_santa_snow[FD_SANTA_SNOW];
static FDStardust   fd_stardust[FD_STARDUST];
static float        fd_santa_x = 15.0f;
static uint8_t      fd_stardust_next = 0;

static void fd_santa_init() {
    matrix->clear();
    fd_santa_x = 15.0f;
    fd_stardust_next = 0;
    for (uint8_t i = 0; i < FD_SANTA_SNOW; i++) {
        fd_santa_snow[i].x  = (float)random16(mw);
        fd_santa_snow[i].y  = (float)random8() * (1.0f / 256.0f) * (float)(mh > 1 ? mh - 1 : 1);
        fd_santa_snow[i].vy = 0.0022f + (float)random8(20) * 0.00012f;
    }
    for (uint8_t i = 0; i < FD_STARDUST; i++) fd_stardust[i].life = 0;
}

static void fd_santa_draw_tree(int cx, uint8_t style, uint8_t tree_id) {
    int ground_y = (int)mh - 1;
    if (ground_y < 3) return;

    // Half-widths from top tip downward (above trunk at ground_y - 1)
    static const uint8_t w_small[4] = { 0, 1, 1, 2 };
    static const uint8_t w_med[6]   = { 0, 1, 2, 1, 2, 2 };
    static const uint8_t w_tall[8]  = { 0, 1, 2, 1, 2, 3, 2, 3 };
    const uint8_t *widths = (style == 0) ? w_small : ((style == 1) ? w_med : w_tall);
    int rows = (style == 0) ? 4 : ((style == 1) ? 6 : 8);
    int top_y = ground_y - 1 - rows;

    // Brown trunk
    fd_set_px(cx, ground_y - 1, CRGB(72, 40, 16));

    // Vary evergreen tint slightly per tree so the forest has depth
    CRGB leaf_dark = (tree_id & 1) ? CRGB(6, 46, 16)  : CRGB(8, 56, 22);
    CRGB leaf_mid  = (tree_id & 1) ? CRGB(12, 74, 24) : CRGB(14, 84, 34);
    CRGB snow_tip  = CRGB(155, 180, 210);

    for (int r = 0; r < rows; r++) {
        int y = top_y + r;
        int hw = widths[r];
        for (int dx = -hw; dx <= hw; dx++) {
            CRGB col = ((dx == -hw || dx == hw) && r > 0) ? leaf_dark : leaf_mid;
            if (r == 0) {
                // Gold topper star on every 3rd tall tree, snow cap on others
                col = (style == 2 && (tree_id % 3 == 0)) ? CRGB(255, 210, 45) : snow_tip;
            } else if (r == 2 && (dx == -hw || dx == hw)) {
                col = CRGB(100, 130, 155); // light snow dusting on upper boughs
            }
            fd_set_px(cx + dx, y, col);
        }
    }

    // Twinkling Christmas ornaments on half the trees
    if ((tree_id & 1) == 0 && rows >= 6) {
        static const CRGB orn_cols[4] = {
            CRGB(220, 20, 25), CRGB(245, 190, 20), CRGB(30, 190, 240), CRGB(210, 40, 190)
        };
        for (int k = 0; k < 3; k++) {
            int oy = top_y + 2 + k * 2;
            if (oy >= ground_y - 1) break;
            int ox = cx + (((tree_id + k) & 1) ? -1 : 1);
            uint8_t pulse = 130 + (sin8((uint8_t)((fd_now_ms >> 3) + tree_id * 41 + k * 85)) >> 1);
            CRGB oc = orn_cols[(tree_id + k) & 3];
            oc.nscale8_video(pulse);
            fd_set_px(ox, oy, oc);
        }
    }
}

static void fd_santa_draw_reindeer(int ox, int oy, uint8_t frame, bool rudolph) {
    // 10x7 facing RIGHT: A=antler, B=body, D=legs, W=tail, C=collar, N=nose
    static const char *const spr[2][7] = {
        { // Frame 0: leaping (legs extended)
            "......A.A.",
            ".......A..",
            ".......BB.",
            ".WBBBBCBBN",
            "..BBBBB...",
            ".D....D...",
            "D......D.."
        },
        { // Frame 1: mid-stride (legs tucked)
            "......A.A.",
            ".......A..",
            ".......BB.",
            ".WBBBBCBBN",
            "..BBBBB...",
            "...D.D....",
            "....D.D..."
        }
    };
    uint8_t nose_glow = 190 + (sin8((uint8_t)(fd_now_ms >> 2)) >> 2);
    for (int r = 0; r < 7; r++) {
        const char *row = spr[frame & 1][r];
        for (int c = 0; c < 10; c++) {
            char ch = row[c];
            if (ch == '.') continue;
            CRGB col;
            switch (ch) {
            case 'A': col = CRGB(215, 175, 95); break;
            case 'B': col = CRGB(170, 92, 34);  break;
            case 'D': col = CRGB(120, 62, 22);  break;
            case 'W': col = CRGB(220, 225, 235); break;
            case 'C': col = rudolph ? CRGB(255, 205, 35) : CRGB(225, 25, 25); break;
            case 'N': col = rudolph ? CRGB(nose_glow, 8, 8) : CRGB(65, 35, 20); break;
            default:  continue;
            }
            fd_set_px(ox + c, oy + r, col);
        }
    }
    if (rudolph) {
        // Soft red beacon glow ahead of Rudolph's nose
        fd_add_px(ox + 10, oy + 3, CRGB(nose_glow >> 2, 0, 0));
    }
}

static void fd_santa_draw_sleigh(int ox, int oy) {
    // 18x8 facing RIGHT: Santa (hat, beard, suit), toy sack + gifts, red/gold sleigh
    static const char *const spr[8] = {
        ".......WRR........",
        "....3..WWWW.......",
        "...112..FFW.......",
        "..KKK2.RRRRW......",
        ".GKKKRRRRRR...GG..",
        "..GRRRRRRRRRRRG...",
        "...g.........g..G.",
        "..GGGGGGGGGGGGGG.."
    };
    for (int r = 0; r < 8; r++) {
        const char *row = spr[r];
        for (int c = 0; c < 18; c++) {
            char ch = row[c];
            if (ch == '.') continue;
            CRGB col;
            switch (ch) {
            case 'R': col = CRGB(235, 15, 15);  break;
            case 'W': col = CRGB(250, 250, 255); break;
            case 'F': col = CRGB(255, 185, 130); break;
            case 'G': col = CRGB(255, 195, 30);  break;
            case 'g': col = CRGB(180, 125, 15);  break;
            case 'K': col = CRGB(140, 80, 30);   break;
            case '1': col = CRGB(30, 215, 55);   break;
            case '2': col = CRGB(40, 175, 255);  break;
            case '3': col = CRGB(255, 225, 45);  break;
            default:  continue;
            }
            fd_set_px(ox + c, oy + r, col);
        }
    }
}

static void fd_santa_draw_line(int x0, int y0, int x1, int y1, CRGB col) {
    int dx = x1 - x0;
    int steps = (dx < 0) ? -dx : dx;
    if (steps == 0) {
        fd_set_px(x0, y0, col);
        return;
    }
    for (int s = 0; s <= steps; s++) {
        int x = x0 + (dx * s) / steps;
        int y = y0 + ((y1 - y0) * s) / steps;
        fd_set_px(x, y, col);
    }
}

static void fd_pat_santa(float delta_ms) {
    float t = (float)fd_now_ms * 0.001f;

    // 1. Winter night sky gradient + twinkling stars
    for (uint16_t y = 0; y < mh; y++) {
        CRGB sky((uint8_t)(1 + (y * 4) / (mh ? mh : 1)),
                 (uint8_t)(3 + (y * 7) / (mh ? mh : 1)),
                 (uint8_t)(12 + (y * 12) / (mh ? mh : 1)));
        for (uint16_t x = 0; x < mw; x++) {
            matrixleds[matrix->XY(x, y)] = sky;
        }
    }
    for (uint16_t x = 0; x < mw; x++) {
        if (((x * 37 + 17) % 19) == 0) {
            uint16_t sy = (x * 13 + 5) % (mh > 5 ? 5 : mh);
            uint8_t tw = 55 + (sin8((uint8_t)((fd_now_ms >> 4) + x * 29)) >> 1);
            fd_add_px(x, sy, CRGB(tw, tw, (uint8_t)qadd8(tw, 25)));
        }
    }

    // 2. Parallax decorated pine forest spanning all 350 pixels
    int num_trees = (int)(mw / 14);
    if (num_trees < 1) num_trees = 1;
    int forest_scroll = (int)floorf(t * 4.5f);
    for (int i = 0; i < num_trees; i++) {
        int base_x = (i * (int)mw) / num_trees + ((i * 5) % 5) - 2;
        uint8_t style = (uint8_t)((i * 7 + 1) % 3); // 0=small, 1=med, 2=tall
        fd_santa_draw_tree(base_x - forest_scroll, style, (uint8_t)i);
    }

    // 3. Snowy ground line + occasional soft drifts
    if (mh > 0) {
        int gy = (int)mh - 1;
        for (uint16_t x = 0; x < mw; x++) {
            uint8_t sp = (sin8((uint8_t)(x * 17 + (fd_now_ms >> 5))) >> 4);
            fd_set_px(x, gy, CRGB(125 + sp, 150 + sp, 185 + sp));
        }
    }

    // 4. Gentle falling snow across full width
    for (uint8_t i = 0; i < FD_SANTA_SNOW; i++) {
        fd_santa_snow[i].x -= 0.006f * delta_ms;
        fd_santa_snow[i].y += fd_santa_snow[i].vy * delta_ms;
        if (fd_santa_snow[i].x < 0.0f) fd_santa_snow[i].x += (float)mw;
        if (fd_santa_snow[i].y >= (float)(mh > 1 ? mh - 1 : 1)) {
            fd_santa_snow[i].y = 0.0f;
            fd_santa_snow[i].x = (float)random16(mw);
        }
        fd_add_px((int)fd_santa_snow[i].x, (int)fd_santa_snow[i].y, CRGB(95, 115, 145));
    }

    // 5. Advance Santa's sleigh left -> right across the full 350 px width
    fd_santa_x += 0.026f * delta_ms; // ~26 px/sec (full 350px pass in ~13.5s)
    if (fd_santa_x >= (float)mw) fd_santa_x -= (float)mw;
    int sx = (int)floorf(fd_santa_x);
    int base_y = (mh >= 12) ? 1 : 0;
    int sy = base_y + (int)roundf(sinf(t * 3.0f) * 0.8f);
    if (sy < 0) sy = 0;
    if (mh >= 10 && sy > (int)mh - 10) sy = (int)mh - 10;

    // 6. Update & draw sparkling golden stardust wake behind the sleigh
    for (uint8_t s = 0; s < 2; s++) {
        FDStardust &p = fd_stardust[fd_stardust_next++ % FD_STARDUST];
        p.x    = fd_santa_x + (float)random8(3);
        p.y    = (float)(sy + 5 + random8(3));
        p.vx   = -0.008f - (float)random8(12) * 0.0008f;
        p.vy   = ((float)random8(20) - 10.0f) * 0.00025f;
        p.life = 180 + random8(75);
        p.hue  = (random8() < 190) ? (34 + random8(14)) : 140; // mostly gold, hints of ice-cyan
    }
    for (uint8_t i = 0; i < FD_STARDUST; i++) {
        FDStardust &p = fd_stardust[i];
        if (p.life == 0) continue;
        p.x += p.vx * delta_ms;
        p.y += p.vy * delta_ms;
        uint8_t decay = (uint8_t)(delta_ms * 0.22f);
        if (decay == 0) decay = 1;
        p.life = (p.life > decay) ? (p.life - decay) : 0;
        if (p.life > 0) {
            fd_add_px((int)floorf(p.x), (int)roundf(p.y), CHSV(p.hue, 180, p.life));
        }
    }

    // 7. Reindeer team (6 on wide fence, fewer on narrow panels) + golden reins
    int num_reindeer = (mw >= 140) ? 6 : ((mw >= 70) ? 3 : 1);
    int prev_x = sx + 15;
    int prev_y = sy + 4;
    CRGB rein_col(190, 145, 30);
    int rx_arr[6], ry_arr[6];
    for (int r = 0; r < num_reindeer; r++) {
        rx_arr[r] = sx + 22 + r * 14;
        int ry = base_y + 1 + (int)roundf(sinf(t * 3.6f - (float)r * 0.75f) * 0.9f);
        if (ry < 0) ry = 0;
        if (mh >= 9 && ry > (int)mh - 9) ry = (int)mh - 9;
        ry_arr[r] = ry;
        fd_santa_draw_line(prev_x, prev_y, rx_arr[r] + 6, ry + 3, rein_col);
        prev_x = rx_arr[r] + 6;
        prev_y = ry + 3;
    }

    // 8. Draw sleigh and animated galloping reindeer on top of reins
    fd_santa_draw_sleigh(sx, sy);
    for (int r = 0; r < num_reindeer; r++) {
        uint8_t gallop = (uint8_t)(((fd_now_ms / 160) + (uint32_t)r) & 1);
        fd_santa_draw_reindeer(rx_arr[r], ry_arr[r], gallop, r == (num_reindeer - 1));
    }
}

static void fd_reset(uint32_t demo) {
    fd_now_ms = 0;
    fd_tron_accum = 0.0f;
    if (mw == 0 || mh == 0) return;
    if (demo == 0) {
        fd_snow_init();
    } else if (demo == 4) {
        matrix->clear();
        for (uint8_t i = 0; i < FD_NUM_METEORS; i++) fd_meteor_spawn(i, true);
    } else if (demo == 5) {
        fd_tron_init();
    } else if (demo == 6) {
        fd_fish_init();
    } else if (demo == 7) {
        fd_santa_init();
    }
}

static void fd_render(uint32_t demo, float delta_ms) {
    if (mw == 0 || mh == 0) return;
    fd_now_ms += (uint32_t)delta_ms;
    switch (demo) {
    case 0: fd_pat_windy_snow(delta_ms); break;
    case 1: fd_pat_pacifica((uint32_t)delta_ms); break;
    case 2: fd_pat_dna(); break;
    case 3: fd_pat_aurora_curtains(); break;
    case 4: fd_pat_meteor_race(delta_ms); break;
    case 5: fd_pat_tron(delta_ms); break;
    case 6: fd_pat_fish_school(delta_ms); break;
    case 7: fd_pat_santa(delta_ms); break;
    default: break;
    }
}

#endif // FENCE_DEMOS_H
