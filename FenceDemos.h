#ifndef FENCE_DEMOS_H
#define FENCE_DEMOS_H

#include <math.h>
#include <stdint.h>
#include <string.h>

static uint32_t fd_now_ms = 0;
static float    fd_now_ms_f = 0.0f;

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

static inline void fd_set_px_clip(int x, int y, CRGB c) {
    if (x < 0 || x >= (int)mw || y < 0 || y >= (int)mh) return;
    matrixleds[matrix->XY((uint16_t)x, (uint16_t)y)] = c;
}

static inline void fd_add_px_clip(int x, int y, CRGB c) {
    if (x < 0 || x >= (int)mw || y < 0 || y >= (int)mh) return;
    matrixleds[matrix->XY((uint16_t)x, (uint16_t)y)] += c;
}


// ============================================================================
// 0: Santa & Reindeer over Pine Forest (slot 180)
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

// ============================================================================
// 1: Sonic the Hedgehog (slot 181)
// Source:  Clean-room 12px-tall Sonic run, speed-blur, skid, spin-dash roll,
//          spinning gold rings, and edge bumper springs for 350x12
// Author:  Written fresh for NeoMatrix-FastLED-IR (Marc MERLIN / Antigravity)
// License: Apache v2.0 (project license)
// ============================================================================
static constexpr uint8_t FD_SONIC_MAX_RINGS  = 21;
static constexpr uint8_t FD_SONIC_MAX_SPARKS = 32;
static constexpr uint8_t FD_SONIC_TRAIL_LEN  = 10;

enum FDSonicMode : uint8_t {
    FD_SONIC_RUN = 0,
    FD_SONIC_SKID = 1,
    FD_SONIC_SPINDASH = 2,
    FD_SONIC_ROLL = 3
};

struct FDSonicRing {
    int16_t x;
    int8_t  y;
    bool    active;
};
struct FDSonicSpark {
    float   x, y, vx, vy;
    uint8_t life;
    CRGB    col;
};
struct FDSonicTrail {
    float   x, y;
    uint8_t life;
    bool    rolling;
};

static FDSonicRing  fd_sonic_rings[FD_SONIC_MAX_RINGS];
static FDSonicSpark fd_sonic_sparks[FD_SONIC_MAX_SPARKS];
static FDSonicTrail fd_sonic_trail[FD_SONIC_TRAIL_LEN];
static uint8_t      fd_sonic_ring_cnt   = 0;
static uint8_t      fd_sonic_spark_next = 0;
static uint8_t      fd_sonic_trail_next = 0;
static float        fd_sonic_x          = 12.0f;
static float        fd_sonic_y_off      = 0.0f; // <= 0 when airborne
static float        fd_sonic_vx         = 0.045f;
static float        fd_sonic_vy         = 0.0f;
static int8_t       fd_sonic_dir        = 1;    // +1 right, -1 left
static FDSonicMode  fd_sonic_mode       = FD_SONIC_RUN;
static float        fd_sonic_state_ms   = 0.0f;
static float        fd_sonic_state_dist = 0.0f;
static float        fd_sonic_next_trick = 95.0f;
static float        fd_sonic_trail_acc  = 0.0f;
static float        fd_sonic_spring_l   = 0.0f;
static float        fd_sonic_spring_r   = 0.0f;
static uint8_t      fd_sonic_rings_held = 0;
static float        fd_sonic_invuln_ms  = 0.0f;
static float        fd_sonic_dead_ms    = 0.0f;
static float        fd_sonic_bug_x[4]   = { 95.0f, 170.0f, 245.0f, 320.0f };
static int8_t       fd_sonic_bug_dir[4] = { -1, 1, -1, 1 };
static bool         fd_sonic_bug_alive[4] = { true, true, true, true };

static void fd_sonic_spawn_spark(float x, float y, float vx, float vy, CRGB col, uint8_t life) {
    FDSonicSpark &p = fd_sonic_sparks[fd_sonic_spark_next++ % FD_SONIC_MAX_SPARKS];
    p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.col = col; p.life = life;
}

static void fd_sonic_place_rings() {
    fd_sonic_ring_cnt = 0;
    int ground_y = (mh > 1) ? ((int)mh - 1) : 0;
    int ring_y = (ground_y >= 6) ? (ground_y - 5) : 0;
    int margin = (mw >= 40) ? 24 : 8;
    int span = (int)mw - 2 * margin;
    if (span < 12) return;

    int clusters = (mw >= 180) ? 3 : ((mw >= 100) ? 2 : 1);
    for (int c = 0; c < clusters && fd_sonic_ring_cnt < FD_SONIC_MAX_RINGS; c++) {
        int cx = (clusters > 1) ? (margin + 12 + (c * (span - 24)) / (clusters - 1)) : (margin + span / 2);
        for (int k = -1; k <= 1 && fd_sonic_ring_cnt < FD_SONIC_MAX_RINGS; k++) {
            int rx = cx + k * 7;
            if (rx < margin - 4 || rx > (int)mw - margin) continue;
            fd_sonic_rings[fd_sonic_ring_cnt].x = (int16_t)rx;
            fd_sonic_rings[fd_sonic_ring_cnt].y = (int8_t)((k == 0 && ring_y > 1) ? (ring_y - 1) : ring_y);
            fd_sonic_rings[fd_sonic_ring_cnt].active = true;
            fd_sonic_ring_cnt++;
        }
    }
}

static void fd_sonic_init() {
    matrix->clear();
    fd_sonic_x          = (mw >= 40) ? 14.0f : 2.0f;
    fd_sonic_y_off      = 0.0f;
    fd_sonic_dir        = 1;
    fd_sonic_vx         = 0.042f;
    fd_sonic_vy         = 0.0f;
    fd_sonic_mode       = FD_SONIC_RUN;
    fd_sonic_state_ms   = 0.0f;
    fd_sonic_state_dist = 0.0f;
    fd_sonic_next_trick = (mw >= 140) ? (75.0f + (float)random8(65)) : (float)(mw / 2);
    fd_sonic_trail_acc  = 0.0f;
    fd_sonic_spring_l   = 0.0f;
    fd_sonic_spring_r   = 0.0f;
    fd_sonic_rings_held = 0;
    fd_sonic_invuln_ms  = 0.0f;
    fd_sonic_dead_ms    = 0.0f;
    uint8_t nbugs = (mw >= 240) ? 4 : ((mw >= 140) ? 2 : ((mw >= 60) ? 1 : 0));
    for (uint8_t b = 0; b < 4; b++) {
        fd_sonic_bug_alive[b] = (b < nbugs);
        fd_sonic_bug_x[b] = (nbugs > 1) ? ((float)(95 + (b * ((int)mw - 125)) / (nbugs - 1)) + (float)((int)random8(21) - 10))
                                        : (float)(mw / 2);
        fd_sonic_bug_dir[b] = (b & 1) ? 1 : -1;
    }
    fd_sonic_spark_next = 0;
    fd_sonic_trail_next = 0;
    for (uint8_t i = 0; i < FD_SONIC_MAX_SPARKS; i++) fd_sonic_sparks[i].life = 0;
    for (uint8_t i = 0; i < FD_SONIC_TRAIL_LEN; i++)  fd_sonic_trail[i].life  = 0;
    fd_sonic_place_rings();
}

static CRGB fd_sonic_color(char ch) {
    switch (ch) {
    case 'B': return CRGB(15, 72, 255);  // Signature cobalt blue
    case 'D': return CRGB(8, 32, 165);   // Deep blue spike shading
    case 'C': return CRGB(80, 195, 255); // Electric cyan highlight
    case 'W': return CRGB(245, 248, 255);// White eye / stripe / glove
    case 'K': return CRGB(8, 10, 18);    // Dark pupil
    case 'P': return CRGB(255, 188, 128);// Peach muzzle / belly
    case 'R': return CRGB(245, 18, 18);  // Red shoes
    case 'O': return CRGB(255, 92, 18);  // Red-orange speed blur
    default:  return CRGB::Black;
    }
}

static void fd_sonic_draw_sprite(int ox, int oy, const char *const *rows, int w, int h, bool flip_x) {
    for (int r = 0; r < h; r++) {
        const char *row = rows[r];
        for (int c = 0; c < w; c++) {
            char ch = row[c];
            if (ch == '.') continue;
            int px = flip_x ? (ox + (w - 1 - c)) : (ox + c);
            fd_set_px_clip(px, oy + r, fd_sonic_color(ch));
        }
    }
}

static void fd_sonic_draw_ball(int ox, int oy, uint8_t frame, bool spin_flash) {
    static const char *const ball[3][7] = {
        {
            "..BBB..",
            ".BCWBB.",
            "BBBWBBB",
            "BBBBBCB",
            "BBBCBBB",
            ".BBBBB.",
            "..BBB.."
        },
        {
            "..BBB..",
            ".BBBBB.",
            "BBBBWCB",
            "BBBWWBB",
            "BCBBBBB",
            ".BBBBB.",
            "..BBB.."
        },
        {
            "..BBB..",
            ".BBBBB.",
            "BBCBBBB",
            "BBWBBBB",
            "BBWBBBB",
            ".BBCBB.",
            "..BBB.."
        }
    };
    for (int r = 0; r < 7; r++) {
        const char *row = ball[frame % 3][r];
        for (int c = 0; c < 7; c++) {
            char ch = row[c];
            if (ch == '.') continue;
            CRGB col = fd_sonic_color(ch);
            if (spin_flash && ch == 'B') col = CRGB(45, 130, 255);
            fd_set_px_clip(ox + c, oy + r, col);
        }
    }
}

static void fd_sonic_draw_spring(bool right_side, float timer_ms, int ground_y) {
    if (mw < 40 || ground_y < 6) return;
    bool hit = (timer_ms > 0.0f);
    bool compressed = (timer_ms > 210.0f);
    int pad_x  = right_side ? ((int)mw - (compressed ? 3 : 4)) : (compressed ? 2 : 3);
    int coil_x = right_side ? ((int)mw - 2) : 1;
    int base_x = right_side ? ((int)mw - 1) : 0;
    CRGB pad_col  = hit ? CRGB(255, 225, 45) : CRGB(230, 20, 20);
    CRGB coil_col = hit ? CRGB(255, 255, 200) : CRGB(210, 175, 25);
    CRGB base_col = CRGB(95, 105, 125);

    for (int y = ground_y - 6; y < ground_y; y++) {
        fd_set_px_clip(base_x, y, base_col);
        if (y >= ground_y - 5 && y <= ground_y - 2) {
            fd_set_px_clip(pad_x, y, pad_col);
            if ((y & 1) == 0) fd_set_px_clip(coil_x, y, coil_col);
        }
    }
}

static void fd_sonic_draw_ring(int ox, int oy, uint8_t phase) {
    // 4x4 spinning gold ring: width cycles 4 -> 3 -> 2 -> 3
    uint8_t step = phase & 3;
    CRGB gold(255, 200, 12);
    CRGB hi(255, 245, 140);
    if (step == 0) {
        fd_set_px_clip(ox + 1, oy,     hi);   fd_set_px_clip(ox + 2, oy,     gold);
        fd_set_px_clip(ox,     oy + 1, gold); fd_set_px_clip(ox + 3, oy + 1, gold);
        fd_set_px_clip(ox,     oy + 2, gold); fd_set_px_clip(ox + 3, oy + 2, gold);
        fd_set_px_clip(ox + 1, oy + 3, gold); fd_set_px_clip(ox + 2, oy + 3, hi);
    } else if (step == 2) {
        fd_set_px_clip(ox + 1, oy,     hi);
        fd_set_px_clip(ox + 1, oy + 1, gold);
        fd_set_px_clip(ox + 1, oy + 2, gold);
        fd_set_px_clip(ox + 1, oy + 3, hi);
    } else {
        fd_set_px_clip(ox + 1, oy,     hi);
        fd_set_px_clip(ox,     oy + 1, gold); fd_set_px_clip(ox + 2, oy + 1, gold);
        fd_set_px_clip(ox,     oy + 2, gold); fd_set_px_clip(ox + 2, oy + 2, gold);
        fd_set_px_clip(ox + 1, oy + 3, gold);
    }
}

