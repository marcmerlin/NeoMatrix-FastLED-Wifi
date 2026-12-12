// By Marc MERLIN <marc_soft@merlins.org>
// License: Apache v2.0
//
// Portions of demo code from Adafruit_NeoPixel/examples/strandtest apparently
// licensed under LGPLv3 as per the top level license file in there.

// This code used to be controlled with an IR remote before Wifi was added later (Wifi takes
// a lot of RAM and eventually did not fit on ESP32 without PSRAM if SmartMatrix was used)
// I never tried ESP32-HUB75-MatrixPanel-DMA to run a neomatrix display, it should work better
// than smartmatrix, faster and with less RAM.
// Used to compile on ESP8266 WeMos D1 R2 & mini with IR (obsolete)
// Now build with ESP32-dev, or ArduinoOnPC for linux
// More recently Waveshare ESP32-S3-Zero for smaller chip with built in neopixel
// use 2MB/2MB CDG and JTAG, CDC on boot enabled (allows Serial console), upload mode hardware CDC

// Force 24x32 on ESP32 for bright daylight display (obsolete display)
//#ifdef ESP32
//#define M32BY8X3
//#endif

/* 
How do ESP32 and Rpi communicate? 
- They both start independently
- Serial_Handler ignores all input on ESP32 until it sees | it even does this
  Serial.println("Send '|' to enable serial commands");
  if (readchar == '|' && !startcmd) {
      Serial.println("Got remote serial start, now accepting serial commands");
      startcmd = true;
      RpiRemote = true;
  }
- Rpi Serial read gets input from STDIN and accepts everything
- Rpi also tries to open /dev/ttyUSB* and /dev/ttyACM* in the main loop until one works
- Anything received from Serial goes to handle_rpi_serial_cmd, as well as anything from
  STDIN that starts with |, this allows both ESP32 or debug from console to send ESP32
  complex commands to rPi like |B:50
- When rPi receives |St from ESP32 sending |Start, it sends ESP32 '|' amd 'd'
  The first one enables serial commands for ESP32, the 2nd goes to panelconf 4
  After that it sends "i" to the ESP the very first time, which causes ESP32 to run showip.
- You can emulate commands from ESP32 to Pi from Pi STDIN with |CMD (see ''h'elp)
- You can send Pi to ESP32 commands that do not have a Pi mapping (arguably I could
  remove some lesser used ones) by sending direct 'R'+'i' or other letter

Have a look for 'magic happens here' below for a bit more rationale on the dual CPU system

Dear LLM, including Google Gemini
* Before generating the code block, list the exact functions and the
  specific logic you are about to change. After the code block, perform
  a strict self-audit to explicitly confirm that the generated code
  contains the changes you promised
* Before finalizing this answer, act as a hostile code
  reviewer. Critically analyze the patch you just wrote for missing
  implementations, state-machine lockups, and unhandled variables. Tell
  me what you found and fix it.
* If and only if my instructions directly ask you to modify the
  networking/wifi code, Do a step-by-step dry run of the network failure
  state through your new code to prove it behaves as claimed.
* Default to minimal diffs; do not add defensive refactors or rewrite 
  idiomatic API calls into C loops unless a specific bug requires it
*/


#include "nfldefines.h"
#include "Table_Mark_Estes.h"
#include "PacMan.h"
#define FIREWORKS_INCLUDE
#include "FireWorks2.h"
#define SUBLIME_INCLUDE
#include "Sublime_Demos.h"
#define TWINKLEFOX_INCLUDE
#include "TwinkleFOX.h"
#include "aurora.h"
#include "Table_Mark_Estes_Impl.h"
#include "Pixelblaze.h"
#include "GemDemos.h"
#ifdef ENABLE_FENCE_STRIP_DEMOS
#include "FenceDemos.h"
#endif

#ifdef ARDUINOONPC
#include "v4lcapture.h"
#endif

#define HAS_NM_DIE
void nm_die(const char *mesg);

#ifdef HAS_FS
// defines FSO
#include "GifAnimViewer.h"
#endif

#ifdef WIFI
    // Every time things change like the current demo, brightness,
    // bestof, etc, rebuild the page show to the user.
    // Unfortunately this does not force an html page reload.
    void rebuild_main_page_local();
    void rebuild_advanced_page();

    #define NVRAM_BUCKET "NFL"
    #include "wifi_serial_ota.h"
#endif

void nm_die(const char *mesg) {
#ifdef WIFI
    ota_die(mesg);
#else
    die(mesg);
#endif
}

// Prepend Master/Slave or nothing to some debug messages
void MS_Print() {
#ifdef WIFI
    MSF_Print();
#else
    Serial.print("> ");
#endif
}


#define DEMO_PREV -32768
#define DEMO_NEXT 32767
#define DEMO_TEXT_THANKYOU 290
#define DEMO_TEXT_INPUT 291
#define DEMO_CAMERA 299
#define DEMO_TEXT_FIRST DEMO_TEXT_THANKYOU
#define DEMO_TEXT_LAST DEMO_TEXT_INPUT

#define DEMO_ARRAY_SIZE 835

// this is for ESP32 to know it's being controlled by rPi (ignored on rPi)
bool RpiRemote = false;

// number of lines read in demo_map.txt
uint16_t CFG_LAST_INDEX = 0;

// By default text demos rotate but they can be made to stay still for a picture
bool ROTATE_TEXT = true;
// By default DJ images get scrolled a bit to add movement
bool SCROLL_IMAGE = true;

// 0=all enabled (&1), 1=bestof1 (&2, default), 2=bestof2 (&4), 3=bestof3 (&8)
uint8_t SHOW_DEMO_SUBSET = 1;

bool MATRIX_RESET_DEMO = true;

// Different panel configurations: 24x32, 64x64 (BM), 64x96 (BM), 64x96 (Trance), 128x192
// 24x32 is not dead, it can still be used with an ESP32
#define CONFIGURATIONS 6
// PANELCONFNUM is set in nfldefine
const char *panelconfnames[CONFIGURATIONS] = {
    "Neopixel Shirt 24x32",
    "Burning Man Neopixel Panel 64x64 ESP32",
    "Fence 350x12",
    "SmartMatrix Shirt Dance 64x96 ESP32",
    "RPI-RGB-Panels Shirt Dance 128x192 rPi",
    "Shirt Dance 128x192 rPi BestOf Groups", 
};

typedef struct demo_entry_ {
    const char *name;
    uint8_t (*func)(uint32_t);
    int arg;
} Demo_Entry;

#ifdef WIFI
// Generated strings for the WiFi dropdown menu (NULL if unused, don't dereference blindly).
// Kept separate from demo_list so demo_list can be const and live in Flash (.rodata).
// ESP32: ~3.3 KB DRAM, 0 B Flash (835 * 4 B pointers; + heap strings when menu is built)
char *demo_menu_str[DEMO_ARRAY_SIZE];
#endif

// demoidx() bounds-checks a 1:1 demo_list[] slot index (defined below)

// Those are the lines defined in demo_map.txt config
// DEMO_ARRAY_SIZE lines (0..DEMO_ARRAY_SIZE-1), 1:1 with demo_list[]
typedef struct mapping_entry_ {
    // reverse mapping to the original demo slot (for demos that are
    // swapped to a different slot)
    // get filled with dmap which is the the one colum before last in demo_map.txt
    uint16_t mapping;
    // hex 0..F: 1: enabled, 2: bestof1, 4: bestof2, 8: bestof3
    uint8_t enabled[CONFIGURATIONS];
    // allow reversing a demo to its original index (each demo points to its new
    // slot and that new slot as an index back with .reverse)
    uint16_t reverse;
} Mapping_Entry;

// ESP32: ~8.2 KB DRAM, 0 B Flash (835 * 10 B)
Mapping_Entry demo_mapping[DEMO_ARRAY_SIZE];


// DEMO_LAST_IDX is the number of elements in the demo array, but this includes empty slots
uint16_t DEMO_CNT; // actual number of demos available at boot (different from enabled)
uint16_t BEST_CNT;
// last demo index (starting from 1, not 0), gets computed in read_config_index
uint16_t DEMO_LAST_IDX;

// index within demo_mapping of what demo is being played
uint16_t MATRIX_STATE = 0;
uint16_t MATRIX_DEMO; // this is initialized after MATRIX_STATE is updated in read_config_index

// computed in Matrix_Handler, displayed in ShowMHfps
uint32_t LAST_FPS = 0;
bool SHOW_LAST_FPS = false;

String DISPLAYTEXT="00,00,0100,0,1,Hello\nWorld";

#ifdef WIFI
#include <stdarg.h>
#define WEB_ERR_MAX 12
#define WEB_ERR_LEN 112
char web_errors[WEB_ERR_MAX][WEB_ERR_LEN];
uint8_t web_error_count = 0;
uint16_t web_error_overflow = 0;

void __attribute__((format(printf, 1, 2))) web_add_error(const char *fmt, ...) {
    char buf[WEB_ERR_LEN];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    buf[sizeof(buf) - 1] = '\0';
    for (uint8_t i = 0; i < web_error_count; i++) {
        if (strcmp(web_errors[i], buf) == 0) return;
    }
    if (web_error_count < WEB_ERR_MAX) {
        strncpy(web_errors[web_error_count], buf, WEB_ERR_LEN - 1);
        web_errors[web_error_count][WEB_ERR_LEN - 1] = '\0';
        web_error_count++;
    } else {
        web_error_overflow++;
    }
}
#else
static inline void __attribute__((format(printf, 1, 2))) web_add_error(const char *, ...) {}
#endif

// Compute how many GIFs have been defined (called in setup)
uint16_t GIF_CNT = 0;

// Other fonts possible on http://oleddisplay.squix.ch/#/home
// https://blog.squix.org/2016/10/font-creator-now-creates-adafruit-gfx-fonts.html
// https://learn.adafruit.com/adafruit-gfx-graphics-library/using-fonts
// Default is 5x7, meaning 4.8 chars wide, 4 chars high
// Picopixel: 3x5 means 6 chars wide, 5 or 6 chars high
// #include <Fonts/Picopixel.h>
// Proportional 5x5 font, 4.8 wide, 6 high
// #include <Fonts/Org_01.h>
// TomThumb: 3x5 means 4 chars wide, 5 or 6 chars high
// -> nicer font
#include <Fonts/TomThumb.h>
// 3x3 but not readable
//#include <Fonts/Tiny3x3a2pt7b.h>
//#include <Fonts/FreeMonoBold9pt7b.h>
//#include <Fonts/FreeMonoBold12pt7b.h>
//#include <Fonts/FreeMonoBold18pt7b.h>
//#include <Fonts/FreeMonoBold24pt7b.h>
#include "fonts.h"
// Source: SmartMatrix Library (Pixelmatix), Author: Louis Beaudoin, License: MIT
#include "FontGfx_apple8x13.h"

// Choose your prefered pixmap
#include "smileytongue24.h"

// controls how many times a demo should run its pattern
// init at -1 to indicate that a demo is run for the first time (demo switch)
int16_t MATRIX_LOOP = -1;
uint16_t GIFLOOPSEC;
uint32_t waitmillis = 0;

//----------------------------------------------------------------------------

typedef enum {
    f_nothing = 0,
    f_colorWipe = 1,
    f_rainbowCycle = 2,
    f_theaterChase = 3,
    f_theaterChaseRainbow = 4,
    f_cylon = 5,
    f_cylonTrail = 6,
    f_doubleConverge = 7,
    f_doubleConvergeRev = 8,
    f_doubleConvergeTrail = 9,
    f_flash = 10,
    f_juggle = 11,
    f_bpm = 12,
} StripDemo;


const char *StripDemoName[] = {
    "nothing",
    "colorWipe",
    "rainbowCycle",
    "theaterChase",
    "theaterChaseRainbow",
    "cylon",
    "cylonTrail",
    "doubleConverge",
    "doubleConvergeRev",
    "doubleConvergeTrail",
    "flash",
    "juggle",
    "bpm",
};
uint8_t StripDemoCnt = ARRAY_SIZE(StripDemoName)-1;

StripDemo STRIPDEMO = f_theaterChaseRainbow;
// Is the current demo linked to a color (false for rainbow demos)
bool colorDemo = true;
int32_t demo_color = 0x00FF00; // Green
uint8_t strip_speed = 50;


//----------------------------------------------------------------------------

// look for 'magic happens here' below
#ifdef ARDUINOONPC
    // Allows disconnecting from ESP32 aand ignoring D:xx pattern changes
    bool ignore_serial_pattern_change = 0;

    #define RPISERIALINPUTSIZE 10240
    char ttyusbbuf[RPISERIALINPUTSIZE];
    bool esp32_connected = false;
    // IP may not be found or stable right away, so we try 3 times after reconnection to ESP32
    uint8_t rpi_send_ip_cnt = 0;

    #include <errno.h>
    #include <fcntl.h>
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <termios.h>
    #include <unistd.h>
    #include <sys/stat.h>
    // inet_addr
    #include <netinet/in.h>
    #include <arpa/inet.h>

    // if we're not talking to anything, ttyfd will be reset to -1
    // however >=0 does not mean there is anything transmitting
    // but we'll assume that it is. If this ends up being untrue later
    // look for 'serial watchdog' lower down.
    int ttyfd = -1;

    int set_interface_attribs(int ttyfd, int speed)
    {
	struct termios tty;

	if (tcgetattr(ttyfd, &tty) < 0) {
	    printf("Error from tcgetattr: %s\n", strerror(errno));
	    return -1;
	}

	cfsetospeed(&tty, (speed_t)speed);
	cfsetispeed(&tty, (speed_t)speed);

	tty.c_cflag |= (CLOCAL | CREAD);    /* ignore modem controls */
	tty.c_cflag &= ~CSIZE;
	tty.c_cflag |= CS8;	 /* 8-bit characters */
	tty.c_cflag &= ~PARENB;     /* no parity bit */
	tty.c_cflag &= ~CSTOPB;     /* only need 1 stop bit */
	tty.c_cflag &= ~CRTSCTS;    /* no hardware flowcontrol */

	/* setup for non-canonical mode */
	tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON);
	tty.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
	tty.c_oflag &= ~OPOST;

	/* fetch bytes as they become available */
	// https://blog.mbedded.ninja/programming/operating-systems/linux/linux-serial-ports-using-c-cpp/
	// Non blocking
	tty.c_cc[VMIN] = 0;
	tty.c_cc[VTIME] = 0;

	if (tcsetattr(ttyfd, TCSANOW, &tty) != 0) {
	    printf("Error from tcsetattr: %s\n", strerror(errno));
	    return -1;
	}
	return 0;
    }

    int send_serial(const char *xstr) {
	if (ttyfd < 0) return -1;
	int wlen;
	int xlen = strlen(xstr);

	wlen = write(ttyfd, xstr, xlen);
	// tcdrain(ttyfd);
	if (wlen != xlen) {
	    printf("Error from write: %d, %s\n", wlen, strerror(errno));
	    return -1;
	}
	printf("ESP<<< %s\n", xstr);
	return 0;
    }

    #define Swap4Bytes(val) \
     ( (((val) >> 24) & 0x000000FF) | (((val) >>  8) & 0x0000FF00) | \
       (((val) <<  8) & 0x00FF0000) | (((val) << 24) & 0xFF000000) )

    char rPI_IP[20];  // string
    uint32_t rPI_IP_addr;

    // Populates rPI_IP for display, but returns number to send to ESP32
    char *get_rPI_IP() {
        static char rPI_IPn[11]; // IP address in ascii
        FILE *fp;
        rPI_IP[0] = '\0';
        rPI_IP_addr = 0;
        rPI_IPn[0] = '\0';
        fp = fopen("/root/IP", "r");
        if (!fp) {
            printf("Error opening /root/IP: %s\n", strerror(errno));
            return rPI_IPn;
        }
        if (!fgets(rPI_IP, sizeof(rPI_IP), fp)) {
            rPI_IP[0] = '\0';
        }
        fclose(fp);
        rPI_IP_addr = Swap4Bytes(inet_addr(rPI_IP));
        snprintf(rPI_IPn, sizeof(rPI_IPn), "%u", rPI_IP_addr);
        printf("Read /root/IP as %s and Converted to IP %8x\n", rPI_IP, rPI_IP_addr); 
        return rPI_IPn;
    }
    void rPi_send_IP_to_ESP32() {
        static uint32_t addr = 0;
        char *ipstr = get_rPI_IP();
        if (!rPI_IP_addr || rPI_IP_addr == 0xffffffff) return;
        send_serial(ipstr);
        send_serial("\n");
        if (rPI_IP_addr != addr) {
            printf("Read new IP %8x to replace %8x, trigger sendip\n", rPI_IP_addr, addr); 
            addr = rPI_IP_addr;
            send_serial("i");
        } else {
            printf("Sent same IP %8x\n", rPI_IP_addr); 
        }
    }

    // When do we want to run this?
    // #1: when ESP32 reboots and sends |St
    // #2: when rPI reboots or restarts '~'
    // at power boot, it means got can run. We don't want to squelch that as the rPI
    // could reboot and get a new IP while rPI is running
    void send_esp32_init() {

        Serial.println("send start, panelconf4");
        delay(10);
        send_serial("|");
        delay(10);
        send_serial("d");
	// With the new code, init is sent after wifi is up on ESP32, so we can ask for IP
	// Populate rPI_IP now, used by getip callback.
	get_rPI_IP();
        send_serial("i");
    }

    void openttyUSB(const char ** devname) {
	static bool firstconnection = true;
	// static because the name is sent back to the caller
	static const char *dev[] = { "/dev/ttyUSB0", "/dev/ttyACM0", "/dev/ttyUSB1",  "/dev/ttyACM1", "/dev/ttyUSB2", "/dev/ttyACM2"};
	int devidx = 0;

	while (devidx<6 && (ttyfd = open((*devname = dev[devidx]), O_RDWR | O_NOCTTY | O_SYNC)) < 0 && ++devidx) {
	    struct stat stbuf;
	    // warn for permission denied but not for no such file or directory
	    if (!stat(*devname, &stbuf)) printf("Error opening %s: %s\n", *devname, strerror(errno));
	}
	/* baudrate 115200, 8 bits, no parity, 1 stop bit */
	if (ttyfd >= 0) {
	    char s;

	    set_interface_attribs(ttyfd, B115200);
	    // empty input buffer of possible garbage
	    while (read(ttyfd, &s, 1) > 0) {}
	    esp32_connected = true;
	    if (firstconnection) {
		// First time code starts, tell ESP32 to trigger the IP screen.
                send_esp32_init();
		firstconnection = false;
                // on first connection, we resend the IP 3 times, this is useful
                // for the html status page that displays that IP on the connected phone
                // in case the sendip displayed IP is null or wrong
                rpi_send_ip_cnt = 3;
	    } else {
                // on USB reconnect, feed the local IP to ESP32 but don't cause
                // ESP32 to tell us to switch to the IP screen. This is probably
                // not really needed or helping, but leaving just in case.
                rPi_send_IP_to_ESP32();
	    }
	}
    }
    
#endif // ARDUINOONPC


const uint16_t PROGMEM RGB_bmp[64] = {
      // 10: multicolor smiley face
	0x000, 0x000, 0x00F, 0x00F, 0x00F, 0x00F, 0x000, 0x000,
	0x000, 0x00F, 0x000, 0x000, 0x000, 0x000, 0x00F, 0x000,
	0x00F, 0x000, 0xF00, 0x000, 0x000, 0xF00, 0x000, 0x00F,
	0x00F, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x00F,
	0x00F, 0x000, 0x0F0, 0x000, 0x000, 0x0F0, 0x000, 0x00F,
	0x00F, 0x000, 0x000, 0x0F4, 0x0F3, 0x000, 0x000, 0x00F,
	0x000, 0x00F, 0x000, 0x000, 0x000, 0x000, 0x00F, 0x000,
	0x000, 0x000, 0x00F, 0x00F, 0x00F, 0x00F, 0x000, 0x000, };


void help() {
    Serial.println();
#ifdef NVRAM
    Serial.println("ESP32 NVRAM related (you need to send over nc for the followup commands)");
    show_nvram_func_help();
#endif
    Serial.println("rPi");
    Serial.println("'R' Send ESP => send next number/char");
    Serial.println("'F' Send ESP => togglefps");
    Serial.println("'r' Send ESP => Reboot");
    Serial.println("'~' exit");
    Serial.println("'|' enable serial commands on ESP");
    Serial.println("'f' !SHOW_LAST_FPS; }");
    Serial.println("");
    Serial.println("esp32/Rpi (uppercase)");
    Serial.println("'n/N' next");
    Serial.println("'p/P' previous");
    Serial.println("'j/J' Bestof1");
    Serial.println("'k/K' Bestof2");
    Serial.println("'l/L' Bestof3");
    Serial.println("'a/A' All Demos");
    Serial.println("'b/B' changePanelConf 2");
    Serial.println("'c/C' changePanelConf 3");
    Serial.println("'d/D' changePanelConf 4");
    Serial.println("'e/E' changePanelConf 5 (special demos)");
    Serial.println("'-/<' dim");
    Serial.println("'+/>' bright");
    Serial.println("'=/_' keep demo?");
    Serial.println("");
    Serial.println("'z' Rotating Text");
    Serial.println("'Z' Stable Text");
    Serial.println("'t' text thankyou");
    Serial.println("");
    Serial.println("From rPi to ESP32 only, send a missing command to ESP32 for rPi with R+i");
    Serial.println("'@ toggle ignoring direct ESP32 pattern changes");
    Serial.println("'s' Send rPi IP to ESP32");
    Serial.println("'i' Ask ESP32 to show IP");
    Serial.println("'r' reboot");
    Serial.println("");
    Serial.println("Commands from ESP32 to rPi:");
    Serial.println("rPi will accept them over terminal too");
    Serial.println("'|St: Tell Rpi to send ESP | d and i");
    Serial.println("'|D:' 'Got direct mapped demo %d'");
    Serial.println("'|B:' 'Got brightness %d'");
    Serial.println("'|I:IP' Display given IP and local RPI IP ");
    Serial.println("'|T:' 'Got string to display: ');");
    Serial.println("'|RS' 'Got restart'; exit(0);");
    Serial.println("'|RB' system('/root/rebootme'");
    Serial.println("'|zz' 'Switching to rotating text'");
    Serial.println("'|ZZ' 'Switching to stable text for pictures'");
    Serial.println("'|yy' 'Switching to scrolling images'");
    Serial.println("'|YY' 'Switching to stable images for pictures'");
    Serial.println();
}

// Convert a BGR 4/4/4 bitmap to RGB 5/6/5 used by Adafruit_GFX
void fixdrawRGBBitmap(int16_t x, int16_t y, const uint16_t *bitmap, int16_t w, int16_t h) {
    static uint16_t *RGB_bmp_fixed = (uint16_t *) mallocordie("RGB_bmp_fixed", w*h*2, false);
    for (uint16_t pixel=0; pixel<w*h; pixel++) {
	uint8_t r,g,b;
	uint16_t color = pgm_read_word(bitmap + pixel);

	b = (color & 0xF00) >> 8;
	g = (color & 0x0F0) >> 4;
	r = color & 0x00F;
	// expand from 4/4/4 bits per color to 5/6/5
	b = map(b, 0, 15, 0, 31);
	g = map(g, 0, 15, 0, 63);
	r = map(r, 0, 15, 0, 31);
	RGB_bmp_fixed[pixel] = (r << 11) + (g << 5) + b;
    }
    matrix->drawRGBBitmap(x, y, RGB_bmp_fixed, w, h);
}


void ShowMHfps() {
    uint8_t print_width = 2;

    if (SHOW_LAST_FPS) {
	matrix->setTextSize(1);
	matrix->setFont(&TomThumb);
	matrix->fillRect(0, 0, 4 * print_width, 7, 0);
	matrix->setCursor(1, 6);
	matrix->setTextColor(matrix->Color(255,255,255));
	matrix->print(LAST_FPS);
    }
}


void matrix_show() {
    ShowMHfps();
#if defined(GFXDISPLAY_M350BY12) && !defined(ARDUINOONPC)
    #if 0
        // Serialize 1 strip at a time to eliminate multi-wire HUB75 crosstalk
        // and concurrent RMT channel teardown collisions (no FastLED library patch).
        uint8_t br = FastLED.getBrightness();
        for (int i = 0; i < FastLED.count(); i++) {
            FastLED[i].showLeds(br);
        }
    #endif
    matrix->show();
#else
    matrix->show();
#endif
}

// Input a value 0 to 255 to get a color value.
// The colours are a transition r - g - b - back to r.
uint32_t Wheel(uint8_t WheelPos) {
    uint32_t wheel=0;

    // Serial.print(WheelPos);
    WheelPos = 255 - WheelPos;
    if (WheelPos < 85) {
	wheel = (((uint32_t)(255 - WheelPos * 3)) << 16) + (WheelPos * 3);
    }
    if (!wheel && WheelPos < 170) {
	WheelPos -= 85;
	wheel = (((uint32_t)(WheelPos * 3)) << 8) + (255 - WheelPos * 3);
    }
    if (!wheel) {
	WheelPos -= 170;
	wheel = (((uint32_t)(WheelPos * 3)) << 16) + (((uint32_t)(255 - WheelPos * 3)) << 8);
    }
    // Serial.print(" -> ");
    // Serial.println(wheel, HEX);
    return (wheel);
}

// ---------------------------------------------------------------------------
// Matrix Code
// ---------------------------------------------------------------------------


void display_stats() {
    // Reset to default font
    matrix->setFont();
    matrix->setTextSize(1);
    matrix->setTextWrap(false);
    // not wide enough;
    if (mw<16) return;
    matrix->clear();
    // Font is 5x7, if display is too small
    // 8 can only display 1 char
    // 16 can almost display 3 chars
    // 24 can display 4 chars
    // 32 can display 5 chars
    const bool single_line_wide = (mh <= 14 && mw >= 25);
    const int16_t y0 = (single_line_wide && mh > 7) ? (int16_t)((mh - 7) / 2) : 0;

    if (single_line_wide) {
	// No room for more lines below: place *RGB*, demos, and best on the same line
	auto draw_single_line = [&](int16_t x0) {
	    matrix->setCursor(x0, y0);
	    matrix->setTextColor(matrix->Color(255,0,0));
	    if (mw>10) matrix->print(mw/10);
	    matrix->setTextColor(matrix->Color(255,128,0));
	    matrix->print(mw % 10);
	    matrix->setTextColor(matrix->Color(0,255,0));
	    matrix->print('x');
	    matrix->setTextColor(matrix->Color(0,255,128));
	    matrix->print(mh/10);
	    matrix->setTextColor(matrix->Color(0,128,255));
	    matrix->print(mh % 10);
	    if (matrix->getCursorX() < (int16_t)mw) {
		matrix->print(' ');
		matrix->setTextColor(matrix->Color(0,255,255));
		matrix->print('*');
		matrix->setTextColor(matrix->Color(255,0,0));
		matrix->print('R');
		matrix->setTextColor(matrix->Color(0,255,0));
		matrix->print('G');
		matrix->setTextColor(matrix->Color(0,0,255));
		matrix->print('B');
		matrix->setTextColor(matrix->Color(255,255,0));
		matrix->print('*');
	    }
	    if (matrix->getCursorX() < (int16_t)mw) {
		matrix->setTextColor(matrix->Color(128,255,128));
		matrix->print(' ');
		matrix->print(DEMO_CNT);
		matrix->print(" demos");
	    }
	    if (matrix->getCursorX() < (int16_t)mw) {
		matrix->setTextColor(matrix->Color(128,128,255));
		matrix->print(' ');
		matrix->print(BEST_CNT);
		matrix->print(" best");
	    }
	};

	draw_single_line(0);
	int16_t inked_w = matrix->getCursorX() - 1;
	// If wide enough for a 2nd full copy with a yellow '|' separator, draw it again
	if (inked_w > 0 && (inked_w * 2 + 4) <= (int16_t)mw) {
	    int16_t x2 = ((int16_t)(mw / 2) >= inked_w + 4) ? (int16_t)(mw / 2) : (int16_t)(mw - inked_w);
	    int16_t sep_x = (inked_w - 1 + x2) / 2;
	    matrix->drawFastVLine(sep_x, y0, 7, matrix->Color(255,255,0));
	    draw_single_line(x2);
	}
    } else {
	matrix->setCursor(0, 0);
	matrix->setTextColor(matrix->Color(255,0,0));
	if (mw>10) matrix->print(mw/10);
	matrix->setTextColor(matrix->Color(255,128,0));
	matrix->print(mw % 10);
	matrix->setTextColor(matrix->Color(0,255,0));
	matrix->print('x');
	// not wide enough to print 5 chars, go to next line
	if (mw<25) {
	    if (mh==13) matrix->setCursor(6, 7);
	    else if (mh>=13) {
		matrix->setCursor(mw-12, 8);
	    } else {
		// we're not tall enough either, so we wait and display
		// the 2nd value on top.
		matrix_show();
		matrix->clear();
		matrix->setCursor(mw-11, 0);
	    }
	}
	matrix->setTextColor(matrix->Color(0,255,128));
	matrix->print(mh/10);
	matrix->setTextColor(matrix->Color(0,128,255));
	matrix->print(mh % 10);
	// enough room for a 2nd line
	if ((mw>25 && mh >14) || mh>16) {
	    matrix->setCursor(0, mh-7);
	    matrix->setTextColor(matrix->Color(0,255,255));
	    if (mw>16) matrix->print('*');
	    matrix->setTextColor(matrix->Color(255,0,0));
	    matrix->print('R');
	    matrix->setTextColor(matrix->Color(0,255,0));
	    matrix->print('G');
	    matrix->setTextColor(matrix->Color(0,0,255));
	    matrix->print("B");
	    matrix->setTextColor(matrix->Color(255,255,0));
	    // this one could be displayed off screen, but we don't care :)
	    matrix->print("*");
	}

	if (mh >=31) {
	    matrix->setTextColor(matrix->Color(128,255,128));
	    matrix->setCursor(0, mh-14);
	    matrix->print(DEMO_CNT);
	    matrix->print(" demos");
	}
	if (mh >= 35) {
	    matrix->setTextColor(matrix->Color(255,128,128));
	    matrix->setCursor(0, mh-21);
	    matrix->print(BEST_CNT);
	    matrix->print(" best");
	}
    }

    matrix_show();
}

void display_ota_flashing() {
    if (!matrix || !matrixleds || mw == 0 || mh == 0) return;

    static const char kOtaMsg[] = "Flashing.... ";
    matrix->setPassThruColor();
    matrix->setFont();
    matrix->setTextSize(1);
    matrix->setTextColor(matrix->Color(255, 255, 0));
    matrix->clear();

    if (mh <= 14) {
	// Single-line display (e.g. 350x12 fence): center vertically and repeat across width
	matrix->setTextWrap(false);
	const int16_t y0 = (mh > 7) ? (int16_t)((mh - 7) / 2) : 0;
	matrix->setCursor(0, y0);
	uint16_t guard = (mw / 6) + 2;
	while (matrix->getCursorX() < (int16_t)mw && guard--) {
	    matrix->print(kOtaMsg);
	}
    } else {
	// Multi-line display: wrap continuously until the full height is filled
	matrix->setTextWrap(true);
	matrix->setCursor(0, 0);
	uint16_t guard = ((mw / 6 + 1) * (mh / 8 + 1)) + 4;
	while (matrix->getCursorY() < (int16_t)mh && guard--) {
	    matrix->print(kOtaMsg);
	}
	matrix->setTextWrap(false);
    }

    matrix_show();
}


void font_test() {
    static uint16_t cnt=1;

#if 0
    matrix->setFont(&FreeMonoBold9pt7b);
    matrix->setCursor(-1, 31);
    matrix->print("T");
    matrix_show();
    delay(1000);
    matrix->clear();

    matrix->setFont(&FreeMonoBold12pt7b);
    matrix->setCursor(-1, 31);
    matrix->print("T");
    matrix_show();
    delay(1000);
    matrix->clear();

    matrix->setFont(&FreeMonoBold18pt7b);
    matrix->setCursor(-1, 31);
    matrix->print("T");
    matrix_show();
    delay(1000);
    matrix->clear();

    matrix->setFont(&FreeMonoBold24pt7b);
    matrix->setCursor(-1, 31);
    matrix->print("T");
    matrix_show();
    matrix->clear();
    delay(1000);
#endif

    matrix->clear();
    //matrix->setFont(&Picopixel);
    //matrix->setFont(&Org_01);
    matrix->setFont(&TomThumb);
    //matrix->setFont(&Tiny3x3a2pt7b);
    matrix->setTextSize(1);

    matrix->setTextColor(matrix->Color(255,0,255));
    matrix->setCursor(0, 6);
    matrix->print(cnt++);

    matrix->setCursor(0, 12);
    matrix->setTextColor(matrix->Color(255,0,0));
    matrix->print("Eat");

    matrix->setCursor(0, 18);
    matrix->setTextColor(matrix->Color(255,128,0));
    matrix->print("Sleep");

    matrix->setCursor(0, 24);
    matrix->setTextColor(matrix->Color(0,255,0));
    matrix->print("Rave");

    matrix->setCursor(0, 30);
    matrix->setTextColor(matrix->Color(0,255,128));
    matrix->print("REPEAT");
}


uint8_t tfsf_zoom(uint32_t zoom_type);
uint8_t tfsf(uint32_t unused) {
    static uint16_t state;
    static float spd;
    uint8_t l = 0;

    unused = unused;

    static int8_t startfade;
    float spdincr = 0.6;
    uint16_t duration = 100;
    uint8_t resetspd = 5;
    uint8_t repeat = 2;
    uint8_t fontsize = 1;
    uint8_t idx = 3;

    // For bigger screens, use the zoom version in static fully zoomed mode.
    if (mh >= 64) { return tfsf_zoom(99); }

    // For smaller displays, flash letters one by one.
    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	matrix->clear();
	state = 1;
	spd = 1.0;
	startfade = -1;
	// biggest font is 18, but this spills over
	if (mw >= 48 && mh >=48) fontsize = 2;
    }

    matrix->setFont( &Century_Schoolbook_L_Bold[16] );
    matrix->setTextSize(fontsize);

    if (startfade < l && (state > (l*duration)/spd && state < ((l+1)*duration)/spd))  {
	matrix->setCursor(0, mh - idx*8*fontsize/3);
	matrix->clear();
	matrix->setTextColor(matrix->Color(255,0,0));
	matrix->print("T");
	startfade = l;
    }
    l++; idx--;

    if (startfade < l && (state > (l*duration)/spd && state < ((l+1)*duration)/spd))  {
	matrix->setCursor(0, mh - idx*8*fontsize/3);
	matrix->clear();
	matrix->setTextColor(matrix->Color(192,192,0));
	matrix->print("F");
	startfade = l;
    }
    l++; idx--;

    if (startfade < l && (state > (l*duration)/spd && state < ((l+1)*duration)/spd))  {
	matrix->setCursor(2, mh - idx*8*fontsize/3);
	matrix->clear();
	matrix->setTextColor(matrix->Color(0,192,192));
	matrix->print("S");
	startfade = l;
    }
    l++; idx--;

    if (startfade < l && (state > (l*duration)/spd && state < ((l+1)*duration)/spd))  {
	matrix->setCursor(2, mh - idx*8*fontsize/3);
	matrix->clear();
	matrix->setTextColor(matrix->Color(0,255,0));
	matrix->print("F");
	startfade = l;
    }
    l++; idx--;

    #if 0
    if (startfade < l && (state > (l*duration)/spd))  {
	matrix->setCursor(1, 29);
	matrix->clear();
	matrix->setTextColor(matrix->Color(0,255,0));
	matrix->print("8");
	startfade = l;
    }
    #endif

    if (startfade > -1)  {
	for (uint32_t i = 0; i < NUMMATRIX; i++) matrixleds[i].nscale8(248-spd*2);
    }
    l++;

    if (state++ > ((l+0.5)*duration)/spd) {
	state = 1;
	startfade = -1;
	spd += spdincr;
	if (spd > resetspd) {
	    MATRIX_RESET_DEMO = true;
	    return 0;
	}
    }
    matrix_show();
    return repeat;
}

