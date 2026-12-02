#pragma once

#include "pico/stdlib.h"

#include <Adafruit_SSD1306.h>
#include "FreeSansBoldOblique12pt7b.h"
#include "bitmaps.h"

static void DrifloonStartupAnimation(Adafruit_SSD1306& display) {
    display.setTextColor(1);
    display.setTextWrap(false);
    display.setFont(&FreeSansBoldOblique12pt7b);

    // 1- All moving and bouncing to right
    for (int i = 0; i < 63; i++) {
        int y_shift = ((i/6) % 2 == 0) ? 3 : 0;

        display.setCursor(136-(i*2), 39 + y_shift);
        display.print("kiteTRAK");
        display.drawBitmap(236-(i*2), 0 + y_shift, drifloon_left_bmp, 15, 22, 1);
        display.drawBitmap(134-(i*2), 1 + y_shift, drifloon_left_bmp, 15, 22, 1);

        display.display();
        busy_wait_ms(15);
        display.clearDisplay();
    }

    // 2 - All bouncing in place -> Drop -> Turnaround
    for (int i = 0; i < 46; i++) {
        int y_shift = ((i/6) % 2 == 0) ? 3 : 0;

        if (i < 6) {
          display.setCursor(12, 39 + y_shift);  
        } else {
          display.setCursor(12, 42);  
        }
        display.print("kiteTRAK");
        if (i < 18) {
            display.drawBitmap(10, 1 + y_shift, drifloon_left_bmp, 15, 22, 1);
        } else {
            display.drawBitmap(10, 1 + y_shift, drifloon_right_bmp, 15, 22, 1);
        }
        display.drawBitmap(112, 0 + y_shift, drifloon_left_bmp, 15, 22, 1);

        display.display();
        busy_wait_ms(15);
        display.clearDisplay();
    }

    // 3 - Drifloon moving outwards to sides
    for (int i = 0; i < (53); i++) {
        int y_shift = ((i/6) % 2 == 0) ? 3 : 0;

        display.setCursor(12, 42);
        display.print("kiteTRAK");
        display.drawBitmap(112+(i*2), 0 + y_shift, drifloon_right_bmp, 15, 22, 1);
        display.drawBitmap(10-(i*2), 1 + y_shift, drifloon_left_bmp, 15, 22, 1);

        display.display();
        busy_wait_ms(15);
        display.clearDisplay();
    }
}