static void fd_pat_sonic(float delta_ms) {
    static const char *const sonic_run[4][10] = {
        { // Stride A
            "..DBBBBB....",
            ".DBBBBBBB...",
            "DBBBBBWWB...",
            "..BBBBWKP...",
            ".DBBBPPP....",
            "...BBBPPW...",
            "..BBBBBB....",
            "..B....B....",
            ".RRW..WWR...",
            "RRR....RRR.."
        },
        { // Stride B
            "...DBBBBB...",
            "..DBBBBBBB..",
            ".DBBBBWWB...",
            "...BBBWKP...",
            "..DBBPPP....",
            "..WBBBPP....",
            "...BBBBB....",
            "....B..B....",
            "...WRRWR....",
            "...RRR.RR..."
        },
        { // Full-speed figure-8 shoe blur A
            "...DBBBBB...",
            ".DDBBBBBBB..",
            "DBBBBBWWB...",
            "..BBBBWKP...",
            ".DBBBPPP....",
            "..WBBBPP....",
            "...BBBBB....",
            "..ORRW.RRO..",
            ".RRO.WWROR..",
            "..ORRRRRRO.."
        },
        { // Full-speed figure-8 shoe blur B
            "...DBBBBB...",
            ".DDBBBBBBB..",
            "DBBBBBWWB...",
            "..BBBBWKP...",
            ".DBBBPPP....",
            "...BBBPPW...",
            "...BBBBB....",
            "..RRO.WRRO..",
            ".ORRW.RRO...",
            "..RROORRRR.."
        }
    };
    static const char *const sonic_skid[10] = {
        "..DBBBBB....",
        ".DBBBBBBB...",
        "DBBBBWWB....",
        "..BBBWKP....",
        ".DBBPPP.....",
        "..WBBBPP....",
        "...BBBBBB...",
        ".....B..B...",
        ".....WRRWR..",
        "......RRRRR."
    };

    int ground_y   = (mh > 1) ? ((int)mh - 1) : 0;
    int left_wall  = (mw >= 40) ? 4 : 0;
    int right_wall = (mw >= 40) ? ((int)mw - 4) : (int)mw;

    // 1. Dark night sky + subtle Green Hill silhouettes + twinkling stars
    for (uint16_t y = 0; y < mh; y++) {
        CRGB sky((uint8_t)(1 + (y * 2) / (mh ? mh : 1)),
                 (uint8_t)(2 + (y * 4) / (mh ? mh : 1)),
                 (uint8_t)(6 + (y * 10) / (mh ? mh : 1)));
        for (uint16_t x = 0; x < mw; x++) {
            matrixleds[matrix->XY(x, y)] = sky;
        }
    }
    for (uint16_t x = 0; x < mw; x++) {
        // Twinkling stars near top
        if (((x * 31 + 11) % 23) == 0 && mh >= 6) {
            uint8_t tw = 35 + (sin8((uint8_t)((fd_now_ms >> 4) + x * 19)) >> 2);
            fd_add_px_clip(x, (x * 7) % 4, CRGB(tw, tw, qadd8(tw, 15)));
        }
        // Dim rolling Green Hill hills (kept dark so cobalt Sonic pops)
        if (ground_y >= 5) {
            int hill_h = 1 + (sin8((uint8_t)(x * 4)) >> 6); // 1..4 px
            for (int h = 1; h <= hill_h; h++) {
                fd_set_px_clip(x, ground_y - h, CRGB(3, 18 + h * 3, 6));
            }
        }
        // Green Hill checkerboard ground on bottom row
        CRGB gcol = ((x & 3) < 2) ? CRGB(18, 125, 22) : CRGB(115, 62, 18);
        if ((x & 1) == 0) gcol = CRGB(22, 145, 26);
        fd_set_px_clip(x, ground_y, gcol);
    }

    // 2. Update Sonic physics & state machine
    fd_sonic_state_ms += delta_ms;
    if (fd_sonic_spring_l > 0.0f) fd_sonic_spring_l = (fd_sonic_spring_l > delta_ms) ? (fd_sonic_spring_l - delta_ms) : 0.0f;
    if (fd_sonic_spring_r > 0.0f) fd_sonic_spring_r = (fd_sonic_spring_r > delta_ms) ? (fd_sonic_spring_r - delta_ms) : 0.0f;
    if (fd_sonic_invuln_ms > 0.0f) fd_sonic_invuln_ms = (fd_sonic_invuln_ms > delta_ms) ? (fd_sonic_invuln_ms - delta_ms) : 0.0f;

    // Classic Sonic pop-up & tumble-off death animation (when hit with 0 rings)
    if (fd_sonic_dead_ms > 0.0f) {
        fd_sonic_dead_ms -= delta_ms;
        if (fd_sonic_dead_ms <= 950.0f) {
            fd_sonic_vy += 0.00014f * delta_ms;
            fd_sonic_y_off += fd_sonic_vy * delta_ms;
        }
        fd_sonic_draw_spring(false, fd_sonic_spring_l, ground_y);
        fd_sonic_draw_spring(true,  fd_sonic_spring_r, ground_y);
        int dsx = (int)roundf(fd_sonic_x);
        int dsy = ground_y - 10 + (int)roundf(fd_sonic_y_off);
        if (fd_sonic_dead_ms > 250.0f && dsy < (int)mh) {
            fd_sonic_draw_sprite(dsx, dsy, sonic_skid, 12, 10, fd_sonic_dir < 0);
        }
        for (uint8_t i = 0; i < FD_SONIC_MAX_SPARKS; i++) {
            FDSonicSpark &p = fd_sonic_sparks[i];
            if (p.life == 0) continue;
            p.x += p.vx * delta_ms; p.y += p.vy * delta_ms; p.vy += 0.00004f * delta_ms;
            uint8_t dec = (uint8_t)(delta_ms * 0.45f); if (dec == 0) dec = 1;
            p.life = (p.life > dec) ? (p.life - dec) : 0;
            if (p.life > 0) { CRGB c = p.col; c.nscale8_video(p.life); fd_add_px_clip((int)roundf(p.x), (int)roundf(p.y), c); }
        }
        if (fd_sonic_dead_ms <= 0.0f) fd_sonic_init();
        return;
    }

    if (fd_sonic_mode == FD_SONIC_RUN) {
        float target = (float)fd_sonic_dir * 0.074f; // ~74 px/s
        float accel  = 0.000055f * delta_ms;
        if (fd_sonic_vx < target) fd_sonic_vx = (fd_sonic_vx + accel > target) ? target : (fd_sonic_vx + accel);
        else                      fd_sonic_vx = (fd_sonic_vx - accel < target) ? target : (fd_sonic_vx - accel);
    } else if (fd_sonic_mode == FD_SONIC_SKID) {
        float brake = 0.00024f * delta_ms;
        if (fabsf(fd_sonic_vx) <= brake) fd_sonic_vx = 0.0f;
        else fd_sonic_vx += (fd_sonic_vx > 0.0f) ? -brake : brake;
        if (random8() < 110) {
            fd_sonic_spawn_spark(fd_sonic_x + (fd_sonic_dir > 0 ? 10.0f : 1.0f), (float)(ground_y - 1),
                                 (float)fd_sonic_dir * 0.012f, -0.010f - (float)random8(8) * 0.001f,
                                 CRGB(220, 210, 175), 180);
        }
        if (fd_sonic_state_ms >= 360.0f || fd_sonic_vx == 0.0f) {
            fd_sonic_mode = FD_SONIC_SPINDASH;
            fd_sonic_state_ms = 0.0f;
            fd_sonic_vx = 0.0f;
        }
    } else if (fd_sonic_mode == FD_SONIC_SPINDASH) {
        fd_sonic_vx = 0.0f;
        if (random8() < 145) {
            fd_sonic_spawn_spark(fd_sonic_x + (fd_sonic_dir > 0 ? 1.0f : 7.0f), (float)(ground_y - 1),
                                 -(float)fd_sonic_dir * (0.018f + (float)random8(15) * 0.001f),
                                 -0.008f - (float)random8(10) * 0.0008f,
                                 (random8() < 140) ? CRGB(120, 215, 255) : CRGB(245, 245, 220), 210);
        }
        if (fd_sonic_state_ms >= 540.0f) {
            fd_sonic_mode = FD_SONIC_ROLL;
            fd_sonic_state_ms = 0.0f;
            fd_sonic_state_dist = 0.0f;
            fd_sonic_next_trick = (mw >= 140) ? (55.0f + (float)random8(55)) : (float)(mw / 2);
            fd_sonic_vx = (float)fd_sonic_dir * 0.118f; // Turbo spin-dash launch!
        }
    } else if (fd_sonic_mode == FD_SONIC_ROLL) {
        // Gentle rolling friction, keeping high speed
        float min_roll = 0.088f;
        if (fabsf(fd_sonic_vx) > min_roll) {
            fd_sonic_vx *= (1.0f - 0.00018f * delta_ms);
        }
    }

    float dx = fd_sonic_vx * delta_ms;
    fd_sonic_x += dx;
    fd_sonic_state_dist += fabsf(dx);

    // Vertical hop physics (spring bounce)
    if (fd_sonic_y_off < 0.0f || fd_sonic_vy < 0.0f) {
        fd_sonic_vy += 0.00011f * delta_ms;
        fd_sonic_y_off += fd_sonic_vy * delta_ms;
        if (fd_sonic_y_off >= 0.0f) {
            fd_sonic_y_off = 0.0f;
            fd_sonic_vy = 0.0f;
        }
    }

    bool rolling_shape = (fd_sonic_mode == FD_SONIC_ROLL || fd_sonic_mode == FD_SONIC_SPINDASH);
    int spr_w = rolling_shape ? 7 : 12;
    int spr_h = rolling_shape ? 7 : 10;

    // Mid-fence trick transitions (well away from walls)
    int safe_margin = (mw >= 60) ? 24 : 8;
    if (fd_sonic_y_off == 0.0f &&
        fd_sonic_x > (float)(left_wall + safe_margin) &&
        fd_sonic_x + (float)spr_w < (float)(right_wall - safe_margin)) {
        if (fd_sonic_mode == FD_SONIC_RUN && fd_sonic_state_dist >= fd_sonic_next_trick) {
            fd_sonic_state_ms = 0.0f;
            fd_sonic_state_dist = 0.0f;
            fd_sonic_next_trick = (mw >= 140) ? (55.0f + (float)random8(50)) : (float)(mw / 2);
            if (random8() < 115) {
                fd_sonic_mode = FD_SONIC_SKID;
            } else {
                fd_sonic_mode = FD_SONIC_ROLL;
                fd_sonic_vx = (float)fd_sonic_dir * 0.098f;
            }
        } else if (fd_sonic_mode == FD_SONIC_ROLL && fd_sonic_state_dist >= fd_sonic_next_trick) {
            fd_sonic_mode = FD_SONIC_RUN;
            fd_sonic_state_ms = 0.0f;
            fd_sonic_state_dist = 0.0f;
            fd_sonic_next_trick = (mw >= 140) ? (95.0f + (float)random8(80)) : (float)(mw / 2);
            fd_sonic_vx = (float)fd_sonic_dir * 0.068f;
        }
    }

    // Edge bumper spring bounce!
    bool hit_left  = (fd_sonic_dir < 0 && fd_sonic_x <= (float)left_wall);
    bool hit_right = (fd_sonic_dir > 0 && fd_sonic_x + (float)spr_w >= (float)right_wall);
    if (hit_left || hit_right) {
        fd_sonic_x = hit_left ? (float)left_wall : (float)(right_wall - spr_w);
        if (hit_left) fd_sonic_spring_l = 360.0f;
        else          fd_sonic_spring_r = 360.0f;

        float impact_x = hit_left ? (float)left_wall : (float)right_wall;
        for (uint8_t s = 0; s < 8; s++) {
            float svx = (hit_left ? 1.0f : -1.0f) * (0.015f + (float)random8(25) * 0.001f);
            float svy = ((float)random8(24) - 14.0f) * 0.0012f;
            CRGB scol = (s & 1) ? CRGB(255, 230, 50) : CRGB(255, 65, 25);
            fd_sonic_spawn_spark(impact_x, (float)(ground_y - 3), svx, svy, scol, 230);
        }

        fd_sonic_dir = -fd_sonic_dir;
        fd_sonic_vy  = -0.028f; // Lively rebound hop off the spring!
        fd_sonic_state_ms = 0.0f;
        fd_sonic_state_dist = 0.0f;
        fd_sonic_next_trick = (mw >= 140) ? (80.0f + (float)random8(85)) : (float)(mw / 2);

        // Mix pinball roll bounce (~35%) vs sprint bounce (~65%)
        if (random8() < 90) {
            fd_sonic_mode = FD_SONIC_ROLL;
            fd_sonic_vx = (float)fd_sonic_dir * 0.104f;
        } else {
            fd_sonic_mode = FD_SONIC_RUN;
            fd_sonic_vx = (float)fd_sonic_dir * 0.062f;
        }
        // Respawn Motobugs on bounce (rings only reset on new life so ring-loss has real stakes!)
        uint8_t nbugs = (mw >= 240) ? 4 : ((mw >= 140) ? 2 : ((mw >= 60) ? 1 : 0));
        for (uint8_t b = 0; b < nbugs; b++) fd_sonic_bug_alive[b] = true;
    }

    int sx = (int)roundf(fd_sonic_x);
    int sy = ground_y - spr_h + (int)roundf(fd_sonic_y_off);
    if (sy < 0) sy = 0;

    // 3. Gold rings: draw & check pickup
    uint8_t ring_phase = (uint8_t)(fd_now_ms / 130);
    for (uint8_t i = 0; i < fd_sonic_ring_cnt; i++) {
        FDSonicRing &rg = fd_sonic_rings[i];
        if (!rg.active) continue;
        if (sx + spr_w >= rg.x && sx <= rg.x + 4 && sy + spr_h >= rg.y && sy <= rg.y + 4) {
            rg.active = false;
            if (fd_sonic_rings_held < 99) fd_sonic_rings_held++;
            for (uint8_t k = 0; k < 5; k++) {
                float svx = ((float)random8(24) - 12.0f) * 0.0012f;
                float svy = ((float)random8(24) - 14.0f) * 0.0012f;
                fd_sonic_spawn_spark((float)(rg.x + 2), (float)(rg.y + 2), svx, svy,
                                     (k & 1) ? CRGB(255, 245, 130) : CRGB(255, 195, 10), 220);
            }
            continue;
        }
        fd_sonic_draw_ring(rg.x, rg.y, ring_phase + i);
    }

    // 3b. Patrolling red/black Motobug badniks (roll smashes; run scatters rings or kills!)
    static const char *const motobug[6] = {
        "..RRRR..",
        ".RRRRRR.",
        "WRRRRRRK",
        "RRRRRRRR",
        ".KKKKKK.",
        "..K..K.."
    };
    for (uint8_t b = 0; b < 4; b++) {
        if (!fd_sonic_bug_alive[b]) continue;
        fd_sonic_bug_x[b] += (float)fd_sonic_bug_dir[b] * 0.026f * delta_ms;
        if (fd_sonic_bug_x[b] < (float)(left_wall + 10)) { fd_sonic_bug_x[b] = (float)(left_wall + 10); fd_sonic_bug_dir[b] = 1; }
        if (fd_sonic_bug_x[b] > (float)(right_wall - 18)) { fd_sonic_bug_x[b] = (float)(right_wall - 18); fd_sonic_bug_dir[b] = -1; }
        if (fabsf(fd_sonic_bug_x[b] - fd_sonic_x) < 7.0f && fd_sonic_y_off > -2.5f) {
            if (fd_sonic_mode == FD_SONIC_ROLL || fd_sonic_mode == FD_SONIC_SPINDASH) {
                fd_sonic_bug_alive[b] = false;
                for (uint8_t k = 0; k < 10; k++) {
                    float svx = ((float)random8(30) - 15.0f) * 0.0015f;
                    float svy = ((float)random8(24) - 16.0f) * 0.0014f;
                    fd_sonic_spawn_spark(fd_sonic_bug_x[b] + 4.0f, (float)(ground_y - 3), svx, svy,
                                         (k & 1) ? CRGB(255, 255, 240) : CRGB(90, 225, 255), 240);
                }
                continue;
            } else if (fd_sonic_invuln_ms == 0.0f) {
                if (fd_sonic_rings_held > 0) {
                    // Iconic bouncing golden ring scatter!
                    fd_sonic_rings_held = 0;
                    fd_sonic_invuln_ms = 900.0f;
                    fd_sonic_vy = -0.026f;
                    fd_sonic_vx = -(float)fd_sonic_dir * 0.030f;
                    for (uint8_t k = 0; k < 12; k++) {
                        float svx = ((float)random8(44) - 22.0f) * 0.0018f;
                        float svy = -0.014f - (float)random8(20) * 0.0012f;
                        fd_sonic_spawn_spark(fd_sonic_x + 5.0f, (float)(ground_y - 5), svx, svy,
                                             (k & 1) ? CRGB(255, 220, 15) : CRGB(255, 250, 150), 255);
                    }
                } else {
                    // Hit with 0 rings -> Sonic dies!
                    fd_sonic_dead_ms = 1200.0f;
                    fd_sonic_vy = -0.044f;
                    fd_sonic_y_off = 0.0f;
                    for (uint8_t k = 0; k < 10; k++) {
                        fd_sonic_spawn_spark(fd_sonic_x + 5.0f, (float)(ground_y - 5), ((float)random8(28) - 14.0f) * 0.0014f, -0.015f,
                                             (k & 1) ? CRGB(40, 155, 255) : CRGB(255, 40, 40), 235);
                    }
                }
            }
        }
        fd_sonic_draw_sprite((int)roundf(fd_sonic_bug_x[b]), ground_y - 6, motobug, 8, 6, fd_sonic_bug_dir[b] > 0);
    }

    // 4. Speed afterimage trail when rolling or sprinting fast
    fd_sonic_trail_acc += delta_ms;
    if (fd_sonic_trail_acc >= 26.0f && (fd_sonic_mode == FD_SONIC_ROLL || fabsf(fd_sonic_vx) > 0.066f)) {
        fd_sonic_trail_acc = 0.0f;
        FDSonicTrail &tr = fd_sonic_trail[fd_sonic_trail_next++ % FD_SONIC_TRAIL_LEN];
        tr.x = (float)sx;
        tr.y = (float)sy;
        tr.life = (fd_sonic_mode == FD_SONIC_ROLL) ? 165 : 95;
        tr.rolling = (fd_sonic_mode == FD_SONIC_ROLL);
    }
    for (uint8_t i = 0; i < FD_SONIC_TRAIL_LEN; i++) {
        FDSonicTrail &tr = fd_sonic_trail[i];
        if (tr.life == 0) continue;
        uint8_t dec = (uint8_t)(delta_ms * 0.55f);
        if (dec == 0) dec = 1;
        tr.life = (tr.life > dec) ? (tr.life - dec) : 0;
        if (tr.life == 0) continue;
        CRGB tc = tr.rolling ? CRGB(20, 125, 255) : CRGB(12, 55, 210);
        tc.nscale8_video(tr.life);
        int tw = tr.rolling ? 5 : 6;
        int th = tr.rolling ? 5 : 6;
        for (int r = 1; r <= th; r++) {
            for (int c = 1; c <= tw; c++) {
                if ((r == 1 || r == th) && (c == 1 || c == tw)) continue;
                fd_add_px_clip((int)tr.x + c, (int)tr.y + r, tc);
            }
        }
    }

    // 5. Bumper springs on both fence edges
    fd_sonic_draw_spring(false, fd_sonic_spring_l, ground_y);
    fd_sonic_draw_spring(true,  fd_sonic_spring_r, ground_y);

    // 6. Draw Sonic (blinks during post-hit invulnerability)
    if (fd_sonic_invuln_ms == 0.0f || (((fd_now_ms / 75) & 1) == 0)) {
        if (fd_sonic_mode == FD_SONIC_ROLL || fd_sonic_mode == FD_SONIC_SPINDASH) {
            uint32_t spin_div = (fd_sonic_mode == FD_SONIC_SPINDASH) ? 35 : 42;
            bool flash = (fd_sonic_mode == FD_SONIC_SPINDASH) && (((fd_now_ms / 55) & 1) != 0);
            fd_sonic_draw_ball(sx, sy, (uint8_t)(fd_now_ms / spin_div), flash);
        } else if (fd_sonic_mode == FD_SONIC_SKID) {
            fd_sonic_draw_sprite(sx, sy, sonic_skid, 12, 10, fd_sonic_dir < 0);
        } else {
            bool fast = (fabsf(fd_sonic_vx) >= 0.062f);
            uint8_t f = fast ? (uint8_t)(2 + ((fd_now_ms / 55) & 1)) : (uint8_t)((fd_now_ms / 95) & 1);
            fd_sonic_draw_sprite(sx, sy, sonic_run[f], 12, 10, fd_sonic_dir < 0);
        }
    }

    // 7. Sparks & dust particles
    for (uint8_t i = 0; i < FD_SONIC_MAX_SPARKS; i++) {
        FDSonicSpark &p = fd_sonic_sparks[i];
        if (p.life == 0) continue;
        p.x += p.vx * delta_ms;
        p.y += p.vy * delta_ms;
        p.vy += 0.00003f * delta_ms;
        uint8_t dec = (uint8_t)(delta_ms * 0.55f);
        if (dec == 0) dec = 1;
        p.life = (p.life > dec) ? (p.life - dec) : 0;
        if (p.life > 0) {
            CRGB c = p.col;
            c.nscale8_video(p.life);
            fd_add_px_clip((int)roundf(p.x), (int)roundf(p.y), c);
        }
    }
}