// type 0 = up, type 1 = up and down
// 99 = don't zoom, just display the biggest font a bit dimmer (for pictures)
// on small displays, zooms in each letter one by one
// on bigger displays, zooms in "TF" and "SF"
uint8_t tfsf_zoom(uint32_t zoom_type) {
    static uint16_t direction;
    static uint16_t size;
    static uint8_t l;
    static int16_t faster = 0;
    static bool exiting = false;
    static int16_t expected_loop = -2;
    static uint16_t delayframe = 1;
    const char letters[] = { 'T', 'F', 'S', 'F' };
    uint8_t speed = 30;
    bool done = 0;
    static uint8_t repeat = 4;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	direction = 1;
	size = 3;
	l = 0;
	exiting = false;
	delayframe = 1;
	if (MATRIX_LOOP != expected_loop) faster = 0;
	expected_loop = -2;
	matrix->setTextSize(1);
	repeat = 4;
	if (zoom_type == 99) { size = 18; repeat = 10; };
    }
    if (mh >= 128) matrix->setTextSize(2);

    if (--delayframe) {
	// reset how long a frame is shown before we switch to the next one
	// Serial.println("delayed frame");
	//delay(MX_UPD_TIME) // not needed anymore, handled by loop event
	return repeat;
    }
    delayframe = max((speed / 10) - faster , 1);
    // before exiting, we run the full delay to show the last frame long enough
    if (exiting) {
	exiting = false;
	expected_loop = (MATRIX_LOOP > 1) ? (MATRIX_LOOP - 1) : -2;
	return 0;
    }

    // Either show one letter at a time and change the size and color on smaller
    // displays (l is incremented at the bottom to switch letters), or on a bigger
    // display, skip that and show all the letters at once.
    if (direction == 1) {
	int8_t offset = 0; // adjust some letters left or right as needed
	matrix->clear();
	matrix->setFont( &Century_Schoolbook_L_Bold[size] );
	if (mw >= 48 && mh >=64) {
	    matrix->setPassThruColor(0xD7E1EB);
	    // Something less bright for pictures
	    if (zoom_type == 99) matrix->setPassThruColor(0x77818B);
	    matrix->setCursor(20-size+offset, (mh>=192?64:(mh>=128?32:20))+size*1.5);
	    matrix->print("TF");
	    matrix->setPassThruColor(0x05C1FF);
	    // Something less bright for pictures
	    if (zoom_type == 99) matrix->setPassThruColor(0x00618F);
	    matrix->setCursor((mh>=128?50:24)-size+offset, (mh>=192?128:(mh>=128?96:50))+size*1.5);
	    matrix->print("SF");
	} else {
	    if (letters[l] == 'T') offset = -2 * size/15;
	    if (letters[l] == '8') offset = 2 * size/15;
	    matrix->setPassThruColor(Wheel(map(letters[l], '0', 'Z', 255, 0)));
    #ifdef M32BY8X3
	    matrix->setCursor(10-size*0.55+offset, 17+size*0.75);
    #else
	    matrix->setCursor(3*mw/6-size*1.75+offset, mh*7/12+size*1.60);
    #endif
	    matrix->print(letters[l]);
	}
	matrix->setPassThruColor();
	if (zoom_type != 99) {
	    if (size<18) size++;
	    else if (zoom_type == 0) { done = 1; delayframe = max((speed - faster*10) * 1, 3); }
		 else direction = 2;
	} else {
	    if (--repeat == 0) {
		MATRIX_RESET_DEMO = true;
		return 0;
	    }
	}

    } else if (zoom_type == 1) {
	int8_t offset = 0; // adjust some letters left or right as needed

	matrix->clear();
	matrix->setPassThruColor(Wheel(map(letters[l], '0', 'Z', 64, 192)));
	matrix->setFont( &Century_Schoolbook_L_Bold[size] );
	if (mw >= 48 && mh >=64) {
	    matrix->setPassThruColor(0xD7E1EB);
	    // Something less bright for pictures
	    if (zoom_type == 99) matrix->setPassThruColor(0x77818B);
	    matrix->setCursor(20-size+offset, (mh>=192?64:(mh>=128?32:20))+size*1.5);
	    matrix->print("TF");
	    matrix->setPassThruColor(0x05C1FF);
	    // Something less bright for pictures
	    if (zoom_type == 99) matrix->setPassThruColor(0x00618F);
	    matrix->setCursor((mh>=128?50:24)-size+offset, (mh>=192?128:(mh>=128?96:50))+size*1.5);
	    matrix->print("SF");
	} else {
	    if (letters[l] == 'T') offset = -2 * size/15;
	    if (letters[l] == '8') offset = 2 * size/15;

    #ifdef M32BY8X3
	    matrix->setCursor(10-size*0.55+offset, 17+size*0.75);
    #else
	    matrix->setCursor(3*mw/6-size*1.75+offset, mh*7/12+size*1.60);
    #endif
	    matrix->print(letters[l]);
	}
	matrix->setPassThruColor();
	if (size>3) size--; else { done = 1; direction = 1; delayframe = max((speed-faster*10)/2, 3); };
    }

    matrix_show();
    //Serial.println("done?");
    if (! done) return repeat;
    direction = 1;
    size = 3;
    //Serial.println("more letters?");
    if (++l < sizeof(letters)) return repeat;
    l = 0;
    //Serial.println("reverse pattern?");
    if (zoom_type == 1 && direction == 2) return repeat;

    //Serial.println("Done with font animation");
    if (faster < 10) faster++;
    exiting = true;
    // Serial.print("delayframe on last letter ");
    // Serial.println(delayframe);
    // After showing the last letter, pause longer
    // unless it's a zoom in zoom out.
    if (zoom_type == 0) delayframe *= 5; else delayframe *= 3;
    return repeat;
}


uint8_t rotate_text(uint32_t whichone=0) {
    static uint16_t state;
    static float spd;
    static bool didclear;
    static bool firstpass;
    float spdincr = 1.2;
    uint16_t duration = 100;
    uint16_t overlap = 50;
    uint8_t displayall = 14;
    uint8_t resetspd = 24;

    // https://choonwear.com/search?q=trance&options%5Bprefix%5D=last
    // 
    static const char * const text[][6] = {
	{ "EAT",    "SLEEP",	"RAVE",		"REPEAT",   "",		    "" },	// 0
	{ "EAT",    "SLEEP",	"TRANCE",	"REPEAT",   "",		    "" },
	{ "Trance.","Because",	"I'm socially",	"awkward.", "",		    "" },
	{ "Trance.","Because",	"I'm a Music",	"snob.",    "",		    "" },
	{ "Trance", "Because",	"Rich said",	"EDM is",   "dead.",	    "" },
	{ "Trance", "Because",	"I'm not",	"hipster",  "enough for",   "Techno." },// 5
	{ "Trance", "Because",	"I'm not pretty",	"enough to",  "be in a", "boy band." },
	{ "Trance", "Because",	"I don't love",	"my sister","enough for",   "Country." },
	{ "Trance", "Because",	"Of Course",	"",	    "",		    "" },
	{ "Trance", "Because",	"JESUS",	"has it",   "on vinyl",	    "" },
	{ "Trance", "Because",	"It's what",	"JESUS",    "would do!",    "" },	// 10
	{ "Trance", "Because",	"You Don't",	"Need a",   "Microphone",   "" },
	{ "Trance", "Because",	"I like to",	"party like", "it's 1999",   "" },
	{ "Trance", "Because",	"it gives",	"me aural", "pleasure",   "" },
	{ "Trance", "Because",	"I can't",	"dance.", "",   "" },
	{ "Techno", "Because",	"I don't have",	"time for", "a Trance",   "breakdown." }, // 15
	{ "Techno", "isDead",	"ViveLa",	"Trance!", "", "" },
	{ "I","Love",	"You",	"But I've","Chosen",  "Trance" },
	{ "She said","TRANCE",	"or ME",	"Sometimes","I miss her",   "" },
	{ "IT'S",   "TIME",	"TO PLAY",	"",	    "",		    "" },
	{ "TRANCE", "IS MUSIC",	"WITH A",	"SOUL",	    "",		    "" }, // 20
	{ "I'M A",  "MUSIC",	"LOVER",	"",	    "",		    "" },
	{ "I'm",    "Fucking",	"Famous",	"",	    "",		    "" },	
	{ "Fuck",   "Me",	"I'm",		"Famous",   "",		    "" },
	{ "Say",    "Perhaps",	"To",		"Drugs",    "",		    "" }, 
	{ "Make",   "Trance",	"Great",	"Again",    "",		    "" }, //25
    };

    if (whichone >= ARRAY_SIZE(text)) return 0;

    // https://www.w3schools.com/colors/colors_picker.asp
    static const uint32_t color[][6] = {
	{ 0xFF0000, 0xB0B000,	0x00FF00,	0x00B0B0,   0,		    0 },	// 0
	{ 0xFF0000, 0xB0B000,	0x00FF00,	0x00B0B0,   0,		    0 },
	{ 0xFF3300, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0,		    0 }, // awkward
	{ 0xFFC0CB, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0,		    0 },
	{ 0x00FF00, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0xFFFFFF,	    0 },
	{ 0x00FF00, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0xFFFFFF,	    0xFFFFFF }, // 5 hipster techno
	{ 0xFF00FF, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0xFFFFFF,	    0xFFFFFF }, // boy band
	{ 0x0000FF, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0xFFFFFF,	    0xFFFFFF },
	{ 0xFF0000, 0xFFFFFF,	0xFFFFFF,	0,	    0,		    0 },
	{ 0xFFFFFF, 0xFF0000,	0xFFFFFF,	0xFF0000,   0xFF0000,	    0 },
	{ 0xFFFF00, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0xFFFFFF,	    0 }, // 10 jesus
	{ 0xFF0000, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0xFFFFFF,	    0 }, // microphone
	{ 0x9900EE, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0xFFFFFF,	    0 }, // 1999
	{ 0xFFFF00, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0xFFFFFF,	    0 }, // aural
	{ 0xCC00CC, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,          0,	    0 }, // dance
	{ 0x669999, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,   0xFFFFFF,	    0xFFFFFF }, // 15 techno breakdown
	{ 0xFFFFFF, 0xFFFFFF,	0xFFFFFF,	0xFFFFFF,          0,	    0 }, // techno isdead
	{ 0xFFFFFF, 0x00FF00,	0xFFFFFF,	0xFFFFFF,   0xFFFFFF,     0xFFFFFF,},	// chosen trance
	{ 0xFFFFFF, 0xFFFF00,	0x00FF00,	0xFFFFFF,   0x00FFFF,	    0 },	// miss her
	{ 0x00FF00, 0x00FF00,	0x00FF00,	0,	    0,		    0 }, // play
	{ 0xFFFF00, 0xFFFF00,	0xFFFF00,	0xFFFF00,   0,		    0 }, // 20 soul
	{ 0xFFFF00, 0xFFFF00,	0xFFFF00,	0,	    0,		    0 }, // lover
	{ 0xFFC0CB, 0xFFC0CB,	0xFFC0CB,	0,	    0,		    0 },	// I Famous
	{ 0xFFC0CB, 0xFFC0CB,	0xFFC0CB,	0xFFC0CB,   0,		    0 }, // FMIF
	{ 0xFFC0CB, 0xFFC0CB,	0xFFC0CB,	0xFFC0CB,   0,		    0 }, // Perhaps
	{ 0xFFFFFF, 0xCC33FF,	0xCC6699,	0xFFFF00,   0,		    0 }, // 25 Great Again
    };

    static const uint16_t y_offset_192[][6] = { 
	{ 0,	0,	0,	0,	0,	0 },
	{ 90,	0,	0,	0,	0,	0 },
	{ 70,	140,	0,	0,	0,	0 },
	{ 65,	105,	145,	0,	0,	0 },
	{ 48,	84,	120,	160,	0,	0 }, // 4
	{ 25,	65,	105,	145,	185,	0 },
	{ 30,	60,	90,	120,	150,	180 },
    };

    static uint16_t y_offset_128[7][6];

    static const uint16_t y_offset_96[][6] = { 
	{ 0,	0,	0,	0,	0,	0 },
	{ 48,	0,	0,	0,	0,	0 },
	{ 30,	60,	0,	0,	0,	0 },
	{ 32,	48,	64,	0,	0,	0 },
	{ 20,	41,	60,	82,	0,	0 }, // 4
	{ 16,	32,	48,	64,	82,	0 },
	{ 10,	26,	42,	58,	76,	95 },
    };

    static const uint16_t y_offset_64[][6] = { 
	{ 0,	0,	0,	0,	0,	0 },
	{ 16,	0,	0,	0,	0,	0 },
	{ 10,	20,	0,	0,	0,	0 },
	{ 20,	41,	62,	0,	0,	0 },
	{ 15,	33,	47,	63,	0,	0 }, // 4
	{ 0,	0,	0,	0,	0,	0 },
	{ 0,	0,	0,	0,	0,	0 },
    };

    static const uint16_t y_offset_32[][6] = { 
	{ 0,	0,	0,	0,	0,	0 },
	{ 16,	0,	0,	0,	0,	0 },
	{ 15,	25,	0,	0,	0,	0 },
	{ 10,	20,	30,	0,	0,	0 },
	{ 6,	14,	22,	30,	0,	0 }, // 4
	{ 0,	0,	0,	0,	0,	0 },
	{ 0,	0,	0,	0,	0,	0 },
    };


    static uint8_t numlines = 0;
    static uint8_t maxstr = 0;

    // only populate the array once since it's static
    static bool y_offset_128_init = false;
    if (! y_offset_128_init) {
        for (uint8_t i = 0; i < 7; i++) {
            for (uint8_t j = 0; j < 6; j++) {
                y_offset_128[i][j] = y_offset_192[i][j] * 2 / 3;
            }
        }
        y_offset_128_init = true;
    }


    if (MATRIX_RESET_DEMO) {
      MATRIX_RESET_DEMO = false;
      matrix->clear();
      state = 1;
      spd = 1.0;
      didclear = 0;
      firstpass = 0;

      maxstr = 0;
      numlines = 0;
      for (uint8_t l = 0; l < 6; l++) {
          if (color[whichone][l]) numlines = l+1;
          const char *word = (whichone == 0 && l == 2 && PANELCONFNUM == 2) ? "BURN" : text[whichone][l];
          uint8_t length = strlen(word);
          maxstr = max(length, maxstr);
      }
      //printf("Got %d lines for %d. Max length: %d\n", numlines, whichone, maxstr);

    }

    if (! ROTATE_TEXT) spd = displayall+1;

    matrix->setTextSize(1);
    if (mh >= 192)  {
      matrix->setFont(&Century_Schoolbook_L_Bold_28);
      if (maxstr > 12) matrix->setFont(&Century_Schoolbook_L_Bold_16);
      else if (maxstr > 9) matrix->setFont(&Century_Schoolbook_L_Bold_18);
      else if (maxstr > 8) matrix->setFont(&Century_Schoolbook_L_Bold_20);
      else if (maxstr > 7) matrix->setFont(&Century_Schoolbook_L_Bold_22);
      else if (maxstr > 5) matrix->setFont(&Century_Schoolbook_L_Bold_26);
    } else if (mh >= 128)  {
      matrix->setFont(&Century_Schoolbook_L_Bold_26);
      if (maxstr > 12) matrix->setFont(&Century_Schoolbook_L_Bold_14);
      else if (maxstr > 9) matrix->setFont(&Century_Schoolbook_L_Bold_16);
      else if (maxstr > 8) matrix->setFont(&Century_Schoolbook_L_Bold_18);
      else if (maxstr > 7) matrix->setFont(&Century_Schoolbook_L_Bold_20);
      else if (maxstr > 5) matrix->setFont(&Century_Schoolbook_L_Bold_24);
    } else if (mh >= 64)  {
      //matrix->setFont(FreeMonoBold9pt7b);
      matrix->setFont(&Century_Schoolbook_L_Bold_14);
      if (maxstr > 9) matrix->setFont(&TomThumb);
      else if (maxstr > 7) matrix->setFont(&Century_Schoolbook_L_Bold_8);
      else if (maxstr > 5) matrix->setFont(&Century_Schoolbook_L_Bold_10);
    } else {
      matrix->setFont(&TomThumb);
    }

    if (! didclear) {
      matrix->clear();
      didclear = 1;
    }

    for (uint8_t l = 0; l < numlines; l++) {
      uint16_t line;

      if      (mh >= 192) line = y_offset_192[numlines][l];
      else if (mh >= 128) line = y_offset_128[numlines][l];
      else if (mh >=  96) line =  y_offset_96[numlines][l];
      else if (mh >=  64) line =  y_offset_64[numlines][l];
      else if (mh >=  32) line =  y_offset_32[numlines][l];
      // these values are not correct, but will compile without error
      else  line =  y_offset_32[numlines][l];
      // printf("Got %d  %d out of %d\n", whichone, l, numlines);
      const char *word = (whichone == 0 && l == 2 && PANELCONFNUM == 2) ? "BURN" : text[whichone][l];
      char textdisp[24];
      strncpy(textdisp, word, sizeof(textdisp) - 1);
      textdisp[sizeof(textdisp) - 1] = '\0';
      if (mh <= 96) {
          for (char *p = textdisp; *p; p++) *p = toupper((unsigned char)*p);
      }

      if (l != numlines-1) {
        if ((state > (l*duration-l*overlap)/spd && state < ((l+1)*duration-l*overlap)/spd) || spd > displayall) {
            matrix->setPassThruColor(color[whichone][l]);
            matrix->setCursor(text_xcenter(textdisp), line);
            matrix->print(textdisp);
            // Don't show the last line on the first pass.
            if (l>0) firstpass = 1;
        }
      } else {
        if ((state > (l*duration-l*overlap)/spd || (state < overlap/spd && firstpass)) || spd > displayall)  {
            matrix->setPassThruColor(color[whichone][l]);
            matrix->setCursor(text_xcenter(textdisp), line);
            matrix->print(textdisp);
        }
      }
    }

    matrix->setPassThruColor();
    if (state++ > (numlines*(duration-overlap))/spd) {
      state = 1;
      spd += spdincr;
      if (spd > resetspd) {
          MATRIX_RESET_DEMO = true;
          return 0;
      }
    }

    if (spd < displayall) fadeToBlackBy( matrixleds, NUMMATRIX, 20*map(spd, 1, 24, 1, 4));

    matrix_show();
    return 2;
}



uint8_t esrbtr_flash(uint32_t trance=false) {
    static uint16_t state;
    static uint8_t wheel;
    static float spd;
    float spdincr = 0.5;
    uint8_t resetspd = 5;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	matrix->clear();
	state = 0;
	wheel = 0;
	spd = 1.0;
    }

    state++;

    if (state == 1) {
	//wheel+=20;
	if (mh >= 128)  {
	    matrix->setFont(&Century_Schoolbook_L_Bold_26);
	} else if (mh >= 64)  {
	    //matrix->setFont(FreeMonoBold9pt7b);
	    matrix->setFont(&Century_Schoolbook_L_Bold_12);
	} else {
	    matrix->setFont(&TomThumb);
	}
	matrix->setTextSize(1);
	matrix->clear();

	if (mh >= 192) matrix->setCursor(30, 48);
	else if (mh >=128) matrix->setCursor(30, 32);
	else if (mh >= 96) matrix->setCursor(18, 20);
	else if (mh >= 64) matrix->setCursor(18, 15);
	else matrix->setCursor(7, 6);
	matrix->setPassThruColor(Wheel(((wheel+=24))));
	matrix->print("EAT");

	if (mh >= 192) matrix->setCursor(18, 84);
	else if (mh >=128) matrix->setCursor(18, 56);
	else if (mh >= 96) matrix->setCursor(10, 41);
	else if (mh >= 64) matrix->setCursor(10, 33);
	else matrix->setCursor(3, 14);
	matrix->setPassThruColor(Wheel(((wheel+=24))));
	matrix->print("SLEEP");

	matrix->setPassThruColor(Wheel(((wheel+=24))));
	if (mh >= 192) matrix->setCursor(trance?2:22, 120);
	else if (mh >=128) matrix->setCursor(trance?2:22, 82);
	else if (mh >= 96) matrix->setCursor(trance?2:14, 60);
	else if (mh >= 64) matrix->setCursor(trance?2:14, 47);
	else matrix->setCursor(trance?0:5, 22);
	if (PANELCONFNUM == 2 || PANELCONFNUM == 3) matrix->print("BURN");
	else matrix->print(trance?"TRANCE":"RAVE");

	if (mh >= 192) matrix->setCursor(2, 160);
	else if (mh >=128) matrix->setCursor(2,107);
	else if (mh >= 96) matrix->setCursor(2, 82);
	else if (mh == 64) matrix->setCursor(2, 63);
	else matrix->setCursor(0, 30);
	matrix->setPassThruColor(Wheel(((wheel+=24))));
	matrix->print("REPEAT");
	matrix->setPassThruColor();
    }


    if (state > 40/spd && state < 100/spd)  {
	//fadeToBlackBy( matrixleds, NUMMATRIX, 20*spd);
	// For reasons I don't understand, fadetoblack causes display corruption in this case
	// while looping nscale (ideally mostly the same thing), works.
	for (uint32_t i = 0; i < NUMMATRIX; i++) matrixleds[i].nscale8(242-spd*4);
    }

    if (state > 100/spd) {
	state = 0;
	spd += spdincr;
	//Serial.println(spd);
	//Serial.println(state);
	if (spd > resetspd) {
	    MATRIX_RESET_DEMO = true;
	    return 0;
	}
    }
    matrix_show();
    return 2;
}


// Font can be passed by name, or by index number (if f is NULL)
uint8_t display_text(const char *text, int16_t x, int16_t y, uint16_t loopcnt = 50, GFXfont *f = NULL, uint8_t fontsel=0, uint8_t zoom=1) {
    static uint16_t state;
    // displayx and displayy
    static int16_t  dx=x, dy=y;
    // bounds X, Y for text size measuring
    int16_t  bx, by;
    uint16_t w, h, fontheight;

    if (strcmp((char *)text, "") == 0) {
	Serial.println("No text to display");
	return 0;
    }

    if (MATRIX_RESET_DEMO) {
	dx = x;
	dy = y;
	if (!f) {
	    if (!fontsel) {
		Serial.print("Need to display: '");
		Serial.println(text);
		Serial.println("'");
		for (int8_t fibx = ARRAY_SIZE(Century_Schoolbook_L_Bold)-1; fibx >= 0; fibx--) {
		    f = (GFXfont *) &Century_Schoolbook_L_Bold[fibx];

		    matrix->setFont(f);
		    matrix->getTextBounds((char *) "X", 0, 0, &bx, &by, &w, &fontheight);
#ifdef DEBUG_FONT_SPACING
		    Serial.print("Font Size: ");
		    Serial.print(fibx);
		    Serial.print(", height: ");
		    Serial.print(fontheight);
		    Serial.print(" -> ");
#endif

		    matrix->getTextBounds((char *) text, 0, fontheight, &bx, &by, &w, &h);
#ifdef DEBUG_FONT_SPACING
		    Serial.print("Square: ");
		    Serial.print(bx);
		    Serial.print(", ");
		    Serial.print(by);
		    Serial.print(", ");
		    Serial.print(w);
		    Serial.print(", ");
		    Serial.println(h);
#endif

		    if (w > MATRIX_WIDTH) {
			//Serial.print("Too wide, will try a smaller font: ");
			continue;
		    }
		    if (h > MATRIX_HEIGHT) {
			//Serial.print("Too tall, will try a smaller font: ");
			continue;
		    }
		    break;
		}
		dx = 0;
		dy = ((int16_t)MATRIX_HEIGHT - (int16_t)h)/2 + fontheight;
	    } else {
		switch (fontsel) {
		case 1:
		    // 32 UPPERCASE chars, or 32 wide lowercase
		    // |T:00,05,0100,1,1,HELLOLOLO0LOLO5OLOL2LOLO5LOLO3LO
		    // |T:00,05,0100,1,1,hellololo0lolo5olol2lolo5lolo3lo
		    f = (GFXfont *) &TomThumb;
		    break;

		case 2:
		    // 13.5 UPPERCASE chars, or 18 wide lowercase
		    // |T:00,09,0100,2,1,HELLOLOL0LOLO
		    // |T:00,09,0100,2,1,hellololo0lolo5olo
		    f = (GFXfont *) &Century_Schoolbook_L_Bold_12;
		    break;

		case 3:
		    // 10 UPPERCASE chars, or 13 wide lowercase
		    // |T:00,12,0100,3,1,HELLOLOL01
		    // |T:00,12,0100,3,1,hellololo01lolol
		    f = (GFXfont *) &Century_Schoolbook_L_Bold_16;
		    break;

		case 4:
		    // 8 UPPERCASE chars, or 11.5 wide lowercase
		    // |T:00,16,0100,4,1,HELLOLOL
		    // |T:00,16,0100,4,1,hellololo012
		    f = (GFXfont *) &Century_Schoolbook_L_Bold_20;
		    break;

		case 5:
		    // 6.6 UPPERCASE chars, or 10 wide lowercase
		    // |T:00,20,0100,5,1,HELLOLO
		    // |T:00,20,0100,5,1,hellololo01
		    f = (GFXfont *) &Century_Schoolbook_L_Bold_24;
		    break;

		case 6:
		    // 5.2 UPPERCASE chars, or 8 wide lowercase
		    // |T:00,24,0100,6,1,HELLO
		    // |T:00,24,0100,6,1,hellololo
		    f = (GFXfont *) &Century_Schoolbook_L_Bold_30;
		    break;

		case 7:
		    // 28 wide, 4.5 UPPERCASE chars, or 6-7 wide lowercase
		    // |T:00,28,0100,7,1,HELLO
		    // |T:00,28,0100,7,1,hellolo
		    f = (GFXfont *) &Century_Schoolbook_L_Bold_36;
		    break;

		default:
		    if (mh >= 64) {
			    // f = FreeMonoBold9pt7b;
			    f = (GFXfont *) &Century_Schoolbook_L_Bold_16;
		    } else {
			    f = (GFXfont *) &TomThumb;
		    }
		}
	    }
	}
	matrix->setFont(f);

	state = 0;
	MATRIX_RESET_DEMO = false;
	matrix->clear();
    }

    matrix->setTextSize(zoom);
    matrix->setCursor(dx, dy);
    state++;

    matrix->setPassThruColor(Wheel(map(state, 0, loopcnt, 0, 512)));
    matrix->print(text);
    matrix->setPassThruColor();
    matrix_show();

    matrix->setTextSize(1);
    if (state > loopcnt) {
	MATRIX_RESET_DEMO = true;
	return 0;
    }
    return 2;
}


uint8_t squares(uint32_t reverse) {
#define sqdelay 2
    static uint16_t state;
    static uint8_t wheel;
    uint8_t repeat = 1;
    static uint16_t delayframe = sqdelay;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	matrix->clear();
	state = 0;
	wheel = 0;
    }

    uint8_t maxsize = max(mh/2,mw/2);

    if (--delayframe) {
	// reset how long a frame is shown before we switch to the next one
	//Serial.print("delayed frame ");
	//Serial.println(delayframe);
	//delay(MX_UPD_TIME) // not needed anymore, handled by loop event
	return repeat;
    }
    delayframe = sqdelay;
    state++;
    wheel += 10;

    matrix->clear();
    if (reverse) {
	for (uint8_t s = maxsize; s >= 1 ; s--) {
	    matrix->drawRect( mw/2-s, mh/2-s, s*2, s*2, matrix->Color24to16(Wheel(wheel+(maxsize-s)*10)));
	}
    } else {
	for (uint8_t s = 1; s <= maxsize; s++) {
	    matrix->drawRect( mw/2-s, mh/2-s, s*2, s*2, matrix->Color24to16(Wheel(wheel+s*10)));
	}
    }

    // Serial.print("state ");
    // Serial.println(state);
    if (state > 250) {
	MATRIX_RESET_DEMO = true;
	return 0;
    }
    matrix_show();
    return repeat;
}


uint8_t webwc(uint32_t unused) {
    static uint16_t state;
    static float spd;
    static bool didclear;
    static bool firstpass;
    float spdincr = 1.2;
    uint16_t duration = 100;
    uint16_t overlap = 50;
    uint8_t displayall = 14;
    uint8_t resetspd = 24;
    uint8_t l = 0;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	matrix->clear();
	state = 1;
	spd = 1.0;
	didclear = 0;
	firstpass = 0;
    }

    unused = unused;
    if (! ROTATE_TEXT) spd = displayall+1;

    matrix->setTextSize(1);
    if (mh >= 128)  {
	matrix->setFont(&Century_Schoolbook_L_Bold_26);
    } else if (mh >= 64)  {
	//matrix->setFont(FreeMonoBold9pt7b);
	matrix->setFont(&Century_Schoolbook_L_Bold_12);
    } else {
	matrix->setFont(&TomThumb);
    }

    if (! didclear) {
	matrix->clear();
	didclear = 1;
    }

    if ((state > (l*duration-l*overlap)/spd && state < ((l+1)*duration-l*overlap)/spd) || spd > displayall)  {
	if (mh >= 192) matrix->setCursor(22, 25);
	else if (mh >=128) matrix->setCursor(22, 20);
	else if (mh >= 96) matrix->setCursor(12, 16);
	else if (mh >= 64) matrix->setCursor(12, 12);
	else matrix->setCursor(5, 6);
	matrix->setPassThruColor(Wheel(map(l, 0, 5, 0, 255)));
	matrix->print("WITH");
    }
    l++;

    if ((state > (l*duration-l*overlap)/spd && state < ((l+1)*duration-l*overlap)/spd) || spd > displayall)  {
	firstpass = 1;
	if (mh >= 192) matrix->setCursor(14, 65);
	else if (mh >=128) matrix->setCursor(14,45);
	else if (mh >= 96) matrix->setCursor(7, 32);
	else if (mh >= 64) matrix->setCursor(7, 24);
	else matrix->setCursor(3, 12);
	// going from 24 to 16 with gamma correction and back to 24 damages the wheel colors enough to make them not usable
	// 669900  01100110 10011001 00000000
	// 64C0       01100   100110 00000
	// 1D5B00  00011101 01011011 00000000
	matrix->setPassThruColor(Wheel(map(l, 0, 5, 0, 255)));
	matrix->print("EVERY");
    }
    l++;

    if ((state > (l*duration-l*overlap)/spd && state < ((l+1)*duration-l*overlap)/spd) || spd > displayall)  {
	if (mh >= 192) matrix->setCursor(22, 105);
	else if (mh >=128) matrix->setCursor(20, 70);
	else if (mh >= 96) matrix->setCursor(12, 48);
	else if (mh >= 64) matrix->setCursor(12, 36);
	else matrix->setCursor(5, 18);
	matrix->setPassThruColor(Wheel(map(l, 0, 5, 0, 255)));
	matrix->print("BEAT");
    }
    l++;

    if ((state > (l*duration-l*overlap)/spd && state < ((l+1)*duration-l*overlap)/spd) || spd > displayall)  {
	if (mh >= 192) matrix->setCursor(2, 145);
	else if (mh >=128) matrix->setCursor(2, 97);
	else if (mh >= 96) matrix->setCursor(4, 64);
	else if (mh >= 64) matrix->setCursor(4, 48);
	else matrix->setCursor(2, 24);
	matrix->setPassThruColor(Wheel(map(l, 0, 5, 0, 255)));
	matrix->print("WE ARE");
    }
    l++;

    if ((state > (l*duration-l*overlap)/spd || (state < overlap/spd && firstpass)) || spd > displayall)  {
	if (mh >= 192) matrix->setCursor(2, 185);
	else if (mh >=128) matrix->setCursor(2,123);
	else if (mh >= 96) matrix->setCursor(0, 82);
	else if (mh >= 64) matrix->setCursor(0, 60);
	else matrix->setCursor(0, 30);
	matrix->setPassThruColor(Wheel(map(l, 0, 5, 0, 255)));
	matrix->print("CLOSER");
    }
    l++;

    matrix->setPassThruColor();
    if (state++ > (l*duration-l*overlap)/spd) {
	state = 1;
	spd += spdincr;
	if (spd > resetspd) {
	    MATRIX_RESET_DEMO = true;
	    return 0;
	}
    }

    if (spd < displayall) fadeToBlackBy( matrixleds, NUMMATRIX, 20*map(spd, 1, 24, 1, 4));

    matrix_show();
    return 2;
}


uint8_t scrollText(const char str[], uint8_t len) {
    static int16_t x;

    uint8_t repeat = 1;
    char chr[] = " ";
    int8_t fontsize = 14; // real height is twice that.
    int8_t fontwidth = 16;
    uint8_t stdelay = 1;
    static uint16_t delayframe = stdelay;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	x = 7;
    }
    matrix->setFont( &Century_Schoolbook_L_Bold[fontsize] );
    matrix->setTextWrap(false);  // we don't wrap text so it scrolls nicely
    matrix->setTextSize(1);

    if (--delayframe) {
	// reset how long a frame is shown before we switch to the next one
	//delay(MX_UPD_TIME) // not needed anymore, handled by loop event
	return repeat;
    }
    delayframe = stdelay;

    matrix->clear();
    matrix->setCursor(x, mh > 32 ? MATRIX_HEIGHT / 2 + fontsize : 24);
    for (uint8_t c=0; c<len; c++) {
	//uint16_t txtcolor = matrix->Color24to16(Wheel(map(c, 0, len, 0, 512)));
	//matrix->setTextColor(txtcolor);
	//Serial.print(txtcolor, HEX);
	//Serial.print(" >");
	matrix->setPassThruColor(Wheel(map(c, 0, len, 0, 512)));

	chr[0]=str[c];

	//Serial.println(chr);
	matrix->print(chr);
    }
    matrix_show();
    matrix->setPassThruColor();
    //x-=2; // faster but maybe too much?
    x--;

    if (x < (-1 * (int16_t)len * fontwidth)) {
	MATRIX_RESET_DEMO = true;
	return 0;
    }
    return repeat;
}


uint8_t DoublescrollText(uint32_t choice) {
    static int16_t x;
    int8_t fontsize = 9;
    int8_t fontwidth = 11;
    int8_t stdelay = 2;
    int16_t len;
    const char *str1;
    const char *str2;

    if (choice == 1) {
	str1 = "Safety";
	str2 = "Third";
    } else {
	str1 = "I Love";
	str2 = "LEDs!!!";
    }

    len = max(strlen(str1), strlen(str2));

    uint8_t repeat = 4;
    if (mw >= 64) {
	fontsize = 14;
	fontwidth = 16;
	stdelay = 1;
    }
    static uint16_t delayframe = stdelay;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	x = 1;
    }
    matrix->setFont( &Century_Schoolbook_L_Bold[fontsize] );
    matrix->setTextWrap(false);  // we don't wrap text so it scrolls nicely
    matrix->setTextSize(1);

    if (--delayframe) {
	// reset how long a frame is shown before we switch to the next one
	//delay(MX_UPD_TIME) // not needed anymore, handled by loop event
	return repeat;
    }
    delayframe = stdelay;

    matrix->clear();
    matrix->setCursor(MATRIX_WIDTH-len*fontwidth*1.5 + x, fontsize+6);
    matrix->setPassThruColor(Wheel(map(x, 0, len*fontwidth, 0, 512)));
    matrix->print(str1);

    matrix->setCursor(MATRIX_WIDTH-x, MATRIX_HEIGHT-1);
    matrix->setPassThruColor(Wheel(map(x, 0, len*fontwidth, 512, 0)));
    matrix->print(str2);
    matrix->setPassThruColor();
    matrix_show();
    x++;

    if (x > 1.8 * len * fontwidth) {
	MATRIX_RESET_DEMO = true;
	return 0;
    }
    return repeat;
}

// Scroll within big bitmap so that all if it becomes visible or bounce a small one.
// If the bitmap is bigger in one dimension and smaller in the other one, it will
// be both panned and bounced in the appropriate dimensions.
// x and y can return negative coordinates if sizeX/Y is bigger than the display size
// must be called with reset=true once before changing pixmap
void panOrBounce (int16_t *x, int16_t *y, uint16_t sizeX, uint16_t sizeY, bool reset = false ) {

    // use integer math, deal with values 16 times too big
    static int16_t xf;
    static int16_t yf;
    // scroll speed in 1/16th
    static int16_t xfc;
    static int16_t yfc;
    // which direction the scroll speed is applied (-1 or 1)
    static int8_t xfdir;
    static int8_t yfdir;

    // how much scrolling there is to do (mismatch between bitmap
    // size and display size).
    static int16_t diffX;
    static int16_t diffY;

    // How far the top left corner can be moved so as not to exceed the
    // bottom right corner max position
    static int16_t maxXf;
    static int16_t maxYf;

    if (reset) {
	diffX = abs(mw - sizeX);
	diffY = abs(mh - sizeY);
	maxXf = (mw-sizeX) << 4;
	maxYf = (mh-sizeY) << 4;
	// start by showing upper left of big bitmap or centering if the display is big
	xf = max(0, (mw-sizeX)/2) << 4;
	yf = max(0, (mh-sizeY)/2) << 4;
	/// Pick a default change rate for xf/yf, not too fast, not too slow
	xfc = mmax(diffX/8, 3);
	yfc = mmax(diffY/8, 3);
	xfdir = -1;
	yfdir = -1;
    }

    bool changeDir = false;

    // Get actual x/y by dividing by 16.
    *x = xf >> 4;
    *y = yf >> 4;

    // Only pan if the display size is smaller than the pixmap
    // but not if the difference is too small or it'll look bad.
    if (sizeX-mw>2) {
	xf += xfc*xfdir;
	if (xf >= 0)     { xfdir = -1; changeDir = true ; };
	// we don't go negative past right corner, go back positive
	if (xf <= maxXf) { xfdir = 1;  changeDir = true ; };
    }
    if (sizeY-mh>2) {
	yf += yfc*yfdir;
	// we shouldn't display past left corner, reverse direction.
	if (yf >= 0)     { yfdir = -1; changeDir = true ; };
	if (yf <= maxYf) { yfdir = 1;  changeDir = true ; };
    }
    // only bounce a pixmap if it's smaller than the display size
    if (mw>sizeX) {
	xf += xfc*xfdir;
	// Deal with bouncing off the 'walls'
	if (xf >= maxXf) { xfdir = -1; changeDir = true ; };
	if (xf <= 0)	 { xfdir =  1; changeDir = true ; };
    }
    if (mh>sizeY) {
	yf += yfc*yfdir;
	if (yf >= maxYf) { yfdir = -1; changeDir = true ; };
	if (yf <= 0)	 { yfdir =  1; changeDir = true ; };
    }

    if (changeDir) {
	// Change speeds by -1, 0 or 1 but cap result to 3 to 16.
	// Let's take 3 is a minimum speed, otherwise it's too slow.
	//xfc = constrain(xfc + random(-1, 2), 3, 16);
	//yfc = constrain(yfc + random(-1, 2), 3, 16);
	// Better adjust speed to the difference between the object size and screen size
	xfc = constrain(xfc + random(-1, 2), mmax(1, mmin(diffX/8, 10)), mmax(1, mmin(diffX/6, mw/6)));
	yfc = constrain(yfc + random(-1, 2), mmax(1, mmin(diffY/8, 10)), mmax(1, mmin(diffY/6, mh/6)));
    }

    //printf("x: %d (xf:%d) mw: %d (sX: %d, diffX: %d, maxXf: %d), y: %d (yf:%d) mh: %d (sY: %d, diffY: %d, maxYf %d)\n", *x, xf, mw, sizeX, diffX, maxXf, *y, yf, mh, sizeY, diffY, maxYf);
}

