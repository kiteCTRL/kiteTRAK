#pragma once

#include "menu.h"
#include "settings.h"

#include <cmath>
#include <cstdlib>
#include "rain.h"
#include "flame.h"

// Display Animations (rain / fire)
struct AnimationsMenu : Menu
{
private:
    struct Splash 
    {
        int x;
        int y;
        uint32_t start_time;
        bool active;
    };

    static constexpr int SPLASH_DURATION = 2000; // total duration in ms
    static constexpr int RING_COUNT = 3;
    static constexpr int RING_DELAY = SPLASH_DURATION / RING_COUNT; // delay between rings
    static constexpr int MAX_RADIUS = 15;                           // maximum radius of rings
    static constexpr int FIZZLE_DURATION = 300;                     // duration for fizzle-out effect in ms
    static constexpr int MAX_SPLASHES = 30;

    int rain_frame = 0;
    int flame_frame = 0;
    uint32_t last_frame_ms = 0;
    Splash splashes[MAX_SPLASHES]{}; // Splash animation state

public:
    virtual const char* MenuName() override { return "Animations"; };
    virtual void Draw(
        const Buttons& buttons,
        const Buttons& previous_buttons,
        const PhobConfig& config, 
        Settings& settings,
        Adafruit_SSD1306& display,
        uint32_t now_ms
    ) override
    {
        display.clearDisplay();

        AnimationsViewIndex anim_view_index = settings.Screen.anim_view_index;

        // Update frame every ~33ms for ~30 fps
        if (now_ms - last_frame_ms >= 33)
        {
            if (anim_view_index == AnimationsViewIndex::RAIN)
            {
                rain_frame = (rain_frame + 1) % 47;
            }
            else if (anim_view_index == AnimationsViewIndex::FLAME)
            {
                flame_frame = (flame_frame + 1) % 157;
            }

            last_frame_ms = now_ms;
        }

        if (anim_view_index == AnimationsViewIndex::RAIN)
        {
            display.drawBitmap(0, 0, epd_bitmap_allArray_rain[rain_frame], 128, 64, SSD1306_WHITE);
        }
        else if (anim_view_index == AnimationsViewIndex::FLAME)
        {
            display.drawBitmap(0, 0, epd_bitmap_allArray_flame[flame_frame], 128, 64, SSD1306_WHITE);
        }
        else if (anim_view_index == AnimationsViewIndex::RIPPLE)
        {
            DrawRippleAnimation(buttons, previous_buttons, display, now_ms);
        }

        display.display();
    }

    virtual void ToggleSubMenu(SubMenuNavDirection direction, Settings& settings) override
    {
        AnimationsViewIndex& anim_view_index = settings.Screen.anim_view_index;
        if (direction == SubMenuNavDirection::DOWN)
        {
            anim_view_index = static_cast<AnimationsViewIndex>((anim_view_index + 1) % AnimationsViewIndex::ANIMATIONS_VIEW_MAX);
        }
        else
        {
            anim_view_index = static_cast<AnimationsViewIndex>((anim_view_index - 1 + AnimationsViewIndex::ANIMATIONS_VIEW_MAX) % AnimationsViewIndex::ANIMATIONS_VIEW_MAX);
        }

        settings.Save();
    }

    virtual void DrawMenuSwitch(Adafruit_SSD1306& display) override
    {
        display.drawBitmap(57, 14, film_bmp, 15, 16, 1);
    }

private:
    void DrawRippleAnimation(const Buttons& buttons, const Buttons& previous_buttons, Adafruit_SSD1306& display, uint32_t now_ms)
    {
        // Button ripple effect (check if any button was just pressed)
        if ((buttons.A && !previous_buttons.A) || (buttons.B && !previous_buttons.B) ||
            (buttons.X && !previous_buttons.X) || (buttons.Y && !previous_buttons.Y) ||
            (buttons.Z && !previous_buttons.Z) || (buttons.S && !previous_buttons.S) ||
            (buttons.Du && !previous_buttons.Du) || (buttons.Dd && !previous_buttons.Dd) ||
            (buttons.Dl && !previous_buttons.Dl) || (buttons.Dr && !previous_buttons.Dr))
        {
            // Find first inactive splash and create new one
            for (int i = 0; i < MAX_SPLASHES; i++)
            {
                if (!splashes[i].active)
                {
                    splashes[i].x = rand() % (SCREEN_WIDTH - 10) + 10;
                    splashes[i].y = rand() % (SCREEN_HEIGHT - 10) + 10;
                    splashes[i].start_time = now_ms;
                    splashes[i].active = true;
                    break;
                }
            }
        }

        // Draw all active splash animations
        for (int s = 0; s < MAX_SPLASHES; s++)
        {
            if (splashes[s].active)
            {
                uint32_t elapsed = now_ms - splashes[s].start_time;

                // Draw each ring with overlap (back-to-back)
                for (int ring = 0; ring < RING_COUNT; ring++)
                {
                    int ring_start = ring * (2 * RING_DELAY / 3);
                    int ring_expand_end = ring_start + RING_DELAY;
                    int fizzle_start = ring_expand_end - FIZZLE_DURATION; // fizzle starts before expansion ends

                    if (elapsed >= ring_start && elapsed < ring_expand_end)
                    {
                        // This ring is expanding
                        int age = elapsed - ring_start;
                        int radius = (age * MAX_RADIUS) / RING_DELAY;

                        if (elapsed < fizzle_start)
                        {
                            // Normal expansion - full circle
                            display.drawCircle(splashes[s].x, splashes[s].y, radius, SSD1306_WHITE);
                        }
                        else
                        {
                            // Fizzle phase during final expansion - draw with increasing gaps
                            int fizzle_age = elapsed - fizzle_start;
                            int gap_size = (fizzle_age * 8) / FIZZLE_DURATION; // gaps grow from 0 to 8 pixels

                            // Draw circle as dashes/segments that disappear
                            for (int angle = 0; angle < 360; angle += (4 + gap_size))
                            {
                                int angle_rad = angle;
                                int next_angle = angle + (4 - gap_size / 2); // shrinking segment
                                if (next_angle > angle)
                                {
                                    // Draw a small arc segment
                                    for (int a = angle_rad; a < next_angle && a < 360; a += 2)
                                    {
                                        float rad = (a * 3.14159 / 180.0);
                                        int px = splashes[s].x + (radius * cos(rad));
                                        int py = splashes[s].y + (radius * sin(rad));
                                        display.drawPixel(px, py, SSD1306_WHITE);
                                    }
                                }
                            }
                        }
                    }
                }

                // Stop animation after total duration
                if (elapsed >= SPLASH_DURATION)
                {
                    splashes[s].active = false;
                }
            }
        }
    }
};