// ============================================================================
// Shared helpers & compact state for 8-bit 350x12 fence demos (slots 182..188)
// ============================================================================
static constexpr uint8_t FD_RETRO_SPARKS = 32;

struct FDRetroSpark {
    float   x, y, vx, vy;
    uint8_t life;
    CRGB    col;
};
static FDRetroSpark fd_retro_sparks[FD_RETRO_SPARKS];
static uint8_t      fd_retro_spark_next = 0;

static void fd_retro_clear_sparks() {
    fd_retro_spark_next = 0;
    for (uint8_t i = 0; i < FD_RETRO_SPARKS; i++) fd_retro_sparks[i].life = 0;
}

static void fd_retro_spark(float x, float y, float vx, float vy, CRGB col, uint8_t life) {
    FDRetroSpark &p = fd_retro_sparks[fd_retro_spark_next++ % FD_RETRO_SPARKS];
    p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.col = col; p.life = life;
}

static void fd_retro_update_sparks(float delta_ms, float gravity, float decay_rate) {
    for (uint8_t i = 0; i < FD_RETRO_SPARKS; i++) {
        FDRetroSpark &p = fd_retro_sparks[i];
        if (p.life == 0) continue;
        p.x += p.vx * delta_ms;
        p.y += p.vy * delta_ms;
        p.vy += gravity * delta_ms;
        uint8_t dec = (uint8_t)(delta_ms * decay_rate);
        if (dec == 0) dec = 1;
        p.life = (p.life > dec) ? (p.life - dec) : 0;
        if (p.life > 0) {
            CRGB c = p.col;
            c.nscale8_video(p.life);
            fd_add_px_clip((int)roundf(p.x), (int)roundf(p.y), c);
        }
    }
}

static CRGB fd_retro_color(char ch, CRGB custom = CRGB::White) {
    switch (ch) {
    case 'X': return custom;
    case 'Y': return CRGB(255, 225, 10);
    case 'G': return CRGB(255, 185, 15);
    case 'R': return CRGB(245, 20, 20);
    case 'M': return CRGB(255, 95, 185);
    case 'm': return CRGB(235, 35, 115);
    case 'C': return CRGB(25, 225, 255);
    case 'B': return CRGB(20, 75, 255);
    case 'O': return CRGB(255, 125, 15);
    case 'E': return CRGB(25, 225, 55);
    case 'e': return CRGB(12, 120, 30);
    case 'P': return CRGB(255, 190, 130);
    case 'T': return CRGB(215, 165, 95);
    case 'K': return CRGB(140, 72, 24);
    case 'W': return CRGB(248, 248, 255);
    case 'S': return CRGB(155, 165, 180);
    case 'V': return CRGB(115, 35, 185); // Spiky Gordo purple
    case 'D': return CRGB(10, 12, 22);
    default:  return CRGB::Black;
    }
}

static void fd_retro_blit(int ox, int oy, const char *const *rows, int w, int h,
                          bool flip_x, bool wrap_x, CRGB custom = CRGB::White) {
    for (int r = 0; r < h; r++) {
        const char *row = rows[r];
        for (int c = 0; c < w; c++) {
            char ch = row[c];
            if (ch == '.') continue;
            int px = flip_x ? (ox + (w - 1 - c)) : (ox + c);
            CRGB col = fd_retro_color(ch, custom);
            if (wrap_x) fd_set_px(px, oy + r, col);
            else        fd_set_px_clip(px, oy + r, col);
        }
    }
}

static void fd_retro_blit_tint(int ox, int oy, const char *const *rows, int w, int h,
                               bool flip_x, CRGB tint) {
    for (int r = 0; r < h; r++) {
        const char *row = rows[r];
        for (int c = 0; c < w; c++) {
            if (row[c] == '.') continue;
            int px = flip_x ? (ox + (w - 1 - c)) : (ox + c);
            fd_set_px_clip(px, oy + r, tint);
        }
    }
}

// Per-demo POD state shared in a union (only one fence demo runs at a time)
union FDRetroUnion {
    struct { // 2: Pac-Man
        float   pac_x;
        int8_t  dir;
        float   fright_ms;
        float   dead_ms;
        bool    dead_popped;
        float   ghost_x[4];
        bool    ghost_eyes[4];
        uint8_t pellets[64]; // bitfield covering up to 512 px
        bool    pwr_l, pwr_r;
    } pac;
    struct { // 3: Super Mario
        float   x, y_off, vy;
        int8_t  dir;
        float   star_ms;
        float   dead_ms;
        bool    dodge_ok;
        float   goomba_x[5];
        int8_t  goomba_dir[5];
        bool    goomba_alive[5];
        float   shell_x;
        int8_t  shell_dir;
        int16_t qx[6];
        bool    qhit[6];
        uint8_t qcount;
        uint8_t qbonks;
    } mario;
    struct { // 4: Nyan Cat
        float x;
    } nyan;
    struct { // 5: Space Invaders
        float   ship_x, ship_y;
        int8_t  ship_dir;
        float   fire_cd;
        float   efire_cd;
        float   dead_ms;
        bool    dodge_ok;
        float   inv_x[8];
        uint8_t inv_y[8];
        bool    inv_alive[8];
        int8_t  inv_dir;
        float   ufo_x;
        bool    ufo_active;
        float   shot_x[6];
        uint8_t shot_y[6];
        int8_t  shot_dir[6];
        bool    shot_active[6];
        float   eshot_x[4];
        uint8_t eshot_y[4];
        bool    eshot_active[4];
    } inv;
    struct { // 6: Mega Man
        float   x;
        int8_t  dir;
        uint8_t mode; // 0=run, 1=charge, 2=slide
        float   mode_ms;
        float   shot_cd;
        float   hurt_ms;
        float   dead_ms;
        float   respawn_cd;
        uint8_t hp;
        bool    dodge_ok;
        float   met_x[6];
        int8_t  met_dir[6];
        float   met_phase[6];
        bool    met_alive[6];
        float   shot_x[6];
        float   shot_dist[6];
        int8_t  shot_dir[6];
        bool    shot_big[6];
        bool    shot_active[6];
        float   eshot_x[4];
        int8_t  eshot_dir[4];
        bool    eshot_active[4];
    } mega;
    struct { // 7: NES Link
        float   x, y_off, vy;
        int8_t  dir;
        float   slash_ms;
        float   beam_cd;
        float   hurt_ms;
        float   dead_ms;
        float   respawn_cd;
        uint8_t hp;
        bool    dodge_ok;
        float   oct_x[6];
        int8_t  oct_dir[6];
        float   oct_cd[6];
        bool    oct_alive[6];
        int16_t rup_x[8];
        bool    rup_active[8];
        float   beam_x[4];
        float   beam_dist[4];
        int8_t  beam_dir[4];
        bool    beam_active[4];
        float   rock_x[4];
        int8_t  rock_dir[4];
        bool    rock_active[4];
    } link;
    struct { // 8: Kirby
        float   x, y_off, vy;
        int8_t  dir;
        uint8_t mode; // 0=run, 1=inhale, 2=float
        float   mode_ms;
        float   dead_ms;
        bool    dodge_ok;
        float   wad_x[5];
        int8_t  wad_dir[5];
        bool    wad_alive[5];
        float   wad_respawn[5];
        float   gordo_x[3];
        uint8_t gordo_cnt;
        float   star_x;
        float   star_dist;
        int8_t  star_dir;
        bool    star_active;
    } kirby;
};
static FDRetroUnion fd_retro;

// ============================================================================
// 2: Pac-Man Fence Chase (slot 182)
// ============================================================================
static void fd_pac_reset_pellets() {
    memset(fd_retro.pac.pellets, 0xFF, sizeof(fd_retro.pac.pellets));
    fd_retro.pac.pwr_l = true;
    fd_retro.pac.pwr_r = true;
}

static void fd_pac_spawn_round(int8_t start_dir) {
    auto &st = fd_retro.pac;
    st.dir = start_dir;
    st.fright_ms = 0.0f;
    st.dead_ms = 0.0f;
    st.dead_popped = false;
    // Calibrated close-chase randomness (~1.5 screens average across rounds)
    float pac_spd = 0.048f, blinky_spd = 0.062f;
    float start_x = (mw >= 180) ? (92.0f + (float)random8(68)) : (float)(mw / 2);
    float pellet_x = (start_dir > 0) ? (float)(mw - 12) : 10.0f;
    float dist_to_pellet = fabsf(pellet_x - ((start_dir > 0) ? start_x : ((float)mw - start_x)));
    float close_dist = dist_to_pellet * (blinky_spd - pac_spd) / pac_spd;
    float gap = close_dist + ((float)random8(59) - 23.0f);
    if (gap < 18.0f) gap = 18.0f;
    if (start_dir > 0) {
        st.pac_x = start_x;
        for (uint8_t g = 0; g < 4; g++) {
            st.ghost_x[g] = st.pac_x - gap - (float)(g * 13);
            if (st.ghost_x[g] < 2.0f) st.ghost_x[g] = 2.0f + (float)(g * 4);
            st.ghost_eyes[g] = false;
        }
    } else {
        st.pac_x = (mw >= 180) ? ((float)mw - start_x) : (float)(mw / 2);
        for (uint8_t g = 0; g < 4; g++) {
            st.ghost_x[g] = st.pac_x + gap + (float)(g * 13);
            if (st.ghost_x[g] > (float)(mw - 11)) st.ghost_x[g] = (float)(mw - 11 - g * 4);
            st.ghost_eyes[g] = false;
        }
    }
    fd_pac_reset_pellets();
}

static void fd_pacman_init() {
    matrix->clear();
    fd_retro_clear_sparks();
    fd_pac_spawn_round(1);
}

static void fd_pat_pacman(float delta_ms) {
    static const char *const pac_spr[3][9] = {
        { "..YYYYY..", ".YYYYYYY.", "YYYYYYYYY", "YYYYYYYYY", "YYYYYYYYY", "YYYYYYYYY", "YYYYYYYYY", ".YYYYYYY.", "..YYYYY.." },
        { "..YYYYY..", ".YYYYYYY.", "YYYYYYYYY", "YYYYYY...", "YYYY.....", "YYYYYY...", "YYYYYYYYY", ".YYYYYYY.", "..YYYYY.." },
        { "..YYYYY..", ".YYYYYY..", "YYYYY....", "YYYY.....", "YYY......", "YYYY.....", "YYYYY....", ".YYYYYY..", "..YYYYY.." }
    };
    static const char *const pac_die[4][9] = {
        { ".........", ".........", "Y.......Y", "YY.....YY", "YYYY.YYYY", "YYYYYYYYY", "YYYYYYYYY", ".YYYYYYY.", "..YYYYY.." },
        { ".........", ".........", ".........", ".........", "YY.....YY", "YYYY.YYYY", ".YYYYYYY.", "..YYYYY..", "...YYY..." },
        { ".........", ".........", ".........", ".........", ".........", ".........", "..YY.YY..", "...YYY...", "....Y...." },
        { ".........", ".........", ".........", ".........", "....Y....", ".........", ".........", ".........", "........." }
    };
    static const char *const ghost_spr[2][9] = {
        { "..XXXXX..", ".XXXXXXX.", "XXWWXWWXX", "XXWDXWDXX", "XXXXXXXXX", "XXXXXXXXX", "XXXXXXXXX", "XXXXXXXXX", "XX.XXX.XX" },
        { "..XXXXX..", ".XXXXXXX.", "XXWWXWWXX", "XXWDXWDXX", "XXXXXXXXX", "XXXXXXXXX", "XXXXXXXXX", "XXXXXXXXX", ".XX.X.XX." }
    };
    static const char *const eyes_spr[3] = { ".WW..WW..", ".WD..WD..", "........." };
    static const CRGB ghost_cols[4] = {
        CRGB(245, 20, 20), CRGB(255, 130, 205), CRGB(25, 235, 255), CRGB(255, 155, 20)
    };

    matrix->clear();
    CRGB rail(22, 42, 220);
    for (uint16_t x = 0; x < mw; x++) {
        fd_set_px_clip(x, 0, rail);
        if (mh > 1) fd_set_px_clip(x, (int)mh - 1, rail);
    }

    auto &st = fd_retro.pac;
    int py = (mh >= 11) ? 1 : 0;
    int pwr_l_x = (mw >= 40) ? 10 : 3;
    int pwr_r_x = (mw >= 40) ? ((int)mw - 12) : ((int)mw - 5);
    int dot_y = (mh >= 10) ? 5 : (int)(mh / 2);

    // Classic Pac-Man radial-collapse death sequence
    if (st.dead_ms > 0.0f) {
        st.dead_ms -= delta_ms;
        int px = (int)roundf(st.pac_x);
        if (st.dead_ms > 900.0f) {
            fd_retro_blit(px, py, pac_spr[2], 9, 9, st.dir < 0, false);
        } else if (st.dead_ms > 300.0f) {
            int df = (int)((900.0f - st.dead_ms) / 150.0f);
            if (df < 0) df = 0;
            if (df > 3) df = 3;
            fd_retro_blit(px, py, pac_die[df], 9, 9, false, false);
        } else if (!st.dead_popped) {
            st.dead_popped = true;
            for (uint8_t k = 0; k < 12; k++) {
                float a = (float)k * (6.283185f / 12.0f);
                fd_retro_spark(st.pac_x + 4.0f, (float)(py + 4), cosf(a) * 0.024f, sinf(a) * 0.018f, CRGB(255, 235, 30), 235);
            }
        }
        fd_retro_update_sparks(delta_ms, 0.0f, 0.55f);
        if (st.dead_ms <= 0.0f) fd_pac_spawn_round(-st.dir);
        return;
    }

    // Pac-Man is SLOWER than chasing ghosts so ghosts actively close the gap!
    float pac_speed = (st.fright_ms > 0.0f) ? 0.064f : 0.048f;
    st.pac_x += (float)st.dir * pac_speed * delta_ms;

    // Prevent awkward instant corner death when fright_ms expires right next to a ghost
    float prev_fright = st.fright_ms;
    if (st.fright_ms > 0.0f) {
        st.fright_ms = (st.fright_ms > delta_ms) ? (st.fright_ms - delta_ms) : 0.0f;
        if (prev_fright > 0.0f && st.fright_ms == 0.0f) {
            for (uint8_t g = 0; g < 4; g++) {
                if (!st.ghost_eyes[g] && fabsf(st.pac_x - st.ghost_x[g]) < 28.0f) {
                    st.ghost_x[g] += (st.ghost_x[g] >= st.pac_x ? 26.0f : -26.0f);
                    if (st.ghost_x[g] < 2.0f) st.ghost_x[g] = 2.0f;
                    if (st.ghost_x[g] > (float)(mw - 11)) st.ghost_x[g] = (float)(mw - 11);
                }
            }
        }
    }

    // Eat Power Pellets near edges -> reverse and hunt frightened ghosts!
    if (st.dir > 0 && st.pwr_r && st.pac_x + 8.0f >= (float)pwr_r_x) {
        st.pwr_r = false;
        st.dir = -1;
        st.fright_ms = 5200.0f;
        for (uint8_t k = 0; k < 8; k++)
            fd_retro_spark((float)pwr_r_x, (float)(py + 4), ((float)random8(24) - 12.0f) * 0.0012f, ((float)random8(24) - 12.0f) * 0.0012f, CRGB(255, 235, 140), 230);
    } else if (st.dir < 0 && st.pwr_l && st.pac_x <= (float)(pwr_l_x + 2)) {
        st.pwr_l = false;
        st.dir = 1;
        st.fright_ms = 5200.0f;
        for (uint8_t k = 0; k < 8; k++)
            fd_retro_spark((float)pwr_l_x, (float)(py + 4), ((float)random8(24) - 12.0f) * 0.0012f, ((float)random8(24) - 12.0f) * 0.0012f, CRGB(255, 235, 140), 230);
    }

    // Bounce at screen walls & replenish pellets
    if (st.pac_x <= 1.0f) {
        st.pac_x = 1.0f; st.dir = 1; fd_pac_reset_pellets();
    } else if (st.pac_x + 9.0f >= (float)(mw - 1)) {
        st.pac_x = (float)(mw - 10); st.dir = -1; fd_pac_reset_pellets();
    }

    // Draw & eat small pellets
    int pac_cx = (int)roundf(st.pac_x) + 4;
    for (int x = pwr_l_x + 8; x < pwr_r_x - 4; x += 6) {
        uint16_t idx = (uint16_t)(x / 6);
        if (idx >= 512) break;
        if (abs(x - pac_cx) <= 3) st.pellets[idx >> 3] &= (uint8_t)~(1u << (idx & 7));
        if (st.pellets[idx >> 3] & (1u << (idx & 7))) {
            fd_set_px_clip(x, dot_y, CRGB(220, 185, 110));
        }
    }

    // Blinking Power Pellets
    bool pwr_blink = ((fd_now_ms / 180) & 1) == 0;
    if (pwr_blink) {
        if (st.pwr_l) for (int dy = -1; dy <= 1; dy++) for (int dx = 0; dx <= 2; dx++) fd_set_px_clip(pwr_l_x + dx, dot_y + dy, CRGB(255, 220, 145));
        if (st.pwr_r) for (int dy = -1; dy <= 1; dy++) for (int dx = 0; dx <= 2; dx++) fd_set_px_clip(pwr_r_x + dx, dot_y + dy, CRGB(255, 220, 145));
    }

    // Update & draw 4 ghosts (FASTER than Pac-Man when chasing, NO force-field gap!)
    uint8_t skirt = (uint8_t)((fd_now_ms / 120) & 1);
    bool flash_white = (st.fright_ms > 0.0f && st.fright_ms < 1500.0f && (((fd_now_ms / 140) & 1) != 0));
    for (uint8_t g = 0; g < 4; g++) {
        float target_dir;
        float gspeed;
        if (st.ghost_eyes[g]) {
            target_dir = (st.dir > 0) ? -1.0f : 1.0f;
            gspeed = 0.115f;
        } else if (st.fright_ms > 0.0f) {
            target_dir = (float)st.dir;
            gspeed = 0.035f + (float)g * 0.002f;
        } else {
            target_dir = (st.pac_x > st.ghost_x[g]) ? 1.0f : -1.0f;
            gspeed = 0.062f - (float)g * 0.0018f; // Blinky fastest (0.062 vs Pac-Man 0.048)
        }
        st.ghost_x[g] += target_dir * gspeed * delta_ms;
        if (st.ghost_x[g] < 2.0f) {
            st.ghost_x[g] = 2.0f;
            if (st.ghost_eyes[g]) st.ghost_eyes[g] = false;
        } else if (st.ghost_x[g] > (float)(mw - 11)) {
            st.ghost_x[g] = (float)(mw - 11);
            if (st.ghost_eyes[g]) st.ghost_eyes[g] = false;
        }

        // Collision with Pac-Man
        if (!st.ghost_eyes[g] && fabsf(st.pac_x - st.ghost_x[g]) < 6.5f) {
            if (st.fright_ms > 0.0f) {
                st.ghost_eyes[g] = true;
                for (uint8_t k = 0; k < 6; k++)
                    fd_retro_spark(st.ghost_x[g] + 4.0f, (float)(py + 4), ((float)random8(24) - 12.0f) * 0.0014f, ((float)random8(24) - 12.0f) * 0.0014f, CRGB(60, 235, 255), 220);
            } else {
                // Ghost caught Pac-Man!
                st.dead_ms = 1150.0f;
                st.dead_popped = false;
                break;
            }
        }

        int gx = (int)roundf(st.ghost_x[g]);
        if (st.ghost_eyes[g]) {
            fd_retro_blit(gx, py + 2, eyes_spr, 9, 3, target_dir < 0.0f, false);
        } else {
            CRGB gc = (st.fright_ms > 0.0f) ? (flash_white ? CRGB(230, 235, 255) : CRGB(24, 38, 225)) : ghost_cols[g];
            fd_retro_blit(gx, py, ghost_spr[skirt], 9, 9, target_dir < 0.0f, false, gc);
        }
    }

    static const uint8_t mouth_seq[4] = { 0, 1, 2, 1 };
    uint8_t mf = mouth_seq[(fd_now_ms / 75) & 3];
    fd_retro_blit((int)roundf(st.pac_x), py, pac_spr[mf], 9, 9, st.dir < 0, false);
    fd_retro_update_sparks(delta_ms, 0.0f, 0.55f);
}

