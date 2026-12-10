#ifndef PIXELBLAZE_H
#define PIXELBLAZE_H

#include <math.h>
#include <stdint.h>
#include <string.h>

static constexpr float PB_PI  = 3.14159265f;
static constexpr float PB_PI2 = 6.28318530f;
static constexpr uint16_t PB_MAX_1D = 512;
static constexpr uint16_t PB_MAX_SPARKS = 80;

static uint32_t pb_now_ms = 0;
static float pb_buf[PB_MAX_1D];
static float pb_buf2[PB_MAX_1D];
static float pb_sparks[PB_MAX_SPARKS];
static float pb_sparkX[PB_MAX_SPARKS];
static float pb_kitt_leader = 0.0f;
static float pb_kitt_dir = 1.0f;
static float pb_wavy_timebase = 0.0f;
static float pb_ball_x[3], pb_ball_y[3], pb_ball_vx[3], pb_ball_vy[3];
static constexpr uint16_t PB_FIRE_W = 66;
static constexpr uint16_t PB_FIRE_H = 13;
static float pb_fire[2][PB_FIRE_W][PB_FIRE_H];
static uint8_t pb_fire_cur = 0;
static int8_t pb_fire_wind = 0;
static float pb_sim_timer = 0.0f;
static float pb_drop_timer = 0.0f, pb_next_drop = 300.0f;
static float pb_floe[4][4];

static inline float pb_frac(float v) { return v - floorf(v); }
static inline float pb_randf(float scale) { return ((float)random16() * (1.0f / 65536.0f)) * scale; }