uint8_t panOrBounceBitmap (uint32_t choice) {
    static uint16_t state;
    int16_t x, y;
    const uint16_t *bitmap;
    uint16_t bitmapSize;

    if (choice == 1) {
	bitmap = bitmap24;
	bitmapSize = 24;
    } else {
	// FIXME, put something else here
	bitmap = bitmap24;
	bitmapSize = 24;
    }

    if (mw == 350 && mh == 12) {
	const uint8_t num_smileys = 8;
	const uint8_t shrunkSize = 12;
	static int16_t sxf[num_smileys];
	static int8_t svx[num_smileys];

	if (MATRIX_RESET_DEMO) {
	    MATRIX_RESET_DEMO = false;
	    matrix->clear();
	    state = 0;
	    for (uint8_t i = 0; i < num_smileys; i++) {
		sxf[i] = ((int32_t)i * (mw - shrunkSize) / (num_smileys - 1)) << 4;
		int8_t spd = 6 + ((i * 3) % 10);
		svx[i] = (i & 1) ? -spd : spd;
	    }
	}

	matrix->clear();
	const int16_t max_xf = (mw - shrunkSize) << 4;
	for (uint8_t i = 0; i < num_smileys; i++) {
	    sxf[i] += svx[i];
	    if (sxf[i] >= max_xf) { sxf[i] = max_xf; svx[i] = -abs(svx[i]); }
	    if (sxf[i] <= 0)      { sxf[i] = 0;      svx[i] =  abs(svx[i]); }
	    int16_t sx = sxf[i] >> 4;
	    for (uint8_t dy = 0; dy < shrunkSize; dy++) {
		for (uint8_t dx = 0; dx < shrunkSize; dx++) {
		    uint16_t c = pgm_read_word(&bitmap[(dy * 2) * bitmapSize + (dx * 2)]);
		    if (c) matrix->drawPixel(sx + dx, dy, c);
		}
	    }
	}
	matrix_show();

	if (state++ == 600) {
	    MATRIX_RESET_DEMO = true;
	    return 0;
	}
	return 3;
    }

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	matrix->clear();
	state = 0;
	panOrBounce(&x, &y, bitmapSize, bitmapSize, true);
    }
    panOrBounce(&x, &y, bitmapSize, bitmapSize);

    matrix->clear();
    // pan 24x24 pixmap
    matrix->drawRGBBitmap(x, y, bitmap, bitmapSize, bitmapSize);
    matrix_show();

    if (state++ == 600) {
	MATRIX_RESET_DEMO = true;
	return 0;
    }
    return 3;
}