// ============================================================================
// 3: Super Mario Run (slot 183)
// ============================================================================
static void fd_mario_init() {
    matrix->clear();
    fd_retro_clear_sparks();
    auto &st = fd_retro.mario;
    st.x = 6.0f; st.y_off = 0.0f; st.vy = 0.0f; st.dir = 1;
    st.star_ms = 0.0f; st.dead_ms = 0.0f; st.qbonks = 0;
    st.dodge_ok = (random8() < 186);
    st.qcount = (mw >= 200) ? 6 : ((mw >= 90) ? 3 : 1);
    for (uint8_t i = 0; i < st.qcount; i++) {
        st.qx[i] = (int16_t)(24 + ((int)i * ((int)mw - 48)) / (st.qcount > 1 ? (st.qcount - 1) : 1));
        st.qhit[i] = false;
    }
    for (uint8_t i = 0; i < 5; i++) {
        st.goomba_x[i] = (float)(48 + (i * ((int)mw - 68)) / 5) + (float)((int)random8(15) - 7);
        st.goomba_dir[i] = (i & 1) ? 1 : -1;
        st.goomba_alive[i] = (i < ((mw >= 140) ? 5 : 2));
    }
    st.shell_x = (float)(mw - 24);
    st.shell_dir = -1;
}

static void fd_pat_mario(float delta_ms) {
    static const char *const mario_spr[3][10] = {
        { "..RRRRR..", ".RRRRRRRR", ".KKPPDP..", "KP.PPPKK.", "..PPPP...", ".RRBRR...", "PRBBBBP..", "..BBBB...", ".BB..BB..", "KK....KK." },
        { "..RRRRR..", ".RRRRRRRR", ".KKPPDP..", "KP.PPPKK.", "..PPPP...", "..RBRRR..", "..BBBBRP.", "..BBBB...", "...BB.B..", "...KK.KK." },
        { "..RRRRRP.", ".RRRRRRRR", ".KKPPDP..", "KP.PPPKK.", "..PPPP...", ".RRBRRR..", "P.BBBB...", ".BB..BB..", "KK....KK.", "........." }
    };
    static const char *const goomba_spr[2][7] = {
        { "..KKK..", ".KKKKK.", "KWKDKWK", "KKKKKKK", ".PPPPP.", ".P...P.", "KK...KK" },
        { "..KKK..", ".KKKKK.", "KWKDKWK", "KKKKKKK", ".PPPPP.", ".P...P.", ".KK.KK." }
    };
    static const char *const shell_spr[5] = { ".EEEEE.", "EEeEeEE", "EEEEEEE", "eEEEEEe", ".WWWWW." };

    auto &st = fd_retro.mario;
    int gy = (mh > 1) ? ((int)mh - 1) : 0;

    // Dark Mario night sky + brick ground
    for (uint16_t y = 0; y < mh; y++) {
        CRGB sky(1, 2, (uint8_t)(8 + (y * 10) / (mh ? mh : 1)));
        for (uint16_t x = 0; x < mw; x++) matrixleds[matrix->XY(x, y)] = sky;
    }
    for (uint16_t x = 0; x < mw; x++) {
        CRGB brick = ((x % 6) == 0) ? CRGB(65, 28, 10) : CRGB(175, 78, 22);
        fd_set_px_clip(x, gy, brick);
    }

    // Draw ? blocks near top
    uint8_t qpulse = 175 + (sin8((uint8_t)(fd_now_ms >> 2)) >> 2);
    for (uint8_t i = 0; i < st.qcount; i++) {
        CRGB bc = st.qhit[i] ? CRGB(85, 52, 22) : CRGB(qpulse, (uint8_t)((qpulse * 3) / 4), 10);
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 4; c++)
                fd_set_px_clip(st.qx[i] + c, r, (r == 1 && (c == 1 || c == 2) && !st.qhit[i]) ? CRGB(255, 250, 200) : bc);
    }

    // Classic NES Mario freeze -> pop-up -> tumble-off death animation
    if (st.dead_ms > 0.0f) {
        st.dead_ms -= delta_ms;
        if (st.dead_ms <= 950.0f) {
            st.vy += 0.00014f * delta_ms;
            st.y_off += st.vy * delta_ms;
        }
        int mx = (int)roundf(st.x);
        int my = gy - 10 + (int)roundf(st.y_off);
        if (st.dead_ms > 250.0f && my < (int)mh) {
            if (st.dead_ms > 950.0f && (((fd_now_ms / 60) & 1) != 0)) {
                fd_retro_blit_tint(mx, my, mario_spr[2], 9, 10, st.dir < 0, CRGB(255, 80, 80));
            } else {
                fd_retro_blit(mx, my, mario_spr[2], 9, 10, st.dir < 0, false);
            }
        }
        fd_retro_update_sparks(delta_ms, 0.00004f, 0.50f);
        if (st.dead_ms <= 0.0f) fd_mario_init();
        return;
    }

    // Starman timer cleanly counts down and returns Mario to normal colors
    if (st.star_ms > 0.0f) st.star_ms = (st.star_ms > delta_ms) ? (st.star_ms - delta_ms) : 0.0f;
    float mspeed = (st.star_ms > 0.0f) ? 0.070f : 0.048f;
    st.x += (float)st.dir * mspeed * delta_ms;

    bool want_jump = false;
    if (st.y_off == 0.0f) {
        if (st.dodge_ok && st.star_ms == 0.0f) {
            for (uint8_t i = 0; i < 5; i++) {
                if (!st.goomba_alive[i]) continue;
                float ahead = (st.goomba_x[i] - st.x) * (float)st.dir;
                if (ahead > 4.0f && ahead < 16.0f) want_jump = true;
            }
            float shell_dist = (st.x - st.shell_x) * (float)st.shell_dir;
            if (shell_dist > 3.0f && shell_dist < 22.0f) want_jump = true;
        }
        for (uint8_t i = 0; i < st.qcount; i++) {
            if (!st.qhit[i] && fabsf((float)st.qx[i] - (st.x + 3.0f)) < 4.0f) want_jump = true;
        }
        if (want_jump) st.vy = -0.034f;
    }
    if (st.y_off < 0.0f || st.vy < 0.0f) {
        st.vy += 0.00012f * delta_ms;
        st.y_off += st.vy * delta_ms;
        if (st.y_off >= 0.0f) {
            st.y_off = 0.0f; st.vy = 0.0f;
            st.dodge_ok = (random8() < 186); // ~73% clean dodge, ~27% suspenseful mistime!
        }
    }

    // Bonk ? blocks when jumping (only grant Starman when not already active!)
    if (st.y_off < -1.5f) {
        for (uint8_t i = 0; i < st.qcount; i++) {
            if (!st.qhit[i] && fabsf((float)st.qx[i] - (st.x + 3.0f)) < 6.0f) {
                st.qhit[i] = true;
                st.qbonks++;
                bool star = (st.star_ms == 0.0f && (st.qbonks % 5) == 0);
                if (star) st.star_ms = 3200.0f;
                for (uint8_t k = 0; k < 7; k++) {
                    CRGB sc = star ? CHSV((uint8_t)(k * 36), 255, 255) : CRGB(255, 225, 20);
                    fd_retro_spark((float)(st.qx[i] + 2), 2.0f, ((float)random8(24) - 12.0f) * 0.0012f, -0.015f - (float)random8(10) * 0.001f, sc, 235);
                }
            }
        }
    }

    // Bounce Mario at edges & respawn ? blocks / Goombas
    if (st.x <= 1.0f || st.x + 9.0f >= (float)(mw - 1)) {
        st.x = (st.x <= 1.0f) ? 1.0f : (float)(mw - 10);
        st.dir = -st.dir;
        st.dodge_ok = (random8() < 186);
        for (uint8_t i = 0; i < st.qcount; i++) st.qhit[i] = false;
        for (uint8_t i = 0; i < 5; i++) if (i < ((mw >= 140) ? 5 : 2)) st.goomba_alive[i] = true;
    }

    // Update & draw Goombas (can kill Mario if he doesn't stomp from above!)
    uint8_t gf = (uint8_t)((fd_now_ms / 180) & 1);
    for (uint8_t i = 0; i < 5; i++) {
        if (!st.goomba_alive[i]) continue;
        st.goomba_x[i] += (float)st.goomba_dir[i] * 0.020f * delta_ms;
        if (st.goomba_x[i] < 4.0f || st.goomba_x[i] > (float)(mw - 12)) st.goomba_dir[i] = -st.goomba_dir[i];
        if (fabsf(st.goomba_x[i] - st.x) < 6.5f) {
            if (st.star_ms > 0.0f || (st.y_off < -1.0f && st.vy > 0.0f)) {
                st.goomba_alive[i] = false;
                if (st.star_ms == 0.0f) st.vy = -0.022f;
                for (uint8_t k = 0; k < 6; k++)
                    fd_retro_spark(st.goomba_x[i] + 3.0f, (float)(gy - 3), ((float)random8(24) - 12.0f) * 0.0014f, -0.014f,
                                   (st.star_ms > 0.0f) ? CHSV((uint8_t)(k * 42), 255, 255) : CRGB(210, 130, 50), 210);
                continue;
            } else if (st.y_off > -1.2f) {
                st.dead_ms = 1200.0f; st.vy = -0.044f; st.y_off = 0.0f;
                for (uint8_t k = 0; k < 10; k++)
                    fd_retro_spark(st.x + 4.0f, (float)(gy - 5), ((float)random8(26) - 13.0f) * 0.0014f, -0.016f, CRGB(255, 70, 30), 220);
                break;
            }
        }
        fd_retro_blit((int)roundf(st.goomba_x[i]), gy - 7, goomba_spr[gf], 7, 7, false, false);
    }

    // Fast green Koopa shell zipping back & forth (deadly on ground!)
    st.shell_x += (float)st.shell_dir * 0.082f * delta_ms;
    if (st.shell_x <= 2.0f || st.shell_x >= (float)(mw - 9)) st.shell_dir = -st.shell_dir;
    if (st.dead_ms == 0.0f && st.star_ms == 0.0f && st.y_off > -1.8f && fabsf(st.shell_x - st.x) < 6.0f) {
        st.dead_ms = 1200.0f; st.vy = -0.044f; st.y_off = 0.0f;
        for (uint8_t k = 0; k < 10; k++)
            fd_retro_spark(st.x + 4.0f, (float)(gy - 4), ((float)random8(26) - 13.0f) * 0.0014f, -0.016f, CRGB(80, 255, 80), 220);
    }
    fd_retro_blit((int)roundf(st.shell_x), gy - 5, shell_spr, 7, 5, false, false);

    // Draw Mario (blinks warning at end of Starman, then reverts cleanly to normal!)
    int mx = (int)roundf(st.x);
    int my = gy - 10 + (int)roundf(st.y_off);
    if (my < 0) my = 0;
    uint8_t mf = (st.y_off < -0.5f) ? 2 : (uint8_t)((fd_now_ms / 110) & 1);
    bool show_rainbow = (st.star_ms > 750.0f) || (st.star_ms > 0.0f && (((fd_now_ms / 85) & 1) == 0));
    if (show_rainbow) {
        CRGB tint = CHSV((uint8_t)(fd_now_ms >> 1), 255, 255);
        for (int r = 0; r < 10; r++) {
            for (int c = 0; c < 9; c++) {
                if (mario_spr[mf][r][c] == '.') continue;
                int px = (st.dir < 0) ? (mx + 8 - c) : (mx + c);
                fd_set_px_clip(px, my + r, (r & 1) ? tint : CRGB(255, 255, 220));
            }
        }
    } else {
        fd_retro_blit(mx, my, mario_spr[mf], 9, 10, st.dir < 0, false);
    }
    fd_retro_update_sparks(delta_ms, 0.00004f, 0.55f);
}

// ============================================================================
// 4: Nyan Cat (slot 184)
// ============================================================================
static void fd_nyan_init() {
    matrix->clear();
    fd_retro.nyan.x = 20.0f;
}

