#ifndef nfldefines_h
#define nfldefines_h

// old old strips were 48, previous ones are 60, new ones are 70
#define LED_LENGTH 70

#ifdef ESP32
    #define WIFI
    #if defined(ARDUINO_ADAFRUIT_MATRIXPORTAL_ESP32S3)
	#pragma message "Adafruit S3 Matrixportal selecting GFXDISPLAY_M350BY12"
	#define GFXDISPLAY_M350BY12
    #else
	// the demo array is too long for smartmatrix to work reliably on
	// ESP32 with PSRAM, and we don't use that output, so turn it off.
	#pragma message "Framebuffer only mode, Disabling SmartMatrix output"
	#define FRAMEBUFFER
	// then this ESP32 doesn't have output and helps run an rPi. As a resut
	// it also waits for a '|' before accepting commands, which it gets once
	// the rPi fully connects and syncs over serial.
	#define WIFIREMOTE4RPI
	// Now we really use ESP32 as wifi bridge no matter what
	#ifdef BOARD_HAS_PSRAM
	    #pragma message "PSRAM and WIFI enabled"
	#else
	    // Depending on backend (FRAMEBUFFER is fine), there may not be enough RAM left
	    #pragma message "WIFI without PSRAM"
	#endif
    #endif
#endif

#define LEDMATRIX
#define DISABLE_MATRIX_TEST
#if defined(GFXDISPLAY_M350BY12) && !defined(LINUX_RENDERER_SDL_SCALE)
    #define LINUX_RENDERER_SDL_SCALE 9
#endif
#include "neomatrix_config.h"

// All my backends (ESP32 and ArduinoOnPC) have some kind of FS
// Backend. Technically this code could run on some chip that has no FS
// (like a teensy with sdcard), and all demos outside of GIFS will work,
// but you will have to make read_config_index work somehow, probably by
// hardcoding the file back into the code (where it used to be, but I moved
// it out so that it can be updated by a web server at runtime).
#define HAS_FS
#ifdef M32BY8X3
    #define mheight 32
    uint8_t PANELCONFNUM = 0;
    #pragma message "autoconf found height 32, panelconf 0"
#elif defined(GFXDISPLAY_M350BY12)
    uint8_t PANELCONFNUM = 2;
    #define mheight 12
    #define ENABLE_FENCE_STRIP_DEMOS
    #pragma message "autoconf found fence height 12, panelconf 2"
#elif defined(ESP32)
    #if defined(M64BY64) || defined(GFXDISPLAY_M64BY64_multi4)
	#define mheight 64
	uint8_t PANELCONFNUM = 1;
	#pragma message "autoconf found height 64, panelconf 1"
	// Force PANELCONFNUM to 2 for burning man
    #else
	#define mheight 96
	uint8_t PANELCONFNUM = 3;
	#pragma message "autoconf found height 96, panelconf 3"
    #endif
#elif defined(ARDUINOONPC)
    #if defined(M64BY64) || defined(GFXDISPLAY_M64BY64_multi4)
	#define mheight 64
	uint8_t PANELCONFNUM = 1;
	#pragma message "autoconf found height 64, panelconf 1"
	// Force PANELCONFNUM to 2 for burning man
    #elif GFXDISPLAY_M64BY96
	#define mheight 96
	uint8_t PANELCONFNUM = 3;
	#pragma message "autoconf found height 96, panelconf 3"
    #else
	uint8_t PANELCONFNUM = 4;
        #define RPI_WITH_ESP32_REMOTE
	#define mheight 192
	#pragma message "autoconf found height 192, panelconf 4"
    #endif
#else
#error "Matrix config undefined, please set height"
#endif


// How many ms used for each matrix update
// This is now used to schedule Matrix_Handler every 20ms
// if possible (50 frames generated per second). 
// Note that actual framerate generation will be slowed
// down by how long things take to run.
#define MX_UPD_TIME 20

// Separate Neopixel Strip, if used. Not the NeoMatrix
uint8_t led_brightness = 64;
// matrix_brightness is defined on neomatrix_config.h


// On ESP32, I have a 64x64 direct matrix (not tiled) with 2 options of drivers.
#if mheight == 96 || mheight == 192
    // Using RGBPanel via SmartMatrix

    // Memory After GIF init:
    // before SmartMatrix::GFX bufferless change
    // Heap/32-bit Memory Available: 114048 bytes total,  85748 bytes largest free block
    // 8-bit/DMA Memory Available  :  28300 bytes total,  15456 bytes largest free block

    // after SmartMatrix::GFX zero copy change.
    // Heap/32-bit Memory Available: 132476 bytes total,  85748 bytes largest free block
    // 8-bit/DMA Memory Available  :  46728 bytes total,  40976 bytes largest free block

    // No LED strip on rPi, but good to run the code on linux to exercise compiler warnings (and ASAN)
    #ifndef RPI
	uint8_t DFL_MATRIX_BRIGHTNESS_LEVEL = 5;
	// You can enable this on ArduinoONPC (linux) for debugging LED trip bugs but
	// turning it off here, not needed to debug
	#ifndef ARDUINOONPC
	    #define STRIP_NUM_LEDS LED_LENGTH
	    CRGB leds[STRIP_NUM_LEDS];
	    #define NEOPIXEL_PIN 13
	#endif
// This does not work here because ESP32 sends brightness at init time
//    #elif defined(GFXDISPLAY_M128BY192ABCPWM)
//	// PWM panels are brighter. Start lower down
//	uint8_t DFL_MATRIX_BRIGHTNESS_LEVEL = 4;
    #else
	uint8_t DFL_MATRIX_BRIGHTNESS_LEVEL = 5;
    #endif

#elif mheight == 12
    // let's light up the street, 50% power (I tested grey at 100% power works, but full white 
    // does not and tops out at 300W, my power supply rating. That said, I don't actually really 
    // ever need full white anyway)
    uint8_t DFL_MATRIX_BRIGHTNESS_LEVEL = 7;
    // MatrixPortal S3's pins_arduino.h predefines NEOPIXEL_PIN 4; undef it so
    // the separate WS2813 strip code doesn't collide with pin 4 in neomatrix_config.h
    #undef NEOPIXEL_PIN
    #define DEBUG_CFG_READ 1
#elif mheight == 64
    uint8_t DFL_MATRIX_BRIGHTNESS_LEVEL = 6;
    // Make the burning man 64x64 brighter by default, we have a big power supply :)
    // Prevent board variant pins_arduino.h from enabling the separate strip without STRIP_NUM_LEDS
    #undef NEOPIXEL_PIN
    #define DEBUG_CFG_READ 1

#elif mheight == 32
    #define STRIP_NUM_LEDS LED_LENGTH
    CRGB leds[STRIP_NUM_LEDS];
    uint8_t DFL_MATRIX_BRIGHTNESS_LEVEL = 7;
    #define NEOPIXEL_PIN 13
    #define DEBUG_CFG_READ 1
#else
    #error "unknown matrix height, no idea what demos to run"
#endif


// Disable fonts in many sizes, was used to save RAM on ESP8266
//#define NOFONTS 1

void matrix_show();
void aurora_setup();
bool sav_newgif(const char *pathname);
void sav_setup();
bool sav_loop();

#endif // nfldefines_h
