#ifndef FENCE_DEMOS_H
#define FENCE_DEMOS_H

#include <math.h>
#include <stdint.h>
#include <string.h>

static uint32_t fd_now_ms = 0;

// ============================================================================
// 0: Pacifica (slot 009)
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
// 1: Horizontal DNA Double Helix (slot 010)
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
// 2: Aurora Borealis Curtains (slot 011)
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
// 3: Meteor Race (slot 012)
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
// 4: Tron Light Cycles (slot 013)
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
// 5: Neon Fish School (Boids) (slot 014)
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

static void fd_reset(uint32_t demo) {
    fd_now_ms = 0;
    fd_tron_accum = 0.0f;
    if (mw == 0 || mh == 0) return;
    if (demo == 3) {
        matrix->clear();
        for (uint8_t i = 0; i < FD_NUM_METEORS; i++) fd_meteor_spawn(i, true);
    } else if (demo == 4) {
        fd_tron_init();
    } else if (demo == 5) {
        fd_fish_init();
    }
}

static void fd_render(uint32_t demo, float delta_ms) {
    if (mw == 0 || mh == 0) return;
    fd_now_ms += (uint32_t)delta_ms;
    switch (demo) {
    case 0: fd_pat_pacifica((uint32_t)delta_ms); break;
    case 1: fd_pat_dna(); break;
    case 2: fd_pat_aurora_curtains(); break;
    case 3: fd_pat_meteor_race(delta_ms); break;
    case 4: fd_pat_tron(delta_ms); break;
    case 5: fd_pat_fish_school(delta_ms); break;
    default: break;
    }
}

#endif // FENCE_DEMOS_H