static void fd_pat_nyan(float delta_ms) {
    static const char *const nyan_spr[2][8] = {
        { "..TTTTTTTT.S.S", ".TMMMMMMMMTSSS", ".TMmMMMMmMSDSD", "STMMMMMMMMSmSm", ".TMmMMMMmMTSSS", ".TMMMMMMMMT...", "..TTTTTTTT....", ".S..S...S..S.." },
        { "..TTTTTTTT.S.S", ".TMMMMMMMMTSSS", ".TMmMMMMmMSDSD", "STMMMMMMMMSmSm", ".TMmMMMMmMTSSS", ".TMMMMMMMMT...", "..TTTTTTTT....", "..S..S...S..S." }
    };
    static const CRGB rbow[6] = {
        CRGB(255, 10, 10), CRGB(255, 130, 0), CRGB(255, 235, 0),
        CRGB(35, 235, 35), CRGB(20, 155, 255), CRGB(145, 45, 255)
    };

    CRGB bg(2, 8, 34);
    for (uint32_t i = 0; i < (uint32_t)mw * mh; i++) matrixleds[i] = bg;
    int star_scroll = (int)(fd_now_ms / 45);
    for (uint16_t s = 0; s < (mw >= 140 ? 28 : 10); s++) {
        int sx = fd_wrap_x((int)(s * 29 + 7) - star_scroll);
        int sy = (s * 7 + 1) % (mh ? mh : 1);
        uint8_t phase = (uint8_t)(((fd_now_ms / 140) + s) & 3);
        fd_set_px(sx, sy, CRGB(220, 235, 255));
        if (phase == 1 || phase == 2) {
            fd_set_px(sx - 1, sy, CRGB(110, 135, 190));
            fd_set_px(sx + 1, sy, CRGB(110, 135, 190));
            if (sy > 0) fd_set_px(sx, sy - 1, CRGB(110, 135, 190));
            if (sy + 1 < (int)mh) fd_set_px(sx, sy + 1, CRGB(110, 135, 190));
        }
    }

    fd_retro.nyan.x += 0.052f * delta_ms;
    if (fd_retro.nyan.x >= (float)mw) fd_retro.nyan.x -= (float)mw;
    int nx = (int)roundf(fd_retro.nyan.x);
    int base_y = (mh >= 12) ? 2 : 0;
    int bob = ((fd_now_ms / 160) & 1) ? 0 : 1;

    int trail_len = (mw >= 140) ? 115 : (int)(mw * 2 / 3);
    for (int d = 1; d <= trail_len; d++) {
        int tx = nx - d + 2;
        int wave = ((((d + (int)(fd_now_ms / 80)) / 7) & 1) != 0) ? 1 : 0;
        uint8_t fade = (d > trail_len - 24) ? (uint8_t)(((trail_len - d) * 255) / 24) : 255;
        for (int b = 0; b < 6; b++) {
            CRGB c = rbow[b];
            c.nscale8_video(fade);
            fd_set_px(tx, base_y + 1 + b + wave, c);
        }
    }

    fd_retro_blit(nx, base_y + bob, nyan_spr[(fd_now_ms / 140) & 1], 14, 8, false, true);
}

// ============================================================================
// 5: Space Invaders Battle (slot 185)
// ============================================================================
static void fd_inv_spawn_wave() {
    auto &st = fd_retro.inv;
    uint8_t count = (mw >= 180) ? 8 : ((mw >= 90) ? 4 : 2);
    float min_spawn = st.ship_x + 42.0f;
    if (min_spawn > (float)(mw - 14)) min_spawn = (float)(mw - 14);
    for (uint8_t i = 0; i < 8; i++) {
        st.inv_alive[i] = (i < count);
        float ix = (float)(mw - 18 - (int)i * 18);
        if (ix < min_spawn) ix = min_spawn + (float)((7 - i) * 6);
        if (ix > (float)(mw - 13)) ix = (float)(mw - 13);
        st.inv_x[i] = ix;
        st.inv_y[i] = (mh >= 12) ? (uint8_t)(2 + (i & 1) * 3) : 1;
    }
    st.inv_dir = -1;
}

static void fd_invaders_init() {
    matrix->clear();
    fd_retro_clear_sparks();
    auto &st = fd_retro.inv;
    st.ship_x = 8.0f; st.ship_y = (mh >= 10) ? 2.0f : 0.0f; st.ship_dir = 1;
    st.fire_cd = 0.0f; st.efire_cd = 800.0f; st.dead_ms = 0.0f;
    st.dodge_ok = (random8() < 215);
    st.ufo_active = false; st.ufo_x = 0.0f;
    for (uint8_t i = 0; i < 6; i++) st.shot_active[i] = false;
    for (uint8_t i = 0; i < 4; i++) st.eshot_active[i] = false;
    fd_inv_spawn_wave();
}

static void fd_pat_invaders(float delta_ms) {
    static const char *const crab[2][7] = {
        { "..X.....X..", "...X...X...", "..XXXXXXX..", ".XX.XXX.XX.", "XXXXXXXXXXX", "X.XXXXXXX.X", "X.X.....X.X" },
        { "..X.....X..", "X..X...X..X", "X.XXXXXXX.X", "XXX.XXX.XXX", ".XXXXXXXXX.", "..X.....X..", ".X.......X." }
    };
    static const char *const fighter[7] = {
        "..RR......", "..SSS.....", ".OSSSSCC..", "OOSSSSSSWW", ".OSSSSCC..", "..SSS.....", "..RR......"
    };
    static const char *const ufo[4] = { "...RRRRRR...", ".RRRRRRRRRR.", "RRWRRWRRWRRR", "..RR....RR.." };

    matrix->clear();
    for (uint16_t x = 0; x < mw; x++) {
        if (((x * 37 + 13) % 29) == 0) {
            uint8_t tw = 35 + (sin8((uint8_t)((fd_now_ms >> 4) + x * 17)) >> 2);
            fd_set_px_clip(x, (x * 11) % (mh ? mh : 1), CRGB(tw, tw, qadd8(tw, 20)));
        }
    }

    auto &st = fd_retro.inv;

    // Starfighter explosion & respawn
    if (st.dead_ms > 0.0f) {
        st.dead_ms -= delta_ms;
        // Keep invaders & UFO visibly drifting while player explodes
        uint8_t af = (uint8_t)((fd_now_ms / 240) & 1);
        for (uint8_t i = 0; i < 8; i++) {
            if (!st.inv_alive[i]) continue;
            CRGB ic = ((i % 3) == 0) ? CRGB(35, 245, 75) : (((i % 3) == 1) ? CRGB(255, 45, 210) : CRGB(35, 215, 255));
            fd_retro_blit((int)roundf(st.inv_x[i]), st.inv_y[i], crab[af], 11, 7, false, false, ic);
        }
        if (st.ufo_active) fd_retro_blit((int)roundf(st.ufo_x), 0, ufo, 12, 4, false, false);
        // Expanding fiery blast ring for first 450 ms
        if (st.dead_ms > 650.0f) {
            int rad = (int)((1100.0f - st.dead_ms) / 70.0f);
            int cx = (int)roundf(st.ship_x) + 4, cy = (int)roundf(st.ship_y) + 3;
            CRGB ringc = (rad & 1) ? CRGB(255, 220, 40) : CRGB(255, 65, 15);
            for (int dy = -rad; dy <= rad; dy++) {
                fd_add_px_clip(cx - rad, cy + dy, ringc);
                fd_add_px_clip(cx + rad, cy + dy, ringc);
            }
        }
        fd_retro_update_sparks(delta_ms, 0.0f, 0.45f);
        if (st.dead_ms <= 0.0f) {
            st.dead_ms = 0.0f;
            st.ship_x = 8.0f; st.ship_dir = 1;
            st.dodge_ok = (random8() < 215);
            for (uint8_t i = 0; i < 4; i++) st.eshot_active[i] = false;
            fd_inv_spawn_wave();
        }
        return;
    }

    // Locate leftmost alive invader so starfighter aggressively pushes right across the fence
    float front_inv = (float)(mw - 16);
    for (uint8_t i = 0; i < 8; i++) {
        if (st.inv_alive[i] && st.inv_x[i] < front_inv) front_inv = st.inv_x[i];
    }

    // Starfighter weaves vertically & actively evades incoming plasma bolts and oncoming Red UFO
    if (mh >= 10) {
        float target_y = 1.5f + sinf((float)fd_now_ms * 0.0042f) * 2.4f;
        if (st.dodge_ok) {
            float best_dx = 9999.0f;
            uint8_t threat_y = 0;
            bool evading = false;
            for (uint8_t e = 0; e < 4; e++) {
                if (!st.eshot_active[e]) continue;
                float dx = st.eshot_x[e] - st.ship_x;
                if (dx > 0.0f && dx < 65.0f && dx < best_dx &&
                    (float)st.eshot_y[e] >= st.ship_y + 0.5f && (float)st.eshot_y[e] <= st.ship_y + 5.5f) {
                    best_dx = dx; threat_y = st.eshot_y[e]; evading = true;
                }
            }
            if (st.ufo_active) {
                float udx = st.ufo_x - st.ship_x;
                if (udx > -10.0f && udx < 38.0f && udx < best_dx && st.ship_y < 3.6f) {
                    threat_y = 1; evading = true;
                }
            }
            if (evading) target_y = (threat_y >= 5) ? 0.0f : 5.0f;
        }
        float dy = target_y - st.ship_y;
        float max_dy = 0.0155f * delta_ms;
        if (dy > max_dy) dy = max_dy;
        else if (dy < -max_dy) dy = -max_dy;
        st.ship_y += dy;
        if (st.ship_y < 0.0f) st.ship_y = 0.0f;
        if (st.ship_y > 5.0f) st.ship_y = 5.0f;
    } else {
        st.ship_y = 0.0f;
    }
    // Aggressively advance right across the fence; fall back only when invaders close within 20 px
    float gap = front_inv - st.ship_x;
    float max_right = (mw > 64) ? (float)(mw - 52) : (float)(mw / 2);
    if (gap < 20.0f) {
        st.ship_dir = -1;
    } else if (gap > 34.0f && st.ship_x < max_right) {
        st.ship_dir = 1;
    }
    st.ship_x += (st.ship_dir > 0 ? 0.045f : -0.022f) * delta_ms;
    if (st.ship_x < 4.0f) { st.ship_x = 4.0f; st.ship_dir = 1; }
    if (st.ship_x > max_right) { st.ship_x = max_right; st.ship_dir = -1; }

    st.fire_cd -= delta_ms;
    if (st.fire_cd <= 0.0f) {
        st.fire_cd = 310.0f;
        for (uint8_t i = 0; i < 6; i++) {
            if (!st.shot_active[i]) {
                int sy = (int)roundf(st.ship_y + 3.0f);
                if (sy < 1) sy = 1;
                if (sy >= (int)mh) sy = (int)mh - 1;
                st.shot_active[i] = true;
                st.shot_x[i] = st.ship_x + 10.0f;
                st.shot_y[i] = (uint8_t)sy;
                st.shot_dir[i] = 1;
                break;
            }
        }
    }

    // Red UFO across the top (shootable AND fires back!)
    if (!st.ufo_active && random8() < 4) { st.ufo_active = true; st.ufo_x = (float)mw; }
    if (st.ufo_active) {
        st.ufo_x -= 0.062f * delta_ms;
        if (st.ufo_x < -14.0f) st.ufo_active = false;
        else fd_retro_blit((int)roundf(st.ufo_x), 0, ufo, 12, 4, false, false);
    }

    // March invaders & trigger wave respawn
    bool any_alive = false, hit_edge = false;
    for (uint8_t i = 0; i < 8; i++) {
        if (!st.inv_alive[i]) continue;
        any_alive = true;
        st.inv_x[i] += (float)st.inv_dir * 0.030f * delta_ms;
        if (st.inv_x[i] < 14.0f || st.inv_x[i] > (float)(mw - 13)) hit_edge = true;
    }
    if (hit_edge) st.inv_dir = -st.inv_dir;
    if (!any_alive) {
        if (st.ship_x > (float)(mw - 90)) st.ship_dir = -1;
        fd_inv_spawn_wave();
    }

    // Invaders & UFO fire red/magenta plasma bolts back at starfighter!
    st.efire_cd -= delta_ms;
    if (st.efire_cd <= 0.0f) {
        st.efire_cd = 620.0f + (float)random8(190) * 2.0f;
        st.dodge_ok = (random8() < 215);
        for (uint8_t e = 0; e < 4; e++) {
            if (st.eshot_active[e]) continue;
            if (st.ufo_active && st.ufo_x > st.ship_x + 25.0f && random8() < 110) {
                st.eshot_active[e] = true;
                st.eshot_x[e] = st.ufo_x;
                st.eshot_y[e] = (uint8_t)(2 + (random8() & 1));
                break;
            }
            uint8_t pick = random8(8);
            for (uint8_t k = 0; k < 8; k++) {
                uint8_t idx = (pick + k) & 7;
                if (st.inv_alive[idx] && st.inv_x[idx] > st.ship_x + 18.0f) {
                    st.eshot_active[e] = true;
                    st.eshot_x[e] = st.inv_x[idx];
                    st.eshot_y[e] = (uint8_t)(st.inv_y[idx] + 3);
                    break;
                }
            }
            break;
        }
    }

    // Player laser bolts -> hit UFO OR invaders!
    for (uint8_t s = 0; s < 6; s++) {
        if (!st.shot_active[s]) continue;
        st.shot_x[s] += (float)st.shot_dir[s] * 0.165f * delta_ms;
        if (st.shot_x[s] < 0.0f || st.shot_x[s] >= (float)mw) { st.shot_active[s] = false; continue; }
        int lx = (int)roundf(st.shot_x[s]);
        for (int k = 0; k < 4; k++) fd_set_px_clip(lx - k, st.shot_y[s], (k == 0) ? CRGB(255, 255, 200) : CRGB(40, 255, 80));

        // Player laser intercepts incoming enemy plasma bolts on the same row!
        bool intercepted = false;
        for (uint8_t e = 0; e < 4; e++) {
            if (st.eshot_active[e] && st.eshot_y[e] == st.shot_y[s] && fabsf(st.shot_x[s] - st.eshot_x[e]) < 5.0f) {
                st.eshot_active[e] = false;
                st.shot_active[s] = false;
                for (uint8_t p = 0; p < 5; p++)
                    fd_retro_spark(st.shot_x[s], (float)st.shot_y[s], ((float)random8(24) - 12.0f) * 0.0014f, ((float)random8(20) - 10.0f) * 0.0012f, CRGB(255, 240, 120), 210);
                intercepted = true;
                break;
            }
        }
        if (intercepted) continue;

        // Check Red UFO hit!
        if (st.ufo_active && st.shot_y[s] <= 3 && lx >= (int)st.ufo_x && lx <= (int)st.ufo_x + 12) {
            st.ufo_active = false;
            st.shot_active[s] = false;
            for (uint8_t p = 0; p < 14; p++)
                fd_retro_spark(st.ufo_x + 6.0f, 2.0f, ((float)random8(34) - 17.0f) * 0.0018f, ((float)random8(20) - 6.0f) * 0.0014f,
                               (p & 1) ? CRGB(255, 30, 30) : CRGB(255, 230, 45), 250);
            continue;
        }

        for (uint8_t i = 0; i < 8; i++) {
            if (!st.inv_alive[i]) continue;
            if (lx >= (int)st.inv_x[i] && lx <= (int)st.inv_x[i] + 11 &&
                st.shot_y[s] >= st.inv_y[i] && st.shot_y[s] <= st.inv_y[i] + 7) {
                st.inv_alive[i] = false;
                st.shot_active[s] = false;
                for (uint8_t p = 0; p < 10; p++)
                    fd_retro_spark(st.inv_x[i] + 5.0f, (float)(st.inv_y[i] + 3), ((float)random8(30) - 15.0f) * 0.0018f, ((float)random8(24) - 12.0f) * 0.0014f,
                                   CHSV((uint8_t)(i * 35 + p * 12), 255, 255), 240);
                break;
            }
        }
    }

    auto kill_ship = [&]() {
        st.dead_ms = 1100.0f;
        for (uint8_t p = 0; p < 18; p++)
            fd_retro_spark(st.ship_x + 4.0f, st.ship_y + 3.0f, ((float)random8(36) - 18.0f) * 0.0018f, ((float)random8(28) - 14.0f) * 0.0015f,
                           (p % 3 == 0) ? CRGB(255, 255, 220) : ((p % 3 == 1) ? CRGB(255, 165, 15) : CRGB(255, 35, 15)), 250);
    };

    // Enemy bolts -> blow up starfighter!
    for (uint8_t e = 0; e < 4; e++) {
        if (!st.eshot_active[e]) continue;
        st.eshot_x[e] -= 0.112f * delta_ms;
        if (st.eshot_x[e] < 0.0f) { st.eshot_active[e] = false; continue; }
        int ex = (int)roundf(st.eshot_x[e]);
        for (int k = 0; k < 3; k++) fd_set_px_clip(ex + k, st.eshot_y[e], (k == 0) ? CRGB(255, 230, 230) : CRGB(255, 25, 95));
        if (ex >= (int)st.ship_x && ex <= (int)st.ship_x + 9 &&
            (float)st.eshot_y[e] >= st.ship_y + 1.4f && (float)st.eshot_y[e] <= st.ship_y + 4.6f) {
            st.eshot_active[e] = false;
            kill_ship();
            break;
        }
    }

    // Any enemy ship touching starfighter (Red UFO or crab invader) kills it!
    if (st.dead_ms <= 0.0f && st.ufo_active &&
        st.ship_x + 9.0f >= st.ufo_x + 1.0f && st.ship_x <= st.ufo_x + 11.0f && st.ship_y <= 3.0f) {
        kill_ship();
    }
    if (st.dead_ms <= 0.0f) {
        for (uint8_t i = 0; i < 8; i++) {
            if (!st.inv_alive[i]) continue;
            if (st.ship_x + 9.0f >= st.inv_x[i] + 1.0f && st.ship_x <= st.inv_x[i] + 10.0f &&
                st.ship_y + 5.5f >= (float)st.inv_y[i] && st.ship_y <= (float)st.inv_y[i] + 6.0f) {
                kill_ship();
                break;
            }
        }
    }

    // Draw invaders & starfighter
    uint8_t af = (uint8_t)((fd_now_ms / 240) & 1);
    for (uint8_t i = 0; i < 8; i++) {
        if (!st.inv_alive[i]) continue;
        CRGB ic = ((i % 3) == 0) ? CRGB(35, 245, 75) : (((i % 3) == 1) ? CRGB(255, 45, 210) : CRGB(35, 215, 255));
        fd_retro_blit((int)roundf(st.inv_x[i]), st.inv_y[i], crab[af], 11, 7, false, false, ic);
    }
    if (st.dead_ms <= 0.0f) {
        fd_retro_blit((int)roundf(st.ship_x), (int)roundf(st.ship_y), fighter, 10, 7, false, false);
    }
    fd_retro_update_sparks(delta_ms, 0.0f, 0.50f);
}

