/*--------------------------------------------------------------------------------------

 DMD32.h   - Function and support library for the Freetronics DMD, a 512 LED matrix display
           panel arranged in a 32 x 16 layout.

This LIibrary (DMD32) is a fork of original DMD library  was modified to work on ESP32 
Modified by: Khudhur Alfarhan  // Qudoren@gmail.com
1/Oct./2020

 Note that the DMD32 library uses the SPI port for the fastest, low overhead writing to the
 display. Keep an eye on conflicts if there are any other devices running from the same
 SPI port, and that the chip select on those devices is correctly set to be inactive
 when the DMD is being written to.


LED Panel Layout in RAM
                            32 pixels (4 uint8_ts)
        top left  ----------------------------------------
                  |                                      |
         Screen 1 |        512 pixels (64 uint8_ts)         | 16 pixels
                  |                                      |
                  ---------------------------------------- bottom right

 ---
 
 This program is free software: you can redistribute it and/or modify it under the terms
 of the version 3 GNU General Public License as published by the Free Software Foundation.

 This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 See the GNU General Public License for more details.

 You should have received a copy of the GNU General Public License along with this program.
 If not, see <http://www.gnu.org/licenses/>.

--------------------------------------------------------------------------------------*/
#ifndef DMD_H_
#define DMD_H_

// Arduino toolchain header, version dependent
#include <Arduino.h>
#include <pgmspace.h>

// SPI library must be included for the SPI scanning/connection method to the DMD
#include <SPI.h>

// ######################################################################################################################
// ######################################################################################################################
#if !defined(ESP32) && !defined(ESP8266)
#error "DMD32 supports ESP32 and ESP8266 boards only."
#endif

// Pin defaults can be overridden from a sketch before including DMD32.h.
// ESP32 default wiring keeps the original DMD32 pinout.
#if defined(ESP32)
#ifndef PIN_DMD_nOE
#define PIN_DMD_nOE      22    // Output Enable
#endif
#ifndef PIN_DMD_A
#define PIN_DMD_A        19    // Row select A
#endif
#ifndef PIN_DMD_B
#define PIN_DMD_B        21    // Row select B
#endif
#ifndef PIN_DMD_CLK
#define PIN_DMD_CLK      18    // SPI SCK / DMD CLK
#endif
#ifndef PIN_DMD_SCLK
#define PIN_DMD_SCLK      2    // DMD latch / SCLK
#endif
#ifndef PIN_DMD_R_DATA
#define PIN_DMD_R_DATA   23    // SPI MOSI / DMD DATA
#endif
#endif

// ESP8266 default wiring uses hardware HSPI:
// CLK=D5/GPIO14, DATA=D7/GPIO13, LATCH=D6/GPIO12.
#if defined(ESP8266)
#ifndef PIN_DMD_nOE
#define PIN_DMD_nOE       4    // D2 / GPIO4
#endif
#ifndef PIN_DMD_A
#define PIN_DMD_A        16    // D0 / GPIO16
#endif
#ifndef PIN_DMD_B
#define PIN_DMD_B         5    // D1 / GPIO5
#endif
#ifndef PIN_DMD_CLK
#define PIN_DMD_CLK      14    // D5 / GPIO14 / HSPI SCK
#endif
#ifndef PIN_DMD_SCLK
#define PIN_DMD_SCLK     12    // D6 / GPIO12 / DMD latch
#endif
#ifndef PIN_DMD_R_DATA
#define PIN_DMD_R_DATA   13    // D7 / GPIO13 / HSPI MOSI
#endif
#ifndef PIN_DMD_SPI_MISO
#define PIN_DMD_SPI_MISO 12    // Required by ESP8266 HSPI pin mapping
#endif
#endif

// Define this to another SPI device chip-select pin if you need scanDisplayBySPI()
// to skip refreshes while that device is active. -1 means no conflict check.
#ifndef PIN_OTHER_SPI_nCS
#define PIN_OTHER_SPI_nCS -1
#endif
// ######################################################################################################################
// ######################################################################################################################

//DMD I/O pin macros
#define LIGHT_DMD_ROW_01_05_09_13()       	{ digitalWrite( PIN_DMD_B,  LOW ); digitalWrite( PIN_DMD_A,  LOW ); }
#define LIGHT_DMD_ROW_02_06_10_14()       	{ digitalWrite( PIN_DMD_B,  LOW ); digitalWrite( PIN_DMD_A, HIGH ); }
#define LIGHT_DMD_ROW_03_07_11_15()       	{ digitalWrite( PIN_DMD_B, HIGH ); digitalWrite( PIN_DMD_A,  LOW ); }
#define LIGHT_DMD_ROW_04_08_12_16()       	{ digitalWrite( PIN_DMD_B, HIGH ); digitalWrite( PIN_DMD_A, HIGH ); }
#define LATCH_DMD_SHIFT_REG_TO_OUTPUT()	{ digitalWrite( PIN_DMD_SCLK, HIGH ); digitalWrite( PIN_DMD_SCLK,  LOW ); }
#define OE_DMD_ROWS_OFF()                 		{ digitalWrite( PIN_DMD_nOE, LOW  ); }
#define OE_DMD_ROWS_ON()                  		{ digitalWrite( PIN_DMD_nOE, HIGH ); }

