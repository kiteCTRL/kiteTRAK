#pragma once

#include <Adafruit_SSD1306.h>
#include "shared_types.h"

static void display_stick(Adafruit_SSD1306& display, const Buttons &btn, const String &stick = "a", bool mini_sticks = false) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setFont();
    display.setCursor(0, 0);

    if (mini_sticks == false) {
        if (stick == "a") {
            //a stickbox draw
            display.drawLine(27, 1, 13, 7, SSD1306_WHITE);
            display.drawLine(13, 7, 7, 21, SSD1306_WHITE);
            display.drawLine(7, 21, 13, 35, SSD1306_WHITE);
            display.drawLine(13, 35, 27, 41, SSD1306_WHITE);
            display.drawLine(27, 41, 41, 35, SSD1306_WHITE);
            display.drawLine(41, 35, 47, 21, SSD1306_WHITE);
            display.drawLine(47, 21, 41, 7, SSD1306_WHITE);
            display.drawLine(41, 7, 27, 1, SSD1306_WHITE);

            const uint16_t Ax_orig = 27;
            const uint16_t Ay_orig = 21;
            display.fillCircle(Ax_orig + btn.Ax_melee*20, Ay_orig - btn.Ay_melee*20, 3, SSD1306_WHITE);
        }
    
        if (stick == "c") {
            //c stickbox draw
            display.drawLine(100, 22, 86, 28, SSD1306_WHITE);
            display.drawLine(86, 28, 80, 42, SSD1306_WHITE);
            display.drawLine(80, 42, 86, 56, SSD1306_WHITE);
            display.drawLine(86, 56, 100, 62, SSD1306_WHITE);
            display.drawLine(100, 62, 114, 56, SSD1306_WHITE);
            display.drawLine(114, 56, 120, 42, SSD1306_WHITE);
            display.drawLine(120, 42, 114, 28, SSD1306_WHITE);
            display.drawLine(114, 28, 100, 22, SSD1306_WHITE);

            const uint16_t Cx_orig = 100;
            const uint16_t Cy_orig = 42;
            display.fillCircle(Cx_orig + btn.Cx_melee*20, Cy_orig - btn.Cy_melee*20, 3, SSD1306_WHITE);
        }
    }
}