// ============================================================================
// 6: Mega Man (slot 186)
// ============================================================================
static void fd_megaman_init() {
    matrix->clear();
    fd_retro_clear_sparks();
    auto &st = fd_retro.mega;
    st.x = 10.0f; st.dir = 1; st.mode = 0; st.mode_ms = 0.0f; st.shot_cd = 200.0f;
    st.hurt_ms = 0.0f; st.dead_ms = 0.0f; st.respawn_cd = 2400.0f; st.hp = 1;
    st.dodge_ok = (random8() < 236);
    for (uint8_t i = 0; i < 6; i++) {
        st.shot_active[i] = false;
        st.met_alive[i] = (i < ((mw >= 160) ? 6 : 2));
        st.met_x[i] = (float)(70 + (i * ((int)mw - 90)) / 6) + (float)((int)random8(17) - 8);
        st.met_dir[i] = (i & 1) ? 1 : -1;
        st.met_phase[i] = (float)random8(220) * 10.0f;
        if (st.met_phase[i] >= 2200.0f) st.met_phase[i] -= 2200.0f;
    }
    for (uint8_t i = 0; i < 4; i++) st.eshot_active[i] = false;
}

static void fd_pat_megaman(float delta_ms) {
    static const char *const mega_run[2][10] = {
        { "..BBBB....", ".BBCBBB...", ".BBPPWD...", ".BBPPPP...", "..CCCC....", ".BCCCCBB..", "..CCCC....", ".CC..CC...", "BB....BB..", "BB....BBB." },
        { "..BBBB....", ".BBCBBB...", ".BBPPWD...", ".BBPPPP...", "..CCCCBBB.", ".BCCCCBBBY", "..CCCC....", "..CC.CC...", "..BB.BB...", ".BB...BBB." }
    };
    static const char *const mega_slide[6] = {
        "..BBBB....", ".BBCBBB...", ".BBPPWD...", "..CCCCCCB.", ".BCCCCCCBB", ".......BB."
    };
    static const char *const met_open[6] = { ".YYYYY.", "YYYYYYY", "YYWYYWY", "YYYYYYY", ".DWDWD.", ".K...K." };
    static const char *const met_duck[4] = { ".YYYYY.", "YYYYYYY", "YYWYYWY", "YYYYYYY" };

    auto &st = fd_retro.mega;
    int gy = (mh > 1) ? ((int)mh - 1) : 0;
    for (uint16_t y = 0; y < mh; y++) {
        CRGB bg(1, (uint8_t)(2 + y / 2), (uint8_t)(6 + y));
        for (uint16_t x = 0; x < mw; x++) matrixleds[matrix->XY(x, y)] = bg;
    }
    for (uint16_t x = 0; x < mw; x++) {
        fd_set_px_clip(x, gy, ((x & 7) == 0) ? CRGB(40, 210, 255) : CRGB(18, 45, 85));
    }

    // Iconic Mega Man 8-direction expanding cyan energy-orb death + vertical teleport respawn!
    if (st.dead_ms > 0.0f) {
        st.dead_ms -= delta_ms;
        for (uint8_t m = 0; m < 6; m++)
            if (st.met_alive[m]) fd_retro_blit((int)roundf(st.met_x[m]), gy - 6, met_open, 7, 6, false, false);
        if (st.dead_ms > 550.0f) {
            float elapsed = (1400.0f - st.dead_ms) * 0.032f;
            float cx = st.x + 5.0f, cy = (float)(gy - 5);
            for (uint8_t k = 0; k < 8; k++) {
                float a = (float)k * (6.283185f / 8.0f);
                int ox = (int)roundf(cx + cosf(a) * elapsed);
                int oy = (int)roundf(cy + sinf(a) * elapsed * 0.65f);
                CRGB oc = (((fd_now_ms / 60) + k) & 1) ? CRGB(245, 255, 255) : CRGB(35, 215, 255);
                fd_set_px_clip(ox, oy, oc);
                fd_add_px_clip(ox + 1, oy, CRGB(20, 120, 200));
            }
        } else if (st.dead_ms < 320.0f) {
            // Classic cyan teleport beam dropping from top
            int tx = (int)roundf((st.dir > 0) ? 14.0f : (float)(mw - 16));
            int beam_bot = (int)(((320.0f - st.dead_ms) / 320.0f) * (float)gy);
            for (int y = 0; y <= beam_bot && y < gy; y++) {
                fd_set_px_clip(tx, y, CRGB(220, 250, 255));
                fd_set_px_clip(tx - 1, y, CRGB(30, 190, 255));
                fd_set_px_clip(tx + 1, y, CRGB(30, 190, 255));
            }
        }
        fd_retro_update_sparks(delta_ms, 0.00003f, 0.55f);
        if (st.dead_ms <= 0.0f) {
            st.dead_ms = 0.0f;
            st.x = (st.dir > 0) ? 10.0f : (float)(mw - 20);
            st.hp = 1; st.hurt_ms = 900.0f; st.mode = 0; st.mode_ms = 0.0f;
            st.dodge_ok = (random8() < 236);
            for (uint8_t i = 0; i < 4; i++) st.eshot_active[i] = false;
        }
        return;
    }

    if (st.hurt_ms > 0.0f) st.hurt_ms = (st.hurt_ms > delta_ms) ? (st.hurt_ms - delta_ms) : 0.0f;
    st.mode_ms += delta_ms;
    st.shot_cd -= delta_ms;

    // Periodically respawn a Mettaur on the far side so enemies are always active!
    st.respawn_cd -= delta_ms;
    if (st.respawn_cd <= 0.0f) {
        st.respawn_cd = 2400.0f;
        uint8_t cap = (mw >= 160) ? 6 : 2;
        for (uint8_t m = 0; m < cap; m++) {
            if (!st.met_alive[m]) {
                st.met_alive[m] = true;
                st.met_x[m] = (st.dir > 0) ? (float)(mw - 18 - random8(45)) : (float)(14 + random8(45));
                st.met_dir[m] = -st.dir;
                st.met_phase[m] = (float)random8(200) * 10.0f;
                break;
            }
        }
    }

    // Find closest Mettaur ahead so Mega Man charges through shields instead of walking/sliding into them
    float near_met = 9999.0f;
    bool near_ducked = false;
    for (uint8_t m = 0; m < 6; m++) {
        if (!st.met_alive[m]) continue;
        float ahead = (st.met_x[m] - st.x) * (float)st.dir;
        if (ahead > 0.0f && ahead < near_met) {
            near_met = ahead;
            near_ducked = (st.met_phase[m] < 800.0f);
        }
    }

    if (st.mode == 0) {
        st.x += (float)st.dir * 0.050f * delta_ms;
        if (st.shot_cd <= 0.0f) {
            st.shot_cd = 400.0f;
            for (uint8_t i = 0; i < 6; i++) if (!st.shot_active[i]) {
                st.shot_active[i] = true; st.shot_big[i] = false; st.shot_dir[i] = st.dir;
                st.shot_x[i] = st.x + (st.dir > 0 ? 10.0f : -1.0f); st.shot_dist[i] = 0.0f; break;
            }
        }
        bool acted = false;
        // Reactively slide under incoming Mettaur pellets when path ahead is clear
        if (st.dodge_ok && near_met > 32.0f) {
            for (uint8_t e = 0; e < 4; e++) {
                if (!st.eshot_active[e] || st.eshot_dir[e] == st.dir) continue;
                float ahead = (st.eshot_x[e] - st.x) * (float)st.dir;
                if (ahead > 6.0f && ahead < 24.0f) {
                    st.mode = 2; st.mode_ms = 0.0f; acted = true; break;
                }
            }
        }
        // Stop and charge big Mega Buster shot to break through shielded/close Mettaurs
        if (!acted && st.dodge_ok && near_met > 16.0f && near_met < 42.0f && (near_ducked || near_met < 24.0f)) {
            st.mode = 1; st.mode_ms = 0.0f; acted = true;
        }
        if (!acted && st.mode_ms > 2400.0f && st.x > 25.0f && st.x < (float)(mw - 35) && near_met > 48.0f) {
            st.mode = (random8() < 135) ? 1 : 2;
            st.mode_ms = 0.0f;
        }
    } else if (st.mode == 1) {
        if (random8() < 140)
            fd_retro_spark(st.x + 5.0f + ((float)random8(12) - 6.0f), (float)(gy - 5) + ((float)random8(8) - 4.0f),
                           0.0f, -0.008f, (random8() < 128) ? CRGB(50, 225, 255) : CRGB(255, 240, 80), 170);
        if (st.dodge_ok && near_met > 32.0f) {
            for (uint8_t e = 0; e < 4; e++) {
                if (!st.eshot_active[e] || st.eshot_dir[e] == st.dir) continue;
                float ahead = (st.eshot_x[e] - st.x) * (float)st.dir;
                if (ahead > 6.0f && ahead < 22.0f) { st.mode = 2; st.mode_ms = 0.0f; break; }
            }
        }
        if (st.mode == 1 && st.mode_ms > 460.0f) {
            for (uint8_t i = 0; i < 6; i++) if (!st.shot_active[i]) {
                st.shot_active[i] = true; st.shot_big[i] = true; st.shot_dir[i] = st.dir;
                st.shot_x[i] = st.x + (st.dir > 0 ? 10.0f : -3.0f); st.shot_dist[i] = 0.0f; break;
            }
            st.mode = 0; st.mode_ms = 0.0f; st.dodge_ok = (random8() < 236);
        }
    } else {
        if (near_met < 18.0f) {
            st.mode = 1; st.mode_ms = 230.0f;
        } else {
            st.x += (float)st.dir * 0.095f * delta_ms;
            if (random8() < 120)
                fd_retro_spark(st.x + (st.dir > 0 ? 1.0f : 9.0f), (float)(gy - 1), -(float)st.dir * 0.014f, -0.009f, CRGB(180, 225, 255), 170);
            if (st.mode_ms > 380.0f) { st.mode = 0; st.mode_ms = 0.0f; st.dodge_ok = (random8() < 236); }
        }
    }

    if (st.x <= 2.0f || st.x + 10.0f >= (float)(mw - 2)) {
        st.x = (st.x <= 2.0f) ? 2.0f : (float)(mw - 12);
        st.dir = -st.dir; st.mode = 0; st.mode_ms = 0.0f;
        st.dodge_ok = (random8() < 236);
    }

    // Update patrolling Mettaurs: alternate ducked (shielded!) vs popped-up firing back
    for (uint8_t m = 0; m < 6; m++) {
        if (!st.met_alive[m]) continue;
        float prev_ph = st.met_phase[m];
        st.met_phase[m] += delta_ms;
        if (st.met_phase[m] >= 2200.0f) st.met_phase[m] -= 2200.0f;
        bool ducked = (st.met_phase[m] < 800.0f);
        if (!ducked) {
            st.met_x[m] += (float)st.met_dir[m] * 0.018f * delta_ms;
            if (st.met_x[m] < 8.0f || st.met_x[m] > (float)(mw - 14)) st.met_dir[m] = -st.met_dir[m];
            // Fire energy pellet once when popping up if Mega Man is within 120 px
            if (prev_ph < 800.0f && fabsf(st.met_x[m] - st.x) < 120.0f) {
                for (uint8_t e = 0; e < 4; e++) if (!st.eshot_active[e]) {
                    st.eshot_active[e] = true;
                    st.eshot_dir[e] = (st.x < st.met_x[m]) ? -1 : 1;
                    st.eshot_x[e] = st.met_x[m] + 3.0f;
                    break;
                }
            }
        }
        // Contact damage if Mega Man runs into a shielded Mettaur
        if (st.hurt_ms == 0.0f && fabsf(st.met_x[m] - st.x) < 6.5f) {
            st.hurt_ms = 1200.0f;
            if (st.hp > 0) st.hp--;
            if (st.hp == 0) st.dead_ms = 1400.0f;
        }
        if (ducked) fd_retro_blit((int)roundf(st.met_x[m]), gy - 4, met_duck, 7, 4, false, false);
        else        fd_retro_blit((int)roundf(st.met_x[m]), gy - 6, met_open, 7, 6, false, false);
    }

    // Player plasma bolts (finite range so they don't clear the whole 350px fence off-screen)
    for (uint8_t s = 0; s < 6; s++) {
        if (!st.shot_active[s]) continue;
        float step = (st.shot_big[s] ? 0.175f : 0.145f) * delta_ms;
        st.shot_x[s] += (float)st.shot_dir[s] * step;
        st.shot_dist[s] += step;
        float max_range = st.shot_big[s] ? 160.0f : 95.0f;
        if (st.shot_x[s] < 0.0f || st.shot_x[s] >= (float)mw || st.shot_dist[s] > max_range) {
            st.shot_active[s] = false; continue;
        }
        int sx = (int)roundf(st.shot_x[s]), sy = gy - 5;
        if (st.shot_big[s]) {
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = 0; dx < 5; dx++)
                    fd_set_px_clip(sx + dx * st.shot_dir[s], sy + dy, (dy == 0 && dx < 3) ? CRGB(255, 255, 240) : CRGB(40, 215, 255));
        } else {
            fd_set_px_clip(sx, sy, CRGB(255, 235, 45));
            fd_set_px_clip(sx - st.shot_dir[s], sy, CRGB(255, 190, 15));
        }
        for (uint8_t m = 0; m < 6; m++) {
            if (!st.met_alive[m]) continue;
            if (fabsf(st.shot_x[s] - (st.met_x[m] + 3.0f)) < 5.0f) {
                bool ducked = (st.met_phase[m] < 800.0f);
                if (ducked && !st.shot_big[s]) {
                    // Ting! Normal lemon ricochets off Mettaur's hard-hat!
                    st.shot_active[s] = false;
                    fd_retro_spark(st.met_x[m] + 3.0f, (float)(gy - 4), -(float)st.shot_dir[s] * 0.025f, -0.024f, CRGB(255, 255, 240), 200);
                } else {
                    st.met_alive[m] = false;
                    if (!st.shot_big[s]) st.shot_active[s] = false;
                    for (uint8_t p = 0; p < 8; p++)
                        fd_retro_spark(st.met_x[m] + 3.0f, (float)(gy - 3), ((float)random8(26) - 13.0f) * 0.0016f, ((float)random8(24) - 14.0f) * 0.0013f,
                                       (p & 1) ? CRGB(255, 225, 30) : CRGB(45, 220, 255), 230);
                }
                break;
            }
        }
    }

    // Mettaur enemy pellets (sliding ducks under them; standing/charging can take a hit!)
    for (uint8_t e = 0; e < 4; e++) {
        if (!st.eshot_active[e]) continue;
        st.eshot_x[e] += (float)st.eshot_dir[e] * 0.095f * delta_ms;
        if (st.eshot_x[e] < 0.0f || st.eshot_x[e] >= (float)mw) { st.eshot_active[e] = false; continue; }
        int ex = (int)roundf(st.eshot_x[e]);
        fd_set_px_clip(ex, gy - 6, CRGB(255, 65, 25));
        fd_set_px_clip(ex, gy - 5, CRGB(255, 200, 60));
        if (st.mode != 2 && st.hurt_ms == 0.0f && fabsf(st.eshot_x[e] - (st.x + 5.0f)) < 5.0f) {
            st.eshot_active[e] = false;
            st.hurt_ms = 1200.0f;
            if (st.hp > 0) st.hp--;
            for (uint8_t p = 0; p < 6; p++)
                fd_retro_spark(st.x + 5.0f, (float)(gy - 5), ((float)random8(24) - 12.0f) * 0.0014f, -0.012f, CRGB(255, 255, 255), 210);
            if (st.hp == 0) st.dead_ms = 1400.0f;
        }
    }

    int mx = (int)roundf(st.x);
    bool flash = (st.hurt_ms > 0.0f && (((fd_now_ms / 70) & 1) != 0));
    if (st.mode == 2) {
        if (flash) fd_retro_blit_tint(mx, gy - 6, mega_slide, 10, 6, st.dir < 0, CRGB(245, 255, 255));
        else       fd_retro_blit(mx, gy - 6, mega_slide, 10, 6, st.dir < 0, false);
    } else {
        uint8_t mf = (st.mode == 1 || st.shot_cd > 390.0f) ? 1 : (uint8_t)((fd_now_ms / 120) & 1);
        if (flash) fd_retro_blit_tint(mx, gy - 10, mega_run[mf], 10, 10, st.dir < 0, CRGB(245, 255, 255));
        else       fd_retro_blit(mx, gy - 10, mega_run[mf], 10, 10, st.dir < 0, false);
    }
    fd_retro_update_sparks(delta_ms, 0.00003f, 0.55f);
}

