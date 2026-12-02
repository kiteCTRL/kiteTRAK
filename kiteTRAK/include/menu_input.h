#pragma once

#include "menu.h"
#include "settings.h"

#include "bitmaps.h"
#include "draw_helpers.h"

// Display Input (sticks / buttons)
struct InputMenu : Menu
{
public:
    virtual const char* MenuName() override { return "Buttons"; }
    virtual void Draw(
        const Buttons& buttons,
        const Buttons& previous_buttons,
        const PhobConfig& config,
        Settings& settings,
        Adafruit_SSD1306& display,
        uint32_t now_ms) override
    {
        InputViewIndex input_view_index = settings.Screen.input_view_index;
        if (input_view_index == InputViewIndex::STICKS)
        {
            // Sticks view
            display_stick(display, buttons, "a");
            display.setCursor(0, 46);
            display.printf("Ax:% 7.4f", buttons.Ax_melee);
            display.setCursor(0, 55);
            display.printf("Ay:% 7.4f", buttons.Ay_melee);

            display_stick(display, buttons, "c");
            display.setCursor(68, 0);
            display.printf("Cx:% 7.4f", buttons.Cx_melee);
            display.setCursor(68, 9);
            display.printf("Cy:% 7.4f", buttons.Cy_melee);
        }
        else if (input_view_index == InputViewIndex::BUTTONS)
        {
            // Buttons view
            draw_dpad(display, 2, 0);
            display.drawCircle(93, 28, 10, 1);                  // a
            display.drawCircle(81, 42, 5, 1);                   // b
            display.drawBitmap(98, 10, xbutton_bmp, 15, 13, 1); // x
            display.drawBitmap(74, 10, ybutton_bmp, 15, 13, 1); // y
            display.drawRoundRect(93, 1, 20, 5, 2, 1);          // z
            display.drawCircle(59, 51, 3, 1);                   // start
            // L trigger: outline box (filled upward based on btn.La value)
            display.drawRect(2, 1, 7, 54, 1);
            int la_fill_height = (buttons.La * 54) / 255; // scale 0-255 to 0-54 pixels
            if (la_fill_height > 0)
            {
                display.fillRect(2, 55 - la_fill_height, 7, la_fill_height, 1); // fill upward from bottom
            }

            // R trigger: outline box (filled upward based on btn.Ra value)
            display.drawRect(119, 1, 7, 54, 1);
            int ra_fill_height = (buttons.Ra * 54) / 255; // scale 0-255 to 0-54 pixels
            if (ra_fill_height > 0)
            {
                display.fillRect(119, 55 - ra_fill_height, 7, ra_fill_height, 1); // fill upward from bottom
            }

            // Trigger value readouts beneath
            display.setTextSize(1);
            display.setFont();
            display.setCursor(0, 57);
            display.printf("%03d", buttons.La);
            display.setCursor(111, 57);
            display.printf("%03d", buttons.Ra);

            if (buttons.A)
            {
                display.fillCircle(93, 28, 10, 1);
            }
            if (buttons.B)
            {
                display.fillCircle(81, 42, 5, 1);
            }
            if (buttons.X)
            {
                display.drawBitmap(98, 10, xbutton_pressed_bmp, 15, 13, 1);
            }
            if (buttons.Y)
            {
                display.drawBitmap(74, 10, ybutton_pressed_bmp, 15, 13, 1);
            }
            if (buttons.Z)
            {
                display.fillRoundRect(93, 1, 20, 5, 2, 1);
            }
            if (buttons.S)
            {
                display.fillCircle(59, 51, 3, 1);
            }
            if (buttons.Dl)
            {
                display.fillRect(22, 27, 9, 5, 1);
            }
            if (buttons.Dr)
            {
                display.fillRect(36, 27, 9, 5, 1);
            }
            if (buttons.Du)
            {
                display.fillRect(31, 18, 5, 9, 1);
            }
            if (buttons.Dd)
            {
                display.fillRect(31, 32, 5, 9, 1);
            }
            if (buttons.L)
            {
                display.fillRect(2, 1, 7, 54, 1);
            }
            if (buttons.R)
            {
                display.fillRect(119, 1, 7, 54, 1);
            }
        }
        else if (input_view_index == InputViewIndex::DASHBOARD)
        {
            // Button/Sticks dashboard view
            display_buttons_dash(display, buttons);
        }

        display.display();
    }

    virtual void ToggleSubMenu(SubMenuNavDirection direction, Settings& settings) override
    {
        InputViewIndex &input_view_index = settings.Screen.input_view_index;
        if (direction == SubMenuNavDirection::DOWN)
        {
            input_view_index = static_cast<InputViewIndex>((input_view_index + 1) % InputViewIndex::INPUT_VIEW_MAX);
        }
        else
        {
            input_view_index = static_cast<InputViewIndex>((input_view_index - 1 + InputViewIndex::INPUT_VIEW_MAX) % InputViewIndex::INPUT_VIEW_MAX);
        }

        settings.Save();
    }

    virtual void DrawMenuSwitch(Adafruit_SSD1306& display) override
    {
        // Analog stick
        display.drawCircle(40, 21, 14, 1);
        display.drawCircle(40, 21, 10, 1);
        display.drawCircle(40, 21, 6, 1);

        display.drawCircle(84, 23, 10, 1); // a button
        display.drawCircle(72, 37, 5, 1); // b button
        display.drawBitmap(89, 5, xbutton_bmp, 15, 13, 1); // x button
        display.drawBitmap(65, 5, ybutton_bmp, 15, 13, 1); // y button
    }

private:
    void draw_dpad(Adafruit_SSD1306& display, int x=0, int y=0) 
    {
        // dpad-y
        display.drawRect(28+x, 17+y, 7, 25, 1);
        // dpad-x
        display.drawRect(19+x, 26+y, 25, 7, 1);
        // dpad-mask-u
        display.drawLine(29+x, 26+y, 33+x, 26+y, 0);
        // dpad-mask-r
        display.drawLine(34+x, 27+y, 34+x, 31+y, 0);
        // dpad-mask-d
        display.drawLine(33+x, 32+y, 29+x, 32+y, 0);
        // dpad-mask-l
        display.drawLine(28+x, 31+y, 28+x, 27+y, 0);
    }

    void display_buttons_dash(Adafruit_SSD1306& display, const Buttons& btn) 
    {
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setFont();
        display.setCursor(0, 0);

        display.println("Digital Inputs:");
        display.print("A"); display.print(btn.A);
        display.print(" B"); display.print(btn.B);
        display.print(" X"); display.print(btn.X);
        display.print(" Y"); display.print(btn.Y);
        display.print(" Z"); display.print(btn.Z);
        display.print(" S"); display.println(btn.S);

        display.print("l"); display.print(btn.Dl);
        display.print(" r"); display.print(btn.Dr);
        display.print(" u"); display.print(btn.Du);
        display.print(" d"); display.print(btn.Dd);
        display.print(" L"); display.print(btn.L);
        display.print(" R"); display.println(btn.R);
        display.println();

        display.println("Analog Inputs:");
        display.printf("Ax:% 7.4f Ay:% 7.4f", btn.Ax_melee, btn.Ay_melee);
        display.println();
        display.printf("Cx:% 7.4f Cy:% 7.4f", btn.Cx_melee, btn.Cy_melee);
        display.println();
        display.printf("La:%03d", btn.La);
        display.printf(" Ra:%03d", btn.Ra);
    }
};