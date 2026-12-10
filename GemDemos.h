#ifndef GEM_DEMOS_H
#define GEM_DEMOS_H

#include <math.h>
#include <stdint.h>
#include <string.h>

static uint32_t gd_now_ms = 0;

// ============================================================================
// 1: Horizontal DNA Double Helix (slot 048)
// Source:  Clean-room implementation (inspired by classic LED matrix DNA helix)
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static void gd_pat_dna() {
    fadeToBlackBy(matrixleds, (uint32_t)mw * mh, 80);
    float t = (float)gd_now_ms * 0.0022f;
    float mid = ((float)mh - 1.0f) * 0.5f;
    float amp = ((float)mh - 2.0f) * 0.45f;
    const float freq = 0.16f;

    for (uint16_t x = 0; x < mw; x++) {
        float ph = (float)x * freq - t;
        float s = sinf(ph);
        float c = cosf(ph);
        float y1 = mid + amp * s;
        float y2 = mid - amp * s;
        uint8_t hue1 = (uint8_t)((x * 2 + (gd_now_ms >> 5)) & 0xFF);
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
// 2: Meteor Race (slot 047)
// Source:  Clean-room multi-row implementation inspired by MeteorRain
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static constexpr uint8_t GD_NUM_METEORS = 16;
struct GDMeteor {
    float x;
    float vx;
    uint16_t y;
    uint8_t hue;
};
static GDMeteor gd_meteors[GD_NUM_METEORS];

static void gd_meteor_spawn(uint8_t i, bool random_x) {
    bool right = (random8() & 1) != 0;
    gd_meteors[i].vx = (right ? 1.0f : -1.0f) * (0.06f + (float)random8(120) * 0.0012f);
    gd_meteors[i].x = random_x ? (float)random16(mw) : (right ? 0.0f : (float)(mw - 1));
    gd_meteors[i].y = (mh > 0) ? (i % mh) : 0;
    gd_meteors[i].hue = random8();
}

static void gd_pat_meteor_race(float delta_ms) {
    uint32_t total = (uint32_t)mw * mh;
    for (uint32_t i = 0; i < total; i++) {
        if (random8() > 60) matrixleds[i].fadeToBlackBy(36);
    }
    for (uint8_t i = 0; i < GD_NUM_METEORS; i++) {
        float prev_x = gd_meteors[i].x;
        gd_meteors[i].x += gd_meteors[i].vx * delta_ms;
        if (gd_meteors[i].x < 0.0f || gd_meteors[i].x >= (float)mw) {
            gd_meteor_spawn(i, false);
            continue;
        }
        int x0 = (int)floorf(prev_x);
        int x1 = (int)floorf(gd_meteors[i].x);
        int step = (x0 <= x1) ? 1 : -1;
        for (int x = x0; ; x += step) {
            if (x >= 0 && x < (int)mw && gd_meteors[i].y < mh) {
                matrixleds[matrix->XY((uint16_t)x, gd_meteors[i].y)] = CHSV(gd_meteors[i].hue, 220, 255);
            }
            if (x == x1) break;
        }
    }
}

// ============================================================================
// 3: Tron Light Cycles (slot 046)
// Source:  Clean-room implementation (inspired by classic Tron Light Cycles)
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static constexpr uint8_t GD_MAX_CYCLES = 64;
struct GDCycle {
    int16_t x, y;
    int8_t dx, dy;
    uint8_t hue;
    uint8_t turn_cd;
};
static GDCycle gd_cycles[GD_MAX_CYCLES];
static uint8_t gd_tron_count = 18;
static float gd_tron_accum = 0.0f;

static void gd_tron_init() {
    static const uint8_t hues[6] = { 136, 20, 212, 96, 48, 168 };
    uint32_t pixels = (uint32_t)mw * (uint32_t)mh;
    uint32_t cnt = (pixels + 116u) / 233u; // 3x original (18 on 350x12 & 64x64, 27 on 64x96, 64 on 128x192)
    if (cnt < 6u) cnt = 6u;
    if (cnt > GD_MAX_CYCLES) cnt = GD_MAX_CYCLES;
    gd_tron_count = (uint8_t)cnt;
    matrix->clear();
    for (uint8_t i = 0; i < gd_tron_count; i++) {
        gd_cycles[i].x = (int16_t)((uint32_t)(i + 1) * mw / ((uint32_t)gd_tron_count + 1));
        gd_cycles[i].y = (mh > 2) ? (int16_t)(1 + ((i * 5) % (mh - 2))) : 0;
        gd_cycles[i].dx = (i & 1) ? -1 : 1;
        gd_cycles[i].dy = 0;
        gd_cycles[i].hue = (uint8_t)(hues[i % 6] + (i / 6) * 11);
        gd_cycles[i].turn_cd = 6 + random8(14);
    }
}

static bool gd_tron_clear(int16_t nx, int16_t ny) {
    if (ny < 0 || ny >= (int16_t)mh) return false;
    if (nx < 0) nx += (int16_t)mw;
    if (nx >= (int16_t)mw) nx -= (int16_t)mw;
    CRGB c = matrixleds[matrix->XY((uint16_t)nx, (uint16_t)ny)];
    return (c.r + c.g + c.b) < 90;
}

static void gd_pat_tron(float delta_ms) {
    gd_tron_accum += delta_ms;
    if (gd_tron_accum < 28.0f) return;
    gd_tron_accum = 0.0f;
    fadeToBlackBy(matrixleds, (uint32_t)mw * mh, 16);

    for (uint8_t i = 0; i < gd_tron_count; i++) {
        GDCycle &c = gd_cycles[i];
        int16_t nx = c.x + c.dx;
        int16_t ny = c.y + c.dy;
        bool want_turn = (c.turn_cd == 0) || !gd_tron_clear(nx, ny);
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
                if (gd_tron_clear(c.x + cand_dx[k], c.y + cand_dy[k])) {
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
// 4: Neon Fish School (Boids) (slot 045)
// Source:  Clean-room implementation of Craig Reynolds' Boids flocking (1986)
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static constexpr uint8_t GD_NUM_FISH = 36;
struct GDFish {
    float x, y;
    float vx, vy;
    uint8_t hue;
};
static GDFish gd_fish[GD_NUM_FISH];

static void gd_fish_init() {
    matrix->clear();
    for (uint8_t i = 0; i < GD_NUM_FISH; i++) {
        gd_fish[i].x = (float)random16(mw);
        gd_fish[i].y = 1.0f + (float)random8(200) * (1.0f / 200.0f) * ((float)mh - 2.0f);
        gd_fish[i].vx = 0.035f + (float)random8(40) * 0.0005f;
        gd_fish[i].vy = ((float)random8(100) - 50.0f) * 0.0002f;
        static const uint8_t reef[5] = { 128, 148, 12, 38, 212 };
        gd_fish[i].hue = reef[i % 5] + random8(14);
    }
}

static void gd_pat_fish_school(float delta_ms) {
    for (uint32_t i = 0; i < (uint32_t)mw * mh; i++) {
        matrixleds[i].fadeToBlackBy(64);
        if (matrixleds[i].b < 10) matrixleds[i].b = 10;
    }
    float dt = delta_ms;
    float school_dir = (sinf((float)gd_now_ms * 0.00025f) >= 0.0f) ? 1.0f : -1.0f;

    for (uint8_t i = 0; i < GD_NUM_FISH; i++) {
        float sep_x = 0.0f, sep_y = 0.0f;
        float ali_vx = 0.0f, ali_vy = 0.0f;
        float coh_x = 0.0f, coh_y = 0.0f;
        int n = 0;
        for (uint8_t j = 0; j < GD_NUM_FISH; j++) {
            if (i == j) continue;
            float dx = gd_fish[j].x - gd_fish[i].x;
            if (dx > (float)mw * 0.5f) dx -= (float)mw;
            if (dx < -(float)mw * 0.5f) dx += (float)mw;
            float dy = gd_fish[j].y - gd_fish[i].y;
            float d2 = dx * dx + dy * dy;
            if (d2 < 144.0f && d2 > 0.01f) {
                ali_vx += gd_fish[j].vx;
                ali_vy += gd_fish[j].vy;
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
            gd_fish[i].vx += (ali_vx * inv - gd_fish[i].vx) * 0.04f + coh_x * inv * 0.0005f + sep_x * 0.012f;
            gd_fish[i].vy += (ali_vy * inv - gd_fish[i].vy) * 0.04f + coh_y * inv * 0.0008f + sep_y * 0.015f;
        }
        gd_fish[i].vx += (school_dir * 0.055f - gd_fish[i].vx) * 0.015f;
        if (gd_fish[i].y < 1.5f) gd_fish[i].vy += 0.004f;
        if (gd_fish[i].y > (float)mh - 2.5f) gd_fish[i].vy -= 0.004f;
        float spd = sqrtf(gd_fish[i].vx * gd_fish[i].vx + gd_fish[i].vy * gd_fish[i].vy);
        if (spd > 0.09f) {
            gd_fish[i].vx *= 0.09f / spd;
            gd_fish[i].vy *= 0.09f / spd;
        }
        gd_fish[i].x += gd_fish[i].vx * dt;
        gd_fish[i].y += gd_fish[i].vy * dt;
        if (gd_fish[i].x < 0.0f) gd_fish[i].x += (float)mw;
        if (gd_fish[i].x >= (float)mw) gd_fish[i].x -= (float)mw;
        if (gd_fish[i].y < 0.0f) gd_fish[i].y = 0.0f;
        if (gd_fish[i].y > (float)(mh - 1)) gd_fish[i].y = (float)(mh - 1);

        int hx = (int)floorf(gd_fish[i].x);
        int hy = (int)roundf(gd_fish[i].y);
        int dir = (gd_fish[i].vx >= 0.0f) ? -1 : 1;
        if (hy >= 0 && hy < (int)mh) {
            for (int t = 0; t < 3; t++) {
                int tx = hx + dir * t;
                if (tx < 0) tx += (int)mw;
                if (tx >= (int)mw) tx -= (int)mw;
                uint8_t bri = (t == 0) ? 255 : (t == 1 ? 170 : 95);
                matrixleds[matrix->XY((uint16_t)tx, (uint16_t)hy)] = CHSV(gd_fish[i].hue, 245, bri);
            }
        }
    }
}

// ============================================================================
// 0: Windy Snowflakes (slot 049)
// Source:  Clean-room 3-layer parallax windblown snow
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static inline int gd_wrap_x(int x) {
    if (mw == 0) return 0;
    int r = x % (int)mw;
    return (r < 0) ? (r + (int)mw) : r;
}

static inline void gd_add_px(int x, int y, CRGB c) {
    if (mw == 0 || y < 0 || y >= (int)mh) return;
    matrixleds[matrix->XY((uint16_t)gd_wrap_x(x), (uint16_t)y)] += c;
}

static constexpr uint8_t GD_NUM_SNOW = 140;
struct GDSnowflake {
    float x, y;
    float vy;
    float phase;
    uint8_t layer; // 0 = far/dim, 1 = mid, 2 = near/bright
};
static GDSnowflake gd_snow[GD_NUM_SNOW];

static void gd_snow_spawn(uint8_t i, bool random_y) {
    uint8_t layer = (i < 55) ? 0 : ((i < 105) ? 1 : 2);
    gd_snow[i].layer = layer;
    gd_snow[i].x = (float)random16(mw) + (float)random8() * (1.0f / 256.0f);
    gd_snow[i].y = random_y ? ((float)random8() * (1.0f / 256.0f) * (float)mh) : 0.0f;
    gd_snow[i].phase = (float)random8() * (6.283185f / 256.0f);
    if (layer == 0)      gd_snow[i].vy = 0.0025f + (float)random8(15) * 0.00010f;
    else if (layer == 1) gd_snow[i].vy = 0.0045f + (float)random8(20) * 0.00010f;
    else                 gd_snow[i].vy = 0.0070f + (float)random8(25) * 0.00010f;
}

static void gd_snow_init() {
    matrix->clear();
    for (uint8_t i = 0; i < GD_NUM_SNOW; i++) gd_snow_spawn(i, true);
}

static void gd_pat_windy_snow(float delta_ms) {
    uint32_t total = (uint32_t)mw * mh;
    for (uint32_t i = 0; i < total; i++) {
        matrixleds[i].fadeToBlackBy(115);
        if (matrixleds[i].r < 1) matrixleds[i].r = 1;
        if (matrixleds[i].g < 3) matrixleds[i].g = 3;
        if (matrixleds[i].b < 9) matrixleds[i].b = 9;
    }
    if (mh > 0) {
        uint16_t by = mh - 1;
        for (uint16_t x = 0; x < mw; x++) {
            uint8_t shimmer = 22 + (sin8((uint8_t)(x * 9 + (gd_now_ms >> 5))) >> 4);
            CRGB &px = matrixleds[matrix->XY(x, by)];
            if (px.r < shimmer)      px.r = shimmer;
            if (px.g < shimmer + 6)  px.g = shimmer + 6;
            if (px.b < shimmer + 16) px.b = shimmer + 16;
        }
    }

    float t = (float)gd_now_ms * 0.001f;
    float wind = sinf(t * 0.65f) * 0.045f + sinf(t * 1.43f + 1.1f) * 0.018f;

    static const float wind_scale[3] = { 0.45f, 0.85f, 1.30f };
    static const CRGB  layer_col[3]  = {
        CRGB(55, 85, 130),
        CRGB(145, 180, 215),
        CRGB(245, 250, 255)
    };

    for (uint8_t i = 0; i < GD_NUM_SNOW; i++) {
        GDSnowflake &f = gd_snow[i];
        float flutter = sinf(t * 2.6f + f.phase) * 0.0045f;
        float vx = wind * wind_scale[f.layer] + flutter;
        f.x += vx * delta_ms;
        f.y += f.vy * delta_ms;

        while (f.x < 0.0f)       f.x += (float)mw;
        while (f.x >= (float)mw) f.x -= (float)mw;
        if (f.y >= (float)mh) {
            gd_snow_spawn(i, false);
            continue;
        }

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
            gd_add_px(px, py, c);
        };
        plot_w(x0,     y0,     (1.0f - fx) * (1.0f - fy));
        plot_w(x0 + 1, y0,     fx          * (1.0f - fy));
        plot_w(x0,     y0 + 1, (1.0f - fx) * fy);
        plot_w(x0 + 1, y0 + 1, fx          * fy);
    }
}

static void gd_reset(uint32_t demo) {
    gd_now_ms = 0;
    gd_tron_accum = 0.0f;
    if (mw == 0 || mh == 0) return;
    if (demo == 0) {
        gd_snow_init();
    } else if (demo == 2) {
        matrix->clear();
        for (uint8_t i = 0; i < GD_NUM_METEORS; i++) gd_meteor_spawn(i, true);
    } else if (demo == 3) {
        gd_tron_init();
    } else if (demo == 4) {
        gd_fish_init();
    }
}

static void gd_render(uint32_t demo, float delta_ms) {
    if (mw == 0 || mh == 0) return;
    gd_now_ms += (uint32_t)delta_ms;
    switch (demo) {
    case 0: gd_pat_windy_snow(delta_ms); break;
    case 1: gd_pat_dna(); break;
    case 2: gd_pat_meteor_race(delta_ms); break;
    case 3: gd_pat_tron(delta_ms); break;
    case 4: gd_pat_fish_school(delta_ms); break;
    default: break;
    }
}

#endif // GEM_DEMOS_H