// ============================================================================
// 7: NES Link (slot 187)
// ============================================================================
static void fd_link_init() {
    matrix->clear();
    fd_retro_clear_sparks();
    auto &st = fd_retro.link;
    st.x = 10.0f; st.y_off = 0.0f; st.vy = 0.0f; st.dir = 1;
    st.slash_ms = 0.0f; st.beam_cd = 450.0f + (float)random8(200) * 2.0f;
    st.hurt_ms = 0.0f; st.dead_ms = 0.0f; st.respawn_cd = 2200.0f; st.hp = 1;
    st.dodge_ok = (random8() < 220);
    for (uint8_t i = 0; i < 4; i++) { st.beam_active[i] = false; st.rock_active[i] = false; }
    for (uint8_t i = 0; i < 6; i++) {
        st.oct_alive[i] = (i < ((mw >= 160) ? 6 : 2));
        st.oct_x[i] = (float)(55 + (i * ((int)mw - 75)) / 6) + (float)((int)random8(17) - 8);
        st.oct_dir[i] = (i & 1) ? 1 : -1;
        st.oct_cd[i] = 600.0f + (float)random8(220) * 6.0f;
    }
    for (uint8_t i = 0; i < 8; i++) {
        st.rup_x[i] = (int16_t)(28 + (i * ((int)mw - 56)) / 8);
        st.rup_active[i] = (i < ((mw >= 140) ? 8 : 3));
    }
}

static void fd_pat_link(float delta_ms) {
    // Facing right: chunky brown/tan/gold wooden Hylian shield on FRONT (cols 7..8) when walking;
    // drops shield while thrusting sword (cols 7..9 = SSW).
    static const char *const link_spr[2][10] = {
        { ".eeeEE....", "..EEEEE...", "..YYPPD...", "..YPPPP...", "..EEEEKT..", "..EEEETGT.", "..GGGGKT..", "..EE.EE...", ".KK...KK..", "KK.....KK." },
        { ".eeeEE....", "..EEEEE...", "..YYPPD...", "..YPPPP...", "..EEEEGSSW", "..EEEEG...", "..GGGG....", "..EE.EE...", "..KK.KK...", ".KK...KK.." }
    };
    static const char *const octorok[7] = { ".RRRRR.", "RRRRRRR", "RWRDRWR", "RRRRRRR", ".RRRRR.", "R.R.R.R", "R.....R" };
    static const CRGB rup_cols[3] = { CRGB(35, 245, 75), CRGB(35, 165, 255), CRGB(245, 35, 45) };

    auto &st = fd_retro.link;
    int gy = (mh > 1) ? ((int)mh - 1) : 0;
    for (uint16_t y = 0; y < mh; y++) {
        CRGB bg(2, 5, 2);
        for (uint16_t x = 0; x < mw; x++) matrixleds[matrix->XY(x, y)] = bg;
    }
    for (uint16_t x = 0; x < mw; x++) {
        if (((x % 24) >= 4) && ((x % 24) <= 9) && gy >= 4) {
            fd_set_px_clip(x, gy - 1, CRGB(8, 36, 12));
            fd_set_px_clip(x, gy - 2, CRGB(10, 48, 14));
        }
        fd_set_px_clip(x, gy, ((x & 3) == 0) ? CRGB(125, 92, 42) : CRGB(155, 115, 55));
    }

    // Classic NES Link spin-flash death -> puff cloud -> respawn
    if (st.dead_ms > 0.0f) {
        float prev = st.dead_ms;
        st.dead_ms -= delta_ms;
        for (uint8_t o = 0; o < 6; o++)
            if (st.oct_alive[o]) fd_retro_blit((int)roundf(st.oct_x[o]), gy - 7, octorok, 7, 7, false, false);
        if (st.dead_ms > 550.0f) {
            bool spin = (((fd_now_ms / 75) & 1) != 0);
            uint8_t cidx = (uint8_t)((fd_now_ms / 60) % 3);
            if (cidx == 0) fd_retro_blit((int)roundf(st.x), gy - 10, link_spr[0], 10, 10, spin, false);
            else           fd_retro_blit_tint((int)roundf(st.x), gy - 10, link_spr[0], 10, 10, spin, (cidx == 1) ? CRGB(255, 50, 35) : CRGB(250, 250, 255));
        } else if (prev > 550.0f) {
            for (uint8_t p = 0; p < 14; p++)
                fd_retro_spark(st.x + 5.0f, (float)(gy - 5), ((float)random8(28) - 14.0f) * 0.0014f, ((float)random8(22) - 12.0f) * 0.0012f,
                               (p & 1) ? CRGB(220, 225, 235) : CRGB(255, 150, 40), 235);
        }
        fd_retro_update_sparks(delta_ms, 0.00002f, 0.50f);
        if (st.dead_ms <= 0.0f) fd_link_init();
        return;
    }

    if (st.hurt_ms > 0.0f) st.hurt_ms = (st.hurt_ms > delta_ms) ? (st.hurt_ms - delta_ms) : 0.0f;
    if (st.slash_ms > 0.0f) st.slash_ms = (st.slash_ms > delta_ms) ? (st.slash_ms - delta_ms) : 0.0f;
    else st.x += (float)st.dir * 0.050f * delta_ms;

    // Jump over rocks coming from behind (~86% clean leap) or imminent Octoroks directly ahead
    if (st.y_off == 0.0f) {
        bool jumped = false;
        if (st.dodge_ok) {
            for (uint8_t r = 0; r < 4; r++) {
                if (!st.rock_active[r]) continue;
                bool rear_rock = (st.rock_dir[r] == st.dir);
                float dist = (st.x + 5.0f - st.rock_x[r]) * (float)st.rock_dir[r];
                if (rear_rock && dist > 4.0f && dist < 13.0f) {
                    st.vy = -0.038f;
                    jumped = true;
                    break;
                }
            }
        }
        if (!jumped) {
            for (uint8_t o = 0; o < 6; o++) {
                if (!st.oct_alive[o]) continue;
                float ahead = (st.oct_x[o] - st.x) * (float)st.dir;
                if (ahead > 4.0f && ahead < 13.0f) {
                    st.vy = -0.042f;
                    break;
                }
            }
        }
    }
    if (st.y_off < 0.0f || st.vy < 0.0f) {
        st.vy += 0.00012f * delta_ms;
        st.y_off += st.vy * delta_ms;
        if (st.y_off >= 0.0f) {
            st.y_off = 0.0f; st.vy = 0.0f;
            st.dodge_ok = (random8() < 220); // ~86% clean leap, ~14% suspenseful mistime
        }
    }

    // Periodically respawn Octoroks on far side so the fence stays lively
    st.respawn_cd -= delta_ms;
    if (st.respawn_cd <= 0.0f) {
        st.respawn_cd = 2200.0f;
        uint8_t cap = (mw >= 160) ? 6 : 2;
        for (uint8_t o = 0; o < cap; o++) {
            if (!st.oct_alive[o]) {
                st.oct_alive[o] = true;
                st.oct_x[o] = (st.dir > 0) ? (float)(mw - 18 - random8(50)) : (float)(12 + random8(50));
                st.oct_dir[o] = -st.dir;
                st.oct_cd[o] = 850.0f;
                break;
            }
        }
    }

    // Hold wooden shield up (~82%) when a frontal rock is incoming instead of slashing straight into it
    st.beam_cd -= delta_ms;
    if (st.beam_cd <= 0.0f) {
        bool front_threat = false;
        for (uint8_t r = 0; r < 4; r++) {
            if (!st.rock_active[r] || st.rock_dir[r] != -st.dir) continue;
            float rdist = (st.x + 5.0f - st.rock_x[r]) * (float)st.rock_dir[r];
            if (rdist > 0.0f && rdist < 36.0f) { front_threat = true; break; }
        }
        if (front_threat && random8() < 210) {
            st.beam_cd = 120.0f;
        } else {
            st.beam_cd = 1050.0f;
            st.slash_ms = 210.0f;
            for (uint8_t i = 0; i < 4; i++) if (!st.beam_active[i]) {
                st.beam_active[i] = true; st.beam_dir[i] = st.dir;
                st.beam_x[i] = st.x + (st.dir > 0 ? 10.0f : -1.0f); st.beam_dist[i] = 0.0f; break;
            }
        }
    }

    if (st.x <= 2.0f || st.x + 10.0f >= (float)(mw - 2)) {
        st.x = (st.x <= 2.0f) ? 2.0f : (float)(mw - 12);
        st.dir = -st.dir;
        st.dodge_ok = (random8() < 220);
        for (uint8_t i = 0; i < 8; i++) if (i < ((mw >= 140) ? 8 : 3)) st.rup_active[i] = true;
    }

    // Gleaming Rupees
    for (uint8_t i = 0; i < 8; i++) {
        if (!st.rup_active[i]) continue;
        if (fabsf((float)st.rup_x[i] - (st.x + 5.0f)) < 6.0f) {
            st.rup_active[i] = false;
            for (uint8_t k = 0; k < 5; k++)
                fd_retro_spark((float)st.rup_x[i], (float)(gy - 3), ((float)random8(20) - 10.0f) * 0.0012f, -0.012f, rup_cols[i % 3], 220);
            continue;
        }
        CRGB rc = rup_cols[i % 3];
        int rx = st.rup_x[i], ry = (gy >= 6) ? (gy - 5) : 0;
        fd_set_px_clip(rx + 1, ry,     CRGB(245, 255, 245));
        fd_set_px_clip(rx,     ry + 1, rc); fd_set_px_clip(rx + 1, ry + 1, rc); fd_set_px_clip(rx + 2, ry + 1, rc);
        fd_set_px_clip(rx,     ry + 2, rc); fd_set_px_clip(rx + 1, ry + 2, rc); fd_set_px_clip(rx + 2, ry + 2, rc);
        fd_set_px_clip(rx + 1, ry + 3, rc);
    }

    // Flashing Master Sword beams (130 px range)
    for (uint8_t b = 0; b < 4; b++) {
        if (!st.beam_active[b]) continue;
        float step = 0.155f * delta_ms;
        st.beam_x[b] += (float)st.beam_dir[b] * step;
        st.beam_dist[b] += step;
        if (st.beam_x[b] < 0.0f || st.beam_x[b] >= (float)mw || st.beam_dist[b] > 125.0f) {
            st.beam_active[b] = false; continue;
        }
        CRGB bc = CHSV((uint8_t)((fd_now_ms >> 1) + b * 60), 220, 255);
        int bx = (int)roundf(st.beam_x[b]);
        for (int k = 0; k < 6; k++) fd_set_px_clip(bx - k * st.beam_dir[b], gy - 6, (k < 2) ? CRGB(250, 255, 255) : bc);
        for (uint8_t o = 0; o < 6; o++) {
            if (!st.oct_alive[o]) continue;
            if (fabsf(st.beam_x[b] - (st.oct_x[o] + 3.0f)) < 5.0f) {
                st.oct_alive[o] = false; st.beam_active[b] = false;
                for (uint8_t p = 0; p < 8; p++)
                    fd_retro_spark(st.oct_x[o] + 3.0f, (float)(gy - 3), ((float)random8(26) - 13.0f) * 0.0015f, -0.012f,
                                   (p & 1) ? CRGB(255, 80, 40) : CRGB(255, 240, 140), 225);
                break;
            }
        }
    }

    // Octoroks patrol & spit rocks back at Link!
    for (uint8_t o = 0; o < 6; o++) {
        if (!st.oct_alive[o]) continue;
        st.oct_x[o] += (float)st.oct_dir[o] * 0.022f * delta_ms;
        if (st.oct_x[o] < 6.0f || st.oct_x[o] > (float)(mw - 12)) st.oct_dir[o] = -st.oct_dir[o];
        st.oct_cd[o] -= delta_ms;
        if (st.oct_cd[o] <= 0.0f) {
            st.oct_cd[o] = 1450.0f + (float)random8(180) * 4.0f;
            if (fabsf(st.oct_x[o] - st.x) < 130.0f) {
                for (uint8_t r = 0; r < 4; r++) if (!st.rock_active[r]) {
                    st.rock_active[r] = true;
                    st.rock_dir[r] = (st.x < st.oct_x[o]) ? -1 : 1;
                    st.rock_x[r] = st.oct_x[o] + 3.0f;
                    break;
                }
            }
        }
        if (st.y_off > -1.8f && st.hurt_ms == 0.0f && fabsf(st.oct_x[o] - st.x) < 6.5f) {
            st.hp = 0; st.dead_ms = 1200.0f;
        }
        fd_retro_blit((int)roundf(st.oct_x[o]), gy - 7, octorok, 7, 7, false, false);
    }

    // Octorok rocks: raised front wooden shield visibly deflects frontal rocks; jumping clears low rocks;
    // any unblocked rock that hits Link kills him in 1 hit!
    for (uint8_t r = 0; r < 4; r++) {
        if (!st.rock_active[r]) continue;
        st.rock_x[r] += (float)st.rock_dir[r] * 0.090f * delta_ms;
        if (st.rock_x[r] < 0.0f || st.rock_x[r] >= (float)mw) { st.rock_active[r] = false; continue; }
        int rx = (int)roundf(st.rock_x[r]);
        fd_set_px_clip(rx, gy - 4, CRGB(210, 125, 45));
        fd_set_px_clip(rx, gy - 3, CRGB(155, 80, 25));
        if (fabsf(st.rock_x[r] - (st.x + 5.0f)) < 5.0f && st.y_off > -1.8f) {
            st.rock_active[r] = false;
            bool shield_up = (st.rock_dir[r] == -st.dir && st.slash_ms == 0.0f);
            if (shield_up) {
                // Physical wooden shield block! Ricochet wood/gold sparks right off front shield
                float sx = st.x + (st.dir > 0 ? 8.5f : 1.5f);
                for (uint8_t p = 0; p < 6; p++)
                    fd_retro_spark(sx, (float)(gy - 4), (float)st.dir * (0.015f + (float)random8(12) * 0.001f),
                                   ((float)random8(22) - 13.0f) * 0.0012f,
                                   (p & 1) ? CRGB(255, 200, 40) : CRGB(215, 165, 95), 210);
            } else {
                // Unblocked hit (mid-slash or from behind) -> 1-hit death!
                st.hp = 0;
                st.dead_ms = 1200.0f;
                for (uint8_t p = 0; p < 8; p++)
                    fd_retro_spark(st.x + 5.0f, (float)(gy - 4), ((float)random8(24) - 12.0f) * 0.0013f, -0.013f, CRGB(255, 65, 35), 220);
            }
        }
    }

    int ly = gy - 10 + (int)roundf(st.y_off);
    if (ly < 0) ly = 0;
    fd_retro_blit((int)roundf(st.x), ly, link_spr[st.slash_ms > 0.0f ? 1 : 0], 10, 10, st.dir < 0, false);
    fd_retro_update_sparks(delta_ms, 0.00003f, 0.55f);
}

