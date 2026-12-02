#pragma once

#include "menu.h"

#include <cstdio>
#include "FreeSerifBoldItalic18pt7b.h"
#include "FreeSerifBoldItalic12pt7b.h"

// Display Clock (elapsed time since power-on)
struct ClockMenu : Menu
{
public:
    virtual const char* MenuName() override { return "Timer"; }
    virtual void Draw(
        const Buttons& buttons,
        const Buttons& previous_buttons,
        const PhobConfig& config,
        Settings& settings,
        Adafruit_SSD1306& display,
        uint32_t now_ms) override
    {
        display.clearDisplay();
       
        // Get elapsed time in milliseconds and convert to seconds
        unsigned long elapsed_ms = now_ms;
        unsigned long total_secs = elapsed_ms / 1000;
        
        // Calculate HH:MM:SS
        int hours = (total_secs / 3600) % 24;
        int minutes = (total_secs / 60) % 60;
        int seconds = total_secs % 60;

        // Format as HH:MM:SS
        char time_str[16];
        snprintf(time_str, sizeof(time_str), "%02d: %02d:", hours, minutes);

        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setFont(&FreeSerifBoldItalic18pt7b);
        display.setCursor(0, 41);
        display.print(time_str);
        display.setFont(&FreeSerifBoldItalic12pt7b);
        display.setCursor(103, 41);
        display.printf("%02d", seconds);

        display.display();
    }

    virtual void DrawMenuSwitch(Adafruit_SSD1306& display) override
    {
        display.drawBitmap(57, 14, clock_bmp, 15, 16, 1);
    }
};