static inline float pb_clamp(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static inline float pb_mod(float a, float b) {
    if (b <= 0.0f) return 0.0f;
    float r = a - floorf(a / b) * b;
    if (r >= b) r = 0.0f;
    if (r < 0.0f) r = 0.0f;
    return r;
}

static inline float pb_time(float interval) {
    float period_ms = interval * 65536.0f;
    if (period_ms <= 0.0f) return 0.0f;
    return fmodf((float)pb_now_ms, period_ms) / period_ms;
}

static inline float pb_wave(float v) {
    return (1.0f + sinf(v * PB_PI2)) * 0.5f;
}

static inline float pb_triangle(float v) {
    float f = v - floorf(v);
    return (f < 0.5f) ? (f * 2.0f) : (2.0f - f * 2.0f);
}

static inline float pb_square(float v, float duty) {
    float f = v - floorf(v);
    return (f < duty) ? 1.0f : 0.0f;
}

static inline CRGB pb_rgb(float r, float g, float b) {
    r = pb_clamp(r, 0.0f, 1.0f);
    g = pb_clamp(g, 0.0f, 1.0f);
    b = pb_clamp(b, 0.0f, 1.0f);
    return CRGB((uint8_t)(r * 255.0f), (uint8_t)(g * 255.0f), (uint8_t)(b * 255.0f));
}

static inline CRGB pb_hsv(float h, float s, float v) {
    h = h - floorf(h);
    if (!(h >= 0.0f && h < 1.0f)) h = 0.0f;
    s = pb_clamp(s, 0.0f, 1.0f);
    v = pb_clamp(v, 0.0f, 1.0f);
    float c = v * s;
    float hp = h * 6.0f;
    float x = c * (1.0f - fabsf(fmodf(hp, 2.0f) - 1.0f));
    float r = 0.0f, g = 0.0f, b = 0.0f;
    if      (hp < 1.0f) { r = c; g = x; }
    else if (hp < 2.0f) { r = x; g = c; }
    else if (hp < 3.0f) { g = c; b = x; }
    else if (hp < 4.0f) { g = x; b = c; }
    else if (hp < 5.0f) { r = x; b = c; }
    else                { r = c; b = x; }
    float m = v - c;
    return CRGB((uint8_t)((r + m) * 255.0f),
                (uint8_t)((g + m) * 255.0f),
                (uint8_t)((b + m) * 255.0f));
}

// Fast 3D Perlin noise returning [-1, 1] via FastLED inoise16
static inline float pb_perlin(float x, float y, float z, float seed) {
    uint32_t ix = (uint32_t)(int32_t)(x * 65536.0f);
    uint32_t iy = (uint32_t)(int32_t)(y * 65536.0f);
    uint32_t iz = (uint32_t)(int32_t)((z + seed * 17.31f) * 65536.0f);
    return ((float)((int32_t)inoise16(ix, iy, iz) - 32768)) * (1.0f / 32768.0f);
}

static inline float pb_perlin_fbm(float x, float y, float z, float lacunarity, float gain, int octaves) {
    float sum = 0.0f, amp = 1.0f, freq = 1.0f;
    for (int i = 0; i < octaves; i++) {
        sum += amp * pb_perlin(x * freq, y * freq, z * freq, 0.0f);
        freq *= lacunarity;
        amp *= gain;
    }
    return sum;
}

static inline float pb_perlin_ridge(float x, float y, float z, float lacunarity, float gain, float offset, int octaves) {
    float sum = 0.0f, amp = 0.5f, freq = 1.0f, weight = 1.0f;
    for (int i = 0; i < octaves; i++) {
        float s = offset - fabsf(pb_perlin(x * freq, y * freq, z * freq, 0.0f));
        s = s * s * weight;
        weight = pb_clamp(s * gain, 0.0f, 1.0f);
        sum += s * amp;
        freq *= lacunarity;
        amp *= 0.5f;
    }
    return sum;
}

static inline float pb_perlin_turb(float x, float y, float z, float lacunarity, float gain, int octaves) {
    float sum = 0.0f, amp = 1.0f, freq = 1.0f;
    for (int i = 0; i < octaves; i++) {
        sum += amp * fabsf(pb_perlin(x * freq, y * freq, z * freq, 0.0f));
        freq *= lacunarity;
        amp *= gain;
    }
    return sum;
}

static inline float pb_smoothstep(float e0, float e1, float x) {
    float t = pb_clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Aspect-preserving X coordinate for wide matrices (e.g. 350x12)
static inline float pb_aspect_x(uint16_t px, float tile_aspect) {
    if (mw > mh * 2) return (float)px / ((float)mh * tile_aspect);
    return (float)px / (float)mw;
}

static inline void pb_draw_col(uint16_t x, CRGB c) {
    for (uint16_t y = 0; y < mh; y++) {
        matrixleds[matrix->XY(x, y)] = c;
    }
}

// 0: color bands (1D)
static void pb_pat_color_bands() {
    float t1 = pb_time(0.25f);
    float t2 = pb_time(0.15f);
    float half_n = (float)mw * 0.5f;
    for (uint16_t i = 0; i < mw; i++) {
        float fi = (float)i;
        float h = fi / half_n;
        float s = pb_wave(-fi / 3.0f + t1);
        s = 1.0f - s * s * s * s;
        float v = pb_wave(fi / 2.0f + t2) * pb_wave(fi / 5.0f - t2) + pb_wave(fi / 7.0f + t2);
        v = v * v * v * v;
        pb_draw_col(i, pb_hsv(h, s, v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 278
// 1: slow color shift (1D)
static void pb_pat_slow_color_shift() {
    float t1 = pb_time(0.15f) * PB_PI2;
    float t2 = pb_time(0.1f);
    float s1 = 5.0f * sinf(t1);
    float l4 = (float)mw * 4.0f;
    for (uint16_t i = 0; i < mw; i++) {
        float fi = (float)i;
        float a = fi * 0.5f + s1;
        float h = (t2 + 1.0f + sinf(a) * 0.2f) + fi / l4;
        float v = pb_wave(a / PB_PI2);
        v = v * v * v * v;
        pb_draw_col(i, pb_hsv(h, 1.0f, v));
    }
}

// 2: KITT (1D)
static void pb_pat_kitt(float delta_ms) {
    uint16_t len = (mw < PB_MAX_1D) ? mw : PB_MAX_1D;
    float speed = (float)len / 800.0f;
    const float fade = 0.0007f;
    int32_t lastL = (int32_t)floorf(pb_kitt_leader);
    pb_kitt_leader += pb_kitt_dir * delta_ms * speed;
    if (pb_kitt_leader >= (float)len) {
        pb_kitt_dir = -pb_kitt_dir;
        pb_kitt_leader = (float)(len - 1);
    }
    if (pb_kitt_leader < 0.0f) {
        pb_kitt_dir = -pb_kitt_dir;
        pb_kitt_leader = 0.0f;
    }
    int32_t curL = (int32_t)floorf(pb_kitt_leader);
    if (lastL < 0) lastL = 0;
    if (lastL >= (int32_t)len) lastL = (int32_t)len - 1;
    if (curL < 0) curL = 0;
    if (curL >= (int32_t)len) curL = (int32_t)len - 1;
    int32_t step = (lastL <= curL) ? 1 : -1;
    for (int32_t i = lastL; ; i += step) {
        pb_buf[i] = 1.0f;
        if (i == curL) break;
    }
    float df = delta_ms * fade;
    for (uint16_t i = 0; i < len; i++) {
        pb_buf[i] -= df;
        if (pb_buf[i] < 0.0f) pb_buf[i] = 0.0f;
        float v = pb_buf[i];
        v = v * v * v;
        pb_draw_col(i, pb_hsv(0.0f, 1.0f, v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 276
// 3: edgeburst (1D)
static void pb_pat_edgeburst() {
    float t1 = pb_triangle(pb_time(0.1f));
    float inv_n = 1.0f / (float)mw;
    for (uint16_t i = 0; i < mw; i++) {
        float pct = (float)i * inv_n;
        float edge = pb_clamp(pb_triangle(pct) + t1 * 4.0f - 2.0f, 0.0f, 1.0f);
        float h = edge * edge - 0.2f;
        float v = pb_triangle(edge);
        pb_draw_col(i, pb_hsv(h, 1.0f, v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 275
// 4: marching rainbow (1D)
static void pb_pat_marching_rainbow() {
    float t1 = pb_time(0.1f);
    float t2 = pb_time(0.05f);
    float inv_n = 1.0f / (float)mw;
    for (uint16_t i = 0; i < mw; i++) {
        float pct = (float)i * inv_n;
        float w1 = pb_wave(t1 + pct);
        float h = pb_wave(pb_wave(w1) - pct);
        float w2 = pb_wave(t2 - pct * 10.0f);
        float v = w1 - w2;
        pb_draw_col(i, pb_hsv(h, 1.0f, v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 274
// 5: rainbow melt (1D)
static void pb_pat_rainbow_melt() {
    float t1 = pb_time(0.1f);
    float scale = (float)mw * 0.5f;
    for (uint16_t i = 0; i < mw; i++) {
        float c1 = 1.0f - fabsf((float)i - scale) / scale;
        float c2 = pb_wave(c1);
        float c3 = pb_wave(c2 + t1);
        float v = pb_wave(c3 + t1);
        v = v * v;
        pb_draw_col(i, pb_hsv(c1 + t1, 1.0f, v));
    }
}

// 6: _Wavy Bands 2D
static void pb_pat_wavy_bands(float delta_ms) {
    pb_wavy_timebase = fmodf(pb_wavy_timebase + delta_ms * 0.001f, 3600.0f);
    float tx = -pb_wavy_timebase * 0.25f;
    float ty =  pb_wavy_timebase * 0.5f;
    const float nColumns = 4.0f;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y0 = (float)py * inv_h;
        for (uint16_t px = 0; px < mw; px++) {
            float x = pb_aspect_x(px, 4.0f);
            float y = y0 - 0.3f * pb_perlin(x * 2.0f, y0 * 2.0f, ty, 1.618f);
            x += 0.1752f * sinf(4.0f * (tx + y));
            float h = floorf(x * nColumns);
            float v = (x * nColumns - 0.5f);
            v = pb_clamp(1.0f - 2.0f * fabsf(v - h), 0.0f, 1.0f);
            matrixleds[matrix->XY(px, py)] = pb_hsv(h / nColumns, 0.9f, powf(v, 1.25f));
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 272
// 7: _Halloween Wavy Bands 2D
static void pb_pat_halloween_wavy_bands(float delta_ms) {
    static const float myColors[10] = {
        0.02f, 0.7f, 0.04f, 0.08f, 0.025f,
        0.8f,  0.04f, 0.075f, 0.025f, 0.7f
    };
    pb_wavy_timebase = fmodf(pb_wavy_timebase + delta_ms * 0.001f, 3600.0f);
    float tx = -pb_wavy_timebase * 0.25f;
    float ty =  pb_wavy_timebase * 0.5f;
    const float nColumns = 10.0f;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y0 = (float)py * inv_h;
        for (uint16_t px = 0; px < mw; px++) {
            float x = pb_aspect_x(px, 8.0f);
            float y = y0 - 0.3f * pb_perlin(x * 2.0f, y0 * 2.0f, ty, 1.618f);
            x += 0.1752f * sinf(4.0f * (tx + y));
            float h = floorf(x * nColumns);
            float v = (x * nColumns - 0.5f);
            v = pb_clamp(1.0f - 2.0f * fabsf(v - h), 0.0f, 1.0f);
            int hi = (int)pb_mod(h, nColumns);
            if (hi < 0) hi = 0;
            if (hi >= 10) hi = 9;
            matrixleds[matrix->XY(px, py)] = pb_hsv(myColors[hi], 0.9f, powf(v, 1.25f));
        }
    }
}

// 8: xorcery 2D/3D
static void pb_pat_xorcery() {
    float t1 = pb_time(0.1f);
    float t2 = pb_time(0.1f) * PB_PI2;
    float t3 = pb_time(0.5f);
    float t4 = pb_time(0.2f) * PB_PI2;
    float m = 0.3f + pb_triangle(t1) * 0.2f;
    float s2 = sinf(t2);
    float k = (pb_triangle(t3) * 10.0f + 4.0f * sinf(t4)) / 50.0f;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        int32_t iy = (int32_t)(5.0f * (y - 0.5f) * 65536.0f);
        for (uint16_t px = 0; px < mw; px++) {
            float x = (mw > mh * 2) ? pb_triangle(pb_aspect_x(px, 3.0f)) : ((float)px / (float)mw);
            int32_t ix = (int32_t)(5.0f * (x - 0.5f) * 65536.0f);
            float xorf = (float)(ix ^ iy) * (1.0f / 65536.0f);
            float h = s2 + pb_wave(fmodf(xorf * k, m));
            float v = fmodf(fabsf(h) + fabsf(m) + t1, 1.0f);
            v = pb_triangle(v * v);
            h = pb_triangle(h) * 0.2f + (x + y) * (1.0f / 3.0f) + t1;
            v = v * v * v;
            matrixleds[matrix->XY(px, py)] = pb_hsv(h, 1.0f, v);
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 270
// 9: _Plasma 3D
static void pb_pat_plasma_3d() {
    float t1 = pb_time(0.1f);
    float wt1 = pb_wave(t1);
    float r1 = sinf(pb_time(0.1f) * PB_PI2);
    float r2 = sinf(pb_time(0.05f) * PB_PI2);
    float r3 = sinf(pb_time(0.07f) * PB_PI2);
    float zc = -1.5f + r3;
    float zc2 = zc * zc;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        float yc = (y - 0.5f) * 3.0f + r2;
        float yc2 = yc * yc + zc2;
        for (uint16_t px = 0; px < mw; px++) {
            float x = pb_aspect_x(px, 2.0f);
            float v = pb_wave(pb_frac(wt1 + x * r1 + y * r2));
            float v2 = pb_triangle(t1 * 5.0f + y + x);
            float xc = (pb_frac(x) - 0.5f) * 3.0f + r1;
            float v3 = pb_wave(sqrtf(xc * xc + yc2));
            v = (v + v2 + v3) * (1.0f / 3.0f);
            v = v * v * v;
            matrixleds[matrix->XY(px, py)] = pb_hsv(v * 0.2f + wt1 * (1.0f / 3.0f), 1.0f, v);
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 269
// 10: _honeycomb 3D
static void pb_pat_honeycomb_3d() {
    const float tf = 5.0f;
    float t1 = pb_wave(pb_time(0.15f * tf)) * PB_PI2;
    float t2 = pb_wave(pb_time(0.19f * tf)) * PB_PI2;
    float zoom = 2.0f + pb_wave(pb_time(0.1f * tf)) * 5.0f;
    float t3 = pb_wave(pb_time(0.13f * tf));
    float t4 = pb_time(0.01f * tf);
    float cz = cosf(t2 + 0.3f);
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        float cy = 1.0f + cosf(y * zoom + t2) + cz;
        for (uint16_t px = 0; px < mw; px++) {
            float x = pb_aspect_x(px, 2.0f);
            float h = (cy + sinf(x * zoom + t1)) * 0.5f;
            float v = pb_wave(h + t4);
            v = v * v * v;
            h = pb_triangle(fmodf(h, 1.0f)) * 0.5f + t3;
            matrixleds[matrix->XY(px, py)] = pb_hsv(h, 1.0f, v);
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 268
// 11: _Sierpinski Rainbow 2D
static void pb_pat_sierpinski_rainbow() {
    float t1 = pb_time(0.1f);
    float t2 = pb_time(0.13f);
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        uint32_t iy = (uint32_t)(y * 65536.0f);
        for (uint16_t px = 0; px < mw; px++) {
            float x = (mw > mh * 2) ? pb_frac(pb_aspect_x(px, 1.0f)) : ((float)px / (float)mw);
            uint32_t ix = (uint32_t)(x * 65536.0f);
            float c1 = (float)(ix & iy) * (1.0f / 65536.0f);
            float c2 = pb_wave(c1);
            float c3 = pb_wave(c2 + t1);
            float v = pb_wave(c3 + t1);
            v = v * v;
            matrixleds[matrix->XY(px, py)] = pb_hsv(c1 + t2, 1.0f, v);
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 267
// 12: _Sinpulse 3D
static void pb_pat_sinpulse_3d() {
    float t1 = pb_time(0.05f) * PB_PI2;
    float t2 = pb_time(0.09f) * PB_PI2;
    float zoom = 1.0f + pb_wave(pb_time(0.2f)) * 3.0f;
    float sz = sinf(t1 - t2);
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        float cy = 1.0f + cosf(y * zoom + t2) + sz;
        for (uint16_t px = 0; px < mw; px++) {
            float x = pb_aspect_x(px, 2.0f);
            float h = (cy + sinf(x * zoom + t1)) * 0.5f;
            float v = h * h * h;
            matrixleds[matrix->XY(px, py)] = pb_hsv(h, 1.0f, v * 0.5f);
        }
    }
}

// 13: _2D Bouncing Additive Primaries
static void pb_pat_bouncing_primaries(float delta_ms) {
    const float radius = 0.5f;
    const float inv_r = 1.0f / radius;
    float dt = delta_ms * 0.001f;
    for (int i = 0; i < 3; i++) {
        pb_ball_x[i] += pb_ball_vx[i] * dt;
        if (pb_ball_x[i] >= 1.0f || pb_ball_x[i] <= 0.0f) {
            pb_ball_x[i] = pb_clamp(pb_ball_x[i], 0.0f, 1.0f);
            pb_ball_vx[i] = -pb_ball_vx[i];
        }
        pb_ball_y[i] += pb_ball_vy[i] * dt;
        if (pb_ball_y[i] >= 1.0f || pb_ball_y[i] <= 0.0f) {
            pb_ball_y[i] = pb_clamp(pb_ball_y[i], 0.0f, 1.0f);
            pb_ball_vy[i] = -pb_ball_vy[i];
        }
    }
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        for (uint16_t px = 0; px < mw; px++) {
            float x = (mw > mh * 2) ? pb_triangle(pb_aspect_x(px, 3.0f)) : ((float)px / (float)mw);
            float c[3] = { 0.0f, 0.0f, 0.0f };
            for (int b = 0; b < 3; b++) {
                float dx = x - pb_ball_x[b];
                float dy = y - pb_ball_y[b];
                float d = sqrtf(dx * dx + dy * dy);
                if (d < radius) {
                    float s = 1.0f - d * inv_r;
                    c[b] = s * s;
                }
            }
            matrixleds[matrix->XY(px, py)] = pb_rgb(c[0], c[1], c[2]);
        }
    }
}

// 14: color twinkles (per-pixel 2D)
static void pb_pat_color_twinkles() {
    float t1 = pb_time(0.50f) * PB_PI2;
    float t2 = pb_time(0.15f) * PB_PI2;
    uint32_t idx = 0;
    for (uint16_t py = 0; py < mh; py++) {
        for (uint16_t px = 0; px < mw; px++) {
            float fi = (float)idx++;
            float h = sinf(fi * (1.0f / 3.0f) + PB_PI2 * sinf(fi * 0.5f + t1));
            float v = pb_wave(fi * (1.0f / (3.0f * PB_PI2)) + sinf(fi * 0.5f + t2));
            v = v * v * v * v;
            if (v <= 0.1f) v = 0.0f;
            matrixleds[matrix->XY(px, py)] = pb_hsv(h, 1.0f, v);
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 264
// 15: glitch bands (1D)
static void pb_pat_glitch_bands() {
    float t1 = pb_time(0.1f) * PB_PI2;
    float t2 = pb_time(0.1f);
    float t3 = pb_time(0.5f);
    float t4 = pb_time(0.2f) * PB_PI2;
    float t5 = pb_time(0.05f);
    float t6 = pb_time(0.02f);
    float s1_base = sinf(t1);
    float h_scale = pb_triangle(t3) * 10.0f + 4.0f * sinf(t4);
    float m = 0.3f + pb_triangle(t2) * 0.2f;
    float inv_n = 1.0f / (float)mw;
    float half_n = (float)mw * 0.5f;
    for (uint16_t i = 0; i < mw; i++) {
        float pct = (float)i * inv_n;
        float h = fmodf(s1_base + ((float)i - half_n) * inv_n * h_scale, m);
        float s1 = pb_triangle(t5 + pct * 5.0f);
        s1 = s1 * s1;
        float s2 = pb_triangle(t6 - pct);
        s2 = s2 * s2 * s2 * s2;
        float s = 1.0f - pb_triangle(s1 * s2);
        float v = (s1 > s2) ? 1.5f : 0.5f;
        pb_draw_col(i, pb_hsv(h, s, v));
    }
}

// 16: millipede (1D)
static void pb_pat_millipede() {
    const float speed = 20.0f;
    const float legs = 10.0f;
    float t1 = pb_time(1.0f / speed);
    float t2 = pb_time(2.0f / speed);
    float wt1 = pb_wave(t1);
    float inv_n = 1.0f / (float)mw;
    for (uint16_t i = 0; i < mw; i++) {
        float pct = (float)i * inv_n;
        float h = pct + wt1 + fmodf((pct + t2) * (legs * 0.5f), 0.5f);
        float v = pb_wave(h + t2);
        v = v * v;
        pb_draw_col(i, pb_hsv(h, 1.0f, v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 262
// 17: opposites (1D)
static void pb_pat_opposites() {
    float t1 = pb_time(6.0f / 65.536f);
    float t2 = pb_time(12.0f / 65.536f);
    float inv_n = 1.0f / (float)mw;
    for (uint16_t i = 0; i < mw; i++) {
        float pct = (float)i * inv_n;
        float w1 = pb_wave(t1 + pct);
        float w2 = pb_wave(t2 - pct);
        float w3 = pb_wave(pct + w1 + w2);
        float h = fmodf(w3, 0.3f);
        h = (h > 0.15f ? h : h + 0.5f) + t1;
        float v = (w1 + 0.1f) * (w2 + 0.1f) * (w3 + 0.1f);
        v = v * v;
        pb_draw_col(i, pb_hsv(h, 1.0f, v));
    }
}

// 18: fireflies (1D)
static void pb_pat_fireflies(float delta_ms) {
    uint16_t len = (mw < PB_MAX_1D) ? mw : PB_MAX_1D;
    uint16_t numSparks = 1 + len / 10;
    if (numSparks > PB_MAX_SPARKS) numSparks = PB_MAX_SPARKS;
    float d = delta_ms * 0.1f;
    for (uint16_t i = 0; i < len; i++) pb_buf[i] *= 0.9f;
    for (uint16_t i = 0; i < numSparks; i++) {
        if (fabsf(pb_sparks[i]) <= 0.01f) {
            pb_sparks[i] = 0.2f - pb_randf(0.4f);
            pb_sparkX[i] = pb_randf((float)len);
        }
        pb_sparks[i] *= 0.99f;
        pb_sparkX[i] += pb_sparks[i] * d;
        if (pb_sparkX[i] >= (float)len) pb_sparkX[i] = 0.0f;
        if (pb_sparkX[i] < 0.0f) pb_sparkX[i] = (float)(len - 1);
        int idx = (int)floorf(pb_sparkX[i]);
        if (idx >= 0 && idx < (int)len) pb_buf[idx] += pb_sparks[i];
    }
    for (uint16_t i = 0; i < len; i++) {
        float v = pb_buf[i];
        pb_draw_col(i, pb_hsv(0.05f, 1.0f, v * v * 10.0f));
    }
}

// 19: firework dust (per-pixel 2D)
static void pb_pat_firework_dust() {
    for (uint16_t py = 0; py < mh; py++) {
        for (uint16_t px = 0; px < mw; px++) {
            if (random16() > 65208) {
                float h = pb_randf(1.0f);
                float s = (random8(100) < 90) ? 1.0f : 0.0f;
                matrixleds[matrix->XY(px, py)] = pb_hsv(h, s, 1.0f);
            } else {
                matrixleds[matrix->XY(px, py)] = CRGB::Black;
            }
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 259
// 20: sparks (1D)
static void pb_pat_sparks(float delta_ms) {
    uint16_t len = (mw < PB_MAX_1D) ? mw : PB_MAX_1D;
    uint16_t numSparks = len / 12;
    if (numSparks < 1) numSparks = 1;
    if (numSparks > PB_MAX_SPARKS) numSparks = PB_MAX_SPARKS;
    float d = delta_ms * 0.1f;
    float friction = 1.0f / (float)len;
    float cool = (d > 0.0f) ? (0.1f / d) : 0.99f;
    if (cool > 0.99f) cool = 0.99f;
    for (uint16_t i = 0; i < len; i++) pb_buf[i] *= cool;
    for (uint16_t i = 0; i < numSparks; i++) {
        if (pb_sparks[i] <= 0.0f) {
            pb_sparks[i] = 1.0f + pb_randf(0.4f);
            pb_sparkX[i] = 0.0f;
        }
        pb_sparks[i] -= friction * d;
        if (pb_sparkX[i] < 0.0f) pb_sparkX[i] = 0.0f;
        pb_sparkX[i] += pb_sparks[i] * pb_sparks[i] * d;
        if (pb_sparkX[i] >= (float)len || pb_sparkX[i] < 0.0f) {
            pb_sparkX[i] = 0.0f;
            pb_sparks[i] = 0.0f;
        }
        int idx = (int)floorf(pb_sparkX[i]);
        if (idx >= 0 && idx < (int)len) pb_buf[idx] += pb_sparks[i];
    }
    for (uint16_t i = 0; i < len; i++) {
        float v = pb_buf[i];
        v *= v;
        pb_draw_col(i, pb_hsv(0.02f, 1.1f - v, v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 258
// 21: sparks center (1D)
static void pb_pat_sparks_center(float delta_ms) {
    uint16_t len = (mw < PB_MAX_1D) ? mw : PB_MAX_1D;
    uint16_t numSparks = len / 6;
    if (numSparks < 1) numSparks = 1;
    if (numSparks > PB_MAX_SPARKS) numSparks = PB_MAX_SPARKS;
    float mid = (float)len * 0.5f;
    float d = delta_ms * 0.1f;
    float friction = 0.5f / (float)len;
    float cool = (d > 0.0f) ? (0.1f / d) : 0.99f;
    if (cool > 0.99f) cool = 0.99f;
    for (uint16_t i = 0; i < len; i++) pb_buf[i] *= cool;
    for (uint16_t i = 0; i < numSparks; i++) {
        if (fabsf(pb_sparks[i]) < 0.001f) {
            pb_sparks[i] = 0.45f + pb_randf(0.45f * 0.66f);
            if (random8() > 127) pb_sparks[i] = -pb_sparks[i];
            pb_sparkX[i] = mid;
        }
        pb_sparks[i] -= friction * d * (pb_sparks[i] > 0.0f ? 1.0f : -1.0f);
        pb_sparkX[i] += pb_sparks[i] * d;
        if (pb_sparkX[i] >= (float)len || pb_sparkX[i] < 0.0f) {
            pb_sparkX[i] = 0.0f;
            pb_sparks[i] = 0.0f;
        }
        int idx = (int)floorf(pb_sparkX[i]);
        if (idx >= 0 && idx < (int)len) pb_buf[idx] += fabsf(pb_sparks[i]);
    }
    for (uint16_t i = 0; i < len; i++) {
        float v = pb_buf[i];
        v *= v;
        pb_draw_col(i, pb_hsv(0.63f, 1.0f - v, v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 257
// 22: blink fade (1D)
static void pb_pat_blink_fade(float delta_ms) {
    uint16_t len = (mw < PB_MAX_1D) ? mw : PB_MAX_1D;
    float dec = 0.0005f * delta_ms;
    float t = pb_time(4.6f / 65.536f);
    float inv_n = 1.0f / (float)len;
    for (uint16_t i = 0; i < len; i++) {
        pb_buf[i] -= dec;
        if (pb_buf[i] <= 0.0f) {
            pb_buf[i] = pb_randf(1.0f);
            pb_buf2[i] = t + 0.2f * pb_triangle((float)i * inv_n);
        }
        float v = pb_buf[i];
        pb_draw_col(i, pb_hsv(pb_buf2[i], 1.0f, v * v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 256
// 23: block reflections (1D)
static void pb_pat_block_reflections() {
    float t1 = pb_time(0.1f);
    float t2 = pb_time(0.1f) * PB_PI2;
    float t3 = pb_time(0.5f);
    float t4 = pb_time(0.2f) * PB_PI2;
    float s2 = sinf(t2);
    float scale = 10.0f * pb_triangle(t3) + 4.0f * sinf(t4);
    float m = 0.3f + 0.2f * pb_triangle(t1);
    float inv_n = 1.0f / (float)mw;
    float half_n = (float)mw * 0.5f;
    for (uint16_t i = 0; i < mw; i++) {
        float h = fmodf(s2 + ((float)i - half_n) * inv_n * scale, m);
        float v = fmodf(fabsf(h) + m + t1, 1.0f);
        pb_draw_col(i, pb_hsv(h, 1.0f, v * v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 255
// 24: honeycomb 2D/3D (replaced removed sparkfire)
static void pb_pat_honeycomb_2d() {
    const float tf = 5.0f;
    float f  = pb_wave(pb_time(tf * 6.6f / 65.536f)) * 5.0f + 2.0f;
    float t1 = pb_wave(pb_time(tf * 9.8f / 65.536f)) * PB_PI2;
    float t2 = pb_wave(pb_time(tf * 12.5f / 65.536f)) * PB_PI2;
    float t3 = pb_wave(pb_time(tf * 9.8f / 65.536f));
    float t4 = pb_time(tf * 0.66f / 65.536f);
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        float cy = 1.0f + cosf(y * f + t2);
        for (uint16_t px = 0; px < mw; px++) {
            float x = pb_aspect_x(px, 2.0f);
            float z = (cy + sinf(x * f + t1)) * 0.5f;
            float v = pb_wave(z + t4);
            float h = pb_triangle(z) * 0.5f + t3;
            matrixleds[matrix->XY(px, py)] = pb_hsv(h, 1.0f, v * v * v);
        }
    }
}

// 25: spiral twirls 2D
static void pb_pat_spiral_twirls() {
    float twist = pb_wave(pb_time(0.015f)) * 2.0f - 1.0f;
    float rotation = pb_time(0.02f);
    float colorShift = pb_time(0.05f);
    const float arms = 3.0f;
    const float startingColor = 0.3f;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = ((float)py * inv_h - 0.5f) * 2.0f;
        for (uint16_t px = 0; px < mw; px++) {
            float x0 = (mw > mh * 2) ? pb_frac(pb_aspect_x(px, 1.5f)) : ((float)px / (float)mw);
            float x = (x0 - 0.5f) * 2.0f;
            float dist = sqrtf(x * x + y * y);
            float angle = (atan2f(y, x) + PB_PI) * (1.0f / PB_PI2);
            angle += dist * twist * 0.5f;
            float h = angle * arms - rotation + 10.0f;
            h = h - floorf(h);
            float v = (1.01f - dist) * (h < 0.5f ? h * h * h : h);
            h = (h + startingColor) * 0.5f + colorShift;
            matrixleds[matrix->XY(px, py)] = pb_hsv(h, 1.0f, v);
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 253
// 26: _Perlin Kaleidoscope 2D
static void pb_pat_perlin_kaleidoscope(float delta_ms) {
    pb_wavy_timebase = fmodf(pb_wavy_timebase + delta_ms * 0.001f, 3600.0f);
    float t1 = pb_wavy_timebase * 0.5f;
    float theta = PB_PI * t1;
    const float slice = PB_PI / 3.0f;
    const float inv_lw = 1.0f / 0.075f;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y0 = (float)py * inv_h - 0.5f;
        for (uint16_t px = 0; px < mw; px++) {
            float x0 = ((mw > mh * 2) ? pb_frac(pb_aspect_x(px, 2.0f)) : ((float)px / (float)mw)) - 0.5f;
            float r = sqrtf(x0 * x0 + y0 * y0);
            float angle = fabsf(theta + pb_mod(atan2f(y0, x0), slice) - slice);
            float x = r * cosf(angle);
            float y = r * sinf(angle);
            float lr = pb_perlin_fbm(x, y, t1, 1.15f, 0.15f, 2);
            float lg = pb_perlin_fbm(y, x, t1, 0.5f, 0.1f, 2);
            float lb = pb_perlin_fbm(t1, x, y, 0.25f, 0.15f, 2);
            float cr = 2.0f - fabsf(y - lr) * inv_lw;
            float cg = 2.0f - fabsf(y - lg) * inv_lw;
            float cb = 2.0f - fabsf(y - lb) * inv_lw;
            matrixleds[matrix->XY(px, py)] = pb_rgb(cr, cg, cb);
        }
    }
}

// 28: _Matrix Green Waterfall 2D
static void pb_pat_matrix_waterfall() {
    float t1 = 20.0f * (pb_time(0.25f) + 0.02f);
    float w = 11.0f + 0.5f * pb_time(0.3f);
    float inv_h = 1.0f / (float)mh;
    for (uint16_t px = 0; px < mw; px++) {
        float x = pb_aspect_x(px, 2.0f);
        float wx = pb_wave(x * w);
        if (wx < 0.05f) wx = 0.05f;
        for (uint16_t py = 0; py < mh; py++) {
            float y = (float)py * inv_h;
            float v = pb_mod(y - t1, wx);
            v = v * v;
            float s = 1.0f - ((v > 0.8f) ? (1.0f / 12.0f) : 0.0f);
            matrixleds[matrix->XY(px, py)] = pb_hsv(0.3333f, s, v);
        }
    }
}

// 29: _Matrix rain 2D
static void pb_pat_matrix_rain(float delta_ms) {
    uint16_t len = (mw < PB_MAX_1D) ? mw : PB_MAX_1D;
    float dt_scale = delta_ms * (1.0f / 30.0f);
    for (uint16_t i = 0; i < len; i++) {
        if (pb_buf[i] >= 0.0f) {
            pb_buf[i] += pb_buf2[i] * dt_scale;
            if (pb_buf[i] >= (float)mh) pb_buf[i] = -1.0f;
        }
    }
    uint16_t spawns = 1 + len / 40;
    for (uint16_t s = 0; s < spawns; s++) {
        if (random8(10) < 4) {
            uint16_t c = random16(len);
            if (pb_buf[c] < 0.0f) {
                pb_buf[c] = 0.0f;
                pb_buf2[c] = 0.2f + pb_randf(0.3f);
            }
        }
    }
    float inv_h = 1.0f / (float)mh;
    for (uint16_t px = 0; px < len; px++) {
        int head = (int)floorf(pb_buf[px]);
        float h = 0.35f + pb_frac((float)px * 0.6180339f) * 0.22f;
        for (uint16_t py = 0; py < mh; py++) {
            int idx = matrix->XY(px, py);
            if (head == (int)py) {
                float v = pb_clamp(1.4f - (float)py * inv_h, 0.0f, 1.0f);
                v = v * v * v * v;
                matrixleds[idx] = pb_hsv(h, 1.0f, v);
            } else {
                matrixleds[idx].nscale8(180);
            }
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 249
// 30: _perlin fire wind tunnel
static void pb_pat_perlin_fire_tunnel() {
    float t1 = pb_time(0.1f);
    float t2 = pb_time(0.07f);
    float t3 = pb_time(0.133f);
    float noiseTime = pb_time(8.0f) * 256.0f;
    float noiseYTime = pb_time(6.0f) * 256.0f;
    float wt3 = pb_wave(t3);
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y0 = (float)py * inv_h - 0.5f;
        float wobble = 0.25f * sinf(((y0 - 0.5f) + t2 + wt3) * PB_PI2) * 0.15f * (1.0f - y0);
        for (uint16_t px = 0; px < mw; px++) {
            float x = ((mw > mh * 2) ? pb_frac(pb_aspect_x(px, 2.0f)) : ((float)px / (float)mw)) - 0.5f + wobble;
            float y = y0;
            float hyp = sqrtf(x * x + y * y);
            if (hyp < 0.02f) hyp = 0.02f;
            float theta = t1 * PB_PI2 + 1.0f / hyp;
            float ct = cosf(theta), st = sinf(theta);
            float rx = ct * x - st * y;
            float ry = st * x + ct * y;
            float v = fabsf(pb_perlin_ridge(rx, ry * 0.5f + noiseYTime, noiseTime, 1.75f, 0.75f, 1.0f, 2));
            v = pb_clamp(v, 0.0f, 1.0f);
            matrixleds[matrix->XY(px, py)] = pb_hsv(0.1f * v, 1.75f - v, v * v * v);
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 248
// 31: _Coronal Mass Ejection 2D sliders
static void pb_pat_cme() {
    float t1 = pb_time(0.2f);
    float noiseTime = pb_time(10.0f) * 256.0f;
    float noiseYTime = pb_time(8.0f) * 256.0f;
    const float densityPiConv = 3.0f / PB_PI;
    const float coreSize = 0.1f, c2 = 0.025f;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y0 = (float)py * inv_h - 0.5f;
        for (uint16_t px = 0; px < mw; px++) {
            float x0 = ((mw > mh * 2) ? pb_frac(pb_aspect_x(px, 2.0f)) : ((float)px / (float)mw)) - 0.5f;
            float r = sqrtf(x0 * x0 + y0 * y0);
            float ang = atan2f(y0, x0) * densityPiConv;
            float v = 1.0f - pb_perlin_turb(ang, r - noiseYTime, noiseTime, 2.0f, 0.25f, 2);
            float a = pb_smoothstep(0.675f, 1.0f, v);
            float b = 1.0f - ((r * v) - c2) / coreSize;
            v = (a > b) ? a : b;
            v = pb_clamp(v, 0.0f, 1.0f);
            v = v * v * v;
            matrixleds[matrix->XY(px, py)] = pb_hsv(t1 - 0.125f * v, 6.5f * r - v, v);
        }
    }
}

// 32: _Line Dancer 2D
static void pb_pat_line_dancer(float delta_ms) {
    pb_wavy_timebase = fmodf(pb_wavy_timebase + delta_ms * 0.001f, 1000.0f);
    float t1 = pb_wavy_timebase * 4.6f;
    float zoom = pb_wave(pb_time(0.075f));
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h - 0.5f;
        for (uint16_t px = 0; px < mw; px++) {
            float x = ((mw > mh * 2) ? pb_frac(pb_aspect_x(px, 2.0f)) : ((float)px / (float)mw)) - 0.5f;
            float radius = 1.75f - sqrtf(x * x + y * y) * 2.4f;
            float theta = radius * radius * sinf(radius + t1);
            float rx = cosf(theta) * x - sinf(theta) * y;
            float b = 1.0f - pb_wave(rx * 4.6f * zoom);
            float h = rx * zoom + zoom + theta * (1.0f / PB_PI2);
            matrixleds[matrix->XY(px, py)] = pb_hsv(h, 1.0f, b * b);
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 246
// 33: _Shimmer Crossfade 2D
static void pb_pat_shimmer_crossfade() {
    const float secPerMode = 5.0f;
    const float xFadePct = 0.3f;
    float modeTime = pb_time(secPerMode * 3.0f / 65.536f) * 3.0f;
    float pctX = (pb_frac(modeTime) - (1.0f - xFadePct)) / xFadePct;
    if (pctX < 0.0f) pctX = 0.0f;
    float xThresh = pb_wave((pctX - 0.5f) * 0.5f);

    float m = pb_clamp(tanf(pb_time(secPerMode / 65.536f) * PB_PI2), -180.0f, 180.0f);
    float inv_m_norm = 1.0f / sqrtf(m * m + 1.0f);
    float t1 = pb_time(3.3f / 65.536f) * PB_PI2;
    float t2 = pb_time(6.0f / 65.536f) * PB_PI2;
    float z = 1.0f + pb_wave(pb_time(13.0f / 65.536f)) * 5.0f;
    float phi = PB_PI2 * pb_time(8.0f / 65.536f);
    float cp = cosf(phi), sp = sinf(phi);
    float t20 = pb_time(3.0f / 65.536f);
    float blocks = 0.5f + 2.0f * pb_wave(t20);

    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        for (uint16_t px = 0; px < mw; px++) {
            float x = (mw > mh * 2) ? pb_frac(pb_aspect_x(px, 2.0f)) : ((float)px / (float)mw);
            int skew = (pb_randf(1.0f) < xThresh) ? 1 : 0;
            int mode = ((int)floorf(modeTime) + skew) % 3;
            CRGB c;
            if (mode == 0) {
                float dist = fabsf(-m * x + y + (m - 1.0f) * 0.5f) * inv_m_norm;
                float v = pb_clamp((0.2f - dist) * 5.0f, 0.0f, 1.0f);
                c = pb_hsv(0.0f, 0.0f, v * v);
            } else if (mode == 1) {
                float h = (1.0f + sinf(x * z + t1) + cosf(y * z + t2)) * 0.5f;
                c = pb_hsv(h, 1.0f, h * h * h * 0.5f);
            } else {
                float dx = x - 0.5f, dy = y - 0.5f;
                float rx = dx * cp - dy * sp + 1.5f;
                float ry = dy * cp + dx * sp + 1.0f;
                float h = (rx + ry - t20 - 1.0f) * 0.05f;
                int chk = (1 + (int)floorf(1.0f + rx * blocks) + (int)floorf(1.0f + ry * blocks)) & 1;
                c = pb_hsv(h, 1.0f, (chk == 0) ? 1.0f : 0.0f);
            }
            matrixleds[matrix->XY(px, py)] = c;
        }
    }
}

// 34: _Doom Fire (v2.0) 2D
static void pb_pat_doom_fire(float delta_ms) {
    pb_sim_timer += delta_ms;
    const uint16_t lastRow = PB_FIRE_H - 1;
    const uint16_t lastCol = PB_FIRE_W - 1;
    if (pb_sim_timer > 55.0f) {
        pb_sim_timer = 0.0f;
        uint8_t src = pb_fire_cur;
        uint8_t dst = 1 - pb_fire_cur;
        pb_fire_cur = dst;
        if (pb_randf(1.0f) < 0.5f) pb_fire_wind = (int8_t)(random8(3)) - 1;
        for (uint16_t x = 1; x < lastCol; x++) {
            for (uint16_t y = 0; y < lastRow; y++) {
                float r = pb_randf(0.24f) * ((float)(y + 1) / (float)lastRow);
                float windFx = fabsf((float)lastRow * 0.5f - (float)y) / (float)lastRow;
                int wx = (int)x + ((pb_randf(1.0f) < 0.5f - windFx) ? pb_fire_wind : 0);
                if (wx < 0) wx = 0;
                if (wx >= (int)PB_FIRE_W) wx = PB_FIRE_W - 1;
                float v = pb_fire[src][wx][y + 1] - r;
                pb_fire[dst][x][y] = (v > 0.0f) ? v : 0.0f;
            }
        }
        float tw = pb_triangle(pb_time(0.3f));
        for (uint16_t i = 0; i < PB_FIRE_W; i++) {
            pb_fire[dst][i][lastRow] = 0.9f + pb_wave(tw + (float)i / (float)PB_FIRE_W) * (1.0f / 3.0f);
        }
    }
    uint8_t cur = pb_fire_cur;
    uint16_t fw = PB_FIRE_W - 2;
    for (uint16_t py = 0; py < mh; py++) {
        uint16_t fy = (uint16_t)((uint32_t)py * (PB_FIRE_H - 1) / mh);
        if (fy >= PB_FIRE_H) fy = PB_FIRE_H - 1;
        for (uint16_t px = 0; px < mw; px++) {
            uint16_t fx = 1 + (px % fw);
            float bri = pb_fire[cur][fx][fy];
            bri = bri * bri * bri;
            matrixleds[matrix->XY(px, py)] = pb_hsv(0.05f * bri, 1.3f - bri * 0.25f, bri);
        }
    }
}

// 35: _Ice Floes 2D
static void pb_pat_ice_floes(float delta_ms) {
    pb_sim_timer += delta_ms;
    if (pb_sim_timer > 60.0f) {
        pb_sim_timer = 0.0f;
        for (int i = 0; i < 4; i++) {
            pb_floe[i][0] = pb_frac(pb_floe[i][0] + pb_floe[i][2] * 0.575f);
            pb_floe[i][1] = pb_frac(pb_floe[i][1] + pb_floe[i][3]);
        }
    }
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        for (uint16_t px = 0; px < mw; px++) {
            float x = (mw > mh * 2) ? pb_frac(pb_aspect_x(px, 2.5f)) : ((float)px / (float)mw);
            float minD = 1.0f;
            float h = 0.6667f;
            for (int i = 0; i < 4; i++) {
                float dx = fabsf(pb_floe[i][0] - x);
                float dy = fabsf(pb_floe[i][1] - y);
                if (dx > 0.5f) dx = 1.0f - dx;
                if (dy > 0.5f) dy = 1.0f - dy;
                float r = sqrtf(dx * dx + dy * dy);
                if (r <= minD) {
                    h = (fabsf(r - minD) < 0.12f) ? 0.6667f : (0.55f + r * 0.15f);
                    minD = r;
                }
            }
            float bri = 1.0f - minD;
            bri = bri * bri * bri;
            matrixleds[matrix->XY(px, py)] = pb_hsv(h, (h == 0.6667f) ? 1.0f : (1.21f - bri), bri);
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 243
// 36: _Traffic 2D
static void pb_pat_traffic(float delta_ms) {
    pb_wavy_timebase = fmodf(pb_wavy_timebase + delta_ms / (1000.0f * 2.25f), 3600.0f);
    float t1 = 0.4f + fmodf(pb_wavy_timebase * (1.0f / 3.0f), 16.0f);
    float yWeight = 0.005f * sinf(pb_wavy_timebase);
    float xWeight = 1.0f - yWeight;
    const float lineWidth = 0.0775f;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y0 = (float)py * inv_h - 0.5f;
        for (uint16_t px = 0; px < mw; px++) {
            float x0 = pb_aspect_x(px, 2.0f) - 0.5f;
            float x = x0 * xWeight + y0 * yWeight;
            float y = y0 * xWeight - x0 * yWeight;
            x = fabsf(pb_mod(x * 4.0f, 2.0f) - 1.0f) * 4.0f;
            y = fabsf(pb_mod(y * 4.0f, 2.0f) - 1.0f) * 4.0f;
            float c = lineWidth / (lineWidth + fabsf(sinf(t1 * (x + y))));
            matrixleds[matrix->XY(px, py)] = pb_hsv(pb_wavy_timebase + c * 0.25f, 1.5f - c, c * c);
        }
    }
}

// 38: color fade pulse (1D)
static void pb_pat_color_fade_pulse() {
    float t1 = pb_time(0.01f);
    float t2 = pb_time(0.02f);
    float t3 = pb_time(0.1f);
    float inv_n = 1.0f / (float)mw;
    for (uint16_t i = 0; i < mw; i++) {
        float pct = (float)i * inv_n;
        float h = pct * 2.0f - t1;
        float v = pb_triangle(pct * 4.0f + t2);
        v = v * v * v * v;
        float s = pb_wave(pct * 0.5f + t3);
        pb_draw_col(i, pb_hsv(h, s, v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 240
// 39: color twinkle bounce (1D)
static void pb_pat_color_twinkle_bounce() {
    float s1 = 5.0f * sinf(pb_time(0.05f) * PB_PI2);
    float t2 = pb_time(0.1f);
    for (uint16_t i = 0; i < mw; i++) {
        float sv = sinf((float)i * 0.5f + s1);
        float h = 1.0f + sv + t2;
        float v = (1.0f + sv) * 0.5f;
        v = v * v * v * v;
        pb_draw_col(i, pb_hsv(h, 1.0f, v));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 239
// 40: green ripple reflections (1D)
static void pb_pat_green_ripple() {
    const float PI10 = PB_PI2 * 5.0f;
    const float PI6  = PB_PI2 * 3.0f;
    float t1 = pb_time(0.03f) * PB_PI2;
    float t2 = pb_time(0.05f) * PB_PI2;
    float s3 = sinf(pb_time(0.04f) * PB_PI2);
    float inv_n = 1.0f / (float)mw;
    for (uint16_t i = 0; i < mw; i++) {
        float pct = (float)i * inv_n;
        float a = sinf(pct * PI10 + t1);
        a = a * a;
        float b = sinf(pct * PI6 - t2);
        float c = pb_triangle((pct * 3.0f + s3) * 0.5f);
        float v = (a + b + c) * (1.0f / 3.0f);
        pb_draw_col(i, pb_hsv(0.3f, a, v * v));
    }
}

// 41: rainbow fonts (1D)
static void pb_pat_rainbow_fonts() {
    float t1 = pb_time(0.1f);
    float scale = (float)mw * 0.5f;
    float offset = sinf(pb_time(0.2f) * PB_PI2) * (float)mw * 0.1f;
    for (uint16_t i = 0; i < mw; i++) {
        float c1 = 1.0f - fabsf(((float)i + offset) - scale) / scale;
        float c2 = pb_wave(c1);
        float c3 = pb_wave(c2 + t1);
        pb_draw_col(i, pb_hsv(c3, 1.0f, 1.0f));
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 237
// 42: spin cycle (1D)
static void pb_pat_spin_cycle() {
    float t1 = pb_time(0.1f);
    float wt1 = pb_wave(t1);
    float inv_n = 1.0f / (float)mw;
    for (uint16_t i = 0; i < mw; i++) {
        float pct = (float)i * inv_n;
        float h = fmodf(pct * (5.0f * wt1 + 5.0f) + 2.0f * wt1, 0.5f) + t1;
        float v = pb_triangle(5.0f * pct + 10.0f * t1);
        pb_draw_col(i, pb_hsv(h, 1.0f, v * v * v));
    }
}

// 43: cube fire 3D
static void pb_pat_cube_fire_3d() {
    float t1 = pb_time(0.1f);
    float wt1 = pb_wave(t1);
    float wt2 = pb_wave(pb_time(0.13f));
    float wt3 = pb_wave(pb_time(0.085f));
    float wz = pb_wave(wt3);
    float scale = (0.5f + wt1) * 0.5f;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        float wy = pb_wave(y * scale + wt2) * wz;
        for (uint16_t px = 0; px < mw; px++) {
            float x = pb_aspect_x(px, 2.0f);
            float h = (x + y) * 0.2f + t1;
            float v = 10.0f * pb_wave(x * scale + wt1) * wy;
            float s = v - 1.0f;
            v = v * v * v;
            matrixleds[matrix->XY(px, py)] = pb_hsv(h, s, v);
        }
    }
}

// MARKED FOR DELETION (replace with a better demo in the same slot later) - slot 235
// 44: fast pulse 2D/3D
static void pb_pat_fast_pulse() {
    float t1 = pb_time(0.1f);
    float base = 3.0f * pb_wave(t1);
    float a = sinf(pb_time(0.10f) * PB_PI2);
    float b = sinf(pb_time(0.05f) * PB_PI2);
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        float by = base + b * y;
        for (uint16_t px = 0; px < mw; px++) {
            float x = pb_aspect_x(px, 2.0f);
            float v = pb_triangle(by + a * x);
            float v2 = v * v;
            v = v2 * v2 * v;
            matrixleds[matrix->XY(px, py)] = pb_hsv(t1, (v < 0.8f) ? 1.0f : 0.0f, v);
        }
    }
}

// 45: pulse 2D
static void pb_pat_pulse_2d() {
    float t1 = pb_time(3.3f / 65.536f) * PB_PI2;
    float t2 = pb_time(6.0f / 65.536f) * PB_PI2;
    float z = 1.0f + pb_wave(pb_time(13.0f / 65.536f)) * 5.0f;
    float inv_h = 1.0f / (float)mh;
    for (uint16_t py = 0; py < mh; py++) {
        float y = (float)py * inv_h;
        float cy = 1.0f + cosf(y * z + t2);
        for (uint16_t px = 0; px < mw; px++) {
            float x = pb_aspect_x(px, 2.0f);
            float h = (cy + sinf(x * z + t1)) * 0.5f;
            matrixleds[matrix->XY(px, py)] = pb_hsv(h, 1.0f, h * h * h * 0.5f);
        }
    }
}

// 46: _Swirlpool 2D (24x12 canvas in pb_fire[0..1], tiled across 350x12)
static void pb_pat_swirlpool() {
    const uint16_t cw = 24, ch = 12;
    float swirlWave = pb_triangle(pb_time(1.0f));
    float baseAng = pb_time(0.02f) * PB_PI2;
    float cTime = pb_time(1.0f + 0.5f * pb_triangle(pb_time(2.0f)));
    for (uint16_t x = 0; x < cw; x++)
        for (uint16_t y = 0; y < ch; y++)
            pb_fire[0][x][y] *= 0.96f;
    for (int arc = 0; arc < 8; arc++) {
        float po = (float)arc * (PB_PI2 / 8.0f);
        float ang = baseAng + po;
        float sw = 1.0f - swirlWave * 1.4142135f;
        float x = 0.5f + 0.25f * (sinf(ang) + sinf(po) * sw);
        float y = 0.5f + 0.25f * (cosf(ang) + cosf(po) * sw);
        int ix = (int)floorf(x * (float)cw);
        int iy = (int)floorf(y * (float)ch);
        if (ix >= 0 && ix < (int)cw && iy >= 0 && iy < (int)ch) {
            pb_fire[0][ix][iy] = 1.0f;
            pb_fire[1][ix][iy] = ((float)arc / 8.0f) + cTime;
        }
    }
    for (uint16_t py = 0; py < mh; py++) {
        uint16_t fy = (uint16_t)((uint32_t)py * ch / mh);
        if (fy >= ch) fy = ch - 1;
        for (uint16_t px = 0; px < mw; px++) {
            uint16_t fx = px % cw;
            float v = pb_fire[0][fx][fy];
            matrixleds[matrix->XY(px, py)] = pb_hsv(pb_fire[1][fx][fy], 1.0f, v * v);
        }
    }
}

// 47: _Raindrops 2D (64x12 ripple sim in pb_fire[0..1], tiled across 350x12)
static void pb_pat_raindrops(float delta_ms) {
    const uint16_t rw = 64, rh = 12;
    pb_drop_timer += delta_ms;
    if (pb_drop_timer > pb_next_drop) {
        uint16_t rx = 1 + random16(rw - 2);
        uint16_t ry = 1 + random16(rh - 2);
        pb_fire[pb_fire_cur][rx][ry] = 1.0f;
        if (rx > 1)      pb_fire[pb_fire_cur][rx - 1][ry] = pb_clamp(pb_fire[pb_fire_cur][rx - 1][ry] + 0.65f, -1.0f, 1.0f);
        if (rx < rw - 2) pb_fire[pb_fire_cur][rx + 1][ry] = pb_clamp(pb_fire[pb_fire_cur][rx + 1][ry] + 0.65f, -1.0f, 1.0f);
        if (ry > 1)      pb_fire[pb_fire_cur][rx][ry - 1] = pb_clamp(pb_fire[pb_fire_cur][rx][ry - 1] + 0.65f, -1.0f, 1.0f);
        if (ry < rh - 2) pb_fire[pb_fire_cur][rx][ry + 1] = pb_clamp(pb_fire[pb_fire_cur][rx][ry + 1] + 0.65f, -1.0f, 1.0f);
        pb_next_drop = 70.0f + pb_randf(160.0f);
        pb_drop_timer = 0.0f;
    }
    pb_sim_timer += delta_ms;
    if (pb_sim_timer > 30.0f) {
        pb_sim_timer = 0.0f;
        uint8_t src = pb_fire_cur;
        uint8_t dst = 1 - pb_fire_cur;
        pb_fire_cur = dst;
        for (uint16_t x = 1; x < rw - 1; x++) {
            for (uint16_t y = 1; y < rh - 1; y++) {
                float val = (pb_fire[src][x - 1][y] + pb_fire[src][x + 1][y] +
                             pb_fire[src][x][y - 1] + pb_fire[src][x][y + 1]) * 0.50f - pb_fire[dst][x][y];
                pb_fire[dst][x][y] = pb_clamp(val * 0.955f, -1.0f, 1.0f);
            }
        }
    }
    uint8_t cur = pb_fire_cur;
    for (uint16_t py = 0; py < mh; py++) {
        uint16_t fy = (uint16_t)((uint32_t)py * rh / mh);
        if (fy >= rh) fy = rh - 1;
        for (uint16_t px = 0; px < mw; px++) {
            uint16_t fx = px % rw;
            float w = pb_fire[cur][fx][fy];
            float bri = pb_clamp(0.26f + w * 2.6f + fabsf(w) * 1.4f, 0.14f, 1.0f);
            float bg = 0.58f + 0.08f * pb_wave((float)fx * 0.06f + (float)fy * 0.14f);
            matrixleds[matrix->XY(px, py)] = pb_hsv(bg, 1.25f - bri * 0.70f, bri);
        }
    }
}

static void pb_reset(uint32_t demo) {
    pb_now_ms = 0;
    pb_wavy_timebase = 0.0f;
    pb_sim_timer = 9999.0f;
    pb_drop_timer = 9999.0f;
    pb_next_drop = 200.0f;
    memset(pb_buf, 0, sizeof(pb_buf));
    memset(pb_buf2, 0, sizeof(pb_buf2));
    memset(pb_sparks, 0, sizeof(pb_sparks));
    memset(pb_sparkX, 0, sizeof(pb_sparkX));
    uint16_t len = (mw < PB_MAX_1D) ? mw : PB_MAX_1D;
    if (len == 0) return;
    if (demo == 2) {
        pb_kitt_leader = 0.0f;
        pb_kitt_dir = 1.0f;
    } else if (demo == 13) {
        for (int i = 0; i < 3; i++) {
            pb_ball_x[i] = (float)i / 3.0f + pb_randf(1.0f / 3.0f);
            pb_ball_y[i] = (float)i / 3.0f + pb_randf(1.0f / 3.0f);
            pb_ball_vx[i] = 0.35f + pb_randf(0.4f);
            pb_ball_vy[i] = 0.35f + pb_randf(0.4f);
        }
    } else if (demo == 20) {
        for (uint16_t i = 0; i < PB_MAX_SPARKS; i++) {
            pb_sparkX[i] = pb_randf((float)len);
            pb_sparks[i] = 1.0f * (1.0f - pb_sparkX[i] / (float)len) + pb_randf(0.4f);
        }
    } else if (demo == 21) {
        float mid = (float)len * 0.5f;
        for (uint16_t i = 0; i < PB_MAX_SPARKS; i++) {
            pb_sparkX[i] = pb_randf((float)len);
            pb_sparks[i] = 0.45f * (1.0f - fabsf(pb_sparkX[i] - mid) / mid) + pb_randf(0.45f * 0.66f);
            if (pb_sparkX[i] < mid) pb_sparks[i] = -pb_sparks[i];
        }
    } else if (demo == 29) {
        for (uint16_t i = 0; i < len; i++) pb_buf[i] = -1.0f;
        matrix->clear();
    } else if (demo == 34) {
        memset(pb_fire, 0, sizeof(pb_fire));
        pb_fire_cur = 0;
        pb_fire_wind = 0;
        for (uint16_t i = 0; i < PB_FIRE_W; i++) {
            pb_fire[0][i][PB_FIRE_H - 1] = 1.0f;
            pb_fire[1][i][PB_FIRE_H - 1] = 1.0f;
        }
    } else if (demo == 35) {
        for (int i = 0; i < 4; i++) {
            pb_floe[i][0] = pb_randf(1.0f);
            pb_floe[i][1] = pb_randf(1.0f);
            pb_floe[i][2] = pb_randf(0.02f) - 0.05f;
            pb_floe[i][3] = 0.015f * (pb_randf(1.0f) - 0.5f);
        }
    } else if (demo == 46 || demo == 47) {
        memset(pb_fire, 0, sizeof(pb_fire));
        pb_fire_cur = 0;
    }
}

static void pb_render(uint32_t demo, float delta_ms) {
    if (mw == 0 || mh == 0) return;
    pb_now_ms += (uint32_t)delta_ms;
    switch (demo) {
    case 0: pb_pat_color_bands(); break;
    case 1: pb_pat_slow_color_shift(); break;
    case 2: pb_pat_kitt(delta_ms); break;
    case 3: pb_pat_edgeburst(); break;
    case 4: pb_pat_marching_rainbow(); break;
    case 5: pb_pat_rainbow_melt(); break;
    case 6: pb_pat_wavy_bands(delta_ms); break;
    case 7: pb_pat_halloween_wavy_bands(delta_ms); break;
    case 8:  pb_pat_xorcery(); break;
    case 9:  pb_pat_plasma_3d(); break;
    case 10: pb_pat_honeycomb_3d(); break;
    case 11: pb_pat_sierpinski_rainbow(); break;
    case 12: pb_pat_sinpulse_3d(); break;
    case 13: pb_pat_bouncing_primaries(delta_ms); break;
    case 14: pb_pat_color_twinkles(); break;
    case 15: pb_pat_glitch_bands(); break;
    case 16: pb_pat_millipede(); break;
    case 17: pb_pat_opposites(); break;
    case 18: pb_pat_fireflies(delta_ms); break;
    case 19: pb_pat_firework_dust(); break;
    case 20: pb_pat_sparks(delta_ms); break;
    case 21: pb_pat_sparks_center(delta_ms); break;
    case 22: pb_pat_blink_fade(delta_ms); break;
    case 23: pb_pat_block_reflections(); break;
    case 24: pb_pat_honeycomb_2d(); break;
    case 25: pb_pat_spiral_twirls(); break;
    case 26: pb_pat_perlin_kaleidoscope(delta_ms); break;
    case 28: pb_pat_matrix_waterfall(); break;
    case 29: pb_pat_matrix_rain(delta_ms); break;
    case 30: pb_pat_perlin_fire_tunnel(); break;
    case 31: pb_pat_cme(); break;
    case 32: pb_pat_line_dancer(delta_ms); break;
    case 33: pb_pat_shimmer_crossfade(); break;
    case 34: pb_pat_doom_fire(delta_ms); break;
    case 35: pb_pat_ice_floes(delta_ms); break;
    case 36: pb_pat_traffic(delta_ms); break;
    case 38: pb_pat_color_fade_pulse(); break;
    case 39: pb_pat_color_twinkle_bounce(); break;
    case 40: pb_pat_green_ripple(); break;
    case 41: pb_pat_rainbow_fonts(); break;
    case 42: pb_pat_spin_cycle(); break;
    case 43: pb_pat_cube_fire_3d(); break;
    case 44: pb_pat_fast_pulse(); break;
    case 45: pb_pat_pulse_2d(); break;
    case 46: pb_pat_swirlpool(); break;
    case 47: pb_pat_raindrops(delta_ms); break;
    default: break;
    }
}

#endif // PIXELBLAZE_H