// ============================================================================
// 8: Kirby Dream Run (slot 188)
// ============================================================================
static void fd_kirby_init() {
    matrix->clear();
    fd_retro_clear_sparks();
    auto &st = fd_retro.kirby;
    st.x = 10.0f; st.y_off = 0.0f; st.vy = 0.0f; st.dir = 1; st.mode = 0; st.mode_ms = 0.0f;
    st.dead_ms = 0.0f; st.dodge_ok = (random8() < 234);
    st.star_active = false; st.star_x = 0.0f; st.star_dist = 0.0f; st.star_dir = 1;
    for (uint8_t i = 0; i < 5; i++) {
        st.wad_alive[i] = (i < ((mw >= 140) ? 5 : 2));
        st.wad_x[i] = (float)(55 + (i * ((int)mw - 80)) / 5) + (float)((int)random8(15) - 7);
        st.wad_dir[i] = (i & 1) ? 1 : -1;
        st.wad_respawn[i] = 0.0f;
    }
    st.gordo_cnt = (mw >= 180) ? 3 : ((mw >= 90) ? 1 : 0);
    for (uint8_t g = 0; g < st.gordo_cnt; g++) {
        st.gordo_x[g] = (float)(85 + g * ((int)(mw - 130) / (st.gordo_cnt > 1 ? (st.gordo_cnt - 1) : 1)));
    }
}

static void fd_pat_kirby(float delta_ms) {
    static const char *const kirby_spr[4][9] = {
        { "..MMMMM..", ".MMMMMMM.", "MMMMMDMDM", "MMMMmMMmM", "MMMMMMMMM", ".MMMMMMM.", "..MMMMM..", ".RR...RR.", "RRR...RRR" },
        { "..MMMMM..", ".MMMMMMM.", "MMMMMDMDM", "MMMMmMMmM", "MMMMMMMMM", ".MMMMMMM.", "..MMMMM..", "..RR.RR..", "..RR.RRR." },
        { "..MMMMM..", ".MMMMMMM.", "MMMMMDMDM", "MMMMmDDDM", "MMMMMDDDM", ".MMMMMMM.", "..MMMMM..", ".RR...RR.", ".RR...RR." },
        { ".MMMMMMM.", "MMMMMMMMM", "MMMMMDMDM", "MMMMmMMmM", "MMMMMMMMM", "MMMMMMMMM", ".MMMMMMM.", "..RR.RR..", "........." }
    };
    static const char *const waddle[7] = { ".OOOOO.", "OOOOOOO", "OOPDPDO", "OOPPPPO", "OOOOOOO", ".OOOOO.", "YY...YY" };
    static const char *const gordo[6]  = { "Y.VV.Y", ".VVVV.", "VVWVWW", "VVVVVV", ".VVVV.", "Y.VV.Y" };

    auto &st = fd_retro.kirby;
    int gy = (mh > 1) ? ((int)mh - 1) : 0;
    for (uint16_t y = 0; y < mh; y++) {
        CRGB sky((uint8_t)(4 + y / 2), (uint8_t)(2 + y / 3), (uint8_t)(12 + y));
        for (uint16_t x = 0; x < mw; x++) matrixleds[matrix->XY(x, y)] = sky;
    }
    for (uint16_t x = 0; x < mw; x++) {
        if (((x * 41 + 9) % 27) == 0 && mh >= 6) fd_set_px_clip(x, (x * 5) % 4, CRGB(120, 125, 165));
        fd_set_px_clip(x, gy, ((x & 1) == 0) ? CRGB(45, 175, 75) : CRGB(32, 135, 58));
    }

    // Spiky Gordos bobbing along the fence (cannot be inhaled!)
    int gordo_y_arr[3];
    for (uint8_t g = 0; g < st.gordo_cnt; g++) {
        int gy_pos = (gy >= 7) ? (gy - 6 - (int)roundf(sinf((float)fd_now_ms * 0.0032f + (float)g * 2.1f) * 1.4f)) : 0;
        if (gy_pos < 0) gy_pos = 0;
        gordo_y_arr[g] = gy_pos;
        fd_retro_blit((int)roundf(st.gordo_x[g]), gy_pos, gordo, 6, 6, false, false);
    }

    // Classic Kirby shocked pop-up & tumble-off death -> gold Warp Star drop-in!
    if (st.dead_ms > 0.0f) {
        st.dead_ms -= delta_ms;
        if (st.dead_ms > 400.0f) {
            if (st.dead_ms <= 1000.0f) {
                st.vy += 0.00014f * delta_ms;
                st.y_off += st.vy * delta_ms;
            }
            int ky = gy - 9 + (int)roundf(st.y_off);
            if (ky < (int)mh) {
                bool spin = (st.dead_ms <= 1000.0f) && (((fd_now_ms / 80) & 1) != 0);
                if (st.dead_ms > 1000.0f && (((fd_now_ms / 60) & 1) != 0))
                    fd_retro_blit_tint((int)roundf(st.x), ky, kirby_spr[2], 9, 9, spin, CRGB(255, 255, 255));
                else
                    fd_retro_blit((int)roundf(st.x), ky, kirby_spr[2], 9, 9, spin, false);
            }
        } else {
            // Descending gold Warp Star respawn!
            float prog = (400.0f - st.dead_ms) / 400.0f;
            int wx = (st.dir > 0) ? 14 : ((int)mw - 18);
            int wy = (int)(prog * (float)(gy - 3));
            fd_set_px_clip(wx, wy, CRGB(255, 255, 220));
            fd_set_px_clip(wx - 1, wy, CRGB(255, 215, 20)); fd_set_px_clip(wx + 1, wy, CRGB(255, 215, 20));
            fd_set_px_clip(wx, wy - 1, CRGB(255, 215, 20)); fd_set_px_clip(wx, wy + 1, CRGB(255, 215, 20));
        }
        fd_retro_update_sparks(delta_ms, 0.00003f, 0.50f);
        if (st.dead_ms <= 0.0f) fd_kirby_init();
        return;
    }

    st.mode_ms += delta_ms;
    if (st.mode == 0) {
        st.x += (float)st.dir * 0.046f * delta_ms;
        // Approach spiky Gordo: float over it if dodge_ok, else risk bumping into spikes!
        for (uint8_t g = 0; g < st.gordo_cnt; g++) {
            float ahead = (st.gordo_x[g] - st.x) * (float)st.dir;
            if (ahead > 8.0f && ahead < 22.0f && st.dodge_ok) {
                st.mode = 2; st.mode_ms = 0.0f; break;
            }
        }
        // Inhale Waddle Dee if right ahead
        if (st.mode == 0) {
            for (uint8_t i = 0; i < 5; i++) {
                if (!st.wad_alive[i]) continue;
                float ahead = (st.wad_x[i] - st.x) * (float)st.dir;
                if (ahead > 8.0f && ahead < 22.0f && st.dodge_ok) { st.mode = 1; st.mode_ms = 0.0f; break; }
            }
        }
    } else if (st.mode == 1) {
        float mouth_x = st.x + (st.dir > 0 ? 9.0f : 0.0f);
        if (random8() < 150)
            fd_retro_spark(mouth_x + (float)st.dir * (float)(8 + random8(14)), (float)(gy - 5) + ((float)random8(6) - 3.0f),
                           -(float)st.dir * 0.045f, 0.0f, CRGB(210, 235, 255), 160);
        for (uint8_t i = 0; i < 5; i++) {
            if (!st.wad_alive[i]) continue;
            float ahead = (st.wad_x[i] - st.x) * (float)st.dir;
            if (ahead > 2.0f && ahead < 26.0f) {
                st.wad_x[i] -= (float)st.dir * 0.065f * delta_ms;
                if (ahead < 8.0f) {
                    st.wad_alive[i] = false;
                    st.wad_respawn[i] = 2000.0f + (float)random8(120) * 10.0f;
                }
            }
        }
        if (st.mode_ms > 550.0f) {
            st.star_active = true; st.star_dir = st.dir; st.star_x = mouth_x; st.star_dist = 0.0f;
            st.mode = 0; st.mode_ms = 0.0f;
            st.dodge_ok = (random8() < 234);
        }
    } else { // Puff float high near top of display
        st.x += (float)st.dir * 0.042f * delta_ms;
        float target_y = (gy >= 10) ? -3.0f : -1.5f;
        st.y_off += (target_y + sinf((float)fd_now_ms * 0.009f) * 0.5f - st.y_off) * 0.20f;
        bool over_gordo = false;
        for (uint8_t g = 0; g < st.gordo_cnt; g++) {
            if (fabsf(st.gordo_x[g] - st.x) < 10.0f) { over_gordo = true; break; }
        }
        if (st.mode_ms > 850.0f && !over_gordo) {
            st.mode = 0; st.mode_ms = 0.0f;
            st.dodge_ok = (random8() < 234);
        }
    }
    if (st.mode != 2 && st.y_off < 0.0f) {
        st.y_off += 0.018f * delta_ms;
        if (st.y_off > 0.0f) st.y_off = 0.0f;
    }

    if (st.x <= 2.0f || st.x + 9.0f >= (float)(mw - 2)) {
        st.x = (st.x <= 2.0f) ? 2.0f : (float)(mw - 11);
        st.dir = -st.dir; st.mode = 0; st.mode_ms = 0.0f;
        st.dodge_ok = (random8() < 234);
    }

    // Spat glowing Star projectile (max 1/4 screen width, kills at most 1 Waddle Dee)
    if (st.star_active) {
        float step = 0.145f * delta_ms;
        st.star_x += (float)st.star_dir * step;
        st.star_dist += step;
        if (st.star_x < 0.0f || st.star_x >= (float)mw || st.star_dist >= (float)mw * 0.25f) {
            st.star_active = false;
            for (uint8_t p = 0; p < 6; p++)
                fd_retro_spark(st.star_x, (float)(gy - 5), ((float)random8(24) - 12.0f) * 0.0012f,
                               ((float)random8(20) - 10.0f) * 0.0012f, CRGB(255, 235, 110), 200);
        } else {
            int sx = (int)roundf(st.star_x), sy = gy - 5;
            fd_set_px_clip(sx, sy, CRGB(255, 255, 220));
            fd_set_px_clip(sx - 1, sy, CRGB(255, 215, 20)); fd_set_px_clip(sx + 1, sy, CRGB(255, 215, 20));
            fd_set_px_clip(sx, sy - 1, CRGB(255, 215, 20)); fd_set_px_clip(sx, sy + 1, CRGB(255, 215, 20));
            if (random8() < 150) fd_retro_spark((float)sx, (float)sy, 0.0f, 0.0f, CHSV((uint8_t)(fd_now_ms >> 1), 220, 255), 170);
            for (uint8_t i = 0; i < 5; i++) {
                if (!st.wad_alive[i]) continue;
                if (fabsf(st.star_x - (st.wad_x[i] + 3.0f)) < 5.0f) {
                    st.wad_alive[i] = false;
                    st.wad_respawn[i] = 2000.0f + (float)random8(120) * 10.0f;
                    st.star_active = false;
                    for (uint8_t p = 0; p < 8; p++)
                        fd_retro_spark(st.wad_x[i] + 3.0f, (float)(gy - 3), ((float)random8(26) - 13.0f) * 0.0015f, -0.012f, CHSV((uint8_t)(p * 32), 255, 255), 230);
                    break;
                }
            }
        }
    }

    int ky = gy - 9 + (int)roundf(st.y_off);
    if (ky < 0) ky = 0;

    // Check spiky Gordo collision (un-inhalable!)
    for (uint8_t g = 0; g < st.gordo_cnt; g++) {
        if (fabsf(st.gordo_x[g] - st.x) < 5.5f &&
            ky + 8 >= gordo_y_arr[g] && ky <= gordo_y_arr[g] + 5 &&
            st.y_off > -2.0f) {
            st.dead_ms = 1250.0f; st.vy = -0.042f;
            for (uint8_t p = 0; p < 12; p++)
                fd_retro_spark(st.x + 4.0f, (float)(ky + 4), ((float)random8(28) - 14.0f) * 0.0015f, -0.015f,
                               (p & 1) ? CRGB(255, 95, 185) : CRGB(255, 230, 40), 230);
            break;
        }
    }

    // Waddle Dees (respawn 4-6.4s after death on far half of fence; bonk Kirby if he fails to inhale/float)
    uint8_t wad_cap = (mw >= 140) ? 5 : 2;
    for (uint8_t i = 0; i < wad_cap; i++) {
        if (!st.wad_alive[i]) {
            st.wad_respawn[i] -= delta_ms;
            if (st.wad_respawn[i] <= 0.0f) {
                st.wad_alive[i] = true;
                float span = (mw > 40) ? (float)(mw / 3) : 10.0f;
                uint8_t rspan = (span < 250.0f) ? (uint8_t)span : 250;
                float rx = (st.x < (float)(mw / 2)) ? ((float)(mw - 16) - (float)random8(rspan))
                                                    : (12.0f + (float)random8(rspan));
                if (rx < 8.0f) rx = 8.0f;
                if (rx > (float)(mw - 12)) rx = (float)(mw - 12);
                st.wad_x[i] = rx;
                st.wad_dir[i] = (rx > st.x) ? -1 : 1;
                for (uint8_t p = 0; p < 5; p++)
                    fd_retro_spark(rx + 3.0f, (float)(gy - 3), ((float)random8(20) - 10.0f) * 0.0012f, -0.010f, CRGB(255, 210, 80), 190);
            }
            continue;
        }
        st.wad_x[i] += (float)st.wad_dir[i] * 0.018f * delta_ms;
        if (st.wad_x[i] < 6.0f || st.wad_x[i] > (float)(mw - 12)) st.wad_dir[i] = -st.wad_dir[i];
        if (st.dead_ms == 0.0f && st.mode == 0 && st.y_off > -1.5f && fabsf(st.wad_x[i] - st.x) < 5.5f) {
            st.dead_ms = 1250.0f; st.vy = -0.042f;
            for (uint8_t p = 0; p < 10; p++)
                fd_retro_spark(st.x + 4.0f, (float)(ky + 4), ((float)random8(26) - 13.0f) * 0.0014f, -0.014f, CRGB(255, 160, 210), 220);
        }
        fd_retro_blit((int)roundf(st.wad_x[i]), gy - 7, waddle, 7, 7, st.wad_dir[i] < 0, false);
    }

    uint8_t kf = (st.mode == 1) ? 2 : ((st.mode == 2) ? 3 : (uint8_t)((fd_now_ms / 130) & 1));
    fd_retro_blit((int)roundf(st.x), ky, kirby_spr[kf], 9, 9, st.dir < 0, false);
    fd_retro_update_sparks(delta_ms, 0.00002f, 0.55f);
}


static void fd_reset(uint32_t demo) {
    fd_now_ms = 0;
    fd_now_ms_f = 0.0f;
    if (mw == 0 || mh == 0) return;
    switch (demo) {
    case 0: fd_santa_init(); break;
    case 1: fd_sonic_init(); break;
    case 2: fd_pacman_init(); break;
    case 3: fd_mario_init(); break;
    case 4: fd_nyan_init(); break;
    case 5: fd_invaders_init(); break;
    case 6: fd_megaman_init(); break;
    case 7: fd_link_init(); break;
    case 8: fd_kirby_init(); break;
    default: break;
    }
}

static void fd_render(uint32_t demo, float delta_ms) {
    if (mw == 0 || mh == 0) return;
    // Run Santa & Reindeer 33% slower (0.67x); run Nyan Cat and the 7 character-game demos
    // 50% slower (0.5x) so movement & action are easy to photograph/film on the fence.
    delta_ms *= (demo == 0) ? 0.67f : 0.5f;
    fd_now_ms_f += delta_ms;
    fd_now_ms = (uint32_t)fd_now_ms_f;
    switch (demo) {
    case 0: fd_pat_santa(delta_ms); break;
    case 1: fd_pat_sonic(delta_ms); break;
    case 2: fd_pat_pacman(delta_ms); break;
    case 3: fd_pat_mario(delta_ms); break;
    case 4: fd_pat_nyan(delta_ms); break;
    case 5: fd_pat_invaders(delta_ms); break;
    case 6: fd_pat_megaman(delta_ms); break;
    case 7: fd_pat_link(delta_ms); break;
    case 8: fd_pat_kirby(delta_ms); break;
    default: break;
    }
}

#endif // FENCE_DEMOS_H
