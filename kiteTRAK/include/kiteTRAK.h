#pragma once

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ktShared.h>
#include <cmath>

#include "FreeSansBold9pt7b.h"
#include "bitmaps.h"
#include "shared_types.h"
#include "menu.h"

// SPI Communication Functions
static uint8_t get_nth_bit(uint8_t num, int n) {
    return (num >> n) & 1;
}

// Input Functions
//=============================================================//

// Stick Snapping to Melee Coord
static void melee_coord_clamp(const int xIn, const int yIn, float &xOut, float &yOut) {
	const float magnitude = sqrt((float) xIn*xIn + yIn*yIn);
	const float scale = fmin(1.0f, 80.0f/magnitude);
	xOut = truncf(xIn*scale)/80.0f;
	yOut = truncf(yIn*scale)/80.0f;
}

// Assign Buttons to Struct
static void assign_buttons(Buttons &btn, const uint8_t* input_buf) {
    btn.A = get_nth_bit(input_buf[0], 0);
    btn.B = get_nth_bit(input_buf[0], 1);
    btn.X = get_nth_bit(input_buf[0], 2);
    btn.Y = get_nth_bit(input_buf[0], 3);
    btn.S = get_nth_bit(input_buf[0], 4);

    btn.Dl = get_nth_bit(input_buf[1], 0);
    btn.Dr = get_nth_bit(input_buf[1], 1);
    btn.Dd = get_nth_bit(input_buf[1], 2);
    btn.Du = get_nth_bit(input_buf[1], 3);
    btn.Z = get_nth_bit(input_buf[1], 4);
    btn.R = get_nth_bit(input_buf[1], 5);
    btn.L = get_nth_bit(input_buf[1], 6);

    btn.Ax = input_buf[2];
    btn.Ay = input_buf[3];
    btn.Cx = input_buf[4];
    btn.Cy = input_buf[5];

    btn.La = input_buf[6];
    btn.Ra = input_buf[7];

    melee_coord_clamp(btn.Ax - ORG, btn.Ay - ORG, btn.Ax_melee, btn.Ay_melee);
    melee_coord_clamp(btn.Cx - ORG, btn.Cy - ORG, btn.Cx_melee, btn.Cy_melee);
}

// Parse PhobGCC Configuration from buffer
static void parse_phob_config(PhobConfig &config, const uint8_t* input_buf) {
    config.calibration_step = ktshared::decodeSigned(input_buf[8]);
    config.aRemap = input_buf[9];
    config.bRemap = input_buf[10];
    config.dRemap = input_buf[11];
    config.lRemap = input_buf[12];
    config.rRemap = input_buf[13];
    config.xRemap = input_buf[14];
    config.yRemap = input_buf[15];
    config.zRemap = input_buf[16];
    config.lConfig = input_buf[17];
    config.rConfig = input_buf[18];
    config.lTriggerOffset = input_buf[19];
    config.rTriggerOffset = input_buf[20];
    config.rumble = input_buf[21];
    config.autoInit = input_buf[22];
    config.xSnapback = ktshared::decodeSigned(input_buf[23]);
    config.ySnapback = ktshared::decodeSigned(input_buf[24]);
    config.cxSmoothing = ktshared::decodeSigned(input_buf[25]);
    config.cySmoothing = ktshared::decodeSigned(input_buf[26]);
    config.axSmoothing = input_buf[27];
    config.aySmoothing = input_buf[28];
    config.cxSmoothing = input_buf[29];
    config.cySmoothing = input_buf[30];
    config.axWaveshaping = input_buf[31];
    config.ayWaveshaping = input_buf[32];
    config.cxWaveshaping = input_buf[33];
    config.cyWaveshaping = input_buf[34];
    config.astickCardinalSnapping = ktshared::decodeSigned(input_buf[35]);
    config.cstickCardinalSnapping = ktshared::decodeSigned(input_buf[36]);
    config.astickAnalogScaler = input_buf[37];
    config.cstickAnalogScaler = input_buf[38];
    config.tournamentToggle = input_buf[39];
    config.whichStick = input_buf[40];
    config.safe_mode = input_buf[41];
}

// Display Helper Functions
//=============================================================//
static void draw_sm_disabled(Adafruit_SSD1306& display) {
    display.setFont();
    display.fillRoundRect(31, 22, 67, 20, 1, 0);
    display.setTextColor(1);
    display.setTextWrap(false);
    display.setCursor(46, 31);
    display.print("Disabled");
    display.drawBitmap(32, 23, sm_border_bmp, 65, 18, 1);
    display.drawBitmap(36, 27, unlock_bmp, 7, 8, 1);
    display.drawBitmap(46, 25, sm_txt_bmp, 36, 5, 1);
}

static void draw_sm_enabled(Adafruit_SSD1306& display) {
    display.setFont();
    display.fillRoundRect(31, 22, 67, 20, 1, 0);
    display.setTextColor(1);
    display.setTextWrap(false);
    display.setCursor(46, 31);
    display.print("Enabled");
    display.drawBitmap(32, 23, sm_border_bmp, 65, 18, 1);
    display.drawBitmap(36, 27, lock_bmp, 7, 8, 1);
    display.drawBitmap(46, 25, sm_txt_bmp, 36, 5, 1);
}

// Display Modes
//=============================================================//

// Switch Mode Menu
static void display_menu(Adafruit_SSD1306& display, Menu& menu, bool Dl, bool Dr, bool Z) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(0, 0);
    display.drawBitmap(16, 1, menu_border_bmp, 96, 61, 1);

    // Draw arrows
    if (Dl && Z) {
        display.fillTriangle(10, 22, 10, 40, 1, 31, SSD1306_WHITE);
    } else {
        display.drawTriangle(10, 22, 10, 40, 1, 31, SSD1306_WHITE);
    }

    if (Dr && Z) {
        display.fillTriangle(118, 22, 118, 40, 127, 31, SSD1306_WHITE);
    } else {
        display.drawTriangle(118, 22, 118, 40, 127, 31, SSD1306_WHITE);
    }

    // Extra drawing
    menu.DrawMenuSwitch(display);

    // Measure text width and height
    int16_t x1, y1;
    uint16_t w, h;
    const char* menu_text = menu.MenuName();
    display.getTextBounds(menu_text, 0, 0, &x1, &y1, &w, &h);

    // Center text on the screen
    int text_x = (SCREEN_WIDTH - w) / 2;
    int text_y = (SCREEN_HEIGHT + h) / 2;

    display.setCursor(text_x, text_y + 18); // Adjust to bottom of border
    display.print(menu_text);
}