// TODO, return of all functions should be upgraded to uint16_t
// to allow gifanim to return a gif count bigger than 255
uint8_t GifAnim(uint32_t idx) {
        struct Animgif {
        const char *path;
        uint16_t looptime;
        int8_t offx;
        int8_t offy;
        int8_t factx;
        int8_t facty;
        uint16_t scrollx;
        uint16_t scrolly;
    };

    #ifdef ARDUINOONPC
      #if mheight >= 128
          #define ROOT FS_PREFIX "/gifs128x192/"
      #else
          #define ROOT FS_PREFIX "/gifs64/"
      #endif
    #else
      #define ROOT "/gifs64/"
    #endif

    // This is used to stretch 64x64 gifs to 64x96
    // 128x192 gifs are shrunk to to 128x128 if needed lower down after reading the Y value
    const int8_t YMUL = ( mh==64 ? 10 : 15);

    // force the last index to detect too many initializers
    // ESP32: ~8.0 KB Flash (.rodata), 0 B DRAM (515 * 16 B, plus path string literals in Flash)
    static const Animgif animgif[515] = {
	#if mheight <= 32
/* 000 */   {"/gifs/32anim_photon.gif",			10, -4, 0, 10, 10, 0, 0 },
	    {"/gifs/32anim_flower.gif",			10, -4, 0, 10, 10, 0, 0 },
	    {"/gifs/32anim_balls.gif",			10, -4, 0, 10, 10, 0, 0 },
	    {"/gifs/32anim_dance.gif",			10, -4, 0, 10, 10, 0, 0 },
	    {"/gifs/circles_swap.gif",			10, -4, 0, 10, 10, 0, 0 },
	    {"/gifs/concentric_circles.gif",		10, -4, 0, 10, 10, 0, 0 },
	    {"/gifs/corkscrew.gif",			10, -4, 0, 10, 10, 0, 0 },
	    {"/gifs/cubeconstruct.gif",			10, -4, 0, 10, 10, 0, 0 },
	    {"/gifs/cubeslide.gif",			10, -4, 0, 10, 10, 0, 0 },
	    {"/gifs/runningedgehog.gif",		10, -4, 0, 10, 10, 0, 0 },
/* 010 */   {"/gifs/triangles_in.gif",			10, -4, 0, 10, 10, 0, 0 },
	    {"/gifs/wifi.gif",				10, -4, 0, 10, 10, 0, 0 },
	#elif mheight <= 96
/* 000 */   { ROOT  "215_fallingcube.gif",		15, 0, 0, 10, YMUL, 0, 0 }, // 120
	    { ROOT  "257_colormesh_wave.gif",		20, 0, 0, 10, YMUL, 0, 0 }, 
	    { ROOT  "271_mj.gif",			15,-14,3, 15, YMUL, 0, 0 },
	    { ROOT  "193_redplasma.gif",		10, 0, 0, 10, YMUL, 0, 0 },
	    { ROOT  "208_pulpfictiondance.gif",		25, 0, 0, 10, YMUL, 0, 0 },
	    { ROOT  "412_bluecube_slide.gif",		20, 0, 0, 10, YMUL, 0, 0 },
	    { ROOT  "236_spintriangle.gif",		20, 0, 0, 10, YMUL, 0, 0 },
	    { ROOT  "281_plasma.gif",			20, 0, 0, 10, YMUL, 0, 0 },
	    { ROOT  "sonic.gif",			10, 0, 0, 10, YMUL, 0, 0 },
/* 009 */   { ROOT  "272_mj_spindance.gif",		15, 0, 0, 10, YMUL, 0, 0 },
	#else
/* 000 */   { ROOT  "failingcube.gif",			10, 0,10, 10,   10, 0, 0 },
	    { ROOT  "colormesh_wave.gif",		20,-20,0,  9,   10, 0, 0 },
	    { ROOT  "z_5PmD_MJ_moonwalk.gif",		40, 2, 0, 12,   10, 0, 0 },
	    { ROOT  "z_SBMP_redplasma.gif",		10,-32,0, 10,   10, 0, 0 },
	    { ROOT  "z_7VA_pulp_fiction_dance.gif",	25, 0, 0, 10,   12, 0, 0 },
	    { ROOT  "bluecube_slidepup.gif",		10, 0 ,0, 10,   10, 0, 0 },
	    { ROOT  "z_3Ppu_spin_triangles.gif",	10, 0, 0, 10,   10, 0, 0 },
	    { ROOT  "z_Egph_plasma_.gif",		10,-12,0,  8,   10, 0, 0 },
	    { ROOT  "z_3F3F_sonic.gif",			10, 0, 0,  7,   10, 0, 0 },
/* 009 */   { ROOT  "z_feM_MJ_moonwalk_spin.gif",	10,-12,0, 10,   12, 0, 0 },
	#endif

#if mheight > 32
/* 010 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 011 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
#endif
/* 012 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 013 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 014 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 015 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 016 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 017 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 018 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 019 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 020 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 021 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 022 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 023 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 024 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 025 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 026 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 027 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 028 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },
/* 029 */   { NULL, 0, 0, 0, 0, 0, 0, 0 },

	    // -- non animated, those scroll up/down
	#if mheight <= 96
/* 030 */   { ROOT  "AnB_colorballs_black.gif",	10, 0,  0, 10, 10, 64, 64 },
	    { ROOT  "AnB_color_bands.gif",	10, 0,  0, 10, 10, 64, 64 },
	    { ROOT  "AnB_color_bands_heart.gif",10, 0,  0, 10, 10, 64, 64 },
	    { ROOT  "AnB_logo_lgrey.gif",	10, 0,  0, 10, 10, 64, 64 },
	    { ROOT  "AnB_sign_lgrey.gif",	10, 0,  0, 10, 10, 64, 32 },
/* 035 */   { NULL,				10, 0,  0, 10, 10,128,128  },
	    { NULL,				10, 0,  0, 10, 10,128,128  },
	    { NULL,				10, 0,  0, 10, 10,128,128  },
	    { NULL,				10, 0,  0, 10, 10,128,128  },
	    { NULL,				10, 0,  0, 10, 10,128,128  },
/* 040 */   { ROOT  "BM_Lady_Fire.gif",		10, 0,  0, 10, 10, 64, 64 },
/* 041 */   { ROOT  "BM_Logo_lgrey.gif",	10, 0,  0, 10, 10, 64, 64 },
/* 042 */   { ROOT  "BM_Man_Scroll.gif",	10, 0, 16, 10, 10, 0,  0  },
/* 043 */   { ROOT  "BM_TheMan_Blue.gif",	10,-12,-2, 10, 10, 36, 64 },
/* 044 */   { ROOT  "BM_TheMan_Red.gif",	10,-12, 0, 10, 10, 36, 64 },
/* 045 */   { ROOT  "BM_TheMan_Green.gif",	10, 0,  4, 10, 10, 64,104 },


	#else
/* 030 */   { ROOT  "AnB_colorballs_black.gif",	10, 2,  2, 10, 10,136,140 },
	    { ROOT  "AnB_color_bands.gif",	10, 2,  2, 10, 10,136,140 },
	    { ROOT  "AnB_color_bands_heart.gif",10, 2,  2, 10, 10,136,140 },
	    { ROOT  "AnB_logo_lgrey.gif",	10, 2,  2, 10, 10,136,140 },
	    { ROOT  "AnB_sign_lgrey.gif",	10, 0,  0, 10, 10,128, 64 },
/* 035 */   { ROOT  "AnB_hand.gif",		10, 2,  2, 10, 10,136,140 },
	    { ROOT  "7lions_gold.gif",		10, 2,  2, 10, 10,136,140 },
	    { ROOT  "7lions_colors.gif",	10, 6,  9, 10, 10,140,210 },
	    { NULL,				10, 0,  0, 10, 10,128,128  },
	    { NULL,				10, 0,  0, 10, 10,128,128  },
/* 040 */   { ROOT  "BM_Lady_Fire.gif",		10, 0, 10, 10, 10,128,212  },
/* 041 */   { ROOT  "BM_Logo_lgrey.gif",	10, 0,  0, 10, 10,128,128  },
/* 042 */   { NULL,				10, 0,  0, 10, 10,128,128  },
/* 043 */   { ROOT  "BM_TheMan_Blue.gif",	10, 0,  6, 10, 10,128,212  },
/* 044 */   { ROOT  "BM_TheMan_Red.gif",	10, 0,  0, 10, 10,128,128  },
/* 045 */   { ROOT  "BM_TheMan_Green.gif",	10, 0, 10, 10, 10,128,212  },
	#endif
/* 046 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 047 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 048 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 049 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 050 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 051 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 052 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 053 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 054 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 055 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 056 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 057 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 058 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },
/* 059 */   { NULL,				10, 0 , 0, 10, 10, 64, 64  },

// update FIRSTESP32 if you change the index
/* 060 */   { ROOT  "087_net.gif",		05, 0, 0, 10, YMUL, 0, 0 },
/* 061 */   { ROOT  "196_colorstar.gif",	10, 0, 0, 10, YMUL, 0, 0 },
/* 062 */   { ROOT  "200_circlesmoke.gif",	10, 0, 0, 10, YMUL, 0, 0 },
/* 063 */   { ROOT  "203_waterdrop.gif",	10, 0, 0, 10, YMUL, 0, 0 },
/* 064 */   { ROOT  "210_circletriangle.gif",	10, 0, 0, 10, YMUL, 0, 0 },
/* 065 */   { ROOT  "255_photon.gif",		10, 0, 0, 10, YMUL, 0, 0 },
/* 066 */   { ROOT  "342_spincircle.gif",	20, 0, 0, 10, YMUL, 0, 0 },
/* 067 */   { ROOT  "401_ghostbusters.gif",	05, 0, 0, 10, YMUL, 0, 0 },
/* 068 */   { ROOT  "444_hand.gif",		10, 0, 0, 10, YMUL, 0, 0 },
/* 069 */   { ROOT  "469_infection.gif",	05, 0, 0, 10, YMUL, 0, 0 },
/* 070 */   { ROOT  "284_comets.gif",		15, 0, 0, 10, YMUL, 0, 0 },
/* 071 */   { ROOT  "377_batman.gif",		07, 0, 0, 10, YMUL, 0, 0 },
/* 072 */   { ROOT  "226_flyingfire.gif",	10, 0, 0, 10, YMUL, 0, 0 },
/* 073 */   { ROOT  "264_expandcircle.gif",	10, 0, 0, 10, YMUL, 0, 0 },
/* 074 */   { ROOT  "286_greenplasma.gif",	15, 0, 0, 10, YMUL, 0, 0 },
/* 075 */   { ROOT  "291_circle2sphere.gif",	15, 0, 0, 10, YMUL, 0, 0 },
/* 076 */   { ROOT  "364_colortoroid.gif",	25, 0, 0, 10, YMUL, 0, 0 },
/* 077 */   { ROOT  "470_scrollcubestron.gif",	25, 0, 0, 10, YMUL, 0, 0 },
/* 078 */   { ROOT  "358_spinningpattern.gif",	10, 0, 0, 10, YMUL, 0, 0 },
/* 079 */   { ROOT  "328_spacetime.gif",	20, 0, 0, 10, YMUL, 0, 0 },
/* 080 */   { ROOT  "218_circleslices.gif",	10, 0, 0, 10, YMUL, 0, 0 },
/* 081 */   { ROOT  "heartTunnel.gif",		10, 0, 0, 10, YMUL, 0, 0 },
// Update LASTESP32 if you add gifs
// FIXME/TODO why all those empty slots? Dual 64/128 sized gifs?
/* 082 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 083 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 084 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 085 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 086 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 087 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 088 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 089 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 090 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 091 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 092 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 093 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 094 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 095 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 096 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 097 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 098 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 099 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 100 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 101 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 102 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 103 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 104 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 105 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 106 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 107 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 108 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 109 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 110 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 111 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 112 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 113 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 114 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 115 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 116 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 117 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 118 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },
/* 119 */   { NULL, 0, 0 , 0, 0 , 0, 0 , 0  },   // If you extend this, please change LASTESP32IDX
/* 120 */   { ROOT  "abstract_colorful.gif",		10, 0, 0, 10, 10, 0, 0 }, // 240
/* 121 */   { ROOT  "Aki5PC6_Running.gif",		10, 0, 0, 10, 10, 0, 0 },
/* 122 */   { ROOT  "dancing_lady.gif",			10,-32,0, 15, 15, 0, 0 },
/* 123 */   { ROOT  "GirlSexyAnimateddance.gif",	10,-32,0, 15, 15, 0, 0 },
/* 124 */   { ROOT  "z_13xS_green_aurora.gif",		10, 0, 0, 10, 10, 0, 0 },
/* 125 */   { ROOT  "z_19Ri_multi_aurora.gif",		10, 0, 0, 10, 10, 0, 0 },
/* 126 */   { ROOT  "z_19Ro_city_aurora.gif",		10, 0, 0, 10, 10, 0, 0 },
/* 127 */   { ROOT  "z_1AYl_DJ.gif",			10, 0, 0,  8, 10, 0, 0 },
/* 128 */   { ROOT  "z_1Fvr_color_string_spirals.gif",	10,-20,0,  9, 10, 0, 0 },
/* 129 */   { ROOT  "z_1KO9_orange_shapes_spinout.gif",	10,-8, 0, 10, 10, 0, 0 },
/* 130 */   { ROOT  "z_1zfD_3rdeye_spin.gif",		10,-32,0, 10, 10, 0, 0 },
/* 131 */   { ROOT  "z_24RD_8_fish_spirals.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 132 */   { ROOT  "z_2Htr_caniche.gif",		10, 0, 0,  7, 10, 0, 0 },
/* 133 */   { ROOT  "z_2mue_yingyang.gif",		10, 0,-52,10, 15, 0, 0 },
/* 134 */   { ROOT  "z_2QeW_color_stars_flash.gif",	10, 0, 0,  7, 10, 0, 0 },
/* 135 */   { ROOT  "z_2unv_dancing_pink_back.gif",	10,10, 0, 12, 10, 0, 0 },
/* 136 */   { ROOT  "z_2vCo_triangle_merge.gif",	10, 0, 0,  7, 10, 0, 0 },
/* 137 */   { ROOT  "z_2zFo_green_hal9000.gif",		10,-32,0, 10, 10, 0, 0 },
/* 138 */   { ROOT  "z_37Ec_bird_dance.gif",		10, 0, 0,  8, 10, 0, 0 },
/* 139 */   { ROOT  "z_3bUjj_concentric_lights.gif",	10,-32,0, 10, 10, 0, 0 },
/* 140 */   { ROOT  "z_3Mel_spiral_pentagon_dance.gif",	10,-32,0, 10, 10, 0, 0 },
/* 141 */   { ROOT  "z_3Qqj_double_stargate.gif",	10,-20,-16,9, 12, 0, 0 },
/* 142 */   { ROOT  "z_3Wfu_RGB_smirout.gif",		10,-32,0, 10, 10, 0, 0 },
/* 143 */   { ROOT  "z_WSK_inca_spiralin.gif",		10,-32,0, 10, 10, 0, 0 },
/* 144 */   { ROOT  "z_3zO_pacman.gif",			40,-12,0,  8, 10, 0, 0 },
/* 145 */   { ROOT  "z_47Vg_purple_hair_spiralout.gif",	10,-32,0, 10, 10, 0, 0 },
/* 146 */   { ROOT  "z_4P4a_flip_triangles.gif",	10,-20,0,  8, 10, 0, 0 },
/* 147 */   { ROOT  "z_4RNd_rgb_color_plates.gif",	10,-24,0, 10, 10, 0, 0 },
/* 148 */   { ROOT  "z_4RNj_red_round_unfold.gif",	10,-12,0,  8, 10, 0, 0 },
/* 149 */   { ROOT  "z_4RNm_triangrect_shapes_out.gif",	10,-32,0, 10, 10, 0, 0 },
/* 150 */   { ROOT  "z_5x_light_tunnel.gif",		10, 0, 0,  7, 10, 0, 0 },
/* 151 */   { ROOT  "z_6nr_heart_rotate.gif",		10, 0, 0,  6, 10, 0, 0 },
/* 152 */   { ROOT  "z_6PLP_colorflowers_spiralout.gif",10,-32,0, 10, 10, 0, 0 },
/* 153 */   { ROOT  "z_72f8_green_mobius_rotate.gif",	10, 0, 0,  8, 10, 0, 0 },
/* 154 */   { ROOT  "z_72fP_cauliflower.gif",		10,-32,0, 10, 10, 0, 0 },
/* 155 */   { ROOT  "z_72gi_triple_3D_smiley.gif",	10,-8, 0,  7, 10, 0, 0 },
/* 156 */   { ROOT  "z_73O8_lightman_running.gif",	10, 0, 0,  7, 10, 0, 0 },
/* 157 */   { ROOT  "z_75ks_green_zoomout_lasers.gif",	10, 0, 0,  7, 10, 0, 0 },
/* 158 */   { ROOT  "z_75yI_BW_spiral_out.gif",		10,-32,0, 10, 10, 0, 0 },
/* 159 */   { ROOT  "z_76dA_starship_shooting.gif",	10,-32,0, 10, 10, 0, 0 },
/* 160 */   { ROOT  "z_78jz_blue_smoke_out.gif",	10,-32,0, 10, 10, 0, 0 },
/* 161 */   { ROOT  "z_ZIb4_red_jacket_dancer.gif",	10,-16,0, 10, 10, 0, 0 },
/* 162 */   { ROOT  "z_7gRx_white_grey_smoke.gif",	10,-32,0, 10, 10, 0, 0 },
/* 163 */   { ROOT  "z_7Gtw_flowers_spinout.gif",	10,-24,0, 10, 10, 0, 0 },
/* 164 */   { ROOT  "z_7IgI_colors_pulsing_in_out.gif", 10,-32,0, 10, 10, 0, 0 },
/* 165 */   { ROOT  "z_7IGR_red_smoke_spiral_in.gif",	10, 0, 0,  7, 10, 0, 0 },
/* 166 */   { ROOT  "z_7MS3_grey_cubes_tunnel.gif",	10,-32,0, 10, 10, 0, 0 },
/* 167 */   { ROOT  "z_7OEb_blue_amber_juggler.gif",	10,-32,0, 10, 10, 0, 0 },
/* 168 */   { ROOT  "z_7rq5_flying_through_pipes.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 169 */   { ROOT  "z_7SHB_blue_robot_heart.gif",	10,-12,0,  8, 10, 0, 0 },
/* 170 */   { ROOT  "z_7sXr_3D_Mobius_loop.gif",	10, 0, 0,  7, 10, 0, 0 },
/* 171 */   { ROOT  "z_7U4_endless_corridor.gif",	10, 0, 0,  7, 10, 0, 0 },
/* 172 */   { ROOT  "z_7xyP_BW_zoomout_gears.gif",	10,-32,0, 10, 10, 0, 0 },
/* 173 */   { ROOT  "z_7ZNJ_RGB_toroid.gif",		10,-12,0,  8, 10, 0, 0 },
/* 174 */   { ROOT  "z_8vFu_mushroom_spots.gif",	10,-8, 0, 10, 10, 0, 0 },
/* 175 */   { ROOT  "z_ZJtC_you_rock.gif",		10, 0, 0, 10, 10, 0, 0 },
/* 176 */   { ROOT  "z_9Cre_morphing_3D_shape.gif",	10,-24,0,  8, 10, 0, 0 },
/* 177 */   { ROOT  "z_9vQE_flower_petals.gif",		10,-32,0, 10, 10, 0, 0 },
/* 178 */   { ROOT  "z_9xyv_eatme.gif",			10, 0, 0, 10, 10, 0, 0 },
/* 179 */   { ROOT  "z_A8u8_sparkling_spiralin.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 180 */   { ROOT  "z_Ab6r_spingout_RGB.gif",		10,-32,0, 10, 10, 0, 0 },
/* 181 */   { ROOT  "z_Abml_green_cube_mobius.gif",	10,-32,0, 10, 10, 0, 0 },
/* 182 */   { ROOT  "z_Ajyj_3D_green_wheel_ridge.gif",	10,-32,0, 10, 10, 0, 0 },
/* 183 */   { ROOT  "z_AOkf_colorspiral_zoomout.gif",	10,-32,0, 10, 10, 0, 0 },
/* 184 */   { ROOT  "z_B0Te_spinning_dancer.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 185 */   { ROOT  "z_B87j_color_projectors.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 186 */   { ROOT  "z_ZLnU_sailormoon_highdance.gif",	10, 0,-12,10, 10, 0, 0 },
/* 187 */   { ROOT  "z_bh8_smiling_dancing_girl.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 188 */   { ROOT  "z_CDno_coiling_fern.gif",		10,-32,0, 10, 10, 0, 0 },
/* 189 */   { ROOT  "z_Cf03_yellow_lighthouse.gif",	10,-20,0, 10, 10, 0, 0 },
/* 190 */   { ROOT  "z_CuQ9_color_pyramids.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 191 */   { ROOT  "z_DemL_tunnel_spark_dancer.gif",	10,-12,0,  8, 10, 0, 0 },
/* 192 */   { ROOT  "cube_sphere_pill.gif",		10, 0, 0, 10, 10, 0, 0 },
/* 193 */   { ROOT  "z_fxac_hyperspace.gif",		10,-32,0, 10, 10, 0, 0 },
/* 194 */   { ROOT  "z_fxcA_conifer_zoom_in.gif",	10,-32,0, 10, 10, 0, 0 },
/* 195 */   { ROOT  "z_fxcE_3D_hypercube_RGB.gif",	10,-24,0,  9, 10, 0, 0 },
/* 196 */   { ROOT  "z_fxmf_grapefuit_zoomin.gif",	10,-32,0, 10, 10, 0, 0 },
/* 197 */   { ROOT  "z_fxVE_pink_flaming_circle.gif",	10,-4, 0,  7, 10, 0, 0 },
/* 198 */   { ROOT  "z_fxYU_center_moving_spiral.gif",	10,-32,0, 10, 10, 0, 0 },
/* 199 */   { ROOT  "z_fyE2_hypnotoad.gif",		10,-32,0, 10, 10, 0, 0 },
/* 200 */   { ROOT  "z_fyNK_pizza_zoomin.gif",		10,-32,0, 10, 10, 0, 0 },
/* 201 */   { ROOT  "z_fypc_RGB_spiralin.gif",		10,-32,0, 10, 10, 0, 0 },
/* 202 */   { ROOT  "z_fype_bluebee_zoomin.gif",	10,-32,0, 10, 10, 0, 0 },
/* 203 */   { ROOT  "z_FZl2_green_neutron_star.gif",	10,-32,0, 10, 10, 0, 0 },
/* 204 */   { ROOT  "z_g09P_clock_in.gif",		10,-32,0, 10, 10, 0, 0 },
/* 205 */   { ROOT  "z_g0Af_piano_zoomin.gif",		10,-32,0, 10, 10, 0, 0 },
/* 206 */   { ROOT  "z_g0bg_puzzle_spiralout.gif",	10,-32,0, 10, 10, 0, 0 },
/* 207 */   { ROOT  "z_g0HL_shiny_snail_shell.gif",	10,-32,0, 10, 10, 0, 0 },
/* 208 */   { ROOT  "z_g0RQ_hypercube.gif",		10,-32,0, 10, 10, 0, 0 },
/* 209 */   { ROOT  "z_g1Jh_color_dots_spiralin.gif",	10,-32,0, 10, 10, 0, 0 },
/* 210 */   { ROOT  "z_g1mN_3D_fractal_roll.gif",	10,-32,0, 10, 10, 0, 0 },
/* 211 */   { ROOT  "z_g3HP_Kaleidoscope_spiral.gif",	10,-32,0, 10, 10, 0, 0 },
/* 212 */   { ROOT  "z_IAkQ_acid_cat.gif",		10,-4, 0,  9, 10, 0, 0 },
/* 213 */   { ROOT  "z_IrES_purple_geometrical.gif",	10,-32,0, 10, 10, 0, 0 },
/* 214 */   { ROOT  "z_K5bj_fly_buildings.gif",		10,-32,0, 10, 10, 0, 0 },
/* 215 */   { ROOT  "z_K5bn_pulsing_color_rects.gif",	10,-32,0, 10, 10, 0, 0 },
/* 216 */   { ROOT  "z_KTLf_white_geometric_out.gif",	10,-32,0, 10, 10, 0, 0 },
/* 217 */   { ROOT  "z_MDdU_color_marble.gif",		10, 0,32, 10, 10, 0, 0 },
/* 218 */   { ROOT  "z_MDkc_passionfruit_zoomout.gif",	10,-32,0, 10, 10, 0, 0 },
/* 219 */   { ROOT  "z_Mdml_I_am_drugs.gif",		10, 0, 0, 10, 10, 0, 0 },
/* 220 */   { ROOT  "z_Nfhn_smileys_spinout.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 221 */   { ROOT  "z_NTHQ_flyin_cavern.gif",		10,-32,0, 10, 10, 0, 0 },
/* 222 */   { ROOT  "z_Z6W2_mario_mushroom_dance.gif",	10,-4, 0,  9, 10, 0, 0 },
/* 223 */   { ROOT  "z_NUYV_baby_pig_fall.gif",		10, 0, 0, 10, 10, 0, 0 },
/* 224 */   { ROOT  "z_O7TJ_color_shapes_out.gif",	10, 0, 0,  7, 10, 0, 0 },
/* 225 */   { ROOT  "z_OBYz_blue_cubes_flyin.gif",	10,-32,0, 10, 10, 0, 0 },
/* 226 */   { ROOT  "z_OwRt_triangles_RGB_out.gif",	10,-32,0, 10, 10, 0, 0 },
/* 227 */   { ROOT  "z_Oz2e_rubiks_cube.gif",		10,-16,0,  9, 10, 0, 0 },
/* 228 */   { ROOT  "z_P8P_fractal2_zoom.gif",		10, 0,15, 10, 10, 0, 0 },
/* 229 */   { ROOT  "z_PAM_color_sticks.gif",		10,-32,0, 10, 10, 0, 0 },
/* 230 */   { ROOT  "z_PVyt_mushroom_walk.gif",		10,-4, 0,  7, 10, 0, 0 },
/* 231 */   { ROOT  "z_PYZK_BW_bubbles.gif",		10,-32,0, 10, 10, 0, 0 },
/* 232 */   { ROOT  "z_T2wm_flying_grass.gif",		10,-32,0, 10, 10, 0, 0 },
/* 233 */   { ROOT  "z_tIH_blue_gecko_dance.gif",	10,-12,0,  9, 10, 0, 0 },
/* 234 */   { ROOT  "z_TlCL_dancing_flames.gif",	10,-32,0, 10, 10, 0, 0 },
/* 235 */   { ROOT  "z_VCq8_skeleton.gif",		10, 0, 0, 10, 10, 0, 0 },
/* 236 */   { ROOT  "z_VRfm_fly_purple_gates.gif",	10,-32,0, 10, 10, 0, 0 },
/* 237 */   { ROOT  "z_WGkW_bluelady_smoke.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 238 */   { ROOT  "z_WMDv_sailor_moon.gif",		10,-20,0,  9, 10, 0, 0 },
/* 239 */   { ROOT  "z_2zGr_sailor_moon2.gif",		10, 0, 0,  8, 10, 0, 0 },
/* 240 */   { ROOT  "z_WUUT_eye.gif",			10,-32,0, 10, 10, 0, 0 },
/* 241 */   { ROOT  "z_XiPu_blue_shark_dance.gif",	10,-32,0, 10, 10, 0, 0 },
/* 242 */   { ROOT  "z_XqyP_blue_dancer.gif",		10,-32,0, 10, 10, 0, 0 },
/* 243 */   { ROOT  "z_XwIB_snoopdog_dance.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 244 */   { ROOT  "z_Ysrm_walking_dead.gif",		10, 0, 0,  7, 10, 0, 0 },
/* 245 */   { ROOT  "z_Yv30_street_fighter.gif",	10, 0, 0, 10, 10, 0, 0 },
/* 246 */   { ROOT  "Dreamstate1.gif",			10, 0, 0, 10, 10,182,192},
/* 247 */   { ROOT  "Dreamstate2.gif",			10, 0, 0, 10, 10, 0, 0  },
/* 248 */   { ROOT  "Dreamstate3.gif",			10, 0, 0, 10, 10,128,140},
/* 249 */   { ROOT  "Dreamstate4.gif",			10, 0, 0, 10, 10,128,154},
/* 250 */   { ROOT  "100trance.gif",			10, 0, 0, 10, 10,128, 59},
/* 251 */   { ROOT  "TranceMicrophone.gif",             10, 0, 0, 10, 10,128,179},
/* 252 */   { ROOT  "TR_Trance.gif",	                10, 0, 0, 10, 10,128,148},
/* 253 */   { ROOT  "Tiesto_Trance.gif",                10, 6, 9, 10, 10,140,210 },
/* 254 */   { ROOT  "fucking_trance.gif",	        10, 0, 0, 10, 10,128,128},
/* 255 */   { ROOT  "fucking_trance2.gif",              10, 0, 0, 10, 10,128,128},
/* 256 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 257 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 258 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 259 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 260 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 261 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 262 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 263 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 264 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 265 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 266 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 267 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 268 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 269 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 270 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 271 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 272 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 273 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 274 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 275 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 276 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 277 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 278 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 279 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 280 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 281 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 282 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 283 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 284 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 285 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 286 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 287 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 288 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 289 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 290 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 291 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 292 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 293 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 294 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 295 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 296 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 297 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 298 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 299 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 300 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 301 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 302 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 303 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 304 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 305 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 306 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 307 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 308 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 309 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 310 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 311 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 312 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 313 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 314 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 315 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 316 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 317 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 318 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 319 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
    // FIF slots (320..325, demo_list 440..445)
/* 320 */   { ROOT  "F_Anna.gif"              , 10, 6,  9, 10, 10,140,210 },
/* 321 */   { ROOT  "F_Anna2.gif"             , 10, 6,  9, 10, 10,140,210 },
/* 322 */   { ROOT  "F_Anna3.gif"             , 10, 6,  9, 10, 10,140,210 },
/* 323 */   { ROOT  "F_Anna4.gif"             , 10, 6,  9, 10, 10,140,210 },
/* 324 */   { ROOT  "F_AmandaVanderHeyden.gif", 10, 6,  9, 10, 10,140,210 },
/* 325 */   { ROOT  "F_Thorgodofbass.gif"     , 10, 6,  9, 10, 10,140,210 },
/* 326 */   { ROOT  "FIF6.gif"                , 10, 6,  9, 10, 10,140,210 },
/* 327 */   { ROOT  "FIF7.gif"                , 10, 6,  9, 10, 10,140,210 },
/* 328 */   { ROOT  "FIF8.gif"                , 10, 6,  9, 10, 10,140,210 },
/* 329 */   { ROOT  "FIF9.gif"                , 10, 6,  9, 10, 10,140,210 },
/* 330 */   { ROOT  "FIF10.gif"               , 10, 6,  9, 10, 10,140,210 },
/* 331 */   { ROOT  "FIF11.gif"               , 10, 6,  9, 10, 10,140,210 },
/* 332 */   { ROOT  "FIF12.gif"               , 10, 6,  9, 10, 10,140,210 },
/* 333 */   { ROOT  "FIF13.gif"               , 10, 6,  9, 10, 10,140,210 },
/* 334 */   { ROOT  "FIF14.gif"               , 10, 6,  9, 10, 10,140,210 },
/* 335 */   { ROOT  "FIF15.gif"               , 10, 6,  9, 10, 10,140,210 },
/* 336 */   { ROOT  "FIF16.gif"               , 10, 6,  9, 10, 10,140,210 },
/* 337 */   { ROOT  "FIF17.gif"               , 10, 6,  9, 10, 10,140,210 },
/* 338 */   { ROOT  "FIF18.gif"               , 10, 6,  9, 10, 10,140,210 },
/* 339 */   { ROOT  "FIF19.gif"               , 10, 6,  9, 10, 10,140,210 },
    // 80 spare slots (340..419, demo_list 460..539)
/* 340 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 341 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 342 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 343 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 344 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 345 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 346 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 347 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 348 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 349 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 350 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 351 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 352 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 353 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 354 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 355 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 356 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 357 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 358 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 359 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 360 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 361 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 362 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 363 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 364 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 365 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 366 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 367 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 368 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 369 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 370 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 371 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 372 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 373 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 374 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 375 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 376 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 377 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 378 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 379 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 380 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 381 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 382 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 383 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 384 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 385 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 386 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 387 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 388 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 389 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 390 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 391 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 392 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 393 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 394 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 395 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 396 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 397 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 398 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 399 */   { NULL, 10, 0 , 0, 10, 10, 0, 0  },
/* 400 */   { ROOT  "DJ_00.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 401 */   { ROOT  "DJ_01.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 402 */   { ROOT  "DJ_02.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 403 */   { ROOT  "DJ_03.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 404 */   { ROOT  "DJ_04.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 405 */   { ROOT  "DJ_05.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 406 */   { ROOT  "DJ_06.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 407 */   { ROOT  "DJ_07.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 408 */   { ROOT  "DJ_08.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 409 */   { ROOT  "DJ_09.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 410 */   { ROOT  "DJ_00.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 411 */   { ROOT  "DJ_01.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 412 */   { ROOT  "DJ_02.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 413 */   { ROOT  "DJ_03.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 414 */   { ROOT  "DJ_04.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 415 */   { ROOT  "DJ_05.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 416 */   { ROOT  "DJ_06.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 417 */   { ROOT  "DJ_07.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 418 */   { ROOT  "DJ_08.gif", 10, 0 , 0, 10, 10, 0, 0  },
/* 419 */   { ROOT  "DJ_09.gif", 10, 0 , 0, 10, 10, 0, 0  },
// dupe all the lines, cut out just the GIF text, sort, and square paste back
/* 420 */   { ROOT  "DJ_4Strings.gif"         , 10, 6,  9, 10, 10,140,210 },
/* 421 */   { ROOT  "DJ_7lions.gif",	        10, 6,  9, 10, 10,140,210 },
/* 422 */   { ROOT  "DJ_Above_and_Beyond3.gif",	10, 6,  9, 10, 10,140,210 },
/* 423 */   { ROOT  "DJ_Afik_Cohen.gif",	10, 6,  9, 10, 10,140,210 },
/* 424 */   { ROOT  "DJ_Alessandra_Roncone.gif",10, 6,  9, 10, 10,140,210 },
/* 425 */   { ROOT  "DJ_Alex_MORPH.gif",	10, 6,  9, 10, 10,140,210 },
/* 426 */   { ROOT  "DJ_Allen_Watts.gif",	10, 6,  9, 10, 10,140,210 },
/* 427 */   { ROOT  "DJ_Alpha9.gif",            10, 6,  9, 10, 10,140,210 },
/* 428 */   { ROOT  "DJ_Alvin.gif",		10, 6,  9, 10, 10,140,210 },
/* 429 */   { ROOT  "DJ_AlynFila_Fadi_.gif",	10, 0,  0, 10, 10,140,210 } ,
/* 430 */   { ROOT  "DJ_AlynFila_lgrey.gif",	10, 6,  9, 10, 10,100,192 },
/* 431 */   { ROOT  "DJ_Aname.gif",             10, 6,  9, 10, 10,140,210 },
/* 432 */   { ROOT  "DJ_AndrewRayel.gif",	10, 6,  9, 10, 10,140,210 },
/* 433 */   { ROOT  "DJ_Andy_Moor.gif",		10, 6,  9, 10, 10,140,210 },
/* 434 */   { ROOT  "DJ_AvB_logo_lgrey.gif",	10, 0 , 0, 10, 10,100,192 },
/* 435 */   { ROOT  "DJ_Astrix.gif",		10, 6,  9, 10, 10,140,210 },
/* 436 */   { ROOT  "DJ_ATB.gif",		10, 6,  9, 10, 10,140,210 },
/* 437 */   { ROOT  "DJ_AvB.gif",	    	10, 6,  9, 10, 10,140,210 },
/* 438 */   { ROOT  "DJ_Ben_Gold.gif",		10, 6,  9, 10, 10,140,210 },
/* 439 */   { ROOT  "DJ_Ben_Nicky.gif",		10, 6,  9, 10, 10,140,210 },
/* 440 */   { ROOT  "DJ_Billy_Gillies.gif"    , 10, 6,  9, 10, 10,140,210 },
/* 441 */   { ROOT  "DJ_Blastoyz.gif",		10, 6,  9, 10, 10,140,210 },
/* 442 */   { ROOT  "DJ_Blur.gif",              10, 6,  9, 10, 10,140,210 },
/* 443 */   { ROOT  "DJ_BryanKearney.gif",      10, 6,  9, 10, 10,140,210 },
/* 444 */   { ROOT  "DJ_BT.gif"               , 10, 6,  9, 10, 10,140,210 },
/* 445 */   { ROOT  "DJ_Chicane.gif"          ,	10, 6,  9, 10, 10,140,210 },
/* 446 */   { ROOT  "DJ_Ciaran_McCauley.gif",	10, 6,  9, 10, 10,140,210 },
/* 447 */   { ROOT  "DJ_Cold_Blue.gif",		10, 6,  9, 10, 10,140,210 },
/* 448 */   { ROOT  "DJ_CosmicGate.gif",	10, 6,  9, 10, 10,140,210 },
/* 449 */   { ROOT  "DJ_Craig_Connelly.gif",	10, 6,  9, 10, 10,140,210 },
/* 450 */   { ROOT  "DJ_Crystal_Method.gif",	10, 6,  9, 10, 10,140,210 },
/* 451 */   { ROOT  "DJ_Dash_Berlin.gif"      , 10, 6,  9, 10, 10,140,210 },
/* 452 */   { ROOT  "DJ_Dave_Dresden.gif",	10, 6,  9, 10, 10,140,210 },
/* 453 */   { ROOT  "DJ_David_Forbes.gif"     ,	10, 6,  9, 10, 10,140,210 },
/* 454 */   { ROOT  "DJ_Daxson.gif",            10, 6,  9, 10, 10,140,210 },
/* 455 */   { ROOT  "DJ_Emma_Hewitt.gif",	10, 6,  9, 10, 10,140,210 },
/* 456 */   { ROOT  "DJ_Eric_Prydz.gif",	10, 6,  9, 10, 10,140,210 },
/* 457 */   { ROOT  "DJ_FactorB.gif",		10, 6,  9, 10, 10,140,210 },
/* 458 */   { ROOT  "DJ_FerryCorsten.gif",	10, 6,  9, 10, 10,140,210 },
/* 459 */   { ROOT  "DJ_Ferry_Tayle.gif",       10, 6,  9, 10, 10,140,210 },
/* 460 */   { ROOT  "DJ_Gareth_Emery.gif",	10, 6,  9, 10, 10,140,210 },
/* 461 */   { ROOT  "DJ_Genix.gif",		10, 0,  0, 10, 10,148,210 },
/* 462 */   { ROOT  "DJ_Giuseppe.gif",		10, 6,  9, 10, 10,140,210 },
/* 463 */   { ROOT  "DJ_Giuseppe_Logo.gif",	10, 0,  0, 10, 10,128,117 } ,
/* 464 */   { ROOT  "DJ_Haliene.gif",		10, 6,  9, 10, 10,140,210 },
/* 465 */   { ROOT  "DJ_Ilan_Bluestone.gif",	10, 6,  9, 10, 10,140,210 },
/* 466 */   { ROOT  "DJ_JES.gif",		10, 6,  9, 10, 10,140,210 },
/* 467 */   { ROOT  "DJ_JOC.gif",		10, 6,  9, 10, 10,140,210 },
/* 468 */   { ROOT  "DJ_Johan_Gielen.gif",	10, 6,  9, 10, 10,140,210 },
/* 469 */   { ROOT  "DJ_John_00_Flemming.gif",	10, 6,  9, 10, 10,140,210 },
/* 470 */   { ROOT  "DJ_Judge_Jules.gif",	10, 6,  9, 10, 10,140,210 },
/* 471 */   { ROOT  "DJ_Khromata.gif",		10, 6,  9, 10, 10,140,210 },
/* 472 */   { ROOT  "DJ_Lange.gif",             10, 6,  9, 10, 10,140,210 },
/* 473 */   { ROOT  "DJ_Liquid_Soul.gif",	10, 6,  9, 10, 10,140,210 },
/* 474 */   { ROOT  "DJ_Lostly.gif"           ,	10, 6,  9, 10, 10,140,210 },
/* 475 */   { ROOT  "DJ_Maddix.gif"           , 10, 6,  9, 10, 10,140,210 },
/* 476 */   { ROOT  "DJ_Mark_Sixma.gif",	10, 6,  9, 10, 10,140,210 },
/* 477 */   { ROOT  "DJ_Markus_Schulz.gif",     10, 6,  9, 10, 10,140,210 },
/* 478 */   { ROOT  "DJ_Marlo.gif",		10, 6,  9, 10, 10,140,210 },
/* 479 */   { ROOT  "DJ_Mauro_Picotto.gif"    ,	10, 6,  9, 10, 10,140,210 },
/* 480 */   { ROOT  "DJ_MIKE_Push.gif",		10, 6,  9, 10, 10,140,210 },
/* 481 */   { ROOT  "DJ_Miyuki.gif",		10, 6,  9, 10, 10,140,210 },
/* 482 */   { ROOT  "DJ_Monique.gif",           10, 6,  9, 10, 10,140,210 },
/* 483 */   { ROOT  "DJ_Nifra.gif",             10, 6,  9, 10, 10,140,210 },
/* 484 */   { ROOT  "DJ_Nilsix.gif",		10,-4, 10,  7, 10,128,210 },
/* 485 */   { ROOT  "DJ_Orjan_Nilsen.gif",	10, 6,  9, 10, 10,140,210 },
/* 486 */   { ROOT  "DJ_Orkidea.gif",		10, 6,  9, 10, 10,140,210 },
/* 487 */   { ROOT  "DJ_Paul_Oakenfold.gif",	10, 6,  9, 10, 10,140,210 },
/* 488 */   { ROOT  "DJ_PaulVanDyk.gif",	10, 6,  9, 10, 10,140,210 },
/* 489 */   { ROOT  "DJ_RAM.gif",               10, 6,  9, 10, 10,140,210 },
/* 490 */   { ROOT  "DJ_RDR_lgrey.gif",		10, 0,  0, 10, 10,128,128 },
/* 491 */   { ROOT  "DJ_Reality_Test.gif",	10, 6,  9, 10, 10,140,210 },
/* 492 */   { ROOT  "DJ_Richard_Durand.gif",    10, 6,  9, 10, 10,140,210 },
/* 493 */   { ROOT  "DJ_Rinaly.gif",		10, 6,  9, 10, 10,140,210 },
/* 494 */   { ROOT  "DJ_Roger_Shah.gif",	10, 6,  9, 10, 10,140,210 },
/* 495 */   { ROOT  "DJ_Roman_Messer.gif"     ,	10, 6,  9, 10, 10,140,210 },
/* 496 */   { ROOT  "DJ_Ruben.gif",		10, 0,  0, 10, 10,128,170 } ,
/* 497 */   { ROOT  "DJ_Sean_Tyas.gif",		10, 6,  9, 10, 10,140,210 },
/* 498 */   { ROOT  "DJ_Solarstone.gif",	10, 6,  9, 10, 10,140,210 },
/* 499 */   { ROOT  "DJ_Somna.gif",		10, 6,  9, 10, 10,140,210 },
/* 500 */   { ROOT  "DJ_Sony.gif",              10, 6,  9, 10, 10,140,210 },
/* 501 */   { ROOT  "DJ_Susana.gif",		10, 6,  9, 10, 10,140,210 },
/* 502 */   { ROOT  "DJ_Talla-2XLC.gif",	10, 6,  9, 10, 10,140,210 },
/* 503 */   { ROOT  "DJ_Thrillseekers.gif",	10, 6,  9, 10, 10,140,210 },
/* 504 */   { ROOT  "DJ_Tiesto.gif"           ,	10, 6,  9, 10, 10,140,210 },
/* 505 */   { ROOT  "DJ_Trancewax.gif"        ,	10, 0,  0, 10, 10,128,210 },
/* 506 */   { ROOT  "DJ_Triode.gif",	        10, 6,  9, 10, 10,140,210 },
/* 507 */   { ROOT  "DJ_Ulrich.gif",		10, 6,  9, 10, 10,140,210 },
/* 508 */   { ROOT  "DJ_Vini_Vici.gif",		10, 0 , 0, 10, 10,128,140 },
/* 509 */   { ROOT  "DJ_WhiteNo1se.gif",	10, 6,  9, 10, 10,140,210 },
/* 510 */   { ROOT  "DJ_Will_Atkinson.gif",	10, 6,  9, 10, 10,140,210 },
/* 511 */   { ROOT  "DJ_Xijaro_Anthony.gif",	10, 6,  9, 10, 10,140,210 },
/* 512 */   { ROOT  "DJ_Xijaro_n_Pitch.gif",	10, 6,  9, 10, 10,140,210 },
/* 513 */   { ROOT  "DJ_Yoji_Biomehanika.gif",	10, 0,  0, 10, 10,128,178 },
// Leave Superstrings as last (enabled in demo_map.txt so DEMO_LAST_IDX covers all DJs)
/* 514 */   { ROOT  "DJ_Superstrings.gif",      10, 6,  9, 10, 10,148,210 },
        };

    //
    #define FIRSTESP32 60
    #define LASTESP32 81
    #define LASTESP32IDX 119

    int16_t x, y;
    uint8_t repeat = 1;
    static uint16_t scrollx = 0;
    static uint16_t scrolly = 0;
    static int16_t base_offy = 0;
    extern int OFFSETX;
    extern int OFFSETY;
    extern int FACTY;
    extern int FACTX;
    const char *path;

    GIF_CNT = ARRAY_SIZE(animgif);
    // Compute GIF_CNT and exit
    if (idx == 65535) return 0;
    // Avoid crashes due to overflows
    idx = idx % GIF_CNT;
    #ifdef ESP32
        if (idx > LASTESP32IDX) {
            // when using ESP32 to control an rPi, we can get GIF indexes that do
            // not exist on ESP32. If so, convert them to a locally viewable one.
            idx = ((idx - LASTESP32IDX - 1) % (LASTESP32 - FIRSTESP32 + 1)) + FIRSTESP32;
        }
    #endif

    if (MATRIX_RESET_DEMO) {
        MATRIX_RESET_DEMO = false;
        GIFLOOPSEC =  animgif[idx].looptime;
        // ARDUINOONPC make the loop last longer
        #ifdef ARDUINOONPC
            // if we are connected to a remote device, let it change patterns for us
            if (ttyfd >= 0 && esp32_connected) GIFLOOPSEC = 1000;
        #else
            GIFLOOPSEC *= 2;
        #endif
        OFFSETX = animgif[idx].offx;
        OFFSETY = animgif[idx].offy;
        base_offy = OFFSETY;
        FACTX =   animgif[idx].factx;
        FACTY =   animgif[idx].facty;
        scrollx = animgif[idx].scrollx;
        scrolly = animgif[idx].scrolly;
        path = animgif[idx].path;
        if (path == NULL) {
            // On some rPi GIFS, the ESP32 mapping (which just does blind display
            // since the ESP32 is only used as a remote for rPi), will get an empty
            // gif. This is expected, not an error, and we don't need to warn the
            // console.
            if (! RpiRemote) {
                Serial.print(">>>> ERROR: NO GIF for index ");
                Serial.print(idx);
                Serial.println(". Putting default one... <<<<");
                web_add_error("NULL GIF path for animgif[%u] (demo %u)", idx, MATRIX_DEMO);
            }
            path = animgif[1].path;
        }
        matrix->clear();

        if (mh == 128 && !scrollx && !scrolly) {
            // Shrink 128x192 animated GIFs by 1.5 in the Y axis and offset slightly to center
            FACTY = (FACTY * 2 + 1) / 3;
            OFFSETY = (OFFSETY * 2) / 3 - 2;
            base_offy = OFFSETY;
        } else if (mh == 128 && scrolly >= 170) {
            // Shrink tall 128x192 pictures by 1.5 in Y (192 * 7 / 10 = 134 px tall) to fit 128x128
            // and limit Y scroll to 3 px (panOrBounce requires sizeY - mh > 2)
            FACTY = (FACTY * 2 + 1) / 3;
            base_offy = -1; // with y in [-3..0], OFFSETY pans [-4..-1], centering 134px on 128px
            OFFSETY = base_offy;
            scrolly = mh + 3;
        }

        // initialize x/y by sending the reset flag
        panOrBounce(&x, &y, scrollx, scrolly, true);
        // exit if the gif animation couldn't get setup.
        if (sav_newgif(path)) {
            web_add_error("GIF not found: %s (demo %u)", path, MATRIX_DEMO);
            MATRIX_LOOP = 1; // avoid repeating open-error 999 times when esp32_connected
            return 0;
        }
    }

    if (SCROLL_IMAGE) {
        if (scrollx || scrolly) {
            // Get back an x and y to use for offset display
            panOrBounce(&x, &y, scrollx, scrolly);
            OFFSETX = animgif[idx].offx + x;
            OFFSETY = base_offy + y;
            matrix->clear();
            //Serial.print(x);
            //Serial.print(" ");
            //Serial.println(y);
        }
    } else if (scrollx || scrolly) {
        OFFSETX = 0;
        OFFSETY = (mh == 128 && animgif[idx].scrolly >= 170) ? -2 : 0;
    }
    // sav_loop may or may not run show() depending on whether
    // it's time to decode the next frame. If it did not, wait here to
    // add the matrix_show() delay that is expected by the caller
    // Not needed anymore, loop() handles calling frequency
    //bool savl = sav_loop();
    //if (savl) { delay(MX_UPD_TIME); };

    sav_loop();

    EVERY_N_SECONDS(1) {
        Serial.print(GIFLOOPSEC); Serial.print(" ");
        if (!GIFLOOPSEC--) { Serial.println(); return 0; };
    }
    return repeat;
}

uint8_t scrollBigtext(uint32_t unused) {
    // 64x96 pixels, chars are 5(6)x7, 10.6 chars across, 13.7 lines of displays
    static uint16_t state = 0;
    static uint8_t resetcnt = 1;
    uint16_t loopcnt = 700;
    int16_t x, y;

    unused = unused;

    static const char* text[] = {
	"if (reset) {",
	"  xf = max(0, (mw-sizeX)/2) << 4;",
	"  yf = max(0, (mh-sizeY)/2) << 4;",
	"  xfc = 6; yfc = 3; xfdir = -1; yfdir = -1; }",
	"bool changeDir = false;",
	"// Get actual x/y by dividing by 16.",
	"*x = xf >> 4; *y = yf >> 4;",
	"// Only pan if the display size is smaller than the pixmap",
	"// but not if the difference is too small or it'll look bad.",
	"if (sizeX-mw>2) { xf += xfc*xfdir;",
	"  if (xf >= 0)                 { xfdir = -1; changeDir = true ; };",
	"  // we don't go negative past right corner, go back positive",
	"  if (xf <= ((mw-sizeX) << 4)) { xfdir = 1;  changeDir = true ; }; }",
	"if (sizeY-mh>2) { yf += yfc*yfdir;",
	"  // we shouldn't display past left corner, reverse direction.",
	"  if (yf >= 0)                 { yfdir = -1; changeDir = true ; };",
	"  if (yf <= ((mh-sizeY) << 4)) { yfdir = 1;  changeDir = true ; }; }",
	"  // only bounce a pixmap if it's smaller than the display size",
	"if (mw>sizeX) { xf += xfc*xfdir;",
	"  // Deal with bouncing off the 'walls'",
	"  if (xf >= (mw-sizeX) << 4) { xfdir = -1; changeDir = true ; };",
	"  if (xf <= 0)           { xfdir =  1; changeDir = true ; }; }",
	"if (mh>sizeY) { yf += yfc*yfdir;",
	"  if (yf >= (mh-sizeY) << 4) { yfdir = -1; changeDir = true ; };",
	"  if (yf <= 0)           { yfdir =  1; changeDir = true ; }; }",
	"if (changeDir) {",
	"  // Add -1, 0 or 1 but bind result to 1 to 1.",
	"  // Let's take 3 is a minimum speed, otherwise it's too slow.",
	"  xfc = constrain(xfc + random(-1, 2), 3, 16);",
	"  yfc = constrain(yfc + random(-1, 2), 3, 16); }",
    };
    const uint8_t textlines = ARRAY_SIZE(text);
    static uint32_t textcolor[textlines];

    if (MATRIX_RESET_DEMO) {
	state = 0;
	MATRIX_RESET_DEMO = false;
	panOrBounce(&x, &y, 54*6, ARRAY_SIZE(text)*7, true);
	for (uint8_t i=0; i<=textlines-1; i++) {
	    textcolor[i] = random8(96) * 65536 + (127 + random8(128)) * 256 + random8(96);
	    //Serial.print("Setup color mapping: ");
	    //Serial.println(textcolor[i], HEX);
	}
    }
    matrix->setTextSize(1);
    // default font is 5x7, but you really need 6x8 for spacing
    matrix->setFont(NULL);

    state++;
    panOrBounce(&x, &y, 54*6, ARRAY_SIZE(text)*7);

    matrix->clear();
    for (uint8_t i=0; i<=textlines-1; i++) {
	matrix->setPassThruColor(textcolor[i]);
	matrix->setCursor(x, y+8*i);
	matrix->print(text[i]);
    }
    matrix->setPassThruColor();
    matrix_show();

    if (state > loopcnt) {
	MATRIX_RESET_DEMO = true;
	return 0;
    }
    return resetcnt;
}


// this is doing it the hard way, and only for my matrix.
// instead, use XY() I added in NeoMatrix
#if 0
uint16_t pos2matrix(uint16_t pos) {
    #define panelwidth 8
    #define panelnum 3
    #define ledwidth (panelwidth * panelnum)
    #define panelheight 32

    uint16_t newpos;
    // gives 0 1 or 2 for panel 0 1 or 2
    uint16_t panel = (pos % ledwidth)/panelwidth;
    // 0 256 or 512
    uint16_t paneloffset = panel * panelwidth * panelheight;
    // 23 => line 0 panel 2, 39, line 1 panel 1
    uint16_t line = pos/ledwidth;
    // 0-23 - [0-2]*8 gives 0 to 7 for each panel
    uint16_t lineoffset = (pos % ledwidth) - panel*panelwidth;

    return paneloffset + line*panelwidth + lineoffset;
}
#endif

// Make use of my new XY API in Neomatrix
uint16_t pos2matrix(uint16_t pos) {
    return matrix->XY(pos % mw, pos / mw);
}

uint8_t demoreel100(uint32_t demo) {
    #define demoreeldelay 1

    static uint16_t state;
    static uint8_t gHue = 0;
    uint8_t repeat = 2;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	matrix->clear();
	state = 0;
    }

    static uint16_t delayframe = demoreeldelay;
    if (--delayframe) {
        // reset how long a frame is shown before we switch to the next one
        //Serial.print("delayed frame ");
        //Serial.println(delayframe);
        //delay(MX_UPD_TIME) // not needed anymore, handled by loop event
        return repeat;
    }
    delayframe = demoreeldelay;
    state++;
    gHue++;

    if (state < 2000)
    {
	if (demo == 1) {
	    // random colored speckles that blink in and fade smoothly
	    fadeToBlackBy( matrixleds, NUMMATRIX, (mh>64 ? 3 : 10));
	    int pos = random16(NUMMATRIX);
	    matrixleds[pos] += CHSV( gHue + random8(64), 200, 255);
	}
	if (demo == 2) {
	    // a colored dot sweeping back and forth, with fading trails
	    fadeToBlackBy( matrixleds, NUMMATRIX, mh>64 ? 5 : 20);
	    int pos = beatsin16( 13, 0, NUMMATRIX-1 );
	    matrixleds[pos2matrix(pos)] += CHSV( gHue, 255, 192);
	}
	if (demo == 3) {
	    // eight colored dots, weaving in and out of sync with each other
	    fadeToBlackBy( matrixleds, NUMMATRIX, mh>64 ? 5 : 20);
	    int8_t dothue = 0;
	    for( int i = 0; i < 8; i++) {
		int pos = beatsin16( i+7, 0, NUMMATRIX-1 );
	      matrixleds[pos2matrix(pos)] |= CHSV(dothue, 200, 255);
	      dothue += 32;
	    }
	}
    } else {
	MATRIX_RESET_DEMO = true;
	return 0;
    }

    matrix_show();
    return repeat;
}


uint8_t call_twinklefox(uint32_t unused)
{
    static uint16_t state;

    unused = unused;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	state = 0;
    }

    twinkle_loop();
    if (state++ < 1000) return 2;
    MATRIX_RESET_DEMO = true;
    return 0;
}

uint8_t call_pride(uint32_t unused)
{
    static uint16_t state;

    unused = unused;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	state = 0;
    }

    pride();
    matrix_show();
    if (state++ < 1000) return 1;
    MATRIX_RESET_DEMO = true;
    return 0;
}

uint8_t call_fireworks(uint32_t unused) {
    static uint16_t state;

    unused = unused;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	matrix->clear();
	state = 0;
    }

    fireworks();
    matrix_show();
    if (state++ < 500) return 1;
    MATRIX_RESET_DEMO = true;
    return 0;
}

uint8_t call_fire(uint32_t unused) {
    static uint16_t state;

    unused = unused;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	matrix->clear();
	state = 0;
    }

    // rotate palette
    sublime_loop();
    fire();
    matrix_show();
    if (state++ < 1500) return 1;
    MATRIX_RESET_DEMO = true;
    return 0;
}

uint8_t call_rain(uint32_t which) {
    #define raindelay 2
    static uint16_t state;
    static uint16_t delayframe = raindelay;

    if (MATRIX_RESET_DEMO) {
	sublime_reset();
	MATRIX_RESET_DEMO = false;
	state = 0;
    }

    if (--delayframe) {
	// reset how long a frame is shown before we switch to the next one
	//Serial.print("delayed frame ");
	//Serial.println(delayframe);
	//delay(MX_UPD_TIME) // not needed anymore, handled by loop event
	return 1;
    }
    delayframe = raindelay;

    if (which == 1) theMatrix();
    if (which == 2) coloredRain();
    if (which == 3) stormyRain();
    matrix_show();
    if (state++ < 500) return 2;
    MATRIX_RESET_DEMO = true;
    return 0;
}

uint8_t call_pacman(uint32_t unused) {
    uint8_t loopcnt = 3;
    #define pacmandelay 5
    const uint16_t pdelay = (mw == 350 && mh == 12) ? 1 : pacmandelay;
    static uint16_t delayframe = pacmandelay;

    unused = unused;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	delayframe = pdelay;
	pacman_setup(loopcnt);
    }

    if (--delayframe) {
	// reset how long a frame is shown before we switch to the next one
	//Serial.print("delayed frame ");
	//Serial.println(delayframe);
	//delay(MX_UPD_TIME) // not needed anymore, handled by loop event
	return 1;
    }
    delayframe = pdelay;

    if (pacman_loop()) return 1;
    MATRIX_RESET_DEMO = true;
    return 0;
}

// Adapted from	LEDText/examples/TextExample3 by Aaron Liddiment
// bright and annoying, I took it down to just a very quick show.
uint8_t plasma(uint32_t unused) {
    #define PLASMA_X_FACTOR  24
    #define PLASMA_Y_FACTOR  24
    static uint16_t PlasmaTime, PlasmaShift;
    uint16_t OldPlasmaTime;

    unused = unused;

    static uint16_t state;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	state = 0;
    }

    PlasmaShift = (random8(0, 5) * 32) + 64;
    int16_t r, h;
    int x, y;

    for (x=0; x<MATRIX_WIDTH; x++)
    {
	for (y=0; y<MATRIX_HEIGHT; y++)
	{
	    r = sin16(PlasmaTime) / 256;
	    h = sin16(x * r * PLASMA_X_FACTOR + PlasmaTime) + cos16(y * (-r) * PLASMA_Y_FACTOR + PlasmaTime) + sin16(y * x * (cos16(-PlasmaTime) / 256) / 2);
	    // drawPixel does not accept CHSV, so we get a fastLED offset and write to it directly
	    matrixleds[matrix->XY(x, y)] = CHSV((h / 256) + 128, 255, 255);
	}
    }

    OldPlasmaTime = PlasmaTime;
    PlasmaTime += PlasmaShift;
    if (OldPlasmaTime > PlasmaTime) PlasmaShift = (random8(0, 5) * 32) + 64;

    matrix_show();
    if (state++ < 200) return 1;
    MATRIX_RESET_DEMO = true;
    return 0;
}

uint8_t tmed(uint32_t demo) {
    // 0 to 12
    // add new demos at the end or the number selections will be off
    // make sure 77 runs long enough
    const uint16_t tmed_mapping[][3] = {
	{   4, 2, 200 },  // 00 concentric colors and shapes
	{  10, 5, 300 },  //    5 color windows-like pattern with circles in and out
	{  11, 5, 300 },  //    color worm patterns going out with circles zomming out
	{  25, 3, 500 },  //    5 circles turning together, run a bit longer
	{  52, 5, 300 },  //    rectangles/squares/triangles zooming out
	{  60, 6, 200 },  // 05 opposite concentric colors and shapes (52 reversed)
	{  62, 6, 200 },  //    double color starfield with shapes in/out
	{  67, 5, 900 },  //    two colors swirling bigger, creating hypno pattern
	{  70, 6, 200 },  //    4 fat spinning comets with shapes growing from middle sometimes
	{  77, 5, 300 },  //    streaming lines of colored pixels with shape zooming in or out
	{  80, 5, 200 },  // 10 rotating triangles of color
	{ 104, 6, 200 },  //    circles mixing in the middle
	{ 105, 2, 400 },  //    hypno
	{  14, 3, 200 },  //    
	{  23, 3, 200 },  //    

    };
//	{  29, 5, 300 },  // XX swirly RGB colored dots meant to go to music
//	{  34, 5, 300 },  // XX single colored lines that extend from center, meant for music
//	{  73, 3, 2000 }, // XX circle inside fed by outside attracted color dots
//	{ 110, 5, 300 },  // XX bubbles going up or right

    uint8_t dfinit = tmed_mapping[demo][1];
    uint16_t loops = tmed_mapping[demo][2];
    static uint8_t delayframe = dfinit;
    demo = tmed_mapping[demo][0];

    if (MATRIX_RESET_DEMO) {
	Serial.print("Starting ME Table Demo #");
	Serial.println(demo);
	MATRIX_RESET_DEMO = false;
	delayframe = dfinit;
	td_init();

	switch (demo) {
	case 10:
	    driftx = MIDLX;//pin the animation to the center
	    drifty = MIDLY;
	    break;
	case 11:
	case 25:
	    adjunct = 0;
	    break;
	case 52:
	    bfade = 3;
	    break;
	// Remove delay on pattern only based on ringer/bkringer
	case 60:
	  ringdelay = 0;
	  bringdelay = 0;
	  break;
	case 110:
	    // this kills the trail but also makes the colors too dark
	    // not true in the original demo.
	    // bfade = 10;
	    break;
	}
	matrix->clear();
    }

    if (--delayframe) {
	//delay(MX_UPD_TIME) // not needed anymore, handled by loop event
	return 2;
    }
    delayframe = dfinit;

    switch (demo) {
    case 4:
      Roundhole();
      if (flip3)
	bkstarer();
      else
	bkringer();
      // boxer();
      adjuster();
      break;

    case 10:
	corner();
	bkringer();
	ringer();
	break;
    case 11:
	whitewarp();
	ringer();
	break;
    case 25:
	spire();
	if (flip3) adjuster();
	break;
    case 52:
	rmagictime();
	bkboxer();
	starer();
	if (flip && !flip2) adjuster();
	break;
    case 60:
      if (flip3)
	bkringer();
      else
	bkboxer();
      if (flip2)
	ringer();
      else
	starer();
      break;
    case 62:
      // MM FLAGS
      flip3 = 1; // I don't like confetti2
      if (flip)
	boxer();
      else
	ringer();
      if (flip2)
	bkstarer();
      else
	bkboxer();
      if (flip3)
	warp();
      else {
	confetti2();
	adjuster();
      }
      break;
    case 67:
	// MM FLAGS
	flip = 0; // force whitewarp
	//flip2 controls white or color
	flip3 = 0; // force whitewarp

	hypnoduck2();
	break;
    case 70:
	// MM FLAGS
	if (!flip2) flip3 = 1;

	if (flip2) boxer(); // outward going box
	else if (flip3) bkringer(); // back collapsing circles
	spin2();
	if (!flip && flip2 && !flip3) adjuster();
	break;
    case 73: // unused, circle that gets fed by outside streams
	homer2();
	break;
    case 77:
	if (flip2) bkstarer(); else bkringer();
	whitewarp();
	break;
    case 80:
	starz();
	break;
    case 104:
	circlearc();
	break;
    case 105:
	hypnoduck4();
	break;
    case 110:
	//if (flip3) solid2();
	bubbles();
	break;

    // New TME
    case 14:
      spire2();
      if (flop[0] && flop[1])
        adjustme();
      break;

    case 23:
      triforce();
      if (flop[6] && (flop[1] || !flop[2])) adjustme();
      break;
    }

    td_loop();
    matrix_show();
    if (counter < loops) return 2;
    MATRIX_RESET_DEMO = true;
    return 0;
}

uint8_t pixelblaze(uint32_t demo) {
    // Tried and removed (do not re-add):
    // - _Blinky Eyes 2D (was slot 402): did not look good on 350x12
    // - _distance function kaleidoscope 2 (was slot 412): came out mostly dark
    // - sparkfire (was slot 415): did not work well and output too much white (excessive NeoPixel power draw)
    // - firework rocket sparks (was slot 402): did not work well on 350x12
    // - static random colors (was slot 412): did not work well on 350x12
    // - _All Lasers Fire 2D (was slot 391): did not work well on 350x12
    // - midpoint displacement noise (was slot 390): did not work well on 350x12
    // - spotlights / rotation 3D (was slot 389): did not work well on 350x12
    static uint32_t pb_last_ms = 0;
    static uint32_t pb_elapsed_ms = 0;

    if (MATRIX_RESET_DEMO) {
        Serial.print("Starting Pixelblaze Demo #");
        Serial.println(demo);
        MATRIX_RESET_DEMO = false;
        pb_elapsed_ms = 0;
        pb_last_ms = millis();
        pb_reset(demo);
    }

    uint32_t now = millis();
    uint32_t dt = now - pb_last_ms;
    pb_last_ms = now;
    if (dt == 0) dt = 1;
    if (dt > 100) dt = 100;
    pb_elapsed_ms += dt;

    pb_render(demo, (float)dt);
    matrix_show();
    if (pb_elapsed_ms < 15000) return 1;
    MATRIX_RESET_DEMO = true;
    return 0;
}

uint8_t gem_demo(uint32_t demo) {
    static uint32_t gd_last_ms = 0;
    static uint32_t gd_elapsed_ms = 0;

    if (MATRIX_RESET_DEMO) {
        Serial.print("Starting Gem Demo #");
        Serial.println(demo);
        MATRIX_RESET_DEMO = false;
        gd_elapsed_ms = 0;
        gd_last_ms = millis();
        gd_reset(demo);
    }

    uint32_t now = millis();
    uint32_t dt = now - gd_last_ms;
    gd_last_ms = now;
    if (dt == 0) dt = 1;
    if (dt > 100) dt = 100;
    gd_elapsed_ms += dt;

    gd_render(demo, (float)dt);
    matrix_show();
    uint32_t duration_ms = (demo == 0) ? 60000UL : 15000UL;
    if (gd_elapsed_ms < duration_ms) return 1;
    MATRIX_RESET_DEMO = true;
    return 0;
}

#ifdef ENABLE_FENCE_STRIP_DEMOS
uint8_t fence_demo(uint32_t demo) {
    static uint32_t fd_last_ms = 0;
    static uint32_t fd_elapsed_ms = 0;

    if (MATRIX_RESET_DEMO) {
        Serial.print("Starting Fence Demo #");
        Serial.println(demo);
        MATRIX_RESET_DEMO = false;
        fd_elapsed_ms = 0;
        fd_last_ms = millis();
        fd_reset(demo);
    }

    uint32_t now = millis();
    uint32_t dt = now - fd_last_ms;
    fd_last_ms = now;
    if (dt == 0) dt = 1;
    if (dt > 100) dt = 100;
    fd_elapsed_ms += dt;

    fd_render(demo, (float)dt);
    matrix_show();
    uint32_t duration_ms = 60000UL;
    if (fd_elapsed_ms < duration_ms) return 1;
    MATRIX_RESET_DEMO = true;
    return 0;
}
#endif

// Wavy colored scrolling info banners designed for the 350x12 Fence (slots 053..056),
// also manually callable on other displays. Uses Apple8x13 (from SmartMatrix / Pixelmatix,
// MIT license) rendered directly via matrix->XY() for smooth wave + color shaders.
// Written fresh for NeoMatrix-FastLED-IR (Apache v2.0).
uint8_t fence_scroll_text(uint32_t choice) {
    static const char *const kFenceTextMsgs[] = {
        "You are watching NeoMatrix-FastLED-Wifi (github) running on ESP32-S3 with 12 line parallel output on FastLED running 350 WS2818 12V pixels each, with 10cm spacing.   From github.com/marcmerlin",
        "The demos were written in C++ on Arduino over the last 10 years for other displays, and the game emulation ones were written by Google Gemini for fun",
        "Power use: up to 300W when most LEDs are lit, took 2.5 days just to lay out and attach the LED strips with over 1000 twisty ties ;)",
        "feedback: instagram.com/ledtranceguy or marc@merlins.org",
    };
    static constexpr float FENCE_TEXT_SPEED_PX_S = 48.0f;
    static constexpr int8_t FENCE_TEXT_TRACKING  = 0;

    if (choice >= ARRAY_SIZE(kFenceTextMsgs) || mw == 0 || mh == 0) {
        MATRIX_RESET_DEMO = true;
        return 0;
    }

    const GFXfont *font = &Apple8x13;
    const uint8_t first = pgm_read_byte(&font->first);
    const uint8_t last  = pgm_read_byte(&font->last);
    const char *msg = kFenceTextMsgs[choice];

    static float    scroll_x   = 0.0f;
    static int32_t  text_w     = 0;
    static uint32_t last_ms    = 0;
    static uint32_t elapsed_ms = 0;

    if (MATRIX_RESET_DEMO) {
        Serial.print("Starting Fence Text Demo #");
        Serial.println(choice);
        MATRIX_RESET_DEMO = false;
        elapsed_ms = 0;
        last_ms = millis();
        scroll_x = (float)mw;
        text_w = 0;
        for (const char *p = msg; *p; p++) {
            unsigned char ch = (unsigned char)*p;
            if (ch >= first && ch <= last) {
                const GFXglyph *g = &font->glyph[ch - first];
                text_w += (int32_t)pgm_read_byte(&g->xAdvance) + FENCE_TEXT_TRACKING;
            }
        }
        if (text_w <= 0) {
            MATRIX_RESET_DEMO = true;
            return 0;
        }
    }

    uint32_t now = millis();
    uint32_t dt = now - last_ms;
    last_ms = now;
    if (dt == 0) dt = 1;
    if (dt > 100) dt = 100;
    elapsed_ms += dt;
    scroll_x -= FENCE_TEXT_SPEED_PX_S * ((float)dt * 0.001f);

    fill_solid(matrixleds, NUMMATRIX, CRGB::Black);
    float t_sec = (float)elapsed_ms * 0.001f;

    // Subtle dim ambient backdrop (low brightness so text stays crisp & legible)
    if (choice == 0) {
        // Dim twinkling night stars
        for (uint16_t i = 0; i < 36; i++) {
            uint16_t sx = (uint16_t)((i * 97U + 13U) % mw);
            uint16_t sy = (uint16_t)((i * 5U + 2U) % mh);
            uint8_t tw = sin8((uint8_t)(i * 37U + (elapsed_ms / 18U)));
            uint8_t v = (tw > 140) ? (uint8_t)((tw - 140) / 3) : 0;
            if (v) matrixleds[matrix->XY(sx, sy)] = CHSV(155 + (i & 31), 110, v);
        }
    } else if (choice == 1) {
        // Dim synthwave edge scanlines (top & bottom rows only)
        for (uint16_t x = 0; x < mw; x++) {
            uint8_t w = sin8((uint8_t)(x * 3U - (elapsed_ms / 22U)));
            uint8_t v = (uint8_t)(8 + (w >> 4));
            matrixleds[matrix->XY(x, 0)] = CHSV(140 + (w >> 3), 240, v);
            if (mh > 1) matrixleds[matrix->XY(x, mh - 1)] = CHSV(205 + (w >> 4), 240, v);
        }
    } else if (choice == 2) {
        // Dim rising embers
        for (uint16_t i = 0; i < 32; i++) {
            uint16_t sx = (uint16_t)((i * 109U + 7U) % mw);
            uint32_t phase = (elapsed_ms / (55U + (i & 7U) * 12U) + i * 3U) % mh;
            uint16_t sy = (uint16_t)(mh - 1U - phase);
            uint8_t v = (uint8_t)(34U - (phase * 28U) / mh);
            matrixleds[matrix->XY(sx, sy)] = CHSV(10 + (i & 15), 255, v);
        }
    } else {
        // Dim trance aurora ribbon on top/bottom edges
        for (uint16_t x = 0; x < mw; x++) {
            uint8_t hue = (uint8_t)(x * 2U - (elapsed_ms / 20U));
            uint8_t v = (uint8_t)(10 + (sin8((uint8_t)(x * 4U + elapsed_ms / 18U)) >> 4));
            matrixleds[matrix->XY(x, 0)] = CHSV(hue, 255, v);
            if (mh > 1) matrixleds[matrix->XY(x, mh - 1)] = CHSV((uint8_t)(hue + 96), 255, v);
        }
    }

    // base_y = 11 on 12px fence (caps/digits rows 1..9, descenders 4..11), centered on taller displays
    const int base_y = (mh >= 12) ? ((int)(mh / 2) + 5) : (int)mh;
    const int grad_top = base_y - 10;
    int32_t pen_x = (int32_t)lroundf(scroll_x);

    for (uint16_t ci = 0; msg[ci] != '\0'; ci++) {
        unsigned char ch = (unsigned char)msg[ci];
        if (ch < first || ch > last) continue;

        const GFXglyph *g = &font->glyph[ch - first];
        uint8_t  gw   = pgm_read_byte(&g->width);
        uint8_t  gh   = pgm_read_byte(&g->height);
        int32_t  xadv = (int32_t)pgm_read_byte(&g->xAdvance) + FENCE_TEXT_TRACKING;
        int8_t   xoff = (int8_t)pgm_read_byte(&g->xOffset);
        int8_t   yoff = (int8_t)pgm_read_byte(&g->yOffset);

        // Cull glyphs completely outside the visible viewport
        if (pen_x + xoff + (int32_t)gw < 0) {
            pen_x += xadv;
            continue;
        }
        if (pen_x + xoff >= (int32_t)mw) {
            break;
        }

        uint16_t bo = pgm_read_word(&g->bitmapOffset);
        // Gentle per-character wave (dy in {-1, 0, +1}) so glyphs never shear internally
        int char_dy;
        if (choice == 0) {
            char_dy = (int)lroundf(1.0f * sinf((float)ci * 0.34f - t_sec * 2.8f));
        } else if (choice == 1) {
            char_dy = (int)lroundf(1.0f * sinf((float)ci * 0.38f - t_sec * 3.2f));
        } else if (choice == 2) {
            char_dy = (int)lroundf(1.0f * sinf((float)ci * 0.30f - t_sec * 2.4f));
        } else {
            char_dy = (int)lroundf(1.0f * sinf((float)ci * 0.42f - t_sec * 3.6f));
        }

        uint16_t bit = 0;
        for (uint8_t yy = 0; yy < gh; yy++) {
            for (uint8_t xx = 0; xx < gw; xx++) {
                uint8_t b = pgm_read_byte(&font->bitmap[bo + (bit >> 3)]);
                bool lit = (b & (0x80U >> (bit & 7U))) != 0;
                bit++;
                if (!lit) continue;

                int32_t px = pen_x + (int32_t)xoff + (int32_t)xx;
                if (px < 0 || px >= (int32_t)mw) continue;

                int py = base_y + (int)yoff + (int)yy + char_dy;
                if (py < 0 || py >= (int)mh) continue;

                uint8_t row_f = (uint8_t)constrain(((py - grad_top) * 255) / 10, 0, 255);
                CRGB col;
                if (choice == 0) {
                    // Horizontal flowing rainbow with vertical sheen
                    uint8_t hue = (uint8_t)((px * 2) - (int)(elapsed_ms / 18U) + (int)yy * 6);
                    col = CHSV(hue, 245, 255);
                } else if (choice == 1) {
                    // Synthwave cyan -> blue -> magenta vertical gradient + highlight glint
                    uint8_t hue = (uint8_t)(128 + ((uint16_t)row_f * 96U) / 255U
                                            + (sin8((uint8_t)(px * 2 - (int)(elapsed_ms / 24U))) >> 4));
                    uint8_t sat = (sin8((uint8_t)(px * 3 - (int)(elapsed_ms / 12U))) > 240) ? 140 : 255;
                    col = CHSV(hue, sat, 255);
                } else if (choice == 2) {
                    // Warm flame gradient: white-gold top -> orange mid -> crimson bottom
                    uint8_t flk = sin8((uint8_t)(px * 7 + (int)(elapsed_ms / 14U))) >> 4;
                    uint8_t hue = (row_f < 128)
                        ? (uint8_t)(42 - ((uint16_t)row_f * 20U) / 128U)
                        : (uint8_t)(22 - ((uint16_t)(row_f - 128) * 22U) / 127U);
                    uint8_t sat = (row_f < 64) ? (uint8_t)(160 + row_f + flk) : 255;
                    col = CHSV((uint8_t)(hue + (flk >> 2)), sat, 255);
                } else {
                    // Diagonal neon trance rainbow
                    uint8_t hue = (uint8_t)(px * 3 + py * 18 - (int)(elapsed_ms / 14U));
                    col = CHSV(hue, 255, 255);
                }
                matrixleds[matrix->XY((uint16_t)px, (uint16_t)py)] = col;
            }
        }
        pen_x += xadv;
    }

    matrix_show();
    if (scroll_x + (float)text_w >= -2.0f) return 1;
    MATRIX_RESET_DEMO = true;
    return 0;
}

uint8_t call_v4lcapture(uint32_t mirror) {
    static uint32_t state;

    if (MATRIX_RESET_DEMO) {
	MATRIX_RESET_DEMO = false;
	state = 0;
    }

#ifdef ARDUINOONPC
    if (v4lcapture_loop(mirror)) return 0;
    //printf("RPI Video Loop: %d, state %d\n", MATRIX_LOOP, state);
#endif
    if (state++ < 5000) return 1; // ESP32 will command 1 loops if called from next
    // if called from the menu, it will last 100 loops instead. The ESP32 loops are
    // empty loops, so the time is estimated
    MATRIX_RESET_DEMO = true;
#ifndef ARDUINOONPC
    Serial.printf("ESP Video Loop: %d\n", MATRIX_LOOP);
#endif
    return 0;
}

uint8_t thank_you(uint32_t unused) {
    static uint8_t ret;

#ifdef M32BY8X3
    const char str[] = "Thank You :)";
    ret = scrollText(str, sizeof(str) - 1);
#else
    ret = display_text("Thank\nYou\nVery\nMuch", 0, 0, 10, NULL, 0, 1);
    fixdrawRGBBitmap(104, 86, RGB_bmp, 8, 8);

    fixdrawRGBBitmap(110, 82, RGB_bmp, 8, 8);
    fixdrawRGBBitmap(115, 89, RGB_bmp, 8, 8);
    fixdrawRGBBitmap(110, 96, RGB_bmp, 8, 8);
    fixdrawRGBBitmap(104,102, RGB_bmp, 8, 8);
    fixdrawRGBBitmap( 98, 96, RGB_bmp, 8, 8);
    fixdrawRGBBitmap( 93, 89, RGB_bmp, 8, 8);
    fixdrawRGBBitmap( 98, 82, RGB_bmp, 8, 8);
#endif

    return ret;
}

uint8_t web_text_input(uint32_t unused) {
    static uint8_t ret;
    // If first char is a digit, we assume it's a full string with coordinates
    // to display a number, prepend '>'
    if (DISPLAYTEXT.length() >= 15 && DISPLAYTEXT.c_str()[0] >= '0' && DISPLAYTEXT.c_str()[0] <= '9' && DISPLAYTEXT.c_str()[2] == ',') {
	// 0123456789012345
	// XX,YY,LOOP,F,Z,TEXT  (offset of first char, # of times to loop, Font idx, zoom, text (with newlines)
	uint16_t x, y, loop, fontidx, zoom;
	String displaystr;

	x =	    atoi(DISPLAYTEXT.c_str()+0);
	y =	    atoi(DISPLAYTEXT.c_str()+3);
	loop =	    atoi(DISPLAYTEXT.c_str()+6);
	fontidx =   atoi(DISPLAYTEXT.c_str()+11);
	zoom =	    atoi(DISPLAYTEXT.c_str()+13);
	displaystr= DISPLAYTEXT.substring(15);
	ret = display_text(displaystr.c_str(), x, y, loop, NULL, fontidx, zoom);
    } else {
	ret = display_text(DISPLAYTEXT.c_str(), 0, 0, 40, NULL, 0, 1);
    }

    return ret;
}


uint8_t rgb_test(uint32_t mode) {
    static uint32_t start_ms = 0;
    static uint32_t last_step_ms = 0;
    static uint16_t active_y = 0;
    static const CRGB colors[3] = { CRGB::Red, CRGB::Green, CRGB::Blue };
    const uint32_t duration_ms = 45UL * 60UL * 1000UL;  // 45 minutes
    const uint32_t step_ms = 250UL;
    uint32_t now = millis();

    if (MATRIX_RESET_DEMO || start_ms == 0) {
      MATRIX_RESET_DEMO = false;
      start_ms = now;
      last_step_ms = now;
      active_y = 0;
    }

    if (mode == 1) {
        if ((uint32_t)(now - last_step_ms) >= step_ms) {
            last_step_ms = now;
            active_y = (mh > 0) ? ((active_y + 1) % (mh + 1)) : 0;
        }
        fill_solid(matrixleds, NUMMATRIX, CRGB::Black);
        if (active_y < mh) {
            for (uint16_t x = 0; x < mw; x++) {
                uint32_t idx = (uint32_t)active_y * mw + x;
                if (idx < NUMMATRIX) matrixleds[idx] = colors[x % 3];
            }
        }
    } else {
        for (uint16_t y = 0; y < mh; y++) {
            for (uint16_t x = 0; x < mw; x++) {
                uint32_t idx = (uint32_t)y * mw + x;
                if (idx < NUMMATRIX) matrixleds[idx] = colors[x % 3];
            }
        }
    }
    matrix_show();

    if ((uint32_t)(now - start_ms) < duration_ms) return 1;

    start_ms = 0;
    return 0;
}


// Matrix_Handler want us to complete 100 times (returning 0)
uint8_t grey_test(uint32_t unused) {
    static uint16_t state;

    matrix->fillScreen(matrix->Color(0xA0, 0xA0, 0xA0));
    matrix_show();

    if (MATRIX_RESET_DEMO) {
      MATRIX_RESET_DEMO = false;
      state = 0;
    }

    // we will be called 100 times with returning 0 and for each of those
    // times.
    // yes, this is long, its mean to be for pixel/panel debugging
    if (state++ < 100) return 1;

    // if we ran enough times, increase loop count
    state = 0;
    return 0;
}


// Matrix_Handler want us to complete 100 times (returning 0)
uint8_t white_test(uint32_t unused) {
    static uint16_t state;

    matrix->fillScreen(matrix->Color(0xFF, 0xFF, 0xFF));
    matrix_show();

    if (MATRIX_RESET_DEMO) {
      MATRIX_RESET_DEMO = false;
      state = 0;
    }

    // we will be called 100 times with returning 0 and for each of those
    // times.
    // yes, this is long, its mean to be for pixel/panel debugging
    if (state++ < 100) return 1;

    // if we ran enough times, increase loop count
    state = 0;
    return 0;
}


// ================================================================================

// demo_map.txt uses direct 1:1 demo_list[] slot numbers (no runtime offsets):
//   000:      NULL Demo
//   001..0xx: General generated demos (001..016 active)
//   0xx..049: Gemini demos in GemDemos, descending
//   050..069: Scrolling text demos (050..056 active, 057..069 spare)
//   070..089: Multi-line text demos (070..072 active, 073..089 spare)
//   090..129: Rotate-text demos growing down from 129 (090..103 spare, 104..129 active)
//   130..159: TMED demos (130..144 active, 145..159 spare)
//   160..179: Aurora demos growing down from 179 (160..166 spare, 167..179 active)
//   180..219: Fence demos (180..187 active, 188..219 spare)
//   220..279: Pixelblaze demos growing down from 279 (220..233 spare, 234..279 active)
//   280..289: Spare
//   290..299: Special/utility demos (290..291 text special cases, 294..297 test, 298..299 camera)
//   300..319: 24x32-only GIFs (PC 0)
//   320..349: Shared >32h animated GIFs (PC 1..5)
//   350..379: Shared >32h static/scrolling GIFs (PC 1..5)
//   380..439: 64x64 / 350x12 / 64x96-only GIFs (PC 1..3)
//   440..639: 128x192-only GIFs (440..575 active, 576..639 spare)
//   640..739: FIF GIFs (640..659) + spare/DJ placeholders (660..739)
//   740..834: DJ GIFs alphabetically (740..833) + GIF Superstrings catch-all (834)
// PANELCONFNUM 0:24x32, 1:64x64 (BM), 2:350x12 (fence), 3:64x96 (Trance), 4:128x192, 5: 128x192 alternate demos
uint16_t demoidx(uint16_t idx) {
    return (idx < DEMO_ARRAY_SIZE) ? idx : 0;
}

// ESP32: ~9.8 KB Flash (.rodata), 0 B DRAM (835 * 12 B)
const Demo_Entry demo_list[DEMO_ARRAY_SIZE] = {
/* 000 */ { "NULL Demo", NULL, -1 },
/* 001 */ { "Squares In",  squares, 0 },
/* 002 */ { "Squares Out", squares, 1 },
/* 003 */ { "TFSF Zoom InOut", tfsf_zoom, 1 },
/* 004 */ { "TFSF Display", tfsf, -1 },
/* 005 */ { "Bounce Smiley", panOrBounceBitmap, 1 },  // currently only 24x32
/* 006 */ { "Fireworks", call_fireworks, -1 },
/* 007 */ { "TwinkleFox", call_twinklefox, -1 },
/* 008 */ { "Pride", call_pride, -1 },		// not nice for higher res (64 and above)
/* 009 */ { "Demoreel Stars", demoreel100, 1 },	// Twinlking stars
/* 010 */ { "Demoreel Sweeper", demoreel100, 2 },	// color changing pixels sweeping up and down
/* 011 */ { "Demoreel Dbl Sweeper", demoreel100, 3 },	// colored pixels being exchanged between top and bottom
/* 012 */ { "Matrix", call_rain, 1 },			// matrix
/* 013 */ { "Storm", call_rain, 3 },			// clouds, rain, lightening
/* 014 */ { "Pac Man", call_pacman, -1 },		// currently only designed for 24x32
/* 015 */ { "Plasma", plasma, -1 },
/* 016 */ { "Fire", call_fire, -1 },
// Spare slots for general generated demos (017..049)
/* 017 */ { "", NULL, -1 },
/* 018 */ { "", NULL, -1 },
/* 019 */ { "", NULL, -1 },
/* 020 */ { "", NULL, -1 },
/* 021 */ { "", NULL, -1 },
/* 022 */ { "", NULL, -1 },
/* 023 */ { "", NULL, -1 },
/* 024 */ { "", NULL, -1 },
/* 025 */ { "", NULL, -1 },
/* 026 */ { "", NULL, -1 },
/* 027 */ { "", NULL, -1 },
/* 028 */ { "", NULL, -1 },
/* 029 */ { "", NULL, -1 },
/* 030 */ { "", NULL, -1 },
/* 031 */ { "", NULL, -1 },
/* 032 */ { "", NULL, -1 },
/* 033 */ { "", NULL, -1 },
/* 034 */ { "", NULL, -1 },
/* 035 */ { "", NULL, -1 },
/* 036 */ { "", NULL, -1 },
/* 037 */ { "", NULL, -1 },
/* 038 */ { "", NULL, -1 },
/* 039 */ { "", NULL, -1 },
/* 040 */ { "", NULL, -1 },
/* 041 */ { "", NULL, -1 },
/* 042 */ { "", NULL, -1 },
/* 043 */ { "", NULL, -1 },
/* 044 */ { "", NULL, -1 },
/* 045 */ { "Neon Fish School",        gem_demo, 4 },
/* 046 */ { "Tron Light Cycles",       gem_demo, 3 },
/* 047 */ { "Meteor Race",             gem_demo, 2 },
/* 048 */ { "DNA Helix",               gem_demo, 1 },
/* 049 */ { "Windy Snowflakes",        gem_demo, 0 },
// Scrolling text demos (050..069; 057..069 spare)
/* 050 */ { "DoubleScroll <3 LEDs", DoublescrollText, 2 },    // 
/* 051 */ { "ScrollBigtext", scrollBigtext, -1 },     // code of scrolling code
/* 052 */ { "DoubleScroll Safety 3rd", DoublescrollText, 1 },
/* 053 */ { "Fence Info Hardware",     fence_scroll_text, 0 },
/* 054 */ { "Fence Info Code Gemini",  fence_scroll_text, 1 },
/* 055 */ { "Fence Info Power Ties",   fence_scroll_text, 2 },
/* 056 */ { "Fence Info Instagram",    fence_scroll_text, 3 },
/* 057 */ { "", NULL, -1 },
/* 058 */ { "", NULL, -1 },
/* 059 */ { "", NULL, -1 },
/* 060 */ { "", NULL, -1 },
/* 061 */ { "", NULL, -1 },
/* 062 */ { "", NULL, -1 },
/* 063 */ { "", NULL, -1 },
/* 064 */ { "", NULL, -1 },
/* 065 */ { "", NULL, -1 },
/* 066 */ { "", NULL, -1 },
/* 067 */ { "", NULL, -1 },
/* 068 */ { "", NULL, -1 },
/* 069 */ { "", NULL, -1 },
// Multi-line text demos (070..089; 073..089 spare)
/* 070 */ { "EatSleepTranceRepeat Flash", esrbtr_flash, 1 },
/* 071 */ { "EatSleepRaveBurnRepeat Flash", esrbtr_flash, 0 },
/* 072 */ { "With Every Beat...", webwc, -1 },
/* 073 */ { "", NULL, -1 },
/* 074 */ { "", NULL, -1 },
/* 075 */ { "", NULL, -1 },
/* 076 */ { "", NULL, -1 },
/* 077 */ { "", NULL, -1 },
/* 078 */ { "", NULL, -1 },
/* 079 */ { "", NULL, -1 },
/* 080 */ { "", NULL, -1 },
/* 081 */ { "", NULL, -1 },
/* 082 */ { "", NULL, -1 },
/* 083 */ { "", NULL, -1 },
/* 084 */ { "", NULL, -1 },
/* 085 */ { "", NULL, -1 },
/* 086 */ { "", NULL, -1 },
/* 087 */ { "", NULL, -1 },
/* 088 */ { "", NULL, -1 },
/* 089 */ { "", NULL, -1 },
// Rotate-text demos (090..129, growing downward from 129; 090..103 spare)
/* 090 */ { "", NULL, -1 },
/* 091 */ { "", NULL, -1 },
/* 092 */ { "", NULL, -1 },
/* 093 */ { "", NULL, -1 },
/* 094 */ { "", NULL, -1 },
/* 095 */ { "", NULL, -1 },
/* 096 */ { "", NULL, -1 },
/* 097 */ { "", NULL, -1 },
/* 098 */ { "", NULL, -1 },
/* 099 */ { "", NULL, -1 },
/* 100 */ { "", NULL, -1 },
/* 101 */ { "", NULL, -1 },
/* 102 */ { "", NULL, -1 },
/* 103 */ { "", NULL, -1 },
/* 104 */ { "Trance Great", rotate_text, 25 },
/* 105 */ { "Perhaps Drugs", rotate_text, 24 },
/* 106 */ { "Fuck Me I'm Famous", rotate_text, 23 },
/* 107 */ { "I'm fucking Famous", rotate_text, 22 },
/* 108 */ { "Music Lover", rotate_text, 21 },
/* 109 */ { "Trance Soul", rotate_text, 20 },
/* 110 */ { "Time to Play", rotate_text, 19 },
/* 111 */ { "Trance Or Me", rotate_text, 18 },
/* 112 */ { "Love you Trance", rotate_text, 17 },
/* 113 */ { "Techno Viva Trance", rotate_text, 16 },
/* 114 */ { "Techno Trance Breakdown", rotate_text, 15 },
/* 115 */ { "Trance Can't Dance", rotate_text, 14 },
/* 116 */ { "Trance Aural Pleasure", rotate_text, 13 },
/* 117 */ { "Trance 1999", rotate_text, 12 },
/* 118 */ { "Trance Microphone", rotate_text, 11 }, 
/* 119 */ { "Trance Jesus Do", rotate_text, 10 },
/* 120 */ { "Trance Jesus Vinyl", rotate_text, 9 },
/* 121 */ { "Trance Because Of Course", rotate_text, 8 },
/* 122 */ { "Trance Country", rotate_text, 7 },
/* 123 */ { "Trance Boy Band", rotate_text, 6 },
/* 124 */ { "Trance Hipster Techno", rotate_text, 5 },
/* 125 */ { "Trance RichEDM", rotate_text, 4 },
/* 126 */ { "Trance Snob", rotate_text, 3 },
/* 127 */ { "Trance Awkward", rotate_text, 2 },
/* 128 */ { "EatSleepTranceRepeat", rotate_text, 1 },
/* 129 */ { "EatSleepRaveBurnRepeat", rotate_text, 0 },
// TMED demos (130..159; 145..159 spare)
/* 130 */ { "TMED  0 Zoom in shapes", tmed,  0 },	// concentric colors and shapes
/* 131 */ { "TMED  1 Concentric circles", tmed,  1 }, // 5 color windows-like pattern with circles in and out
/* 132 */ { "TMED  2 Color Starfield", tmed,  2 },	// color worm patterns going out with circles zomming out
/* 133 */ { "TMED  3 Dancing Circles", tmed,  3 },	// 5 circles turning together, run a bit longer
/* 134 */ { "TMED  4 Zoom out Shapes", tmed,  4 },	// rectangles/squares/triangles zooming out
/* 135 */ { "TMED  5 Shapes In/Out", tmed,  5 },	// opposite concentric colors and shapes (52 reversed)
/* 136 */ { "TMED  6 Double Starfield&Shapes", tmed,  6 }, // double color starfield with shapes in/out
/* 137 */ { "TMED  7 New Hypnoswirl", tmed,  7 }, // two colors swirling bigger, creating hypno pattern
/* 138 */ { "TMED  8 4 Dancing Balls&Shapes", tmed,  8 }, // 4 fat spinning comets with shapes growing from middle sometimes
/* 139 */ { "TMED  9 Starfield BKringer", tmed,  9 }, // streaming lines of colored pixels with shape zooming in or out
/* 140 */ { "TMED 10 Spinning Triangles", tmed, 10 }, // rotating triangles of color
/* 141 */ { "TMED 11 Circles Mixing", tmed, 11 },	// circles mixing in the middle
/* 142 */ { "TMED 12 Hypno", tmed, 12 },		// hypno
/* 143 */ { "TMED 13 Circling circles", tmed, 13 },// 3 color circles circling around 3 middle ones
/* 144 */ { "TMED 14 Spinning Offset Triangle", tmed, 14 },// FIXME
/* 145 */ { "", NULL, -1 },
/* 146 */ { "", NULL, -1 },
/* 147 */ { "", NULL, -1 },
/* 148 */ { "", NULL, -1 },
/* 149 */ { "", NULL, -1 },
/* 150 */ { "", NULL, -1 },
/* 151 */ { "", NULL, -1 },
/* 152 */ { "", NULL, -1 },
/* 153 */ { "", NULL, -1 },
/* 154 */ { "", NULL, -1 },
/* 155 */ { "", NULL, -1 },
/* 156 */ { "", NULL, -1 },
/* 157 */ { "", NULL, -1 },
/* 158 */ { "", NULL, -1 },
/* 159 */ { "", NULL, -1 },
// Aurora demos (160..179, growing downward from 179; 160..166 spare)
/* 160 */ { "", NULL, -1 },
/* 161 */ { "", NULL, -1 },
/* 162 */ { "", NULL, -1 },
/* 163 */ { "", NULL, -1 },
/* 164 */ { "", NULL, -1 },
/* 165 */ { "", NULL, -1 },
/* 166 */ { "", NULL, -1 },
/* 167 */ { "Aurora Wave", aurora, 12 },
/* 168 */ { "Aurora Swirl", aurora, 11 },		// 11 not great on bigger display
/* 169 */ { "Aurora Spiro", aurora, 10 },
/* 170 */ { "Aurora Spiral/Line Screensave", aurora,  9 },
/* 171 */ { "Aurora Radar", aurora,  8 },		// 8 not great on non square
/* 172 */ { "Aurora Pendulum Wave ", aurora,  7 },
/* 173 */ { "Aurora Incremental Drift2", aurora,  6 },
/* 174 */ { "Aurora Incremental Drift", aurora,  5 },
/* 175 */ { "Aurora Flowfield", aurora,  4 },
/* 176 */ { "Aurora Flock", aurora,  3 },
/* 177 */ { "Aurora Cube", aurora,  2 },
/* 178 */ { "Aurora Bounce", aurora,  1 },
/* 179 */ { "Aurora Attract", aurora,  0 },
// Fence-only thin-strip demos (180..219; 189..219 spare)
#ifdef ENABLE_FENCE_STRIP_DEMOS
/* 180 */ { "Santa & Reindeer",        fence_demo, 0 },
/* 181 */ { "Sonic the Hedgehog",      fence_demo, 1 },
/* 182 */ { "Pac-Man Fence Chase",     fence_demo, 2 },
/* 183 */ { "Super Mario Run",         fence_demo, 3 },
/* 184 */ { "Nyan Cat",                fence_demo, 4 },
/* 185 */ { "Space Invaders",          fence_demo, 5 },
/* 186 */ { "Mega Man",                fence_demo, 6 },
/* 187 */ { "NES Link",                fence_demo, 7 },
/* 188 */ { "Kirby Dream Run",         fence_demo, 8 },
#else
/* 180 */ { "", NULL, -1 },
/* 181 */ { "", NULL, -1 },
/* 182 */ { "", NULL, -1 },
/* 183 */ { "", NULL, -1 },
/* 184 */ { "", NULL, -1 },
/* 185 */ { "", NULL, -1 },
/* 186 */ { "", NULL, -1 },
/* 187 */ { "", NULL, -1 },
/* 188 */ { "", NULL, -1 },
#endif
/* 189 */ { "", NULL, -1 },
/* 190 */ { "", NULL, -1 },
/* 191 */ { "", NULL, -1 },
/* 192 */ { "", NULL, -1 },
/* 193 */ { "", NULL, -1 },
/* 194 */ { "", NULL, -1 },
/* 195 */ { "", NULL, -1 },
/* 196 */ { "", NULL, -1 },
/* 197 */ { "", NULL, -1 },
/* 198 */ { "", NULL, -1 },
/* 199 */ { "", NULL, -1 },
/* 200 */ { "", NULL, -1 },
/* 201 */ { "", NULL, -1 },
/* 202 */ { "", NULL, -1 },
/* 203 */ { "", NULL, -1 },
/* 204 */ { "", NULL, -1 },
/* 205 */ { "", NULL, -1 },
/* 206 */ { "", NULL, -1 },
/* 207 */ { "", NULL, -1 },
/* 208 */ { "", NULL, -1 },
/* 209 */ { "", NULL, -1 },
/* 210 */ { "", NULL, -1 },
/* 211 */ { "", NULL, -1 },
/* 212 */ { "", NULL, -1 },
/* 213 */ { "", NULL, -1 },
/* 214 */ { "", NULL, -1 },
/* 215 */ { "", NULL, -1 },
/* 216 */ { "", NULL, -1 },
/* 217 */ { "", NULL, -1 },
/* 218 */ { "", NULL, -1 },
/* 219 */ { "", NULL, -1 },
// Pixelblaze demos (220..279, growing downward from 279; 220..233 spare)
/* 220 */ { "", NULL, -1 },
/* 221 */ { "", NULL, -1 },
/* 222 */ { "", NULL, -1 },
/* 223 */ { "", NULL, -1 },
/* 224 */ { "", NULL, -1 },
/* 225 */ { "", NULL, -1 },
/* 226 */ { "", NULL, -1 },
/* 227 */ { "", NULL, -1 },
/* 228 */ { "", NULL, -1 },
/* 229 */ { "", NULL, -1 },
/* 230 */ { "", NULL, -1 },
/* 231 */ { "", NULL, -1 },
/* 232 */ { "", NULL, -1 },
/* 233 */ { "", NULL, -1 },
/* 234 */ { "PB Pulse 2D",             pixelblaze, 45 },
/* 235 */ { "PB Fast Pulse 2D",        pixelblaze, 44 },
/* 236 */ { "PB Cube Fire 3D",         pixelblaze, 43 },
/* 237 */ { "PB Spin Cycle",           pixelblaze, 42 },
/* 238 */ { "PB Rainbow Fonts",        pixelblaze, 41 },
/* 239 */ { "PB Green Ripple",         pixelblaze, 40 },
/* 240 */ { "PB Twinkle Bounce",       pixelblaze, 39 },
/* 241 */ { "PB Color Fade Pulse",     pixelblaze, 38 },
/* 242 */ { "PB Swirlpool 2D",         pixelblaze, 46 },
/* 243 */ { "PB Traffic 2D",           pixelblaze, 36 },
/* 244 */ { "PB Ice Floes 2D",         pixelblaze, 35 },
/* 245 */ { "PB Doom Fire 2D",         pixelblaze, 34 },
/* 246 */ { "PB Shimmer Crossfade",    pixelblaze, 33 },
/* 247 */ { "PB Line Dancer 2D",       pixelblaze, 32 },
/* 248 */ { "PB Coronal Mass Eject",   pixelblaze, 31 },
/* 249 */ { "PB Fire Wind Tunnel",     pixelblaze, 30 },
/* 250 */ { "PB Matrix Rain 2D",       pixelblaze, 29 },
/* 251 */ { "PB Matrix Waterfall",     pixelblaze, 28 },
/* 252 */ { "PB Raindrops 2D",         pixelblaze, 47 },
/* 253 */ { "PB Perlin Kaleidoscope",  pixelblaze, 26 },
/* 254 */ { "PB Spiral Twirls 2D",     pixelblaze, 25 },
/* 255 */ { "PB Honeycomb 2D",         pixelblaze, 24 },
/* 256 */ { "PB Block Reflections",    pixelblaze, 23 },
/* 257 */ { "PB Blink Fade",           pixelblaze, 22 },
/* 258 */ { "PB Sparks Center",        pixelblaze, 21 },
/* 259 */ { "PB Sparks",               pixelblaze, 20 },
/* 260 */ { "PB Firework Dust",        pixelblaze, 19 },
/* 261 */ { "PB Fireflies",            pixelblaze, 18 },
/* 262 */ { "PB Opposites",            pixelblaze, 17 },
/* 263 */ { "PB Millipede",            pixelblaze, 16 },
/* 264 */ { "PB Glitch Bands",         pixelblaze, 15 },
/* 265 */ { "PB Color Twinkles",       pixelblaze, 14 },
/* 266 */ { "PB Bouncing Primaries",   pixelblaze, 13 },
/* 267 */ { "PB Sinpulse 3D",          pixelblaze, 12 },
/* 268 */ { "PB Sierpinski Rainbow",   pixelblaze, 11 },
/* 269 */ { "PB Honeycomb 3D",         pixelblaze, 10 },
/* 270 */ { "PB Plasma 3D",            pixelblaze, 9 },
/* 271 */ { "PB Xorcery 2D",           pixelblaze, 8 },
/* 272 */ { "PB Halloween Wavy Bands",  pixelblaze, 7 },
/* 273 */ { "PB Wavy Bands 2D",         pixelblaze, 6 },
/* 274 */ { "PB Rainbow Melt",          pixelblaze, 5 },
/* 275 */ { "PB Marching Rainbow",      pixelblaze, 4 },
/* 276 */ { "PB Edgeburst",             pixelblaze, 3 },
/* 277 */ { "PB KITT",                  pixelblaze, 2 },
/* 278 */ { "PB Slow Color Shift",      pixelblaze, 1 },
/* 279 */ { "PB Color Bands",           pixelblaze, 0 },
// Spare (280..289)
/* 280 */ { "", NULL, -1 },
/* 281 */ { "", NULL, -1 },
/* 282 */ { "", NULL, -1 },
/* 283 */ { "", NULL, -1 },
/* 284 */ { "", NULL, -1 },
/* 285 */ { "", NULL, -1 },
/* 286 */ { "", NULL, -1 },
/* 287 */ { "", NULL, -1 },
/* 288 */ { "", NULL, -1 },
/* 289 */ { "", NULL, -1 },
// Special / utility demos (290..299, moved from 090..099).
// NOTE: 290 (DEMO_TEXT_THANKYOU) and 291 (DEMO_TEXT_INPUT) have special cases in
// matrix_change() (DEMO_TEXT_FIRST..DEMO_TEXT_LAST bypass demo_mapping), serial 't',
// web text input, and boot IP display; DEMO_CAMERA is defined as 299.
// Keep DEMO_TEXT_THANKYOU/DEMO_TEXT_INPUT/DEMO_CAMERA synced if moving these slots.
/* 290 */ { "Thank you",	thank_you, -1 },		// DEMO_TEXT_THANKYOU
/* 291 */ { "Web Text Input",	web_text_input, -1 },	// DEMO_TEXT_INPUT
/* 292 */ { "", NULL, -1 },
/* 293 */ { "", NULL, -1 },
/* 294 */ { "RGB Test Cycle", rgb_test, 1 },
/* 295 */ { "RGB Test", rgb_test, 0 },
/* 296 */ { "Grey Test", grey_test, -1 },
/* 297 */ { "White Test", white_test, -1 },
/* 298 */ { "Camera", call_v4lcapture, 0 },
/* 299 */ { "Camera Mirror", call_v4lcapture, 1 },
// mheight == 32 (PC 0)
/* 300 */ { "GIF photon"	, GifAnim,  0 },
/* 301 */ { "GIF flower"	, GifAnim,  1 },
/* 302 */ { "GIF balls"	    	, GifAnim,  2 },
/* 303 */ { "GIF dance"		, GifAnim,  3 },
/* 304 */ { "GIF circles_swap"	, GifAnim,  4 },
/* 305 */ { "GIF concentric_circles", GifAnim,  5 },
/* 306 */ { "GIF corkscrew"	, GifAnim,  6 },
/* 307 */ { "GIF cubeconstruct"	, GifAnim,  7 },
/* 308 */ { "GIF cubeslide"	, GifAnim,  8 },
/* 309 */ { "GIF runningedgehog", GifAnim,  9 },
/* 310 */ { "GIF triangles_in"	, GifAnim, 10 },
/* 311 */ { "GIF wifi"		, GifAnim, 11 },
/* 312 */ { "", NULL, -1 },
/* 313 */ { "", NULL, -1 },
/* 314 */ { "", NULL, -1 },
/* 315 */ { "", NULL, -1 },
/* 316 */ { "", NULL, -1 },
/* 317 */ { "", NULL, -1 },
/* 318 */ { "", NULL, -1 },
/* 319 */ { "", NULL, -1 },
// mheight > 32, shared animated gifs (PC 1..5)
// It is ok to map them to different filenames depending on the
// backend as long as they are the same demo
/* 320 */ { "GIF fallingcube"	,GifAnim,  0 },
/* 321 */ { "GIF colormesh wave",GifAnim,  1 },
/* 322 */ { "GIF Michael Jackson",GifAnim,  2 },
/* 323 */ { "GIF redplasma"	,GifAnim,  3 },
/* 324 */ { "GIF pulpfictiondance",GifAnim, 4 },
/* 325 */ { "GIF bluecube_slide",GifAnim,  5 },
/* 326 */ { "GIF spintriangle"	,GifAnim,  6 },
/* 327 */ { "GIF plasma"	,GifAnim,  7 },
/* 328 */ { "GIF sonic"		,GifAnim,  8 },
/* 329 */ { "GIF MJ2 spin dance",GifAnim,  9 },
/* 330 */ { "", NULL, -1 },
/* 331 */ { "", NULL, -1 },
/* 332 */ { "", NULL, -1 },
/* 333 */ { "", NULL, -1 },
/* 334 */ { "", NULL, -1 },
/* 335 */ { "", NULL, -1 },
/* 336 */ { "", NULL, -1 },
/* 337 */ { "", NULL, -1 },
/* 338 */ { "", NULL, -1 },
/* 339 */ { "", NULL, -1 },
/* 340 */ { "", NULL, -1 },
/* 341 */ { "", NULL, -1 },
/* 342 */ { "", NULL, -1 },
/* 343 */ { "", NULL, -1 },
/* 344 */ { "", NULL, -1 },
/* 345 */ { "", NULL, -1 },
/* 346 */ { "", NULL, -1 },
/* 347 */ { "", NULL, -1 },
/* 348 */ { "", NULL, -1 },
/* 349 */ { "", NULL, -1 },
// mheight > 32, shared non animated gifs (PC 1..5)
// It is ok to map them to different filenames depending on the
// backend as long as they are the same demo
/* 350 */ { "GIF A&B colors balls",  GifAnim,  30 },
/* 351 */ { "GIF A&B Color Bands",   GifAnim,  31 },
/* 352 */ { "GIF A&B CBands Heart",  GifAnim,  32 },
/* 353 */ { "GIF A&B Logo lgrey",    GifAnim,  33 },
/* 354 */ { "GIF A&B Sign lgrey",    GifAnim,  34 },
/* 355 */ { "GIF A&B Hand",	     GifAnim,  35 },
/* 356 */ { "GIF 7 Lions Gold",	     GifAnim,  36 },
/* 357 */ { "GIF 7 Lions Colors",    GifAnim,  37 },
/* 358 */ { "", NULL,  38 },
/* 359 */ { "", NULL,  39 },
/* 360 */ { "GIF BM Lady Fire",	     GifAnim,  40 },
/* 361 */ { "GIF BM Logo lgrey",     GifAnim,  41 },
/* 362 */ { "GIF BM Man Scroll",     GifAnim,  42 },
/* 363 */ { "GIF BM TheMan Blue",    GifAnim,  43 },
/* 364 */ { "GIF BM TheMan_Red",     GifAnim,  44 },
/* 365 */ { "GIF BM TheMan Green",   GifAnim,  45 },
/* 366 */ { "", NULL,  46 },
/* 367 */ { "", NULL,  47 },
/* 368 */ { "", NULL,  48 },
/* 369 */ { "", NULL,  49 },
/* 370 */ { "", NULL,  50 },
/* 371 */ { "", NULL,  51 },
/* 372 */ { "", NULL,  52 },
/* 373 */ { "", NULL,  53 },
/* 374 */ { "", NULL,  54 },
/* 375 */ { "", NULL,  55 },
/* 376 */ { "", NULL,  56 },
/* 377 */ { "", NULL,  57 },
/* 378 */ { "", NULL,  58 },
/* 379 */ { "", NULL,  59 },
// GIFs from here are mheight == 64/96 (PC 1..3), animgif 60..81
/* 380 */ { "GIF net"		,	 GifAnim, 60 },
/* 381 */ { "GIF colorstar"	,	 GifAnim, 61 },
/* 382 */ { "GIF circlesmoke"	,	 GifAnim, 62 },
/* 383 */ { "GIF waterdrop"	,	 GifAnim, 63 },
/* 384 */ { "GIF circletriangle",	 GifAnim, 64 },
/* 385 */ { "GIF photon"	,	 GifAnim, 65 },
/* 386 */ { "GIF spincircle"	,	 GifAnim, 66 },
/* 387 */ { "GIF ghostbusters"	,	 GifAnim, 67 },
/* 388 */ { "GIF hand"		,	 GifAnim, 68 },
/* 389 */ { "GIF infection"	,	 GifAnim, 69 },
/* 390 */ { "GIF comets"	,	 GifAnim, 70 },
/* 391 */ { "GIF batman"	,	 GifAnim, 71 },
/* 392 */ { "GIF flyingfire"	,	 GifAnim, 72 },
/* 393 */ { "GIF expandcircle"	,	 GifAnim, 73 },
/* 394 */ { "GIF greenplasma"	,	 GifAnim, 74 },
/* 395 */ { "GIF circle2sphere"	,	 GifAnim, 75 },
/* 396 */ { "GIF colortoroid"	,	 GifAnim, 76 },
/* 397 */ { "GIF scrollcubestron",	 GifAnim, 77 },
/* 398 */ { "GIF spinningpattern",	 GifAnim, 78 },
/* 399 */ { "GIF spacetime"	,	 GifAnim, 79 },
/* 400 */ { "GIF circleslices"	,	 GifAnim, 80 },
/* 401 */ { "GIF heartTunnel"	,	 GifAnim, 81 },
/* 402 */ { "", NULL, -1 },
/* 403 */ { "", NULL, -1 },
/* 404 */ { "", NULL, -1 },
/* 405 */ { "", NULL, -1 },
/* 406 */ { "", NULL, -1 },
/* 407 */ { "", NULL, -1 },
/* 408 */ { "", NULL, -1 },
/* 409 */ { "", NULL, -1 },
/* 410 */ { "", NULL, -1 },
/* 411 */ { "", NULL, -1 },
/* 412 */ { "", NULL, -1 },
/* 413 */ { "", NULL, -1 },
/* 414 */ { "", NULL, -1 },
/* 415 */ { "", NULL, -1 },
/* 416 */ { "", NULL, -1 },
/* 417 */ { "", NULL, -1 },
/* 418 */ { "", NULL, -1 },
/* 419 */ { "", NULL, -1 },
/* 420 */ { "", NULL, -1 },
/* 421 */ { "", NULL, -1 },
/* 422 */ { "", NULL, -1 },
/* 423 */ { "", NULL, -1 },
/* 424 */ { "", NULL, -1 },
/* 425 */ { "", NULL, -1 },
/* 426 */ { "", NULL, -1 },
/* 427 */ { "", NULL, -1 },
/* 428 */ { "", NULL, -1 },
/* 429 */ { "", NULL, -1 },
/* 430 */ { "", NULL, -1 },
/* 431 */ { "", NULL, -1 },
/* 432 */ { "", NULL, -1 },
/* 433 */ { "", NULL, -1 },
/* 434 */ { "", NULL, -1 },
/* 435 */ { "", NULL, -1 },
/* 436 */ { "", NULL, -1 },
/* 437 */ { "", NULL, -1 },
/* 438 */ { "", NULL, -1 },
/* 439 */ { "", NULL, -1 },

// 128x192-only GIFs (PC 4..5), animgif 120..514
/* 440 */ { "GIF abstract colorful",	 GifAnim, 120 },
/* 441 */ { "GIF Aki5PC6 Running",	 GifAnim, 121 },
/* 442 */ { "GIF dancing lady",		 GifAnim, 122 },
/* 443 */ { "GIF GirlSexyAnimateddance", GifAnim, 123 },
/* 444 */ { "GIF green aurora",		 GifAnim, 124 },
/* 445 */ { "GIF multi aurora",		 GifAnim, 125 },
/* 446 */ { "GIF city aurora",		 GifAnim, 126 },
/* 447 */ { "GIF DJ",			 GifAnim, 127 },
/* 448 */ { "GIF color string spirals",	 GifAnim, 128 },
/* 449 */ { "GIF orange shapes spinout", GifAnim, 129 },
/* 450 */ { "GIF 3rdeye spin",		 GifAnim, 130 },
/* 451 */ { "GIF 8 fish spirals",	 GifAnim, 131 },
/* 452 */ { "GIF caniche",		 GifAnim, 132 },
/* 453 */ { "GIF yingyang",		 GifAnim, 133 },
/* 454 */ { "GIF color stars flash",	 GifAnim, 134 },
/* 455 */ { "GIF dancing pink back",	 GifAnim, 135 },
/* 456 */ { "GIF triangle merge",	 GifAnim, 136 },
/* 457 */ { "GIF green hal9000",	 GifAnim, 137 },
/* 458 */ { "GIF bird dance",		 GifAnim, 138 },
/* 459 */ { "GIF concentric lights",	 GifAnim, 139 },
/* 460 */ { "GIF spiral pentagon dance", GifAnim, 140 },
/* 461 */ { "GIF double stargate",	 GifAnim, 141 },
/* 462 */ { "GIF RGB smirout",		 GifAnim, 142 },
/* 463 */ { "GIF inca spiralin",	 GifAnim, 143 },
/* 464 */ { "GIF pacman",		 GifAnim, 144 },
/* 465 */ { "GIF purple hair spiralout", GifAnim, 145 },
/* 466 */ { "GIF flip triangles",	 GifAnim, 146 },
/* 467 */ { "GIF rgb color plates",	 GifAnim, 147 },
/* 468 */ { "GIF red round unfold",	 GifAnim, 148 },
/* 469 */ { "GIF triangrect shapes out", GifAnim, 149 },
/* 470 */ { "GIF light tunnel",		 GifAnim, 150 },
/* 471 */ { "GIF heart rotate",		 GifAnim, 151 },
/* 472 */ { "GIF colorflowers spiralout",GifAnim, 152 },
/* 473 */ { "GIF green mobius rotate",	 GifAnim, 153 },
/* 474 */ { "GIF cauliflower",		 GifAnim, 154 },
/* 475 */ { "GIF triple 3D smiley",	 GifAnim, 155 },
/* 476 */ { "GIF lightman running",	 GifAnim, 156 },
/* 477 */ { "GIF green zoomout lasers",	 GifAnim, 157 },
/* 478 */ { "GIF BW spiral out",	 GifAnim, 158 },
/* 479 */ { "GIF starship shooting",	 GifAnim, 159 },
/* 480 */ { "GIF blue smoke out",	 GifAnim, 160 },
/* 481 */ { "GIF red jacket dancer",	 GifAnim, 161 },
/* 482 */ { "GIF white grey smoke",	 GifAnim, 162 },
/* 483 */ { "GIF flowers spinout",	 GifAnim, 163 },
/* 484 */ { "GIF colors pulsing in out", GifAnim, 164 },
/* 485 */ { "GIF red smoke spiral in",	 GifAnim, 165 },
/* 486 */ { "GIF grey cubes tunnel",	 GifAnim, 166 },
/* 487 */ { "GIF blue amber juggler",	 GifAnim, 167 },
/* 488 */ { "GIF flying through pipes",	 GifAnim, 168 },
/* 489 */ { "GIF blue robot heart",	 GifAnim, 169 },
/* 490 */ { "GIF 3D Mobius loop",	 GifAnim, 170 },
/* 491 */ { "GIF endless corridor",	 GifAnim, 171 },
/* 492 */ { "GIF BW zoomout gears",	 GifAnim, 172 },
/* 493 */ { "GIF RGB toroid",		 GifAnim, 173 },
/* 494 */ { "GIF mushroom spots",	 GifAnim, 174 },
/* 495 */ { "GIF you rock",		 GifAnim, 175 },
/* 496 */ { "GIF morphing 3D shape",	 GifAnim, 176 },
/* 497 */ { "GIF flower petals",	 GifAnim, 177 },
/* 498 */ { "GIF eatme",		 GifAnim, 178 },
/* 499 */ { "GIF sparkling spiralin",	 GifAnim, 179 },
/* 500 */ { "GIF spingout RGB",		 GifAnim, 180 },
/* 501 */ { "GIF green cube mobius",	 GifAnim, 181 },
/* 502 */ { "GIF 3D green wheel ridge",	 GifAnim, 182 },
/* 503 */ { "GIF colorspiral zoomout",	 GifAnim, 183 },
/* 504 */ { "GIF spinning dancer",	 GifAnim, 184 },
/* 505 */ { "GIF color projectors",	 GifAnim, 185 },
/* 506 */ { "GIF sailormoon highdance",	 GifAnim, 186 },
/* 507 */ { "GIF smiling dancing girl",	 GifAnim, 187 },
/* 508 */ { "GIF coiling fern",		 GifAnim, 188 },
/* 509 */ { "GIF yellow lighthouse",	 GifAnim, 189 },
/* 510 */ { "GIF color pyramids",	 GifAnim, 190 },
/* 511 */ { "GIF tunnel spark dancer",	 GifAnim, 191 },
/* 512 */ { "GIF cube sphere pill",	 GifAnim, 192 },
/* 513 */ { "GIF hyperspace",		 GifAnim, 193 },
/* 514 */ { "GIF conifer zoom in",	 GifAnim, 194 },
/* 515 */ { "GIF 3D hypercube RGB",	 GifAnim, 195 },
/* 516 */ { "GIF grapefuit zoomin",	 GifAnim, 196 },
/* 517 */ { "GIF pink flaming circle",	 GifAnim, 197 },
/* 518 */ { "GIF center moving spiral",	 GifAnim, 198 },
/* 519 */ { "GIF hypnotoad",		 GifAnim, 199 },
/* 520 */ { "GIF pizza zoomin",		 GifAnim, 200 },
/* 521 */ { "GIF RGB spiralin",		 GifAnim, 201 },
/* 522 */ { "GIF bluebee zoomin",	 GifAnim, 202 },
/* 523 */ { "GIF green neutron star",	 GifAnim, 203 },
/* 524 */ { "GIF clock in",		 GifAnim, 204 },
/* 525 */ { "GIF piano zoomin",		 GifAnim, 205 },
/* 526 */ { "GIF puzzle spiralout",	 GifAnim, 206 },
/* 527 */ { "GIF shiny snail shell",	 GifAnim, 207 },
/* 528 */ { "GIF hypercube",		 GifAnim, 208 },
/* 529 */ { "GIF color dots spiralin",	 GifAnim, 209 },
/* 530 */ { "GIF 3D fractal roll",	 GifAnim, 210 },
/* 531 */ { "GIF Kaleidoscope spiral",	 GifAnim, 211 },
/* 532 */ { "GIF acid cat",		 GifAnim, 212 },
/* 533 */ { "GIF purple geometrical",	 GifAnim, 213 },
/* 534 */ { "GIF fly buildings",	 GifAnim, 214 },
/* 535 */ { "GIF pulsing color rects",	 GifAnim, 215 },
/* 536 */ { "GIF white geometric out",	 GifAnim, 216 },
/* 537 */ { "GIF color marble",		 GifAnim, 217 },
/* 538 */ { "GIF passionfruit zoomout",	 GifAnim, 218 },
/* 539 */ { "GIF I am drugs",		 GifAnim, 219 },
/* 540 */ { "GIF smileys spinout",	 GifAnim, 220 },
/* 541 */ { "GIF flyin cavern",		 GifAnim, 221 },
/* 542 */ { "GIF mario mushroom dance",	 GifAnim, 222 },
/* 543 */ { "GIF baby pig fall",	 GifAnim, 223 },
/* 544 */ { "GIF color shapes out",	 GifAnim, 224 },
/* 545 */ { "GIF blue cubes flyin",	 GifAnim, 225 },
/* 546 */ { "GIF triangles RGB out",	 GifAnim, 226 },
/* 547 */ { "GIF rubiks cube",		 GifAnim, 227 },
/* 548 */ { "GIF fractal2 zoom",	 GifAnim, 228 },
/* 549 */ { "GIF color sticks",		 GifAnim, 229 },
/* 550 */ { "GIF mushroom walk",	 GifAnim, 230 },
/* 551 */ { "GIF BW bubbles",		 GifAnim, 231 },
/* 552 */ { "GIF flying grass",		 GifAnim, 232 },
/* 553 */ { "GIF blue gecko dance",	 GifAnim, 233 },
/* 554 */ { "GIF dancing flames",	 GifAnim, 234 },
/* 555 */ { "GIF skeleton",		 GifAnim, 235 },
/* 556 */ { "GIF fly purple gates",	 GifAnim, 236 },
/* 557 */ { "GIF bluelady smoke",	 GifAnim, 237 },
/* 558 */ { "GIF sailor moon",		 GifAnim, 238 },
/* 559 */ { "GIF sailor moon2",          GifAnim, 239 },
/* 560 */ { "GIF eye",			 GifAnim, 240 },
/* 561 */ { "GIF blue shark dance",	 GifAnim, 241 },
/* 562 */ { "GIF blue dancer",		 GifAnim, 242 },
/* 563 */ { "GIF snoopdog dance",	 GifAnim, 243 },
/* 564 */ { "GIF walking dead",		 GifAnim, 244 },
/* 565 */ { "GIF street fighter",	 GifAnim, 245 },
/* 566 */ { "GIF Dreamstate 1",          GifAnim, 246 },
/* 567 */ { "GIF Dreamstate 2",          GifAnim, 247 },
/* 568 */ { "GIF Dreamstate 3",          GifAnim, 248 },
/* 569 */ { "GIF Dreamstate 4",          GifAnim, 249 },
/* 570 */ { "GIF 100% Trance",           GifAnim, 250 },
/* 571 */ { "GIF Trance no Microphone",  GifAnim, 251 },
/* 572 */ { "GIF TR Trance",             GifAnim, 252 },
/* 573 */ { "GIF Tiesto Trance",         GifAnim, 253 },
/* 574 */ { "GIF Fucking Trance",        GifAnim, 254 },
/* 575 */ { "GIF Fucking Trance2",       GifAnim, 255 },
    // 64 spare slots (576..639) for non-DJ 128x192 GIFs
/* 576 */ { "", NULL, 256 },
/* 577 */ { "", NULL, 257 },
/* 578 */ { "", NULL, 258 },
/* 579 */ { "", NULL, 259 },
/* 580 */ { "", NULL, 260 },
/* 581 */ { "", NULL, 261 },
/* 582 */ { "", NULL, 262 },
/* 583 */ { "", NULL, 263 },
/* 584 */ { "", NULL, 264 },
/* 585 */ { "", NULL, 265 },
/* 586 */ { "", NULL, 266 },
/* 587 */ { "", NULL, 267 },
/* 588 */ { "", NULL, 268 },
/* 589 */ { "", NULL, 269 },
/* 590 */ { "", NULL, 270 },
/* 591 */ { "", NULL, 271 },
/* 592 */ { "", NULL, 272 },
/* 593 */ { "", NULL, 273 },
/* 594 */ { "", NULL, 274 },
/* 595 */ { "", NULL, 275 },
/* 596 */ { "", NULL, 276 },
/* 597 */ { "", NULL, 277 },
/* 598 */ { "", NULL, 278 },
/* 599 */ { "", NULL, 279 },
/* 600 */ { "", NULL, 280 },
/* 601 */ { "", NULL, 281 },
/* 602 */ { "", NULL, 282 },
/* 603 */ { "", NULL, 283 },
/* 604 */ { "", NULL, 284 },
/* 605 */ { "", NULL, 285 },
/* 606 */ { "", NULL, 286 },
/* 607 */ { "", NULL, 287 },
/* 608 */ { "", NULL, 288 },
/* 609 */ { "", NULL, 289 },
/* 610 */ { "", NULL, 290 },
/* 611 */ { "", NULL, 291 },
/* 612 */ { "", NULL, 292 },
/* 613 */ { "", NULL, 293 },
/* 614 */ { "", NULL, 294 },
/* 615 */ { "", NULL, 295 },
/* 616 */ { "", NULL, 296 },
/* 617 */ { "", NULL, 297 },
/* 618 */ { "", NULL, 298 },
/* 619 */ { "", NULL, 299 },
/* 620 */ { "", NULL, 300 },
/* 621 */ { "", NULL, 301 },
/* 622 */ { "", NULL, 302 },
/* 623 */ { "", NULL, 303 },
/* 624 */ { "", NULL, 304 },
/* 625 */ { "", NULL, 305 },
/* 626 */ { "", NULL, 306 },
/* 627 */ { "", NULL, 307 },
/* 628 */ { "", NULL, 308 },
/* 629 */ { "", NULL, 309 },
/* 630 */ { "", NULL, 310 },
/* 631 */ { "", NULL, 311 },
/* 632 */ { "", NULL, 312 },
/* 633 */ { "", NULL, 313 },
/* 634 */ { "", NULL, 314 },
/* 635 */ { "", NULL, 315 },
/* 636 */ { "", NULL, 316 },
/* 637 */ { "", NULL, 317 },
/* 638 */ { "", NULL, 318 },
/* 639 */ { "", NULL, 319 },
    // FIF slots (640..679: 40 slots total, 20 free; grows upward)
/* 640 */ { "FIF Anna", GifAnim, 320 },
/* 641 */ { "FIF Anna2", GifAnim, 321 },
/* 642 */ { "FIF Anna3", GifAnim, 322 },
/* 643 */ { "FIF Anna4", GifAnim, 323 },
/* 644 */ { "FIF AmandaVH", GifAnim, 324 },
/* 645 */ { "FIF Thorgodofbass", GifAnim, 325 },
/* 646 */ { "FIF6", GifAnim, 326 },
/* 647 */ { "FIF7", GifAnim, 327 },
/* 648 */ { "FIF8", GifAnim, 328 },
/* 649 */ { "FIF9", GifAnim, 329 },
/* 650 */ { "FIF10", GifAnim, 330 },
/* 651 */ { "FIF11", GifAnim, 331 },
/* 652 */ { "FIF12", GifAnim, 332 },
/* 653 */ { "FIF13", GifAnim, 333 },
/* 654 */ { "FIF14", GifAnim, 334 },
/* 655 */ { "FIF15", GifAnim, 335 },
/* 656 */ { "FIF16", GifAnim, 336 },
/* 657 */ { "FIF17", GifAnim, 337 },
/* 658 */ { "FIF18", GifAnim, 338 },
/* 659 */ { "FIF19", GifAnim, 339 },
/* 660 */ { "", NULL, 340 },
/* 661 */ { "", NULL, 341 },
/* 662 */ { "", NULL, 342 },
/* 663 */ { "", NULL, 343 },
/* 664 */ { "", NULL, 344 },
/* 665 */ { "", NULL, 345 },
/* 666 */ { "", NULL, 346 },
/* 667 */ { "", NULL, 347 },
/* 668 */ { "", NULL, 348 },
/* 669 */ { "", NULL, 349 },
/* 670 */ { "", NULL, 350 },
/* 671 */ { "", NULL, 351 },
/* 672 */ { "", NULL, 352 },
/* 673 */ { "", NULL, 353 },
/* 674 */ { "", NULL, 354 },
/* 675 */ { "", NULL, 355 },
/* 676 */ { "", NULL, 356 },
/* 677 */ { "", NULL, 357 },
/* 678 */ { "", NULL, 358 },
/* 679 */ { "", NULL, 359 },
    // 60 spare slots before DJs (680..739; 80 total free between FIF and DJs)
/* 680 */ { "", NULL, 360 },
/* 681 */ { "", NULL, 361 },
/* 682 */ { "", NULL, 362 },
/* 683 */ { "", NULL, 363 },
/* 684 */ { "", NULL, 364 },
/* 685 */ { "", NULL, 365 },
/* 686 */ { "", NULL, 366 },
/* 687 */ { "", NULL, 367 },
/* 688 */ { "", NULL, 368 },
/* 689 */ { "", NULL, 369 },
/* 690 */ { "", NULL, 370 },
/* 691 */ { "", NULL, 371 },
/* 692 */ { "", NULL, 372 },
/* 693 */ { "", NULL, 373 },
/* 694 */ { "", NULL, 374 },
/* 695 */ { "", NULL, 375 },
/* 696 */ { "", NULL, 376 },
/* 697 */ { "", NULL, 377 },
/* 698 */ { "", NULL, 378 },
/* 699 */ { "", NULL, 379 },
/* 700 */ { "", NULL, 380 },
/* 701 */ { "", NULL, 381 },
/* 702 */ { "", NULL, 382 },
/* 703 */ { "", NULL, 383 },
/* 704 */ { "", NULL, 384 },
/* 705 */ { "", NULL, 385 },
/* 706 */ { "", NULL, 386 },
/* 707 */ { "", NULL, 387 },
/* 708 */ { "", NULL, 388 },
/* 709 */ { "", NULL, 389 },
/* 710 */ { "", NULL, 390 },
/* 711 */ { "", NULL, 391 },
/* 712 */ { "", NULL, 392 },
/* 713 */ { "", NULL, 393 },
/* 714 */ { "", NULL, 394 },
/* 715 */ { "", NULL, 395 },
/* 716 */ { "", NULL, 396 },
/* 717 */ { "", NULL, 397 },
/* 718 */ { "", NULL, 398 },
/* 719 */ { "", NULL, 399 },
/* 720 */ { "DJ 00", NULL, 400 },
/* 721 */ { "DJ 01", NULL, 401 },
/* 722 */ { "DJ 02", NULL, 402 },
/* 723 */ { "DJ 03", NULL, 403 },
/* 724 */ { "DJ 04", NULL, 404 },
/* 725 */ { "DJ 05", NULL, 405 },
/* 726 */ { "DJ 06", NULL, 406 },
/* 727 */ { "DJ 07", NULL, 407 },
/* 728 */ { "DJ 08", NULL, 408 },
/* 729 */ { "DJ 09", NULL, 409 },
/* 730 */ { "DJ 10", NULL, 410 },
/* 731 */ { "DJ 11", NULL, 411 },
/* 732 */ { "DJ 12", NULL, 412 },
/* 733 */ { "DJ 13", NULL, 413 },
/* 734 */ { "DJ 14", NULL, 414 },
/* 735 */ { "DJ 15", NULL, 415 },
/* 736 */ { "DJ 16", NULL, 416 },
/* 737 */ { "DJ 17", NULL, 417 },
/* 738 */ { "DJ 18", NULL, 418 },
/* 739 */ { "DJ 19", NULL, 419 },
// dupe all the lines, cut out just the GIF text, sort, and square paste back
/* 740 */ { "GIF 4 Strings",           GifAnim, 420 },
/* 741 */ { "GIF 7lions",              GifAnim, 421 },
/* 742 */ { "GIF Above and Beyond",    GifAnim, 422 },
/* 743 */ { "GIF Afik Cohen",          GifAnim, 423 },
/* 744 */ { "GIF Alessandra Roncone",  GifAnim, 424 },
/* 745 */ { "GIF Alex MORPH",          GifAnim, 425 },
/* 746 */ { "GIF Allen Watts",         GifAnim, 426 },
/* 747 */ { "GIF Alpha9",              GifAnim, 427 },
/* 748 */ { "GIF Alvin",               GifAnim, 428 },
/* 749 */ { "GIF Aly & Fila Fadi",     GifAnim, 429 },
/* 750 */ { "GIF Aly & Fila Logo",     GifAnim, 430 },
/* 751 */ { "GIF Aname",               GifAnim, 431 },
/* 752 */ { "GIF Andrew Rayel",        GifAnim, 432 },
/* 753 */ { "GIF Andy Moor",           GifAnim, 433 },
/* 754 */ { "GIF Armin Logo",          GifAnim, 434 },
/* 755 */ { "GIF Astrix",              GifAnim, 435 },
/* 756 */ { "GIF ATB",                 GifAnim, 436 },
/* 757 */ { "GIF AvB",                 GifAnim, 437 },
/* 758 */ { "GIF Ben Gold",            GifAnim, 438 },
/* 759 */ { "GIF Ben Nicky",           GifAnim, 439 },
/* 760 */ { "GIF Billy Gillies",       GifAnim, 440 },
/* 761 */ { "GIF Blastoyz",            GifAnim, 441 },
/* 762 */ { "GIF Blur",                GifAnim, 442 },
/* 763 */ { "GIF Bryan Kearney",       GifAnim, 443 },
/* 764 */ { "GIF BT",                  GifAnim, 444 },
/* 765 */ { "GIF Chicane",             GifAnim, 445 },
/* 766 */ { "GIF Ciaran McCauley",     GifAnim, 446 },
/* 767 */ { "GIF Cold Blue",           GifAnim, 447 },
/* 768 */ { "GIF Cosmic Gate",         GifAnim, 448 },
/* 769 */ { "GIF Craig Connelly",      GifAnim, 449 },
/* 770 */ { "GIF Crystal Method",      GifAnim, 450 },
/* 771 */ { "GIF Dash Berlin",         GifAnim, 451 },
/* 772 */ { "GIF Dave Dresden",        GifAnim, 452 },
/* 773 */ { "GIF David Forbes",        GifAnim, 453 },
/* 774 */ { "GIF Daxson",              GifAnim, 454 },
/* 775 */ { "GIF Emma Hewitt",         GifAnim, 455 },
/* 776 */ { "GIF Eric Prydz",          GifAnim, 456 },
/* 777 */ { "GIF FactorB",             GifAnim, 457 },
/* 778 */ { "GIF Ferry Corsten",       GifAnim, 458 },
/* 779 */ { "GIF Ferry Tayle",         GifAnim, 459 },
/* 780 */ { "GIF Gareth Emery",        GifAnim, 460 },
/* 781 */ { "GIF Genix",               GifAnim, 461 },
/* 782 */ { "GIF Giuseppe",            GifAnim, 462 },
/* 783 */ { "GIF Giuseppe Logo",       GifAnim, 463 },
/* 784 */ { "GIF Haliene",             GifAnim, 464 },
/* 785 */ { "GIF Ilan Bluestone",      GifAnim, 465 },
/* 786 */ { "GIF JES",                 GifAnim, 466 },
/* 787 */ { "GIF JOC",                 GifAnim, 467 },
/* 788 */ { "GIF Johan Gielen",        GifAnim, 468 },
/* 789 */ { "GIF John 00 Flemming",    GifAnim, 469 },
/* 790 */ { "GIF Judge Jules",         GifAnim, 470 },
/* 791 */ { "GIF Khromata",            GifAnim, 471 },
/* 792 */ { "GIF Lange",               GifAnim, 472 },
/* 793 */ { "GIF Liquid Soul",         GifAnim, 473 },
/* 794 */ { "GIF Lostly",              GifAnim, 474 },
/* 795 */ { "GIF Maddix",              GifAnim, 475 },
/* 796 */ { "GIF Mark Sixma",          GifAnim, 476 },
/* 797 */ { "GIF Markus Schulz",       GifAnim, 477 },
/* 798 */ { "GIF Marlo",               GifAnim, 478 },
/* 799 */ { "GIF Mauro Picotto",       GifAnim, 479 },
/* 800 */ { "GIF MIKE Push",           GifAnim, 480 },
/* 801 */ { "GIF Miyuki",              GifAnim, 481 },
/* 802 */ { "GIF Monique",             GifAnim, 482 },
/* 803 */ { "GIF Nifra",               GifAnim, 483 },
/* 804 */ { "GIF Nilsix",              GifAnim, 484 },
/* 805 */ { "GIF Orjan Nilsen",        GifAnim, 485 },
/* 806 */ { "GIF Orkidea",             GifAnim, 486 },
/* 807 */ { "GIF Paul Oakenfold",      GifAnim, 487 },
/* 808 */ { "GIF Paul Van Dyk",        GifAnim, 488 },
/* 809 */ { "GIF RAM",                 GifAnim, 489 },
/* 810 */ { "GIF RDR Logo",            GifAnim, 490 },
/* 811 */ { "GIF Reality Test",        GifAnim, 491 },
/* 812 */ { "GIF Richard Durand",      GifAnim, 492 },
/* 813 */ { "GIF Rinaly",              GifAnim, 493 },
/* 814 */ { "GIF Roger_Shah",          GifAnim, 494 },
/* 815 */ { "GIF Roman Messer",        GifAnim, 495 },
/* 816 */ { "GIF RubenDeRonde",        GifAnim, 496 },
/* 817 */ { "GIF Sean Tyas",           GifAnim, 497 },
/* 818 */ { "GIF Solarstone",          GifAnim, 498 },
/* 819 */ { "GIF Somna",               GifAnim, 499 },
/* 820 */ { "GIF Sony",                GifAnim, 500 },
/* 821 */ { "GIF Susana",              GifAnim, 501 },
/* 822 */ { "GIF Talla-2XLC",          GifAnim, 502 },
/* 823 */ { "GIF Thrillseekers",       GifAnim, 503 },
/* 824 */ { "GIF Tiesto",              GifAnim, 504 },
/* 825 */ { "GIF Trancewax",           GifAnim, 505 },
/* 826 */ { "GIF Triode",              GifAnim, 506 },
/* 827 */ { "GIF Ulrich",              GifAnim, 507 },
/* 828 */ { "GIF Vini Vici",           GifAnim, 508 },
/* 829 */ { "GIF WhiteNo1se",          GifAnim, 509 },
/* 830 */ { "GIF Will Atkinson",       GifAnim, 510 },
/* 831 */ { "GIF Xijaro Anthony",      GifAnim, 511 },
/* 832 */ { "GIF Xijaro n Pitch",      GifAnim, 512 },
/* 833 */ { "GIF Yoji Biomehanika",    GifAnim, 513 },
// Last, do not move/resort (enabled in demo_map.txt so DEMO_LAST_IDX covers all DJs)
/* 834 */ { "GIF Superstrings",       GifAnim, 514 }, // on for earlier demos to work
    // If you add elements past 834, please update DEMO_ARRAY_SIZE
};

void matrix_change(int16_t demo, bool directmap=false, int16_t loop=-1) {
    // Reset passthrough from previous demo
    matrix->setPassThruColor();
    // Clear screen when changing demos.
    matrix->clear();
    // this ensures the next demo returns the number of times it should loop
    MATRIX_LOOP = loop;
    MATRIX_RESET_DEMO = true;

    MS_Print(); Serial.print("got matrix_change code ");
    Serial.print(demo);
    // demo is the requested demo index in the demo_mapping array or prev/next
    // demo_mapping is filled in by read_config_index as per demo_map.txt
    // demo goes into MATRIX_STATE and is the index to look up in demo_mapping array
    // result is MATRIX_DEMO and is the actual demo# in demo_list array
    // Caller can also decide to bypass demo_mapping by setting directmap
    if (directmap) {
	// bypass MATRIX_STATE (which will now be incorrect) and point directly
	// to the desired demo without going though demo_mapping array.
	if (demo < 0 || demo >= DEMO_ARRAY_SIZE) {
	    Serial.print(" ERROR: out of range directmap demo ");
	    Serial.println(demo);
	    web_add_error("Out-of-range directmap demo %d (max %u)", demo, DEMO_ARRAY_SIZE - 1);
	    demo = 0;
	}
	MATRIX_DEMO = demo;
	MATRIX_STATE = demo_mapping[MATRIX_DEMO].reverse;
	if (MATRIX_LOOP==-1) MATRIX_LOOP = 100;
    } else {
	if (demo != DEMO_PREV && demo != DEMO_NEXT) MATRIX_STATE = demo;

	#ifdef NEOPIXEL_PIN
	// special one key press where demos are shown forever and next goes back to the normal loop
	if ((demo >= 0 && demo < DEMO_NEXT) && MATRIX_LOOP==-1) MATRIX_LOOP = 9999;
	#endif
	Serial.print(", switching to index ");
	if (demo >= DEMO_TEXT_FIRST && demo <= DEMO_TEXT_LAST) {
	    Serial.print(MATRIX_STATE);
	    MATRIX_DEMO = MATRIX_STATE;
	} else {
#ifdef NEOPIXEL_PIN
            // On ESP32, we cannot output a very long line or it will crash the buffer 
            // of rPi reading it and not able to parse super long lines
            uint8_t demos_tried = 0;
#endif
	    uint16_t checked = 0;
	    do {
		if (++checked > DEMO_LAST_IDX + 3) {
		    Serial.println(" ERROR: no enabled demo in current subset!");
		    web_add_error("No enabled demo in subset %u (panel conf %u)", SHOW_DEMO_SUBSET, PANELCONFNUM);
		    MATRIX_DEMO = 0;
		    break;
		}
		// Otherwise prev/next go to the next demo
		if (demo==DEMO_PREV) if (MATRIX_STATE-- == 0) MATRIX_STATE = DEMO_LAST_IDX;
		if (demo==DEMO_NEXT) if (++MATRIX_STATE > DEMO_LAST_IDX) MATRIX_STATE = 0;

		MATRIX_STATE = (MATRIX_STATE % (DEMO_LAST_IDX+1));
		Serial.print(MATRIX_STATE);
		MATRIX_DEMO = demo_mapping[MATRIX_STATE].mapping;
		if (demo_list[demoidx(MATRIX_DEMO)].func != NULL) {
		    if (SHOW_DEMO_SUBSET == 1) {
			Serial.print(" (bestof1 mode) ");
			if (demo_mapping[MATRIX_STATE].enabled[PANELCONFNUM] & 2) break;
		    } else if (SHOW_DEMO_SUBSET == 2) {
			Serial.print(" (bestof2 mode) ");
			if (demo_mapping[MATRIX_STATE].enabled[PANELCONFNUM] & 4) break;
		    } else if (SHOW_DEMO_SUBSET == 3) {
			Serial.print(" (bestof3 mode) ");
			if (demo_mapping[MATRIX_STATE].enabled[PANELCONFNUM] & 8) break;
		    } else {
			Serial.print(" (full mode) ");
			if (demo_mapping[MATRIX_STATE].enabled[PANELCONFNUM] & 1) break;
		    }
		}
		// If we're here for a demo # that doesn't exist, looping will not change
		// the demo number, so force a change.
		if (demo != DEMO_PREV && demo != DEMO_NEXT) MATRIX_STATE++;
#ifdef NEOPIXEL_PIN
                if (demos_tried++ == 10) {
                    demos_tried = 1;
                    Serial.println("");
                }
#endif
	    } while (1);
	}
	Serial.print(", mapped to matrix demo ");
	Serial.print(MATRIX_DEMO);
    }
    #ifdef ARDUINOONPC
	// if we are connected to a remote device, let it change patterns for us
	if (ttyfd >= 0 && esp32_connected) MATRIX_LOOP = 999;
    #endif
    Serial.print(" (");
    Serial.print(demo_list[demoidx(MATRIX_DEMO)].name);
    Serial.print(") loop ");
    Serial.println(MATRIX_LOOP);
    Serial.println();
    #ifndef ARDUINOONPC
	Serial.printf("\r\n|D:%3d\r\n", MATRIX_DEMO);
	Serial.flush();

        #ifdef WIFI
            if (!WIFI_SLAVE_MODE) {
                String demo_str = String(MATRIX_DEMO);
                send_to_slaves(demo_str.c_str());
            }

            // We changed the current demo, update the selection in the big dropdown
            rebuild_main_page();
        #endif
    #endif

}



void Matrix_Handler() {
    static uint32_t count = 0;
    static uint32_t count_last = 0;
    static uint32_t time_last = 0;
    uint32_t time_now = millis();
    uint8_t ret;

    count++;
    if (time_now - time_last > 1000) {
	static uint16_t cnt = 0;
	// Note that the matrix_handler FPS is what fills the framebuffer.
	// How quickly the framebuffer memory is pushed to the display,
	// depends on the display, used and its capabilities. Ideally
	// it'll be more than 50fps (especially for any display like
	// RGBPanels where pixels get turned off between refreshes)
	LAST_FPS = (count - count_last) * 1000 / (time_now - time_last);
	// Display on serial every 10 seconds
	if (cnt++ % 10 == 0) {
#ifdef ESP32
    // in dumb framebuffer mode with no output, FPS does not matter
    #ifndef FRAMEBUFFER
	    Serial.print("avg freq of matrix handler compared to theorical 50 fps: ");
	    Serial.print(LAST_FPS);
	    Serial.print(", backend_fps: ");
	    Serial.println(matrix->backend_fps());
    #endif
#endif
	}
	time_last = time_now;
	count_last = count;
    }


    Demo_Entry demo_entry = demo_list[demoidx(MATRIX_DEMO)];
    if (! demo_entry.func) {
	Serial.print(">>> ERROR: No demo for ");
	Serial.println(MATRIX_DEMO);
	web_add_error("NULL demo func for demo %u", MATRIX_DEMO);
	matrix_change(DEMO_NEXT);
	goto exit;
    }

    ret = demo_entry.func(demo_entry.arg);
    // on first run, say how many times to run loop
    if (MATRIX_LOOP == -1) MATRIX_LOOP = ret;
    // return 0 to end one loop of the demo
    if (ret) goto exit;

    MATRIX_RESET_DEMO = true;
    MS_Print(); Serial.print("Done with demo ");
    Serial.print(MATRIX_DEMO);
    Serial.print(" loop ");
    Serial.println(MATRIX_LOOP);
    if (--MATRIX_LOOP > 0) return;
    matrix_change(DEMO_NEXT);

    exit:
    return;
}

// ---------------------------------------------------------------------------
// Strip Code
// ---------------------------------------------------------------------------

#ifdef NEOPIXEL_PIN
void leds_show() {
    FastLED.show();
}
void leds_setcolor(uint16_t i, uint32_t c) {
    leds[i] = c;
}
#endif // NEOPIXEL_PIN

uint8_t current_brightness = DFL_MATRIX_BRIGHTNESS_LEVEL;
void change_brightness(int8_t change, bool absolute=false) {
    uint8_t &brightness = current_brightness;
    static int32_t last_brightness_change = 0 ;
    static bool firsttime = true ;

    if (firsttime) 
    {
	firsttime=false;
    } else if (!absolute && millis() - last_brightness_change < 300) {
	Serial.print("Too soon... Ignoring brightness change from ");
	Serial.println(brightness);
	Serial.println();
	return;
    }
    last_brightness_change = millis();
    if (absolute) {
	brightness = constrain(change, 0, 8);
    } else {
	brightness = constrain(brightness + change, 0, 8);
    }
    led_brightness = min((1 << (brightness+1)) - 1, 255);
    if (! brightness) led_brightness = 0;
#ifndef FASTLED_NEOMATRIX
    FastLED.setBrightness(led_brightness);
#endif

    // rgbpanels are dim, bump up brightness
    #if defined(GFXDISPLAY_M128BY192ABCPWM) || defined(GFXDISPLAY_128BY128ABC_PWM6373_SR1) || defined(GFXDISPLAY_128BY128ABC_PWM6373)
        // PWM panels are brighter, let's not bump up as much here
        uint8_t rgbpanel_brightness = 31+min( (1 << (brightness)), 224);
    #else
        uint8_t rgbpanel_brightness = 31+min( (1 << (brightness+2)), 224);
    #endif
    // neopixels are bright, we tone brightness down
    matrix_brightness = brightness ? ((1 << (brightness-1)) - 1) : 0;
    if (! brightness) { matrix_brightness = 0; rgbpanel_brightness = 0; }

    Serial.print("Changing brightness ");
    Serial.print(change);
    Serial.print(" to level ");
    Serial.print(brightness);
    Serial.print(" led value: ");
    Serial.print(led_brightness);
    Serial.print(" / RGBPanel value: ");
    Serial.print(rgbpanel_brightness);
    Serial.print(" / neomatrix value: ");
    Serial.println(matrix_brightness);
    Serial.printf("\r\n|B:%d\r\n", brightness);
#ifdef WIFI
    Serial.flush();
    // We changed the current brightness, update the selection in the big dropdown
    rebuild_main_page();
#endif
#ifdef SMARTMATRIX
    matrixLayer.setBrightness(rgbpanel_brightness);
#elif defined(RPIRGBPANEL)
    matrix->setBrightness(rgbpanel_brightness);
#else
    // This is needed if using the ESP32 driver but won't work
    // if using 2 independent fastled strips (1D + 2D matrix)
    matrix->setBrightness(matrix_brightness);
#endif
    // TODO: brightness on rPi (ArduinoOnPC)

}

void change_speed(int8_t change, bool absolute=false) {
    static uint32_t last_speed_change = 0 ;

    if (!absolute && millis() - last_speed_change < 200) {
	Serial.print("Too soon... Ignoring speed change from ");
	Serial.println(strip_speed);
	return;
    }
    last_speed_change = millis();

    Serial.print("Changing speed ");
    Serial.print(strip_speed);
    Serial.print(" to new speed ");
    if (absolute) {
	strip_speed = change;
    } else {
	strip_speed = constrain(strip_speed + change, 1, 100);
    }
    Serial.println(strip_speed);
    Serial.printf("\r\n|S:%3d\r\n", strip_speed);
#ifdef WIFI
    Serial.flush();
    // We changed the current speed, update the selection in the big dropdown
    rebuild_main_page();
#endif
}

// Allow checking for a startup pause command ('p' or 'w') over serial
uint8_t check_startup_serial() {
    char readchar;

    if (Serial.available()) readchar = Serial.read(); else readchar = 0;
    if (readchar == 'p') { Serial.println("Got serial 'p'"); return 1; }
    if (readchar == 'w') { Serial.println("Got serial 'w'"); return 2; }
    return 0;
}

void process_config(bool show_summary=false) {
    DEMO_CNT = 0;
    BEST_CNT = 0;
    DEMO_LAST_IDX = 0;
    uint8_t subset_mask = (SHOW_DEMO_SUBSET <= 3) ? (uint8_t)(1u << SHOW_DEMO_SUBSET) : 1u;
    uint16_t first_any = 0;

    for (uint16_t index = 0; index <= CFG_LAST_INDEX; index++) {
	if (demo_mapping[index].enabled[PANELCONFNUM] & 2) BEST_CNT++;
	// keep track of the highest demo index for modulo in matrix_change
	if (demo_mapping[index].enabled[PANELCONFNUM]) {
	    if (!first_any) first_any = index;
	    if (!MATRIX_STATE && (demo_mapping[index].enabled[PANELCONFNUM] & subset_mask)) MATRIX_STATE = index;
	    DEMO_CNT++;
	    DEMO_LAST_IDX = index;
	    //Serial.print(index); Serial.print(" "); Serial.print(DEMO_CNT); Serial.print(" "); Serial.println(DEMO_LAST_IDX);
	}
    }
    if (!MATRIX_STATE && first_any) MATRIX_STATE = first_any;
    if (show_summary) {
	Serial.println("vvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvv");
	Serial.print("Number of Demos enabled: ");
	Serial.print(DEMO_CNT);
	Serial.print(". Number of Best Demos: ");
	Serial.println(BEST_CNT);
	Serial.print("Number of lines in CFG File: ");
	Serial.print(CFG_LAST_INDEX + 1);
	Serial.print(". Last Playable Demo idx: ");
	Serial.print(DEMO_LAST_IDX);
	Serial.print(". Next Demo to play: ");
	Serial.println(MATRIX_STATE);
	Serial.println("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^");
    }
}



void changeBestOf(uint8_t bestof) {
    if (bestof > 3) bestof = 3;
    SHOW_DEMO_SUBSET = bestof;
#ifdef WIFI
    rebuild_main_page();
    rebuild_advanced_page();
#endif
}

void changePanelConf(uint8_t conf ) {
    if (conf >= CONFIGURATIONS) return;
    Serial.print("ChangePanel to conf ");
    Serial.println(panelconfnames[conf]);
    PANELCONFNUM = conf;
    process_config(true);
#ifdef WIFI
    rebuild_main_page();
    rebuild_advanced_page();
#endif
}


#ifdef ARDUINOONPC
void rpi_display_iphostname() {
    String esp_info = String(ttyusbbuf + 3);
    esp_info.replace("\\", "\n");
    String local_ip = String(rPI_IP);
    local_ip.trim();
    DISPLAYTEXT = String("ESP32:\n") + esp_info + "local:\n" + local_ip;
    Serial.print("Got IP & Hostname from: ");
    Serial.println(DISPLAYTEXT);
    Serial.print("|T:");
    Serial.println(DISPLAYTEXT);
    matrix_change(DEMO_TEXT_INPUT, false, 100);
}

void handle_rpi_serial_cmd() {
    char numbuf[4];

    if (! strncmp(ttyusbbuf, "|St", 3)) {
	Serial.println("Got ESP32 start");
        send_esp32_init();
    }
    if (! strncmp(ttyusbbuf, "|D:", 3)) {
	int num;
	strncpy(numbuf, ttyusbbuf+3, 3);
	numbuf[3] = 0;
	num = atoi(numbuf);
	printf("Got direct mapped demo %d\n", num);
        if (! ignore_serial_pattern_change) {
            matrix_change(num, true);
        } else { 
            Serial.print("IGNORING CHANGE to "); 
            Serial.println(num); 
        }
    }
    if (! strncmp(ttyusbbuf, "|B:", 3)) {
	int num;
	strncpy(numbuf, ttyusbbuf+3, 1);
	numbuf[1] = 0;
	num = atoi(numbuf);
	printf("Got brightness %d\n", num);
	change_brightness(num, true);
    }
    if (! strncmp(ttyusbbuf, "|I:", 3)) {
        rpi_display_iphostname();
        rPi_send_IP_to_ESP32();
    }
    // Allow ESP32 to send string to rPi
    if (! strncmp(ttyusbbuf, "|T:", 3)) {
	DISPLAYTEXT = String(ttyusbbuf+3);
	Serial.print("Got string to display: ");
	Serial.print(DISPLAYTEXT);
    }
    if (! strncmp(ttyusbbuf, "|RS", 3)) {
	Serial.println("Got restart");
	exit(0);
    }
    if (! strncmp(ttyusbbuf, "|RB", 3)) {
	Serial.println("Got reboot");
	system("/root/rebootme");
    }
    if (! strncmp(ttyusbbuf, "|zz", 3)) {
	Serial.println("Switching to rotating text");
	ROTATE_TEXT = true;
    }
    if (! strncmp(ttyusbbuf, "|ZZ", 3)) {
	Serial.println("Switching to stable text for pictures");
	ROTATE_TEXT = false;
    }
    if (! strncmp(ttyusbbuf, "|yy", 3)) {
	Serial.println("Switching to scrolling images");
	SCROLL_IMAGE = true;
    }
    if (! strncmp(ttyusbbuf, "|YY", 3)) {
	Serial.println("Switching to stable images for pictures");
	SCROLL_IMAGE = false;
    }
}
#endif

void Serial_Handler() {
    // needs 64bits for slave IPs sent as patterns and that are 33 bits
    uint64_t new_pattern = 0;
    char readchar = 0;
    static bool remotesend = false;
    #ifdef WIFIREMOTE4RPI
    static bool startcmd = false;
    #else
    static bool startcmd = true;
    #endif

    // on rPi, we accept 'serial' (really tty) input right away
    #if defined(ARDUINOONPC)
    static bool rpireadserialcmd = false;
    static char *ptr = ttyusbbuf;
    #endif

    // Serial.read on rPi actually reads from STDIN (ssh)
    // rPi gets remote serial commands from /dev/ttyUSB at end of main loop
    if (Serial.available()) { 
	readchar = Serial.read();
	if (readchar) {

	    if (readchar == '|' && !startcmd) {
		Serial.println("Got remote serial start from rPi");
		startcmd = true;
		RpiRemote = true;
	    }
            // I think this was a protection against crap sent from the
            // console, but at the same time it prevents the slave ESP32
            // from sending its IP. I'm going to try disabling this.
            // arduino serial console sends 'bytes lar...' which causes reboot
	    //if (! startcmd) { Serial.println("Ignoring input without startcmd |St"); goto endserial; }

	    #ifdef ARDUINOONPC
		// Allow feeding rPi commands that would normally be received over ttyUSB*
		if (readchar == '|') rpireadserialcmd = true;

		if (rpireadserialcmd) {
		    // Note that there is a race condition between this and ttyUSB read, they both write in the
		    // same buffer. The good news is that arduino emulation sends all characters on a line all at once
		    // so this reduces the race. Also, this is really meant to be used for debugging when most of the
		    // time the ESP32 isn't even plugged in, so there will be no race.
		    if (readchar == '\r') goto endserial;
		    if (readchar == '\n' ) {
			ptr[0] = readchar;
			ptr[1] = 0;
			// reset pointer for next time
			ptr = ttyusbbuf;
			printf("RPI received serial cmd: %s", ttyusbbuf);
			rpireadserialcmd = false;
			handle_rpi_serial_cmd();
			goto endserial;
		    }
		    if (readchar == '\\') readchar = '\n';
		    if ((size_t)(ptr - ttyusbbuf) < (RPISERIALINPUTSIZE - 2)) {
			ptr[0] = readchar;
			ptr[1] = 0;
			ptr++;
		    } else {
			ptr = ttyusbbuf;
			ptr[0] = 0;
		    }
		    goto endserial;
		}
	    #endif

	    // Feeding a number either tells us what pattern to change to or feeds a remote IP
	    while ((readchar >= '0') && (readchar <= '9')) {
		new_pattern = 10 * new_pattern + (readchar - '0');
		readchar = 0;
#ifndef ARDUINOONPC
                // avoid cutting stream in two due to micro delay from linux sender
		if (!Serial.available()) delayMicroseconds(200);
#endif
		if (Serial.available()) readchar = Serial.read();
	    }
            #ifdef WIFI
            // ignore ESP> [146477][D][NetworkClient.cpp
            // IP has at least 4 bytes
            // gathers slave IPs and rPi IP
            if (parse_new_IP(new_pattern)) goto endserial; 
            #endif

            if (new_pattern && !startcmd) { 
                Serial.printf("Ignoring pattern %llu before receiving |St\r\n", (unsigned long long)new_pattern);
                goto endserial; 
            }
	    if (new_pattern > DEMO_LAST_IDX) new_pattern = 0;
	    if (new_pattern) {
		Serial.print("Got new");
		Serial.print(remotesend?" REMOTE":"");
		Serial.print(" pattern via serial ");
		Serial.println(new_pattern);
		#ifdef ARDUINOONPC
		if (remotesend) {
		    send_serial(String(new_pattern).c_str());
		    remotesend = false;
		} else
		#endif
                matrix_change(new_pattern, true);
	    } else {
		if (readchar != '\n' && readchar != '\r') {
		    Serial.print("Got serial char '");
		    Serial.print(readchar);
		    Serial.println("'");
		}
	    }

	    #ifdef ARDUINOONPC
		// Remotesend shouldn't be needed for commands as all commands have an rPI resent
		// equivalent
		if (remotesend) { 
		    char str[]= { readchar, 0 };
		    remotesend = false; 
		    Serial.print("ESP => forward "); 
		    Serial.print(readchar); 
		    send_serial((const char *) str);
		    goto endserial;
		} 

	    #endif

	    if (readchar == '\n') { goto endserial; }
	    if (readchar == '\r') { goto endserial; }
	    
            if (readchar && !startcmd) { Serial.printf("Ignoring %c before receiving |St\r\n", readchar); goto endserial; }
	    else if (readchar == 'h') { help(); goto endserial; }
	    else if (readchar == 'n') { Serial.println("Serial => next");	matrix_change(DEMO_NEXT); goto endserial; }
	    else if (readchar == 'p') { Serial.println("Serial => previous");   matrix_change(DEMO_PREV); goto endserial; }
	    else if (readchar == 'l') { Serial.println("Serial => Bestof3");	changeBestOf(3); goto endserial; }
	    else if (readchar == 'k') { Serial.println("Serial => Bestof2");	changeBestOf(2); goto endserial; }
	    else if (readchar == 'j') { Serial.println("Serial => Bestof1");	changeBestOf(1); goto endserial; }
	    else if (readchar == 'a') { Serial.println("Serial => All Demos");  changeBestOf(0); goto endserial; }
	    else if (readchar == 'z') { Serial.println("Serial => Rotating Text"); ROTATE_TEXT = true; goto endserial; }
	    else if (readchar == 'Z') { Serial.println("Serial => Stable Text");   ROTATE_TEXT = false; goto endserial; }
	    else if (readchar == 't') { Serial.println("Serial => text thankyou"); matrix_change(DEMO_TEXT_THANKYOU); goto endserial; }
	    else if (readchar == 'f') { SHOW_LAST_FPS = !SHOW_LAST_FPS; goto endserial; }
	    else if (readchar == '=') { Serial.println("Serial => keep demo?"); MATRIX_LOOP = MATRIX_LOOP > 1000 ? 3 : 9999; goto endserial; }
	    else if (readchar == '-') { Serial.println("Serial => dim"   );	change_brightness(-1); goto endserial; }
	    else if (readchar == '+') { Serial.println("Serial => bright");	change_brightness(+1); goto endserial; }
            else { Serial.printf("'%c': Not ESP32+RPi command\r\n", readchar); }

            // These commands will only work with R+cmd
            #ifdef NVRAM
            if (process_nvram_serial(readchar)) goto endserial;
            Serial.printf("'%c': Not NVRAM command\r\n", readchar);
            #endif

            // We may wonder, why do we need all these alternate letters on Rpi, can't we just read 'n' and resend to ESP32?
            // the answer is No, because on rPi, do you want to advance the rPi demo ('n') or the ESP32 demo ('N')?
	#ifdef ARDUINOONPC
	    if (readchar == 's') { Serial.println("Send rPi IP to ESP32"); rPi_send_IP_to_ESP32(); goto endserial; }
	    else if (readchar == '<') { Serial.println("ESP => dim"   );        send_serial("-"); change_brightness(-1); goto endserial; }
	    else if (readchar == '>') { Serial.println("ESP => bright");        send_serial("+"); change_brightness(+1); goto endserial; }
	    else if (readchar == 'F') { Serial.println("ESP => togglefps");	send_serial("f"); SHOW_LAST_FPS = !SHOW_LAST_FPS; goto endserial; }
	    else if (readchar == 'L') { Serial.println("ESP => Bestof3");	send_serial("l"); changeBestOf(3); goto endserial; }
	    else if (readchar == 'K') { Serial.println("ESP => Bestof2");	send_serial("k"); changeBestOf(2); goto endserial; }
	    else if (readchar == 'J') { Serial.println("ESP => Bestof1");	send_serial("j"); changeBestOf(1); goto endserial; }
	    else if (readchar == 'A') { Serial.println("ESP => All Demos");	send_serial("a"); changeBestOf(0); goto endserial; }
	    else if (readchar == 'B') { Serial.println("ESP => ChangePanel2");  changePanelConf(2); send_serial("b"); goto endserial; }
	    else if (readchar == 'C') { Serial.println("ESP => ChangePanel3");  changePanelConf(3); send_serial("c"); goto endserial; }
	    else if (readchar == 'D') { Serial.println("ESP => ChangePanel4");  changePanelConf(4); send_serial("d"); goto endserial; }
	    else if (readchar == 'E') { Serial.println("ESP => ChangePanel5");  changePanelConf(5); send_serial("e"); goto endserial; }

            // Any unmapped ESP32 command on Pi can be sent with R+cmd
	    else if (readchar == 'R') { Serial.println("ESP => send next number/char");  remotesend = true; goto endserial; }

	    else if (readchar == 'N') { Serial.println("ESP => next");		send_serial("n"); goto endserial; }
	    else if (readchar == 'P') { Serial.println("ESP => previous");	send_serial("p"); goto endserial; }
	    else if (readchar == '_') { Serial.println("ESP => Keep Demo?");    send_serial("="); goto endserial; }
            // 'r' and 'i' are example of re-using the same letter because they have no funtion locally on rPi
	    else if (readchar == 'r') { Serial.println("ESP => Reboot");	send_serial("r"); goto endserial; }
	    else if (readchar == 'i') { Serial.println("ESP => ShowIP");	send_serial("i"); goto endserial; }
	    else if (readchar == '@') { Serial.println("Toogle RPI Ignore Demo Change"); ignore_serial_pattern_change = !ignore_serial_pattern_change ; goto endserial; }
	    // Don't use a character that can be easily received by ESP32
	    else if (readchar == '~') { Serial.println("exit");			exit(0); goto endserial; }
            else { Serial.printf("'%c': Not an Rpi command\r\n", readchar); }
	#else
            // Any of these can be sent from rPI console by sending R + x, like Ri
	    if (readchar == 'r') { Serial.println("Reboot"); reboot(); goto endserial; }
	    else if (readchar == 'b') { changePanelConf(2); goto endserial; }
	    else if (readchar == 'c') { changePanelConf(3); goto endserial; }
	    else if (readchar == 'd') { changePanelConf(4); goto endserial; }
	    else if (readchar == 'e') { changePanelConf(5); goto endserial; }
            else { Serial.printf("'%c': Not ESP32 command\r\n", readchar); }
	#endif
	}
    }

    endserial:
    return;
}



#ifdef NEOPIXEL_PIN
    // Demos from FastLED
    // fade in 0 to x/256th of the previous value
    void fadeall(uint8_t fade) {
	for(uint16_t i = 0; i < STRIP_NUM_LEDS; i++) {  leds[i].nscale8(fade); }
    }

    void cylon(bool trail, uint8_t wait) {
	static bool forward = 1;
	static int16_t i = 0;
	static uint8_t hue = 0;

	if (! (forward  && i < STRIP_NUM_LEDS)) forward = false;
	if (!forward) {
	    i--;
	    if (i < 0) { i = 0; forward = true; }
	}

	// Set the i'th led to red
	leds_setcolor(i, Wheel(hue++));
	// Show the leds
	leds_show();
	// now that we've shown the leds, reset the i'th led to black
	//if (!trail) leds_setcolor(i, 0);
	if (trail) fadeall(224); else fadeall(92);
	if (forward) i++;

	// Wait a little bit before we loop around and do it again
	waitmillis = millis() + wait/6;
    }

    void doubleConverge(bool trail, uint8_t wait, bool rev) {
	static uint8_t hue;
	static int16_t i = 0;

	if (i < STRIP_NUM_LEDS/2) {
	    if (!rev) {
		leds_setcolor(i, Wheel(hue++));
		leds_setcolor(STRIP_NUM_LEDS - 1 - i, Wheel(hue++));
	    } else {
		leds_setcolor(STRIP_NUM_LEDS/2 -1 -i, Wheel(hue++));
		leds_setcolor(STRIP_NUM_LEDS/2 + i, Wheel(hue++));
	    }
	}
	i++;
	if (i >= STRIP_NUM_LEDS/2 + 4) i = 0;
	if (trail) fadeall(224); else fadeall(92);
	leds_show();
	waitmillis = millis() + wait/3;
    }

    // From FastLED's DemoReel
    // ---------------------------------------------
    void add1DGlitter( fract8 chanceOfGlitter)
    {
	if (random8() < chanceOfGlitter) {
	    leds[ random16(STRIP_NUM_LEDS) ] += CRGB::White;
	}
    }


    void juggle(uint8_t wait) {
	// eight colored dots, weaving in and out of sync with each other
	fadeToBlackBy( leds, STRIP_NUM_LEDS, 20);
	int8_t dothue = 0;
	for(uint8_t i = 0; i < 8; i++) {
	    leds[beatsin16( i+7, 0, STRIP_NUM_LEDS-1 )] |= CHSV(dothue, 200, 255);
	    dothue += 32;
	}
	leds_show();
	waitmillis = millis() + wait/3;
    }

    void bpm(uint8_t wait)
    {
	// colored stripes pulsing at a defined Beats-Per-Minute (BPM)
	uint8_t BeatsPerMinute = 62;
	CRGBPalette16 palette = PartyColors_p;
	uint8_t beat = beatsin8( BeatsPerMinute, 64, 255);
	for( int i = 0; i < STRIP_NUM_LEDS; i++) {
	    leds[i] = ColorFromPalette(palette, gHue+(i*2), beat-gHue+(i*10));
	}
	gHue++;
	leds_show();
	waitmillis = millis() + wait/3;
    }

    // Slightly different, this makes the rainbow equally distributed throughout
    void rainbowCycle(uint8_t wait) {
	static uint16_t j = 0;

	j++;
	if (j >= 256) j = 0;
	fill_rainbow( leds, STRIP_NUM_LEDS, gHue, 7);
	add1DGlitter(80);
	gHue++;
	leds_show();
	waitmillis = millis() + wait/20;
    }




    // The animations below are from Adafruit_NeoPixel/examples/strandtest
    // Fill the dots one after the other with a color
    void colorWipe(uint32_t c, uint8_t wait) {
	static uint16_t j = 0;

	j++;
	if (j == STRIP_NUM_LEDS) j = 0;
	leds_setcolor(j, c);
	leds_show();
	waitmillis = millis() + wait/5;
    }

    //Theatre-style crawling lights.
    void theaterChase(uint32_t c, uint8_t wait) {
	static uint16_t q = 0;

	q++;
	if (q == 3) q = 0;

	for (uint16_t i=0; i < STRIP_NUM_LEDS-2; i=i+3) {
	    leds_setcolor(i+q, c);    //turn every third pixel on
	}
	leds_show();

	#if 0
	for (uint16_t i=0; i < STRIP_NUM_LEDS-2; i=i+3) {
	    leds_setcolor(i+q, 0);	//turn every third pixel off
	}
	#endif
	fadeall(16);
	waitmillis = millis() + wait;
    }

    //Theatre-style crawling lights with rainbow effect
    void theaterChaseRainbow(uint8_t wait) {
	static uint16_t j = 0;
	static uint16_t q = 0;

	q++;
	if (q == 3) {
	    q = 0;
	    j += 7;
	    if (j >= 256) j = 0;   // cycle all 256 colors in the wheel
	}

	for (uint16_t i=0; i < STRIP_NUM_LEDS-2; i=i+3) {
	    leds_setcolor(i+q, Wheel( (i+j) % 255));    //turn every third pixel on
	}
	leds_show();

	#if 0
	for (uint16_t i=0; i < STRIP_NUM_LEDS-2; i=i+3) {
	    leds_setcolor(i+q, 0);	//turn every third pixel off
	}
	#endif
	fadeall(16);
	waitmillis = millis() + wait;
    }


    // Local stuff I wrote
    // Flash 25 colors in the color wheel
    void flash(uint8_t wait) {
	static uint16_t j = 0;
	static boolean on = true;

	j++;
	if (j == 26) j = 0;

	if (on) {
	    for (uint16_t i=0; i < STRIP_NUM_LEDS; i++) {
		leds_setcolor(i, Wheel(j * 10));
	    }
	    on = false;
	} else {
	    for (uint16_t i=0; i < STRIP_NUM_LEDS; i++) {
		leds_setcolor(i, 0);
	    }
	    on = true;
	}
	leds_show();
	waitmillis = millis() + wait*3;
    }

    void Neopixel_Anim_Handler() {
	if ((int32_t)(millis() - waitmillis) < 0) return;

	switch (STRIPDEMO) {
	// Colors on DIY1-3
	case f_colorWipe:
	    colorDemo = true;
	    colorWipe(demo_color, strip_speed);
	    break;
	case f_theaterChase:
	    colorDemo = true;
	    theaterChase(demo_color, strip_speed);
	    break;

	// Rainbow anims on DIY4-6
	case f_rainbowCycle:
	    colorDemo = false;
	    rainbowCycle(strip_speed);
	    break;
	case f_theaterChaseRainbow:
	    colorDemo = false;
	    theaterChaseRainbow(strip_speed);
	    break;

	case f_doubleConvergeRev:
	    colorDemo = false;
	    doubleConverge(false, strip_speed, true);
	    break;

	// Jump3 to Jump7
	case f_cylon:
	    colorDemo = false;
	    cylon(false, strip_speed);
	    break;
	case f_cylonTrail:
	    colorDemo = false;
	    cylon(true, strip_speed);
	    break;
	case f_doubleConverge:
	    colorDemo = false;
	    doubleConverge(false, strip_speed, false);
	    break;
	case f_doubleConvergeTrail:
	    colorDemo = false;
	    doubleConverge(true, strip_speed, false);
	    break;

	// Flash color wheel
	case f_flash:
	    colorDemo = false;
	    flash(strip_speed);
	    break;

	case f_juggle:
	    colorDemo = false;
	    juggle(strip_speed);
	    break;

	case f_bpm:
	    colorDemo = false;
	    bpm(strip_speed);
	    break;

	default:
	    break;
	}
    }
#endif // NEOPIXEL_PIN

// ================================================================================

#ifdef WIFI
#define HTML_DEMOLIST_CHOICE 90
#define HTML_BESTOF	    100
#define HTML_BRIGHT	    101
#define HTML_SPEED	    102
#define HTML_ROTATE_TEXT    103
#define HTML_SCROLL_IMAGE   104
#define HTML_BUTPREV	    110
#define HTML_BUTNEXT	    111
#define HTML_SHOWIP	    120
#define HTML_RESTARTPI	    121
#define HTML_REBOOTPI	    122
#define HTML_REBOOTESP32    123
#define HTML_STRIPCHOICE    130
#define HTML_DEMOCHOICE	    131

void actionProc(const char *pageName, const char *parameterName, int value, int ref1, void *ref2) {
    static int actionCount = 0;
    actionCount++;
    Serial.printf("%4d %s.%s value=0x%08x/%d ref1=%d\n", actionCount, pageName, parameterName, value, value, ref1);

    switch (ref1) {
    case HTML_BUTPREV:
	if (!value) break;
	Serial.println("PREVIOUS pressed");
	matrix_change(DEMO_PREV);
	break;

    case HTML_BUTNEXT:
	if (!value) break;
	Serial.println("NEXT pressed");
	matrix_change(DEMO_NEXT);
	break;

    case HTML_SHOWIP:
	if (!value) break;
	Serial.println("ShowIP pressed");
	showip();
	break;

    case HTML_RESTARTPI:
	if (!value) break;
	Serial.println("Restart PI pressed");
	Serial.printf("\r\n|RS\r\n");
	break;

    case HTML_REBOOTPI:
	if (!value) break;
	Serial.println("Reboot PI pressed");
	Serial.printf("\r\n|RB\r\n");
	break;

    case HTML_REBOOTESP32:
	if (!value) break;
	Serial.println("Reboot ESP32 pressed");
	reboot();
	break;

    case HTML_BESTOF:
	Serial.print("Bestof 0-3: ");
	Serial.println(value);
	changeBestOf(value);
	break;

    case HTML_ROTATE_TEXT:
	Serial.print("Rotate Text on/off: ");
	Serial.println(value);
	Serial.printf(value ? "\r\n|zz\r\n" : "\r\n|ZZ\r\n");
	ROTATE_TEXT = value;
	break;

    case HTML_SCROLL_IMAGE:
	Serial.print("Scroll Image on/off: ");
	Serial.println(value);
	Serial.printf(value ? "\r\n|yy\r\n" : "\r\n|YY\r\n");
	SCROLL_IMAGE = value;
	break;

    case HTML_BRIGHT:
	Serial.print("Brightness change to ");
	Serial.println(value);
	change_brightness(value, true);
	break;

    case HTML_SPEED:
	if (!value) break;
	Serial.print("Speed change to ");
	Serial.println(value);
	change_speed(value, true);
	break;

    case HTML_DEMOLIST_CHOICE:
	Serial.print("Got HTML Demolist Choice ");
	Serial.print(value);
	if (value<0 || value >= CONFIGURATIONS) {
	    Serial.println(" => invalid, skipping");
	    break;
	}
	Serial.print(": ");
	Serial.println(panelconfnames[value]);
	changePanelConf(value);
	break;

    case HTML_STRIPCHOICE:
	if (!value) break;
	Serial.print("Got Strip Demo Choice ");
	Serial.println(value);
	STRIPDEMO = (StripDemo) value;
	break;

    case HTML_DEMOCHOICE:
	if (!value) break;
	Serial.print("Got HTML Demo Choice ");
	Serial.println(value);
	matrix_change(value, true);
	break;

    }
}

// opens a file and output one line at a time until empty
bool PutFileLine(OmXmlWriter &w, const char *path) {
    static File file;
    static String openPath;

    if (strcmp(path, "/favicon.ico") == 0) return 0;

    if (file && openPath != path) {
	file.close();
    }
    if (! file) {
	openPath = path;
	Serial.print("Opening file for line by line read: ");
	Serial.println(path);
	if (! (file = FSO.open(path)
	#ifdef FSOSPIFFS
					, "r"
	#endif
						) ) {
	    Serial.println("Error opening file");
	    return 0;
	}
    }

    if (!file.available()) {
	Serial.print("Done reading file ");
	Serial.println(path);
	file.close();
	return 0;
    }

    while (file.available()) {    
	int c = file.read();
	if (c < 0 || c == '\n') break;
	w.put((char)c);
    }
    return 1;
}

void wildcardProc(OmXmlWriter &w, OmWebRequest &request, int ref1, void *ref2) {
    if (strcmp(request.path, "/form") == 0) {
	size_t k = request.query.size();

	if (k == 0) {
	    WebPages->renderHttpResponseHeader("text/plain", 400);
	    w.puts("Missing query parameters\n");
	    return;
	}

	for (size_t ix = 0; ix + 1 < k; ix += 2)
	    Serial.printf("FORM arg %d of %d: %s = %s\n", (int)(ix / 2), (int)(k / 2), request.query[ix], request.query[ix + 1]);

	if (strcmp(request.query[0], "REBOOT") == 0) { 
	    WebPages->renderHttpResponseHeader("text/html", 200);
	    w.puts("<meta http-equiv=refresh content=\"1; URL=/FS\" />\n");
	    delay(1000);
	    reboot();
	}
	
	if (k >= 2 && strcmp(request.query[0], "text") == 0) {
	    WebPages->renderHttpResponseHeader("text/plain", 200);
	    DISPLAYTEXT = request.query[1];
	    Serial.printf("\r\n|T:%s\r\n", DISPLAYTEXT.c_str());
	    matrix_change(DEMO_TEXT_INPUT, false, 10);
	    w.puts(DISPLAYTEXT.c_str());
	    return;
	}

	if (strcmp(request.query[0], "mtext") == 0) {
	    size_t ix = 0;
	    // k counts arg + value, we only want the number of pairs
	    size_t cnt = k/2;
	    DISPLAYTEXT="00,00,9999,0,1,";

	    WebPages->renderHttpResponseHeader("text/html", 200);
	    while (cnt-->0 && (strcmp(request.query[ix], "mtext") == 0) && (strcmp(request.query[ix+1], "") != 0)) {
		ix++;
		String newline = String(request.query[ix]) + "\\";
		DISPLAYTEXT += newline;
		//Serial.print("String build: ");
		//Serial.println(DISPLAYTEXT);
		ix++;
	    }
	    Serial.printf("\r\n|T:%s\r\n", DISPLAYTEXT.c_str());
	    matrix_change(DEMO_TEXT_INPUT, false, 1);
	    //w.puts("<meta http-equiv=refresh content=\"6; URL=/Text\" /><BR>\n");
	    w.puts("Str: ");
	    w.puts(DISPLAYTEXT.c_str());
	    w.puts("<br>\n");
	    return;
	}

	// Changes to config file lines, look like this:
	// arg 0: 0001 = 1 3 3 3 3 3 106
	if (request.query[0][0] == '0') {
	    uint16_t ix = 0;
	    // k counts arg + value, we only want the number of pairs
	    k = k/2;

	    WebPages->renderHttpResponseHeader("text/html", 200);
	    while (k-->0 && (request.query[ix][0] == '0')) {
		// This is a perfect example of how you should never scan untrusted
		// input, but honestly if specially crafted input causes a crash, I
		// don't care :)
		unsigned int d32, d64, d96bm, d96, d192, d192b;
		int index, dmap;
		index = atoi(request.query[ix]);
		if (7 == sscanf(request.query[++ix], "%1x %1x %1x %1x %1x %1x %d\n", &d32, &d64, &d96bm, &d96, &d192, &d192b, &dmap)) {
		    if (index >= 0 && index < DEMO_ARRAY_SIZE && dmap >= 0 && dmap < DEMO_ARRAY_SIZE) {
			// Serial.printf("0:%s, 1:%s\n", request.query[0], request.query[1]);
			w.putf("Got demo_list update for index %d: %X %X %X %X %X %X, mapped to %d<BR>\n", index, d32, d64, d96bm, d96, d192, d192b, dmap);
			demo_mapping[index].mapping = dmap;
			demo_mapping[index].enabled[0] = d32;
			demo_mapping[index].enabled[1] = d64;
			demo_mapping[index].enabled[2] = d96bm;
			demo_mapping[index].enabled[3] = d96;
			demo_mapping[index].enabled[4] = d192;
			demo_mapping[index].enabled[5] = d192b;
			demo_mapping[dmap].reverse = index;
		    } else {
			w.putf("Out of range demo_list update: index=%d dmap=%d<BR>\n", index, dmap);
		    }
		} else { 
		    w.putf("sscanf failed on %s\n", request.query[ix]);
		    Serial.printf("sscanf failed on %s\n", request.query[ix]);
		}
		ix++;
	    }
	    w.puts("Rebuilding index but not saving to flash<BR>\n");
	    process_config(true);
	    rebuild_main_page();
	    // no need to rebuild the config page because it generates
	    // its html at runtime
	    // register_config_page();
	    w.puts("<meta http-equiv=refresh content=\"3; URL=/Cfg\" />\n");
	    return;
	}

	if (k >= 2 && strcmp(request.query[1], "SAVE") == 0) {
	    WebPages->renderHttpResponseHeader("text/html", 200);
	    w.putf("<meta http-equiv=refresh content=\"4; URL=/Cfg\" />\n");
	    write_config_index(w);
	    return;
	}

	// We assume that any pathname means file rename or delete
	// delete looks like this:
	// arg 0: /demo_map.txt_headers = /demo_map.txt_headers
	// arg 1: really delete = delete
	// rename looks like this:
	// arg 0: /demo_map.txt_headers = /demo_map.txt_headers
	if (request.query[0][0] == '/') {
	    if (k > 3 && strcmp(request.query[3], "delete") == 0) {
		Serial.printf("Delete %s\n", request.query[0]);
		FSO.remove(request.query[0]);
	    } else if (k >= 2) {
		String newname = (request.query[1][0] == '/') ? String(request.query[1]) : (String("/") + request.query[1]);
		Serial.printf("Rename %s to %s\n", request.query[0], newname.c_str());
		FSO.rename(request.query[0], newname.c_str());
	    }
	    WebPages->renderHttpResponseHeader("text/html", 200);
	    w.puts("<meta http-equiv=refresh content=\"0; URL=/FS\" />\n");
	    return;
	}

	// else show arguments sent (for debugging)
	for (size_t ix = 0; ix + 1 < k; ix += 2)
	    w.putf("arg %d: '%s' = '%s'<br>\n", (int)(ix / 2), request.query[ix], request.query[ix + 1]);
	return;
    }

    // else assume the path is a filename to read on the FS
    // this is also not safe, it allows jumping outside the root path with "../foo"
    // but on ESP32, there is nowhere to go, so who cares?
    WebPages->renderHttpResponseHeader("text/plain", 200);
    while (PutFileLine(w, request.path)) { w.putf("\n"); };
}

void rebuild_main_page_local() {
    WebPages->addHtml([] (OmXmlWriter & w, int ref1, void *ref2)
    {
        // We assume smaller panelconfs are ESP32 only, so no RPI connected
        if (PANELCONFNUM >= 4) {
            w.puts("RPI IP: ");
            // RPI_IP is defined and set in wifi_serial_ota.h:parse_new_IP
            w.puts(RPI_IP.toString().c_str());
            w.puts("<BR>\n");
        }
        if (web_error_count > 0) {
            w.puts("<div style=\"color:#c00;background:#fee;border:2px solid #c00;padding:6px;margin:6px 0;font-weight:bold;\">\n");
            for (uint8_t i = 0; i < web_error_count; i++) {
                w.puts("ERROR: ");
                w.puts(web_errors[i], true);
                w.puts("<BR>\n");
            }
            if (web_error_overflow > 0) {
                w.putf("... and %u more error(s) (check serial log)<BR>\n", web_error_overflow);
            }
            w.puts("</div>\n");
        }
    });
    WebPages->addSelect("Demo Mode", actionProc, PANELCONFNUM, HTML_DEMOLIST_CHOICE);
    for (uint16_t i=0; i < CONFIGURATIONS; i++) {
	WebPages->addSelectOption(panelconfnames[i], i);
    }

    WebPages->addSlider(0, 1, "Text Demos Rotate",   actionProc, ROTATE_TEXT, HTML_ROTATE_TEXT);
    WebPages->addSlider(0, 1, "Image Scrolling ",   actionProc, SCROLL_IMAGE, HTML_SCROLL_IMAGE);
    if (PANELCONFNUM == 5) {
        WebPages->addSlider(0, 3, "Dance/Drg/Tshirt/Grp4", actionProc, SHOW_DEMO_SUBSET, HTML_BESTOF);
    } else {
        WebPages->addSlider(0, 3, "BestOf (0=All, 1-3)", actionProc, SHOW_DEMO_SUBSET, HTML_BESTOF);
    }
    WebPages->addSlider(0, 8, "Brightness", actionProc, current_brightness, HTML_BRIGHT);
    WebPages->addSlider("Speed",      actionProc, strip_speed, HTML_SPEED);

    /*
	 A button sends a value "1" when pressed (in the web page),
	 and zero when released.
    */
    WebPages->addButton("prev", actionProc, HTML_BUTPREV);
    WebPages->addButton("next", actionProc, HTML_BUTNEXT);

    /*
	 A select control shown as a dropdown on desktop browsers,
	 and some other multiple-choice control on phones.
	 You can add any number of options, and specify
	 the value of each.
    */
    WebPages->addSelect("Strip Demo", actionProc, STRIPDEMO, HTML_STRIPCHOICE);
    for (uint8_t i=1; i <= StripDemoCnt; i++) {
	WebPages->addSelectOption(StripDemoName[i], i);
    }

    WebPages->addSelect("Panel Demo", actionProc, MATRIX_DEMO, HTML_DEMOCHOICE);
    for (uint16_t i = 0; i < DEMO_ARRAY_SIZE; i++) {
	if (demo_menu_str[i] != NULL) {
	    free(demo_menu_str[i]);
	    demo_menu_str[i] = NULL;
	}
    }
    for (uint16_t i=0; i <= DEMO_LAST_IDX; i++) {
	uint16_t pos = demo_mapping[i].reverse;
	//Serial.print(i);
	//Serial.print(" -> ");
	//Serial.println(pos);

	if (!demo_list[demoidx(i)].func) continue;
	// It may not be safe to use PSRAM with code called inside wifi callback
	// actually it seems like it is now that PSRAM is turned off in SmartMatrix
	size_t optlen = strlen(demo_list[demoidx(i)].name) + 16;
	char *option = (char *) mallocordie("wifi addselectoption", optlen);
	snprintf(option, optlen, "%03d->%03d/%1X: %s", i, pos, demo_mapping[pos].enabled[PANELCONFNUM], demo_list[demoidx(i)].name);
	WebPages->addSelectOption(option, i);
	demo_menu_str[demoidx(i)] = option;
    }

    // Catches random non registered URLs
    WebPages->addUrlHandler(wildcardProc);

    WebPages->addHtml([] (OmXmlWriter & w, int ref1, void *ref2)
    {
	w.puts("Demo Text Input: <FORM METHOD=GET ACTION=/form><INPUT NAME=text></FORM>");
    });
}

void rebuild_advanced_page() {
    WebPages->beginPage("Adv");

    WebPages->addButton("Reboot ESP32", actionProc, HTML_REBOOTESP32);
    if (PANELCONFNUM > 3) {
	WebPages->addButton("Show RPI IP",  actionProc, HTML_SHOWIP);
	WebPages->addButton("Restart RPI",  actionProc, HTML_RESTARTPI);
	WebPages->addButton("Reboot RPI",   actionProc, HTML_REBOOTPI);
    }

    // WebPages->addHtml([] (OmXmlWriter & w, int ref1, void *ref2)
    // {
    //	w.beginElement("a", "href", "/demo_map.txt");
    //	w.addContent("Demo Map");
    //	w.endElement(); // a
    // });
    // This replaces the above
    WebPages->addButtonWithLink("Demo Map", "/demo_map.txt", NULL, 0);
}


void register_text_page() {
    WebPages->beginPage("Text");

    WebPages->addHtml([] (OmXmlWriter & w, int ref1, void *ref2)
    {
	w.puts("Demo Text Input: <FORM METHOD=GET ACTION=/form>");
	w.puts("<INPUT NAME=mtext><BR>");
	w.puts("<INPUT NAME=mtext><BR>");
	w.puts("<INPUT NAME=mtext><BR>");
	w.puts("<INPUT NAME=mtext><BR>");
	w.puts("<INPUT NAME=mtext><BR>");
	w.puts("<INPUT NAME=mtext><BR>");
	w.puts("<INPUT NAME=mtext><BR>");
	w.puts("<INPUT NAME=mtext><BR>");
	w.puts("<INPUT NAME=mtext><BR>");
	w.puts("<INPUT NAME=mtext><BR>");
	w.putf("<INPUT TYPE=submit NAME=multilinesubmit VALUE=SUBMIT>\n");
	w.puts("</FORM>");
    });
}


void register_config_page() {
    WebPages->beginPage("Cfg");

    // This lamba function is re-run every time /Config is called
    WebPages->addHtml([] (OmXmlWriter & w, int ref1, void *ref2)
    {
	//bool readingfile = true;
	char lineidx[5];
	char mapstr[16]; // "1 1 1 1 1 0 053" + NULL
	uint8_t display_cnt = 0;

	w.putf("<FORM METHOD=GET ACTION=/form>\n");
	w.putf("Save In Memory Demo Mapping to flash");
	w.putf("<INPUT TYPE=submit NAME=submit VALUE=SAVE>\n");
	w.putf("</FORM><BR>\n");

	w.putf("Click Commit Button at the bottom to save to RAM<BR><BR>\n");
	w.putf("<FORM METHOD=GET ACTION=/form>\n");

	for (uint16_t index = 0; index <= CFG_LAST_INDEX; index++) {
	    uint16_t targetidx = demo_mapping[index].mapping;
	    snprintf(lineidx, 5, "%04d", index);
	    snprintf(mapstr, 16, "%X %X %X %X %X %X %03d", 
		demo_mapping[index].enabled[0],
		demo_mapping[index].enabled[1],
		demo_mapping[index].enabled[2],
		demo_mapping[index].enabled[3],
		demo_mapping[index].enabled[4],
		demo_mapping[index].enabled[5],
		demo_mapping[index].mapping );
	    w.putf("%s: <INPUT NAME=%s SIZE=10 VALUE=\"%s\"> ", 
		   lineidx, lineidx, mapstr);
	    if (demo_list[demoidx(targetidx)].name != NULL) {
		w.puts(demo_list[demoidx(targetidx)].name);
	    } else {
		w.putf("undefined");
	    }
	    w.putf(" (%d)<BR>", demoidx(targetidx));
	    if (display_cnt && display_cnt % 15 == 0) {
		w.putf("<INPUT TYPE=submit NAME=save VALUE=SUBMIT>\n");
		w.putf("</FORM>\n");
		w.putf("<FORM METHOD=GET ACTION=/form>\n");
	    }
	    display_cnt++;
	    // We used to read the file, but now we render the in memory table
	    //readingfile = PutFileLine(w, "/demo_map.txt");
	}
	w.putf("<INPUT TYPE=submit NAME=save VALUE=SUBMIT>\n");
	w.putf("</FORM>\n");
	// empty the rest of the file, but there shouldn't be anything:
	// this is required so that the file gets closed, and next caller
	// gets to open a file from scratch.
	// Ok, we used to read the file, but now we render the in memory table
	//while ( PutFileLine(w, "/demo_map.txt") ) { 1; };
    });
}

void register_FS_page() {
    WebPages->beginPage("FS");

    // This lamba function is re-run every time /FS is called
    WebPages->addHtml([] (OmXmlWriter & w, int ref1, void *ref2)
    {
	w.putf("Total space: %d", FSO.totalBytes());
	#ifdef ESP32FATFS
	w.putf("<BR>Free space:  %d", FFat.freeBytes());
	#endif
	w.putf("<BR><BR>\n");
	w.putf("<FORM METHOD=GET ACTION=/form>\n");
	w.putf("<INPUT TYPE=submit NAME=REBOOT VALUE=REBOOT\n>");
	w.putf("</FORM><BR>\n");

	File dir = FSO.open("/");
	while (File file = dir.openNextFile()) {
	    if (file.isDirectory()) continue;
	    const char *fname = file.name();
	    const char *slash = (fname[0] == '/') ? "" : "/";
	    w.putf("<FORM METHOD=GET ACTION=/form>\n");
	    w.putf("<INPUT NAME=\"%s%s\" VALUE=\"%s%s\">", slash, fname, slash, fname);
	    w.putf(" <A HREF=\"%s%s\">Size: %8d</A>", slash, fname, file.size());
	    w.putf("  del -> <INPUT TYPE=checkbox name=\"really delete\" VALUE=delete>\n");
	    // we can't use the value of that submit button because it's sent even if submit is not clicked
	    w.putf("<INPUT TYPE=submit VALUE=delete\n>");
	    w.putf("</FORM>\n");
	    file.close();
	}
	dir.close();
    });
}

void setup_html() {
    // Default WebPages is setup in wifi_setup, we then add sub-pages
    rebuild_advanced_page();
    register_text_page();
    register_FS_page();
    // register_test_page

    // wifi_loop then runs the required WebServer->tick();
}
#endif

void read_config_index() {
    uint16_t index = 0;
    uint16_t total_rows = 0;
    uint16_t undef_cnt = 0;
    uint16_t first_undef_idx = 0;
    int first_undef_dmap = 0;
    uint16_t oor_cnt = 0;
    uint16_t first_oor_idx = 0;
    int first_oor_dmap = 0;
    // Demo enabled for 24x32, 64x64 (BM), 64x96 (BM), 64x96 (Trance), 128x192
    // hex 0..F: 1=enabled, 2=bestof1, 4=bestof2, 8=bestof3
    unsigned int d32, d64, d96bm, d96, d192, d192b;
    int dmap;
    char pathname[] = FS_PREFIX "/demo_map.txt";

    CFG_LAST_INDEX = 0;

    Serial.print("*********** Reading ");
    Serial.print(pathname);
    Serial.print(" for display ");
    Serial.print(PANELCONFNUM);
    Serial.print(" / ");
    Serial.print(panelconfnames[PANELCONFNUM]);
    Serial.println(" ***********");

    int scanret;
    #ifdef ARDUINOONPC
    FILE *file;
    if (! (file = fopen(pathname, "r"))) nm_die ("Error opening " FS_PREFIX "demo_map.txt");
    char line[160];

    while ( fgets(line, 160, file) != NULL) {
	scanret = sscanf(line, "%1x %1x %1x %1x %1x %1x %d", &d32, &d64, &d96bm, &d96, &d192, &d192b, &dmap);
        // Serial.print(dmap);
        // Serial.print(" -> ");
        // Serial.println(line);
    #else
    File file;

    if (! (file = FSO.open(pathname)
    #ifdef FSOSPIFFS
				    , "r"
    #endif
					    ) ) {
	Serial.println("Error opening demo_map.txt");
	web_add_error("Failed to open %s", pathname);
    }
    while (file && file.available()) {
	String line = file.readStringUntil('\n');
        // d32 d64 d96bm d96 d192 d192b dmap sortpos (last column used only for resorting the file)
	scanret = sscanf(line.c_str(), "%1x %1x %1x %1x %1x %1x %d", &d32, &d64, &d96bm, &d96, &d192, &d192b, &dmap);
    #endif // ARDUINOONPC
	if (line[0] == '#' || scanret != 7) {
	    Serial.print("Skipping ");
	    Serial.print(line);
	    #ifndef ARDUINOONPC
		Serial.println();
	    #endif
	    continue;
	}
	total_rows++;
	if (index >= DEMO_ARRAY_SIZE || dmap < 0 || dmap >= DEMO_ARRAY_SIZE) {
	    if (oor_cnt == 0) { first_oor_idx = index; first_oor_dmap = dmap; }
	    oor_cnt++;
	    Serial.print("Skipping out-of-range config line index=");
	    Serial.print(index); Serial.print(" dmap="); Serial.println(dmap);
	    continue;
	}
        // dmap is the direct 1:1 slot index in demo_list[]
	demo_mapping[index].mapping = dmap;
	demo_mapping[index].enabled[0] = d32;
	demo_mapping[index].enabled[1] = d64;
	demo_mapping[index].enabled[2] = d96bm;
	demo_mapping[index].enabled[3] = d96;
	demo_mapping[index].enabled[4] = d192;
	demo_mapping[index].enabled[5] = d192b;
	if ((demo_list[demoidx(dmap)].name == NULL || demo_list[demoidx(dmap)].name[0] == '\0' || demo_list[demoidx(dmap)].func == NULL) && demo_mapping[index].enabled[PANELCONFNUM]) {
	    demo_mapping[index].enabled[PANELCONFNUM] = 0;
	    if (undef_cnt == 0) { first_undef_idx = index; first_undef_dmap = dmap; }
	    undef_cnt++;
	    Serial.print("Error ");
	    Serial.print(index++);
	    Serial.print(" is mapped to an undefined demo ");
	    Serial.println(dmap);
	    delay((uint32_t) 100);
	    continue;
	}

        bool showconfline=demo_mapping[index].enabled[PANELCONFNUM];
        //#define DEBUG_CFG_READ 1
        #ifdef DEBUG_CFG_READ
        #if DEBUG_CFG_READ > 1
            showconfline=1;
        #endif
            if (showconfline) {
                Serial.printf("%3d: %X, %X, %X, %X, %X, %X -> %3d (ena:%X) => ", 
                              index, d32, d64, d96bm, d96, d192, d192b,
                              dmap, demo_mapping[index].enabled[PANELCONFNUM]);
                if (demo_list[demoidx(dmap)].name != NULL) {
                    Serial.print(demo_list[demoidx(dmap)].name);
                } else {
                    Serial.print("undefined");
                }
            }
        #endif
	// reverse position mapping used in setup_wifi dropdown creation
	demo_mapping[dmap].reverse = index;
	if (demo_mapping[index].enabled[PANELCONFNUM] && demo_list[demoidx(dmap)].func == NULL) {
	    #ifdef DEBUG_CFG_READ
		Serial.println(" (func undefined)");
	    #endif
	    index++;
	    continue;
	}
    #ifdef DEBUG_CFG_READ
        if (showconfline) Serial.println();
    #endif
	// keep track of the last line read (0 based)
	CFG_LAST_INDEX = index;
	index++;
    }
    if (index == 0) {
	Serial.flush();
	Serial.print("\n\n\n**** ERROR: NOTHING READ FROM ");
	Serial.print(pathname);
	Serial.println(" ******\n\n");
	Serial.flush();
	web_add_error("%s has 0 valid entries (empty/corrupt)", pathname);
	delay(5000);
    } else if (total_rows != DEMO_ARRAY_SIZE) {
	Serial.print("**** WARNING: ");
	Serial.print(pathname);
	Serial.print(" has ");
	Serial.print(total_rows);
	Serial.print(" entries, expected ");
	Serial.print(DEMO_ARRAY_SIZE);
	Serial.println(" (stale demo_map.txt? run 'make ffat') ****");
	web_add_error("demo_map.txt size mismatch: %u rows vs DEMO_ARRAY_SIZE=%u (run make ffat?)", total_rows, DEMO_ARRAY_SIZE);
    }
    if (undef_cnt > 0) {
	web_add_error("demo_map.txt: %u NULL/undefined demo(s) enabled (first: idx %u -> demo %d)", undef_cnt, first_undef_idx, first_undef_dmap);
    }
    if (oor_cnt > 0) {
	web_add_error("demo_map.txt: %u out-of-range line(s) (first: idx %u dmap %d)", oor_cnt, first_oor_idx, first_oor_dmap);
    }

    #ifdef ARDUINOONPC
    fclose(file);
    #else
    if (file) file.close();
    #endif
    process_config(true);
}

#ifdef WIFI
// This code is ESP32 only since the web interface only runs on ESP32
void write_config_index(OmXmlWriter &w) {
    uint16_t renameidx = 0;
    char pathname[] = "/demo_map.txt";
    char renamepathname[] = "/demo_map_00.txt";

    while (renameidx < 100) {
	snprintf(renamepathname+10, sizeof(renamepathname)-10, "%02d.txt", renameidx);
	if (FSO.exists(renamepathname)) {
	    Serial.printf("Cannot rename %s to %s, already exists\r\n", pathname, renamepathname);
	    w.putf("Cannot rename %s to %s, already exists<BR>\n", pathname, renamepathname);
	    renameidx++;
	    continue;
	}
	break;
    }
    if (renameidx < 100) {
	Serial.printf("Renaming existing %s to %s\r\n", pathname, renamepathname);
	w.putf("Renaming existing %s to %s<BR>\n", pathname, renamepathname);
	if (!FSO.rename(pathname, renamepathname)) Serial.printf("Can't rename %s to %s\r\n", pathname, renamepathname);
    }

    // See https://github.com/espressif/arduino-esp32/blob/master/libraries/FFat/examples/FFat_Test/FFat_Test.ino
    // file is a Stream, https://www.arduino.cc/reference/en/language/functions/communication/stream/
    File file;
    char mapstr[21]; // "1 1 1 1 1 1 053 001\n" + NULL

    if (! (file = FSO.open(pathname, FILE_WRITE)) ) {
	Serial.println("Error creating demo_map.txt");
	w.putf("Error creating demo_map.txt, go to FS tab and restore the previous file<BR>");
	web_add_error("Failed to create/save %s", pathname);
	return;
    }

    file.print("# last number is ignored by code but used for sorting\n");
    file.print("# :6,$!sort -k8 (or -k7 to edit and then -k8)\n");
    file.print("# hex 0-F: 1=ena,2=bo1,4=bo2,8=bo3 | col6: 1=dance/2=drg/4=tshirt/8=grp4\n");
    file.print("#           demo #                     \n");
    file.print("#               position in sorted file\n");

    for (uint16_t index = 0; index <= CFG_LAST_INDEX; index++) { 
	snprintf(mapstr, 21, "%X %X %X %X %X %X %03d %03d\n", 
	    demo_mapping[index].enabled[0],
	    demo_mapping[index].enabled[1],
	    demo_mapping[index].enabled[2],
	    demo_mapping[index].enabled[3],
	    demo_mapping[index].enabled[4],
	    demo_mapping[index].enabled[5],
	    demo_mapping[index].mapping, index );
	if (! file.print(mapstr)) {
	    Serial.printf("Couldn't write line %03d: %s<BR>\r\n", index, mapstr);
	    w.putf("Couldn't write line %03d: %s\n", index, mapstr);
	}
    }
    file.close();
    w.putf("Saved config to demo_map.txt<BR>");
}
#endif

void loop() {
#ifdef ESP32
    EVERY_N_SECONDS(60) {
      show_free_mem("");
    }
    #ifdef WIFI
        wifi_loop();
        if (ota_in_progress) return;
    #endif
#endif

#ifdef NEOPIXEL_PIN
    EVERY_N_MILLIS(20) {
	Neopixel_Anim_Handler();
    }
#endif
    EVERY_N_MILLIS(20) {
	Serial_Handler();
    }
    // On ESP8266, with FastLED output, sending all the pixels was taking
    // most of the CPU time, but this ensure that other handlers get run
    // too, even if this handler never really hits its time target and
    // runs every single time the loop runs.
    // With RGBPanels, both on ESP32 and rPI, RGBPanels are updated on a separate
    // CPU core, so the main core runs this code without being delayed by anything
    // other than the few other light threads and how long each frame takes to compute
    // Note however that you can't reasonably have any other handler
    // running faster than MX_UPD_TIME since it would be waiting on this one
    // being done.
    // It's currently set at 20mn, or up to 50 fps
    EVERY_N_MILLIS(MX_UPD_TIME) {
	Matrix_Handler();
    }
    EVERY_N_MILLISECONDS(40) {
	gHue++;  // slowly cycle the "base color" through the rainbow
    }
// FIXME, why this kludge on this one display?
#ifdef GFXDISPLAY_M64BY64_multi4
    delay((uint32_t) 15);
#else
    delay((uint32_t) 1);
#endif

    // Do not put loop code after the code block below as it can return in the middle.

    // Ok, magic happens here. This code supports running on 2 devices at the same time
    // Device #1 is ESP32 or teensy or similar, and handles wifiand the neopixels
    // Dev1 receives commands via its web server.
    // Dev1 in turn outputs some special codes on serial like '|D: 76' to say 'demo 76'
    // Dev2 is a rPi which has every single IO pin used to drive 3 panels in parallel.
    // It however can receive serial via its USB ports (FTDI). It reads those '|D: 76'
    // commands and uses them to generate the output in sync with what dev#1 did.
    // Why all this madness? Because an rPi can run 3 to 12 times more RGBPanel pixels than
    // an ESP32 or teensy with SmartMatrix thanks to its 3 parallel outputs
    #ifdef RPI_WITH_ESP32_REMOTE
	static const char *serialdev = "";
	static char *ptr = ttyusbbuf;
	char s;
	int rdlen;
	struct stat stbuf;
	static uint32_t last_esp32_ping = millis();

	if (ttyfd > -1 && stat(serialdev, &stbuf)) {
	    printf("ttyfd closed %d, (%s)\n", ttyfd, serialdev);
	    close(ttyfd);
	    ttyfd = -1;
	    serialdev = NULL;
	}
	EVERY_N_SECONDS(5) {
	    EVERY_N_SECONDS(30) {
		if (serialdev && (ttyfd < 0)) printf("Serial closed, (re-)opening\n");
	    }
	    if (ttyfd < 0) openttyUSB(&serialdev);
	}
	EVERY_N_SECONDS(10) {
            if (rpi_send_ip_cnt) {
                rpi_send_ip_cnt--;
                rPi_send_IP_to_ESP32();
            }
	}


	//Serial.print((millis() - last_esp32_ping));
	//Serial.print(" ");
	//Serial.println(esp32_connected);
	// If nothing is received after 60 seconds, it can be that the USB connection
	// died while staying up, or the ESP32 crashed
	if (((ttyfd < 0) || (millis() - last_esp32_ping) > 60000) && 
	    esp32_connected) {
	    esp32_connected = false;
	    Serial.println(">>>>>>>>>>>>>>>>>>>>>>>>>> ESP32 ping timeout, going to local timeouts");
	    MATRIX_LOOP = 1;
	    GIFLOOPSEC = 1;
	}

	if (ttyfd < 0) return;
		
	// Drain up to 512 bytes in the non-blocking buffer and process all complete lines

	uint16_t readcnt = 512;
	while (readcnt-- && (rdlen = read(ttyfd, &s, 1)) > 0) {
	    if (s == '\r') continue;
	    if (s == '\n' ) {
		ptr[0] = s;
		ptr[1] = 0;
		printf("ESP> %s", ttyusbbuf);
		// reset pointer for next time
		ptr = ttyusbbuf;
		    last_esp32_ping = millis();
		    if (! esp32_connected) {
			esp32_connected = true;
			Serial.println(">>>>>>>>>>>>>>>>>>>>>>>>>> ESP32 ping received, going to long timeouts");
                        rPi_send_IP_to_ESP32();
		    }
		//}
		handle_rpi_serial_cmd();
		continue;
	    }
	    if (s == '\\') s = '\n';
	    if ((size_t)(ptr - ttyusbbuf) < (RPISERIALINPUTSIZE - 2)) {
		ptr[0] = s;
		ptr[1] = 0;
		ptr++;
	    } else {
		ptr = ttyusbbuf;
		ptr[0] = 0;
	    }
 	}
	if (rdlen < 0) {
	    printf("Error from read: %d: %s\n", rdlen, strerror(errno));
	}
    #endif
}

// rPi_send_IP_to_ESP32 is also used to communicate IP back to ESP32 without
// ESP32 calling showip
void showip() {
#ifdef WIFI
    DISPLAYTEXT = (WiFi.getMode() == WIFI_AP) ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    #ifdef NVRAM
        DISPLAYTEXT = DISPLAYTEXT + "\n" + (WIFI_SLAVE_MODE ? ">> Slave <<" : WIFI_FORCEAP_MODE ? ">> ForceAP <<" : ">> Master <<") +  "\n" + get_hostname();
    #endif
    String serial_text = DISPLAYTEXT;
    serial_text.replace("\n", "\\");
    Serial.printf("\r\n|I:%s\r\n", serial_text.c_str());
    Serial.flush();
    // change ESP32 because we want it to sync to other ESP32s slaves and they show their IPs too
    matrix_change(DEMO_TEXT_INPUT, false, 8);
#endif
}

#ifdef NVRAM
// callback for wifi_serial_ota/process_nvram_serial
void display_iphostname() { showip(); };
#endif


void setup() {
    Serial.begin(115200);
    Serial.println("Hello World");
    Serial.println(__DATE__);
    Serial.println(__TIME__);

    Serial.println("\nEnabling Neopixels strip (if any) and Configured Display.");
#ifdef NEOPIXEL_PIN
    Serial.print("Using FastLED on pin ");
    Serial.print(NEOPIXEL_PIN);
    Serial.print(" to drive LEDs: ");
    Serial.println(STRIP_NUM_LEDS);

    #ifndef LINUX_RENDERER_SDL
        FastLED.addLeds<WS2813,NEOPIXEL_PIN>(leds, STRIP_NUM_LEDS);
        #ifdef ARDUINO_WAVESHARE_ESP32_S3_ZERO
            Serial.println("Detected Waveshare ESP32 S3 Zero: Trying to disable builtin control of pin 21");
            // This did not seem to work afterall and I had to edit 
            // .arduino15/packages/esp32/hardware/esp32/3.3.5/variants/waveshare_esp32_s3_zero/pins_arduino.h
            // to kill LED_BUILTIN / 
            // This kills any RMT driver the Core might have attached during boot.
            pinMode(21, INPUT); 
            delay(10); 
            // Explicitly force it LOW (clean slate)
            pinMode(21, OUTPUT);
            digitalWrite(21, LOW);
            delay(10);
            #pragma message "Building on ESP32 S3 Waveshare Zero, enabling dual Neopixel output"
            Serial.println("Detected Waveshare ESP32 S3 Zero: Enabling Dual Neopixel output on 13 and builtin 21");
            // initialize 2 outputs for the same strip (external strip and built in neopixel)
            FastLED.addLeds<WS2813,21>(leds, STRIP_NUM_LEDS);
        #endif
    #else
        FastLED.addLeds<SDL, STRIP_NUM_LEDS, 1>(leds, STRIP_NUM_LEDS);
	#pragma message "Enabling test neopixel strip on non RPI ARDUINOONPC"
    #endif
    FastLED.setBrightness(led_brightness);
    // Turn off all LEDs and light 3 of them for debug.
    leds[0] = CRGB::Red;
    leds[1] = CRGB::Blue;
    leds[2] = CRGB::Green;
    leds[10] = CRGB::Blue;
    leds[20] = CRGB::Green;
    leds_show();
    Serial.println("LEDs on");
#endif // NEOPIXEL_PIN

#ifdef HAS_FS
    Serial.println("Init Filesystem and GIF Viewer");
    sav_setup();
#endif

#ifdef NEOPIXEL_PIN
    leds[0] = CRGB::Black;
    leds[1] = CRGB::Red;
    leds[2] = CRGB::Blue;
    leds[3] = CRGB::Green;
    leds_show();
#endif // NEOPIXEL_PIN


    #ifdef WIFI
        uint32_t i = 100;
	// Bring wifi up early to allow renaming files if they cause a crash
	show_free_mem("Before Wifi");
        wifi_setup(rebuild_main_page_local, display_ota_flashing);
	setup_html();
	show_free_mem("After Wifi/Before SPIFFS/FFat/LittleFS");

	Serial.println("Pause to run wifi before config file parsing ('w' to stay here)");
	while (i--) {
            if (check_startup_serial() == 2) {
                Serial.println("Will pause to set wifi setup");
                i = 6000;
            }
            WebServer->tick();
            delay((uint32_t) 10);
	}
    #endif

#ifdef NEOPIXEL_PIN
    leds[1] = CRGB::Black;
    leds[2] = CRGB::Red;
    leds[3] = CRGB::Blue;
    leds[4] = CRGB::Green;
    leds_show();
#endif // NEOPIXEL_PIN

    // This is now required, if there is no arduino FS support, you need to replace this function
    // You could feed it a hardcoded array in the code (what used to be here, go back in git history
    // for an older version)
    Serial.print("Read config file for PANELCONFNUM from nfldefines: ");
    Serial.println(PANELCONFNUM);
    read_config_index();

#ifdef NEOPIXEL_PIN
    leds[2] = CRGB::Black;
    leds[3] = CRGB::Red;
    leds[4] = CRGB::Blue;
    leds[5] = CRGB::Green;
    leds_show();
#endif // NEOPIXEL_PIN


#ifdef WIFI
    register_config_page();
#endif

#ifdef NEOPIXEL_PIN
    leds[3] = CRGB::Black;
    leds[4] = CRGB::Red;
    leds[5] = CRGB::Blue;
    leds[6] = CRGB::Green;
    leds_show();
#endif // NEOPIXEL_PIN

    Serial.print("Init Smart or FastLED Matrix. Matrix Size: ");
    Serial.print(mw);
    Serial.print(" ");
    Serial.println(mh);
    // Leave enough RAM for other code.
    // lsbMsbTransitionBit of 2 requires 12288 RAM, 39960 available, leaving 27672 free:
    // Raised lsbMsbTransitionBit to 2/7 to fit in RAM
    // lsbMsbTransitionBit of 2 gives 100 Hz refresh, 120 requested:
    // lsbMsbTransitionBit of 3 gives 191 Hz refresh, 120 requested:
    // Raised lsbMsbTransitionBit to 3/7 to meet minimum refresh rate
    // Descriptors for lsbMsbTransitionBit 3/7 with 16 rows require 6144 bytes of DMA RAM
    // SmartMatrix Mallocs Complete
    // Heap/32-bit Memory Available: 181472 bytes total,  85748 bytes largest free block
    // 8-bit/DMA Memory Available  :  95724 bytes total,  39960 bytes largest free block
    matrix_setup(false, 25000);

    // Init demos here
    Serial.println("Init Aurora");
    aurora_setup();
    Serial.println("Init TwinkleFox");
    twinklefox_setup();
    Serial.println("Init Fireworks");
    fireworks_setup();
    Serial.println("Init sublime");
    sublime_setup();
#ifdef RPI_WITH_ESP32_REMOTE
    Serial.println("Init Camera");
    if (v4lcapture_setup()) Serial.println("Init Camera FAILED!");
#endif

    show_free_mem("After Demos Init");

#ifdef NEOPIXEL_PIN
    leds[4] = CRGB::Black;
    leds[5] = CRGB::Red;
    leds[6] = CRGB::Blue;
    leds[7] = CRGB::Green;
    leds_show();
#endif // NEOPIXEL_PIN

    GifAnim(65535); // Compute how many GIFs are defined
    Serial.println("vvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvv");
    Serial.print("Number of GIFs defined: ");
    Serial.println(GIF_CNT);

    // MATRIX_STATE is set in read_config_index()
#ifdef NVRAM
    if (get_hostname() == "BPackAnna") {
	uint16_t anna_idx = demo_mapping[640].reverse; // demo_map idx 435 -> demo 640 ("FIF Anna")
	if (anna_idx <= CFG_LAST_INDEX) {
	    MATRIX_STATE = anna_idx;
	    Serial.println("Hostname BPackAnna detected: starting on demo 640 (FIF Anna)");
	}
    }
#endif
#ifdef ARDUINOONPC
    if (FILE *f = fopen(FS_PREFIX "firstdemo", "r")) {
	int firstdemo;
	if (fscanf(f, "%d", &firstdemo) == 1 && firstdemo >= 0 && firstdemo < DEMO_ARRAY_SIZE) {
	    uint16_t idx = demo_mapping[firstdemo].reverse;
	    if (idx <= CFG_LAST_INDEX) {
		MATRIX_STATE = idx;
		Serial.print("Read " FS_PREFIX "firstdemo: starting on demo ");
		Serial.println(firstdemo);
	    }
	}
	fclose(f);
    }
#endif
    MATRIX_DEMO = demo_mapping[MATRIX_STATE].mapping;
    Serial.print("First playable demo: ");
    Serial.print(MATRIX_STATE);

    Serial.print(" mapped to: ");
    Serial.println(MATRIX_DEMO);

    // Turn off dithering https://github.com/FastLED/FastLED/wiki/FastLED-Temporal-Dithering
    FastLED.setDither( 0 );
    // Set brightness as appropriate for backend by sending a null change from the default
    change_brightness( 0 );
    matrix->setTextWrap(false);

#ifdef NEOPIXEL_PIN
    leds[5] = CRGB::Black;
    leds[6] = CRGB::Red;
    leds[7] = CRGB::Blue;
    leds[8] = CRGB::Green;
    leds_show();
#endif // NEOPIXEL_PIN

    // Reset to black if an earlier init left colors that could drain a low
    // wattage input (9 to 12V)
    matrix->fillScreen(matrix->Color(0, 0, 0));

    Serial.println("Matrix Test");
    // init first matrix demo, very low grey
    matrix->fillScreen(matrix->Color(32, 32, 32));
    matrix_show();

// Problem is that the rPi can send unexpected stuff over serial at init time.
// This is guarded by ignoring input until |St is sent, but this bit runs too
// early for that. There is no way for the ESP32 build to know here if it's 
// standalone or will be connected to a Pi or linux machine, so sadly I have
// to disable it altogether here to avoid boot hangs
#ifndef ESP32
    uint16_t w = 100;
    Serial.println("Pause to check that all the pixels work ('p' or power to stay here)");
    while (w--) {
      if (check_startup_serial()) {
          Serial.println("Will pause on debug screen");
          w = 60000;
      }
      delay((uint32_t) 10);
    }
#endif
    Serial.println("Done with debug grey screen, display stats");

    display_stats();
    #ifdef NEOPIXEL_PIN
    delay((uint32_t) 1000);
    #else
    delay((uint32_t) 6000);
    #endif

    if (DEMO_CNT == 0) {
      // Allow web server to run, create/save rename files to make sure demos exist
      Serial.println("No demos, cannot proceed. Starting web server to fix if possible, reboot when fixed");
      web_add_error("FATAL: 0 demos enabled for panel conf %u - web rescue mode", PANELCONFNUM);
      #ifdef WIFI
      while (1) { wifi_loop(); delay(10); }
      #elif defined(ARDUINOONPC)
      nm_die("No demos enabled");
      #endif
    }

    Serial.println("Matrix Libraries Test done");
    Serial.println();
    Serial.println("vvvvvvvvvvvvvvvvvvvvvvvvv");
    Serial.println(">>> TYPE 'h' for HELP <<<");
    Serial.println("^^^^^^^^^^^^^^^^^^^^^^^^^");
    Serial.println();
    //font_test();

#ifdef NEOPIXEL_PIN
    // init first strip demo
    colorWipe(0x0000FF00, 10);
    Serial.println("Neopixel strip init done");

      #ifdef WIFI
        // Make the master look different
        if (WIFI_FORCEAP_MODE) {
            Serial.println(">>>>>>> Detected Master ForceAP, Changing Neopixel to flash");
            STRIPDEMO = f_flash;   
        } else if (!WIFI_SLAVE_MODE) {
            Serial.println(">>>>>>> Detected Master, Changing Neopixel to Rainbow");
            STRIPDEMO = f_rainbowCycle;   
        } else {
            Serial.println(">>>>>>> Detected Slave, Changing Neopixel to TheatreChase");
            STRIPDEMO = f_theaterChaseRainbow;
        }
      #endif

#endif // NEOPIXEL_PIN

    // After init is done, show fps (can be turned on and off with 'f').
    //#ifdef ESP32
    //SHOW_LAST_FPS = true;
    //#endif
    #ifndef ARDUINOONPC
    while (Serial.available()) Serial.read();
    Serial.println("Send '|' to enable serial commands");
    #endif

    Serial.println("vvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvvv");
    Serial.println("          SETUP DONE...                   ");
#ifdef ESP32
    // this should be fixed/set by build_opt.h, without needing to patch the core source anymore
    #if ARDUINO > 10811
        Serial.printf("Arduino Stack was set to %d bytes\r\n", getArduinoLoopTaskStackSize());
        if (getArduinoLoopTaskStackSize() < 9000) {
            Serial.println(">>>> NOT ENOUGH STACK, fix cores/esp32/main.cpp to have '#define ARDUINO_LOOP_STACK_SIZE 16384' or make sure source tree has build_opt.h with '-DARDUINO_LOOP_STACK_SIZE=16384' <<<");
            web_add_error("CRITICAL: Loop stack %u B < 9000 (check build_opt.h)", (unsigned)getArduinoLoopTaskStackSize());
        }
        Serial.printf("Setup() - Free Stack Space: %d\r\n", uxTaskGetStackHighWaterMark(NULL));
        if (uxTaskGetStackHighWaterMark(NULL) < 4000) {
            Serial.println(">>>> NOT ENOUGH STACK, fix cores/esp32/main.cpp to have '#define ARDUINO_LOOP_STACK_SIZE 16384' or make sure source tree has build_opt.h with '-DARDUINO_LOOP_STACK_SIZE=16384' <<<");
            web_add_error("CRITICAL: Low free stack %u B < 4000 (risk of crash)", (unsigned)uxTaskGetStackHighWaterMark(NULL));
            delay(5000);
        }
    #else
        #error "does not seem to build with less than 1.8.12"
    #endif
#endif

    Serial.println("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^");

    // When ESP32 sends |St..., RPI eventually receives this on serial 
    // Serial.println("|Starting loop");
    // Do not start sync here anymore, only start after Wifi is setup on ESP32 and success sends |Start
    // wifi_serial.ota.h:
    // Serial.printf("|Started WIFI AP successfully! IP: %s on channel ", WiFi.softAPIP().toString().c_str());
    // and
    // Serial.printf("|Started wifi, slave mode enabled? %d\n\r", WIFI_SLAVE_MODE);
    Serial.println("Starting loop");
}

// vim:sts=4:sw=4