//Pixel/graphics writing modes (bGraphicsMode)
#define GRAPHICS_NORMAL	0
#define GRAPHICS_INVERSE	1
#define GRAPHICS_TOGGLE	2
#define GRAPHICS_OR		3
#define GRAPHICS_NOR	4

//drawTestPattern Patterns
#define PATTERN_ALT_0	0
#define PATTERN_ALT_1	1
#define PATTERN_STRIPE_0	2
#define PATTERN_STRIPE_1	3

//display screen (and subscreen) sizing
#define DMD_PIXELS_ACROSS	32      //pixels across x axis (base 2 size expected)
#define DMD_PIXELS_DOWN	16      //pixels down y axis
#define DMD_BITSPERPIXEL		1      //1 bit per pixel, use more bits to allow for pwm screen brightness control
#define DMD_RAM_SIZE_uint8_tS	((DMD_PIXELS_ACROSS*DMD_BITSPERPIXEL/8)*DMD_PIXELS_DOWN)
                                  // (32x * 1 / 8) = 4 uint8_ts, * 16y = 64 uint8_ts per screen here.
#ifndef DMD_MAX_BRIGHTNESS_US
#define DMD_MAX_BRIGHTNESS_US 800
#endif

// Lookup table for DMD::writePixel to make the pixel indexing routine faster.
extern const uint8_t bPixelLookupTable[8];

// Font Indices
#define FONT_LENGTH			0
#define FONT_FIXED_WIDTH		2
#define FONT_HEIGHT			3
#define FONT_FIRST_CHAR		4
#define FONT_CHAR_COUNT 	5
#define FONT_WIDTH_TABLE	6

typedef uint8_t (*FontCallback)(const uint8_t*);

#ifndef pgm_read_uint8_t
#define pgm_read_uint8_t(addr) pgm_read_byte(addr)
#endif


//The main class of DMD library functions
class DMD
{
  public:
    //Instantiate the DMD
    DMD(uint8_t panelsWide, uint8_t panelsHigh);
	//virtual ~DMD();

  //Set or clear a pixel at the x and y location (0,0 is the top left corner)
  void writePixel( unsigned int bX, unsigned int bY, uint8_t bGraphicsMode, uint8_t bPixel );

  //Draw a string
  void drawString( int bX, int bY, const char* bChars, uint8_t length, uint8_t bGraphicsMode);

  //Select a text font
  void selectFont(const uint8_t* font);

  //Draw a single character
  int drawChar(const int bX, const int bY, const unsigned char letter, uint8_t bGraphicsMode);

  //Find the width of a character
  int charWidth(const unsigned char letter);

  //Draw a scrolling string
  void drawMarquee( const char* bChars, uint8_t length, int left, int top);

  //Move the maquee accross by amount
  bool stepMarquee( int amountX, int amountY);

  //Clear the screen in DMD RAM
  void clearScreen( uint8_t bNormal );

  //Set display brightness, 0 is off and 255 is full brightness
  void setBrightness( uint8_t brightness );

  //Read current display brightness
  uint8_t getBrightness() const;

  //Draw or clear a line from x1,y1 to x2,y2
  void drawLine( int x1, int y1, int x2, int y2, uint8_t bGraphicsMode );

  //Draw or clear a circle of radius r at x,y centre
  void drawCircle( int xCenter, int yCenter, int radius, uint8_t bGraphicsMode );

  //Draw or clear a box(rectangle) with a single pixel border
  void drawBox( int x1, int y1, int x2, int y2, uint8_t bGraphicsMode );

  //Draw or clear a filled box(rectangle) with a single pixel border
  void drawFilledBox( int x1, int y1, int x2, int y2, uint8_t bGraphicsMode );

  //Draw the selected test pattern
  void drawTestPattern( uint8_t bPattern );

  //Scan the dot matrix LED panel display, from the RAM mirror out to the display hardware.
  //Call 4 times to scan the whole display which is made up of 4 interleaved rows within the 16 total rows.
  //Insert the calls to this function into the main loop for the highest call rate, or from a timer interrupt
  void scanDisplayBySPI();


  private:
    void drawCircleSub( int cx, int cy, int x, int y, uint8_t bGraphicsMode );

    //Mirror of DMD pixels in RAM, ready to be clocked out by the main loop or high speed timer calls
    uint8_t *bDMDScreenRAM;

    //Marquee values
    char marqueeText[256];
    uint8_t marqueeLength;
    int marqueeWidth;
    int marqueeHeight;
    int marqueeOffsetX;
    int marqueeOffsetY;

    //Pointer to current font
    const uint8_t* Font;
    

    //Display information
    uint8_t DisplaysWide;
    uint8_t DisplaysHigh;
    uint8_t DisplaysTotal;
    int row1, row2, row3;

    //scanning pointer into bDMDScreenRAM, setup init @ 48 for the first valid scan
    volatile uint8_t bDMDuint8_t;

    //Brightness control, 0 is off and 255 is full brightness
    volatile uint8_t brightness;
    
    // Uninitialised pointer to SPI object
    SPIClass *dmdSPI = nullptr;
    static const uint32_t spiClk = 4000000; // 4 MHz SPI clock
	

	

};

#endif /* DMD_H_ */
