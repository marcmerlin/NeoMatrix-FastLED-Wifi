#define LEDMATRIX
#include "neomatrix_config.h"
#include <LEDSprites.h>

cLEDSprites Sprites(&ledmatrix);

#define MY_SPRITE_WIDTH  11
#define MY_SPRITE_HEIGHT 10
#define PACMAN_FRAMES  3
#define PINKY_FRAMES  2

#define max_x (MATRIX_WIDTH - MY_SPRITE_WIDTH - 1)
#define max_y (MATRIX_HEIGHT - MY_SPRITE_HEIGHT -1)

#define POWER_PILL_SIZE	4
const uint8_t PowerPillData[] = 
{
  B8_1BIT(01100000),
  B8_1BIT(11110000),
  B8_1BIT(11110000),
  B8_1BIT(01100000)
};
const CRGB PowerPillColTab[] =  {  CRGB(48, 48, 255)  };

const uint8_t PacmanRightData[] = 
{
  // Pacman Open
  B8_2BIT(00021112),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(01111111),B8_2BIT(00000000),
  B8_2BIT(21111110),B8_2BIT(00000000),
  B8_2BIT(11111000),B8_2BIT(00000000),
  B8_2BIT(11111000),B8_2BIT(00000000),
  B8_2BIT(21111110),B8_2BIT(00000000),
  B8_2BIT(01111111),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(00021112),B8_2BIT(00000000),
  // Pacman Half
  B8_2BIT(00021112),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(21111111),B8_2BIT(11200000),
  B8_2BIT(11111200),B8_2BIT(00000000),
  B8_2BIT(11111200),B8_2BIT(00000000),
  B8_2BIT(21111111),B8_2BIT(11200000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(00021112),B8_2BIT(00000000),
  // Pacman Closed
  B8_2BIT(00021112),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(21111111),B8_2BIT(11200000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(21111111),B8_2BIT(11200000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(00021112),B8_2BIT(00000000)
};
const uint8_t PacmanRightMask[] = 
{
  // Pacman Open
  B8_1BIT(00011111),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(01111111),B8_1BIT(00000000),
  B8_1BIT(11111110),B8_1BIT(00000000),
  B8_1BIT(11111000),B8_1BIT(00000000),
  B8_1BIT(11111000),B8_1BIT(00000000),
  B8_1BIT(11111110),B8_1BIT(00000000),
  B8_1BIT(01111111),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(00011111),B8_1BIT(00000000),
  // Pacman Half
  B8_1BIT(00011111),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111100),B8_1BIT(00000000),
  B8_1BIT(11111100),B8_1BIT(00000000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(00011111),B8_1BIT(00000000),
  // Pacman Closed
  B8_1BIT(00011111),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(00011111),B8_1BIT(00000000)
};
const CRGB PacmanRightColTab[] =  {  CRGB(255, 255, 0), CRGB(100, 100, 0), CRGB(255, 255, 255)  };

const uint8_t PinkyData[] = 
{
  // Pinky Frame 1
  B8_2BIT(00001110),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(01122212),B8_2BIT(22000000),
  B8_2BIT(11122312),B8_2BIT(23100000),
  B8_2BIT(11122212),B8_2BIT(22100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(11001110),B8_2BIT(01100000),
  // Pinky Frame 2
  B8_2BIT(00001110),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(01122212),B8_2BIT(22000000),
  B8_2BIT(11122312),B8_2BIT(23100000),
  B8_2BIT(11122212),B8_2BIT(22100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(10011011),B8_2BIT(00100000),
};
const uint8_t PinkyMask[] = 
{
  // Pinky Frame 1
  B8_1BIT(00001110),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11001110),B8_1BIT(01100000),
  // Pinky Frame 2
  B8_1BIT(00001110),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(10011011),B8_1BIT(00100000),
};
const CRGB PinkyColTab[] =  {  CRGB(255, 0, 0), CRGB(255, 255, 255), CRGB(0, 0, 255)  };

const uint8_t PacmanLeftData[] = 
{
  // Pacman Open
  B8_2BIT(00021112),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(00011111),B8_2BIT(11000000),
  B8_2BIT(00001111),B8_2BIT(11200000),
  B8_2BIT(00000011),B8_2BIT(11100000),
  B8_2BIT(00000011),B8_2BIT(11100000),
  B8_2BIT(00001111),B8_2BIT(11200000),
  B8_2BIT(00011111),B8_2BIT(11000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(00021112),B8_2BIT(00000000),
  // Pacman Half
  B8_2BIT(00021112),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(21111111),B8_2BIT(11200000),
  B8_2BIT(00000211),B8_2BIT(11100000),
  B8_2BIT(00000211),B8_2BIT(11100000),
  B8_2BIT(21111111),B8_2BIT(11200000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(00021112),B8_2BIT(00000000),
  // Pacman Closed
  B8_2BIT(00021112),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(21111111),B8_2BIT(11200000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(21111111),B8_2BIT(11200000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(00021112),B8_2BIT(00000000)
};
const uint8_t PacmanLeftMask[] = 
{
  // Pacman Open
  B8_1BIT(00011111),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(00011111),B8_1BIT(11000000),
  B8_1BIT(00001111),B8_1BIT(11100000),
  B8_1BIT(00000011),B8_1BIT(11100000),
  B8_1BIT(00000011),B8_1BIT(11100000),
  B8_1BIT(00001111),B8_1BIT(11100000),
  B8_1BIT(00011111),B8_1BIT(11000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(00011111),B8_1BIT(00000000),
  // Pacman Half
  B8_1BIT(00011111),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(00000111),B8_1BIT(11100000),
  B8_1BIT(00000111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(00011111),B8_1BIT(00000000),
  // Pacman Closed
  B8_1BIT(00011111),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(00011111),B8_1BIT(00000000)
};
const CRGB PacmanLeftColTab[] =  {  CRGB(255, 255, 0), CRGB(100, 100, 0), CRGB(255, 255, 255)  };

const uint8_t GhostData[] = 
{
  // Ghost Frame 1
  B8_2BIT(00001110),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(01122122),B8_2BIT(11000000),
  B8_2BIT(11122122),B8_2BIT(11100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(11131313),B8_2BIT(11100000),
  B8_2BIT(11313131),B8_2BIT(31100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(11001110),B8_2BIT(01100000),
  // Ghost Frame 2
  B8_2BIT(00001110),B8_2BIT(00000000),
  B8_2BIT(00111111),B8_2BIT(10000000),
  B8_2BIT(01111111),B8_2BIT(11000000),
  B8_2BIT(01122122),B8_2BIT(11000000),
  B8_2BIT(11122122),B8_2BIT(11100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(11131313),B8_2BIT(11100000),
  B8_2BIT(11313131),B8_2BIT(31100000),
  B8_2BIT(11111111),B8_2BIT(11100000),
  B8_2BIT(10011011),B8_2BIT(00100000)
};
const uint8_t GhostMask[] = 
{
  // Ghost Frame 1
  B8_1BIT(00001110),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11001110),B8_1BIT(01100000),
  // Ghost Frame 2
  B8_1BIT(00001110),B8_1BIT(00000000),
  B8_1BIT(00111111),B8_1BIT(10000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(01111111),B8_1BIT(11000000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(11111111),B8_1BIT(11100000),
  B8_1BIT(10011011),B8_1BIT(00100000)
};
const CRGB GhostColTab[] =  {  CRGB(0, 0, 255), CRGB(255, 255, 255), CRGB(255, 90, 120)  };

const uint8_t S200Data[] = 
{
  B8_1BIT(00000000),B8_1BIT(00000000),
  B8_1BIT(01000100),B8_1BIT(01000000),
  B8_1BIT(10101010),B8_1BIT(10100000),
  B8_1BIT(10101010),B8_1BIT(10100000),
  B8_1BIT(00101010),B8_1BIT(10100000),
  B8_1BIT(01001010),B8_1BIT(10100000),
  B8_1BIT(11100100),B8_1BIT(01000000),
  B8_1BIT(00000000),B8_1BIT(00000000),
  B8_1BIT(00000000),B8_1BIT(00000000),
  B8_1BIT(00000000),B8_1BIT(00000000)
};
const CRGB S200ColTab[] =  {  CRGB(0, 192, 255)  };

const uint8_t EyesData[] = 
{
  B8_2BIT(00000000),B8_2BIT(00000000),
  B8_2BIT(00000000),B8_2BIT(00000000),
  B8_2BIT(01110001),B8_2BIT(11000000),
  B8_2BIT(11111011),B8_2BIT(11100000),
  B8_2BIT(11122011),B8_2BIT(12200000),
  B8_2BIT(11122011),B8_2BIT(12200000),
  B8_2BIT(01110001),B8_2BIT(11000000),
  B8_2BIT(00000000),B8_2BIT(00000000),
  B8_2BIT(00000000),B8_2BIT(00000000),
  B8_2BIT(00000000),B8_2BIT(00000000)
};
const uint8_t EyesMask[] = 
{
  B8_1BIT(00000000),B8_1BIT(00000000),
  B8_1BIT(00000000),B8_1BIT(00000000),
  B8_1BIT(01110001),B8_1BIT(11000000),
  B8_1BIT(11111011),B8_1BIT(11100000),
  B8_1BIT(11111011),B8_1BIT(11100000),
  B8_1BIT(11111011),B8_1BIT(11100000),
  B8_1BIT(01110001),B8_1BIT(11000000),
  B8_1BIT(00000000),B8_1BIT(00000000),
  B8_1BIT(00000000),B8_1BIT(00000000),
  B8_1BIT(00000000),B8_1BIT(00000000)
};
const CRGB EyesColTab[] =  {  CRGB(255, 255, 255), CRGB(0, 0, 255), CRGB(0, 0, 0)  };

cSprite SprPacmanRight(MY_SPRITE_WIDTH, MY_SPRITE_HEIGHT, PacmanRightData, PACMAN_FRAMES, _2BIT, PacmanRightColTab, PacmanRightMask);
cSprite SprPinky(MY_SPRITE_WIDTH, MY_SPRITE_HEIGHT, PinkyData, PINKY_FRAMES, _2BIT, PinkyColTab, PinkyMask);
cSprite SprPacmanLeft(MY_SPRITE_WIDTH, MY_SPRITE_HEIGHT, PacmanLeftData, PACMAN_FRAMES, _2BIT, PacmanLeftColTab, PacmanLeftMask);
cSprite SprGhost(MY_SPRITE_WIDTH, MY_SPRITE_HEIGHT, GhostData, PINKY_FRAMES, _2BIT, GhostColTab, GhostMask);
cSprite SprPill(POWER_PILL_SIZE, POWER_PILL_SIZE, PowerPillData, 1, _1BIT, PowerPillColTab, PowerPillData);
cSprite Spr200(MY_SPRITE_WIDTH, MY_SPRITE_HEIGHT, S200Data, 1, _1BIT, S200ColTab, S200Data);
cSprite SprEyes(MY_SPRITE_WIDTH, MY_SPRITE_HEIGHT, EyesData, 1, _2BIT, EyesColTab, EyesMask);

static uint8_t inmaze = 0;
static uint8_t pinmaze = 0;
static uint8_t ginmaze = 0;
static bool ghostdead = false;
static uint8_t pacman_loops;

const CRGB GhostColPink[]   = { CRGB(255, 105, 180), CRGB(255, 255, 255), CRGB(0, 0, 255) };
const CRGB GhostColCyan[]   = { CRGB(0, 255, 255),   CRGB(255, 255, 255), CRGB(0, 0, 255) };
const CRGB GhostColOrange[] = { CRGB(255, 140, 0),   CRGB(255, 255, 255), CRGB(0, 0, 255) };

cSprite SprGhostNormal[4] = {
    cSprite(MY_SPRITE_WIDTH, MY_SPRITE_HEIGHT, PinkyData, PINKY_FRAMES, _2BIT, PinkyColTab,    PinkyMask),
    cSprite(MY_SPRITE_WIDTH, MY_SPRITE_HEIGHT, PinkyData, PINKY_FRAMES, _2BIT, GhostColPink,   PinkyMask),
    cSprite(MY_SPRITE_WIDTH, MY_SPRITE_HEIGHT, PinkyData, PINKY_FRAMES, _2BIT, GhostColCyan,   PinkyMask),
    cSprite(MY_SPRITE_WIDTH, MY_SPRITE_HEIGHT, PinkyData, PINKY_FRAMES, _2BIT, GhostColOrange, PinkyMask),
};

enum Pm1dState : uint8_t { PM1D_CHASE = 0, PM1D_POWERED, PM1D_DYING, PM1D_ROUND_END };
enum Pm1dGhostState : uint8_t { PM1D_G_NORMAL = 0, PM1D_G_FRIGHTENED, PM1D_G_SCORE, PM1D_G_EYES, PM1D_G_GONE };

struct Pm1dGhost {
    int16_t x;
    int8_t dir;
    Pm1dGhostState state;
    uint8_t timer;
};

static Pm1dState pm1d_state = PM1D_CHASE;
static int16_t pm1d_pac_x = 0;
static int8_t pm1d_pac_dir = 1;
static int16_t pm1d_pill_x = 0;
static bool pm1d_pill_active = false;
static uint16_t pm1d_tick = 0;
static uint8_t pm1d_timer = 0;
static uint64_t pm1d_dots = 0;
static Pm1dGhost pm1d_ghosts[4];

#define PM1D_GHOST_GAP 14
#define PM1D_Y         1
#define PM1D_PILL_Y    4
#define PM1D_DOT_STEP  10

static void pacman_1d_spawn_round()
{
    const int16_t max_sprite_x = (int16_t)mw - MY_SPRITE_WIDTH;
    bool ghosts_on_left = random(2);

    if (ghosts_on_left) {
        int16_t lead_x = random(50, 96);
        for (uint8_t i = 0; i < 4; i++) {
            pm1d_ghosts[i].x = lead_x - (int16_t)i * PM1D_GHOST_GAP;
            pm1d_ghosts[i].dir = 1;
            pm1d_ghosts[i].state = PM1D_G_NORMAL;
            pm1d_ghosts[i].timer = 0;
        }
        pm1d_pac_x = random(lead_x + 55, max_sprite_x - 65);
        if (random(100) < 65) {
            pm1d_pill_x = random(pm1d_pac_x + 40, (int16_t)mw - 12);
        } else {
            pm1d_pill_x = random(8, lead_x - 10);
        }
    } else {
        int16_t lead_x = random(max_sprite_x - 95, max_sprite_x - 49);
        for (uint8_t i = 0; i < 4; i++) {
            pm1d_ghosts[i].x = lead_x + (int16_t)i * PM1D_GHOST_GAP;
            pm1d_ghosts[i].dir = -1;
            pm1d_ghosts[i].state = PM1D_G_NORMAL;
            pm1d_ghosts[i].timer = 0;
        }
        pm1d_pac_x = random(65, lead_x - 55);
        if (random(100) < 65) {
            pm1d_pill_x = random(12, pm1d_pac_x - 40);
        } else {
            pm1d_pill_x = random(lead_x + 10, (int16_t)mw - 12);
        }
    }

    pm1d_pac_dir = (pm1d_pill_x >= pm1d_pac_x) ? 1 : -1;
    pm1d_pill_active = true;
    pm1d_state = PM1D_CHASE;
    pm1d_tick = 0;
    pm1d_timer = 0;
    pm1d_dots = ~0ULL;
}

static void pacman_1d_setup(uint8_t loopcnt)
{
    pacman_loops = loopcnt;
    pacman_1d_spawn_round();
}

static uint8_t pacman_1d_loop()
{
    const int16_t max_sprite_x = (int16_t)mw - MY_SPRITE_WIDTH;
    pm1d_tick++;

    if ((pm1d_tick % 4) == 0) {
        SprPacmanRight.IncreaseFrame();
        SprPacmanLeft.IncreaseFrame();
    }
    if ((pm1d_tick % 5) == 0) {
        SprGhost.IncreaseFrame();
        for (uint8_t i = 0; i < 4; i++) {
            SprGhostNormal[i].IncreaseFrame();
        }
    }

    if (pm1d_state == PM1D_CHASE) {
        pm1d_pac_dir = (pm1d_pill_x >= pm1d_pac_x) ? 1 : -1;
        pm1d_pac_x += pm1d_pac_dir;
        if (pm1d_pac_x < 0) pm1d_pac_x = 0;
        if (pm1d_pac_x > max_sprite_x) pm1d_pac_x = max_sprite_x;

        // Eat pellets as Pac-Man passes
        uint16_t dot_idx = (uint16_t)(pm1d_pac_x + 5) / PM1D_DOT_STEP;
        if (dot_idx < 64) pm1d_dots &= ~(1ULL << dot_idx);

        // Ghosts chase Pac-Man
        for (uint8_t i = 0; i < 4; i++) {
            pm1d_ghosts[i].dir = (pm1d_pac_x >= pm1d_ghosts[i].x) ? 1 : -1;
            pm1d_ghosts[i].x += pm1d_ghosts[i].dir;
            if (pm1d_ghosts[i].x < 0) pm1d_ghosts[i].x = 0;
            if (pm1d_ghosts[i].x > max_sprite_x) pm1d_ghosts[i].x = max_sprite_x;
        }

        // Check power pill collision first
        if (pm1d_pill_active && abs((pm1d_pac_x + 5) - (pm1d_pill_x + 2)) <= 5) {
            pm1d_pill_active = false;
            pm1d_state = PM1D_POWERED;
            for (uint8_t i = 0; i < 4; i++) {
                pm1d_ghosts[i].state = PM1D_G_FRIGHTENED;
                pm1d_ghosts[i].dir = (pm1d_ghosts[i].x >= pm1d_pac_x) ? 1 : -1;
            }
        } else {
            // Check ghost collision -> Pac-Man dies
            for (uint8_t i = 0; i < 4; i++) {
                if (abs(pm1d_pac_x - pm1d_ghosts[i].x) <= (MY_SPRITE_WIDTH - 3)) {
                    pm1d_state = PM1D_DYING;
                    pm1d_timer = 28;
                    break;
                }
            }
        }
    } else if (pm1d_state == PM1D_POWERED) {
        // Find nearest frightened ghost for Pac-Man to chase
        int16_t best_dist = 32767;
        int8_t target_idx = -1;
        for (uint8_t i = 0; i < 4; i++) {
            if (pm1d_ghosts[i].state == PM1D_G_FRIGHTENED) {
                int16_t d = abs(pm1d_ghosts[i].x - pm1d_pac_x);
                if (d < best_dist) {
                    best_dist = d;
                    target_idx = (int8_t)i;
                }
            }
        }

        if (target_idx >= 0) {
            pm1d_pac_dir = (pm1d_ghosts[target_idx].x >= pm1d_pac_x) ? 1 : -1;
            pm1d_pac_x += pm1d_pac_dir;
            if (pm1d_pac_x < 0) pm1d_pac_x = 0;
            if (pm1d_pac_x > max_sprite_x) pm1d_pac_x = max_sprite_x;
            uint16_t dot_idx = (uint16_t)(pm1d_pac_x + 5) / PM1D_DOT_STEP;
            if (dot_idx < 64) pm1d_dots &= ~(1ULL << dot_idx);
        }

        bool any_active = false;
        for (uint8_t i = 0; i < 4; i++) {
            Pm1dGhost &g = pm1d_ghosts[i];
            if (g.state == PM1D_G_FRIGHTENED) {
                any_active = true;
                // Flee at half speed so Pac-Man catches them
                if (pm1d_tick & 1) {
                    g.x += g.dir;
                }
                if (g.x < -MY_SPRITE_WIDTH || g.x > (int16_t)mw) {
                    g.state = PM1D_G_GONE;
                } else if (abs(pm1d_pac_x - g.x) <= (MY_SPRITE_WIDTH - 3)) {
                    g.state = PM1D_G_SCORE;
                    g.timer = 12;
                }
            } else if (g.state == PM1D_G_SCORE) {
                any_active = true;
                if (g.timer > 0) {
                    g.timer--;
                } else {
                    g.state = PM1D_G_EYES;
                    g.dir = (g.x < (int16_t)(mw / 2)) ? -1 : 1;
                }
            } else if (g.state == PM1D_G_EYES) {
                any_active = true;
                g.x += g.dir * 3;
                if (g.x < -MY_SPRITE_WIDTH || g.x > (int16_t)mw) {
                    g.state = PM1D_G_GONE;
                }
            }
        }

        if (!any_active) {
            pm1d_state = PM1D_ROUND_END;
            pm1d_timer = 20;
        }
    } else if (pm1d_state == PM1D_DYING) {
        if (pm1d_timer > 0) {
            pm1d_timer--;
        } else {
            pm1d_state = PM1D_ROUND_END;
            pm1d_timer = 12;
        }
    } else if (pm1d_state == PM1D_ROUND_END) {
        if (pm1d_timer > 0) {
            pm1d_timer--;
        } else if (pacman_loops > 0) {
            pacman_loops--;
            pacman_1d_spawn_round();
        } else {
            return 0;
        }
    }

    // Render frame
    matrix->clear();

    // Top & bottom blue maze walls
    ledmatrix.DrawLine(0, 0, mw - 1, 0, CRGB(0, 0, 96));
    ledmatrix.DrawLine(0, mh - 1, mw - 1, mh - 1, CRGB(0, 0, 96));

    // Pellets along center corridor
    for (uint16_t idx = 1; idx < 64; idx++) {
        int16_t dx = (int16_t)(idx * PM1D_DOT_STEP);
        if (dx >= (int16_t)mw - 4) break;
        if (pm1d_dots & (1ULL << idx)) {
            ledmatrix(dx, 5) = CRGB(120, 100, 40);
            ledmatrix(dx, 6) = CRGB(120, 100, 40);
        }
    }

    // Blinking power pill
    if (pm1d_pill_active && ((pm1d_tick >> 3) & 1)) {
        SprPill.SetPosition(pm1d_pill_x, PM1D_PILL_Y);
        SprPill.Render(&ledmatrix);
    }

    // Ghosts
    for (uint8_t i = 0; i < 4; i++) {
        Pm1dGhost &g = pm1d_ghosts[i];
        if (g.state == PM1D_G_NORMAL) {
            SprGhostNormal[i].SetPosition(g.x, PM1D_Y);
            SprGhostNormal[i].Render(&ledmatrix);
        } else if (g.state == PM1D_G_FRIGHTENED) {
            SprGhost.SetPosition(g.x, PM1D_Y);
            SprGhost.Render(&ledmatrix);
        } else if (g.state == PM1D_G_SCORE) {
            Spr200.SetPosition(g.x, PM1D_Y);
            Spr200.Render(&ledmatrix);
        } else if (g.state == PM1D_G_EYES) {
            SprEyes.SetPosition(g.x, PM1D_Y);
            SprEyes.Render(&ledmatrix);
        }
    }

    // Pac-Man (or shrinking death animation)
    if (pm1d_state == PM1D_DYING) {
        int16_t rad = (pm1d_timer * 5) / 28;
        if (rad > 0 && ((pm1d_timer >> 1) & 1)) {
            ledmatrix.DrawFilledCircle(pm1d_pac_x + 5, 6, rad, CRGB(255, 255, 0));
        }
    } else if (pm1d_state != PM1D_ROUND_END) {
        cSprite &pac = (pm1d_pac_dir >= 0) ? SprPacmanRight : SprPacmanLeft;
        pac.SetPosition(pm1d_pac_x, PM1D_Y);
        pac.Render(&ledmatrix);
    }

    matrix->show();
    return 1;
}

void pacman_setup(uint8_t loopcnt)
{
    if (mw == 350 && mh == 12) {
        pacman_1d_setup(loopcnt);
        return;
    }
    Serial.println("Sprite setup");
    // Cleanup from previous run
    Sprites.RemoveSprite(&SprPacmanLeft);
    Sprites.RemoveSprite(&SprPacmanRight);
    Sprites.RemoveSprite(&SprPinky);
    Sprites.RemoveSprite(&SprGhost);
    Sprites.RemoveSprite(&SprPill);
    Sprites.RemoveSprite(&SprEyes);
    Sprites.RemoveSprite(&Spr200);
    // Rate is a divider, higher rate is slower.
    SprPacmanRight.SetPositionFrameMotionOptions(0/*X*/, -10/*Y*/, 0/*Frame*/, 4/*FrameRate*/, 0/*XChange*/, 0/*XRate*/, 1/*YChange*/, 1/*YRate*/, SPRITE_DETECT_EDGE | SPRITE_DETECT_COLLISION);
    Sprites.AddSprite(&SprPacmanRight);
    SprPinky.SetPositionFrameMotionOptions(     0 /*X*/, -62/*Y*/, 0/*Frame*/, 2/*FrameRate*/, 0/*XChange*/, 0/*XRate*/, 1/*YChange*/, 1/*YRate*/, SPRITE_Y_KEEPIN | SPRITE_DETECT_EDGE);
    Sprites.AddSprite(&SprPinky);
    Serial.print("Top X for sprite: ");
    Serial.print(max_x);
    Serial.print(". Top Y for sprite: ");
    Serial.println(max_y);
    Serial.println("Sprite setup done");
    inmaze = 0;
    pinmaze = 0;
    ginmaze = 0;
    ghostdead = false;
    pacman_loops = loopcnt;
}

uint8_t pacman_loop()
{
    if (mw == 350 && mh == 12) return pacman_1d_loop();

    //uint8_t pcmr = SprPacmanRight.GetFlags();

    int16_t pcmrx = SprPacmanRight.m_X;
    int16_t pcmry = SprPacmanRight.m_Y;
    int16_t pcmlx = SprPacmanLeft.m_X;
    int16_t pcmly = SprPacmanLeft.m_Y;
    int16_t gx = SprGhost.m_X;
    int16_t gy = SprGhost.m_Y;
    int16_t px = SprPinky.m_X;
    int16_t py = SprPinky.m_Y;
    //int8_t ex = SprEyes.m_X;
    //int8_t ey = SprEyes.m_Y;

    matrix->clear();
    Sprites.UpdateSprites();
    Sprites.DetectCollisions();
#if 0
    Serial.print("rx: ");
    Serial.print(pcmrx);
    Serial.print(" ry: ");
    Serial.print(pcmry);
    Serial.print(" / ");

    Serial.print("lx: ");
    Serial.print(pcmlx);
    Serial.print(" ly: ");
    Serial.print(pcmly);
    Serial.print(" / ");

    Serial.print("px: ");
    Serial.print(px);
    Serial.print(" py: ");
    Serial.print(py);
    Serial.print(" | ");

    Serial.print("gx: ");
    Serial.print(gx);
    Serial.print(" gy: ");
    Serial.print(gy);
    Serial.print(" / ");

    Serial.print(pcmr & SPRITE_EDGE_X_MIN);
    Serial.print(pcmr & SPRITE_EDGE_X_MAX);
    Serial.print(pcmr & SPRITE_EDGE_Y_MIN);
    Serial.print(pcmr & SPRITE_EDGE_Y_MAX);
    Serial.print(" ");
    Serial.print(pcmr, HEX);
    Serial.print(" ");
    Serial.println(inmaze);
#endif

    // So you are going to ask "why are you not using the edge detection code"
    // First, SPRITE_X|Y_KEEPIN does not work if you want your sprite to go around
    // the screen like I'm doing
    // Second, the edge detection is buggy-ish and triggered either right at the 
    // boundary or one pixel too late. That's not a big deal if you use it to
    // bounce back, but it breaks things if you change direction at the edge, like
    // I'm doing.
    // On top of that, I have a small state machine to keep track of what kind
    // of bouncing I'm doing depending on which time around it is, so there you go
    // the code below is what I need...

    // void SetMotion XRate, int8_t YChange, uint8_t YRate);
    // Sets the X & Y change values and the rate of change. If the XRate and/or
    // YRate is '0' then the appropriate axis motion will be disabled.
    // The higher the rate, the more the sprite slows down
    if (gy < 1 && ginmaze == 6) {
	//Serial.println("Ghost hit bottom/left wall2");
	SprGhost.SetMotion(1, 2, 0, 0);
	ginmaze = 7;
    }
    else if (gx > max_x && ginmaze == 7) {
	//Serialln("Ghost hit bottom/right wall2");
	SprGhost.SetMotion(0, 0, 1, 2);
	ginmaze = 8;
    }
    else if (gy > max_y && ginmaze == 8) {
	SprGhost.SetMotion(-1, 2, 0, 0);
	//Serialln("Ghost hit top/right wall2");
	ginmaze = 9;
    }
    else if (gx < 1 && ginmaze == 9) {
	//Serialln("Ghost hit top/left wall3");
	SprGhost.SetMotion(0, 0, -1, 2);
	ginmaze = 10;
    }


    if (pcmry >= max_y && !inmaze) inmaze = 1;
    if (pcmry >= max_y && inmaze == 1) {
	SprPacmanRight.SetMotion(1, 1, 0, 0);
	//Serialln("Pacman hit top/left wall");
	inmaze = 2;
    }
    else if (pcmrx >= max_x && inmaze == 2) {
	//Serialln("Pacman hit top/right wall");
	SprPacmanRight.SetMotion(0, 0, -1, 1);
	inmaze = 3;
    }
    else if (pcmry <= 1 && inmaze == 3) {
	//Serialln("Pacman hit bottom/right wall");
	SprPacmanRight.SetMotion(-1, 1, 0, 0);
	inmaze = 4;
	if (pacman_loops == 0) {
	    SprPill.SetPositionFrameMotionOptions(3 /*X*/, MATRIX_HEIGHT - 7/*Y*/, 0/*Frame*/, 0/*FrameRate*/, 0/*XChange*/, 0/*XRate*/, 0/*YChange*/, 0/*YRate*/, 0);
	    Sprites.AddSprite(&SprPill);
	} else { pacman_loops--; }
    }
    else if (pcmrx <= 1 && inmaze == 4) {
	//Serialln("Pacman hit bottom/left wall");
	SprPacmanRight.SetMotion(0, 0, 1, 1);
	inmaze = 1;
    }

    if (inmaze<6 && SprPacmanRight.GetFlags() & SPRITE_COLLISION)
    {
	//Serialln("Pill Collision");
	inmaze = 6;
	ginmaze = 6;
	Sprites.RemoveSprite(&SprPinky);
	Sprites.RemoveSprite(&SprPacmanRight);
	Sprites.RemoveSprite(&SprPill);
	SprPacmanLeft.SetPositionFrameMotionOptions(SprPacmanRight.m_X, SprPacmanRight.m_Y, 0/*Frame*/, 4/*FrameRate*/, 0/*XChange*/, 0/*XRate*/, -1/*YChange*/, 1/*YRate*/, SPRITE_DETECT_EDGE | SPRITE_DETECT_COLLISION);
	Sprites.AddSprite(&SprPacmanLeft);
	SprGhost.SetPositionFrameMotionOptions(SprPinky.m_X, SprPinky.m_Y, 0/*Frame*/, 3/*FrameRate*/, 0/*XChange*/, 2/*XRate*/, -1/*YChange*/, 2/*YRate*/, SPRITE_DETECT_EDGE | SPRITE_DETECT_COLLISION);
	Sprites.AddSprite(&SprGhost);
    }
    else if (pcmly <= 1 && inmaze == 6) {
	//Serialln("Pacman hit bottom/left wall2");
	SprPacmanLeft.SetMotion(1, 1, 0, 0);
	inmaze = 7;
    }
    else if (pcmlx >= max_x && inmaze == 7) {
	//Serialln("Pacman hit bottom/right wall2");
	SprPacmanLeft.SetMotion(0, 0, 1, 1);
	inmaze = 8;
    }
    else if (pcmly >= max_y && inmaze == 8) {
	SprPacmanLeft.SetMotion(-1, 1, 0, 0);
	//Serialln("Pacman hit top/right wall2");
	inmaze = 9;
    }
    else if (pcmlx <= 1 && inmaze == 9) {
	//Serialln("Pacman hit top/left wall3");
	SprPacmanLeft.SetMotion(0, 0, -1, 1);
	inmaze = 10;
    }


    if (py >= max_y && !pinmaze) pinmaze = 1;
    if (py >= max_y && pinmaze == 1) {
	SprPinky.SetMotion(1, 1, 0, 0);
	//Serialln("Pinky hit top/left wall");
	pinmaze = 2;
    }
    else if (px >= max_x && pinmaze == 2) {
	//Serialln("Pinky hit top/right wall");
	SprPinky.SetMotion(0, 0, -1, 1);
	pinmaze = 3;
    }
    else if (py <= 1 && pinmaze == 3) {
	//Serialln("Pinky hit bottom/right wall");
	SprPinky.SetMotion(-1, 1, 0, 0);
	pinmaze = 4;
    }
    else if (px <= 1 && pinmaze == 4) {
	//Serialln("Pinky hit bottom/left wall");
	SprPinky.SetMotion(0, 0, 1, 1);
	pinmaze = 1;
    }

    // ginmaze > 5 && 
    if (!ghostdead && SprGhost.GetFlags() & SPRITE_COLLISION)
    {
	//Serialln("Ghost killed");
	Sprites.RemoveSprite(&SprGhost);
	Spr200.SetPositionFrameMotionOptions(SprGhost.m_X+1, SprGhost.m_Y, 0, 0, 0, 0, 0, 0);
	Sprites.AddSprite(&Spr200);

	ghostdead = true;
	SprEyes.SetPositionFrameMotionOptions(SprGhost.m_X, SprGhost.m_Y, 0, 0, 0, 0, -1, 3, 0);
	Sprites.AddSprite(&SprEyes);
    }

    if (ghostdead && SprEyes.m_Y < 1) {
	//Serialln("Eye Bounce #1");
	SprEyes.m_Y = 1;
	SprEyes.SetMotion(0, 0, 1, 3);
    }
    else if (SprEyes.m_Y > MATRIX_HEIGHT) {
	//Serialln("Ghost eyes left the building, stopping");
	SprEyes.m_Y = 0;
	return 0;
    }

    Sprites.RenderSprites();
    ledmatrix.DrawLine (ledmatrix.Width()/2, MY_SPRITE_HEIGHT, ledmatrix.Width()/2, ledmatrix.Height() - 1 - MY_SPRITE_HEIGHT, CRGB::Grey);
    matrix->show();
    return 1;
}
// vim:sts=4:sw=4
