#pragma once

#include "menu.h"
#include "settings.h"

#include <cstdio>
#include <cstdlib>
#include "flame.h"
#include "FreeSansBoldOblique12pt7b.h"

// Display Inputs Per Minute (IPM) Visuals
struct IpmMenu : Menu
{
private:
    // Rolling IPM (inputs per minute) buffer settings (0.25s buckets)
    static constexpr int WINDOW_SECONDS = 6; // total rolling window in seconds
    static constexpr int BUCKET_MS = 250; // each bucket duration in milliseconds (0.25s)
    static constexpr int ROLLING_BUCKETS = (WINDOW_SECONDS * 1000) / BUCKET_MS; // 24 buckets for 6s (0.25s buckets)

    static constexpr int IPM_SCALE = 60 / WINDOW_SECONDS; // scale factor to convert window to per-minute (60/6 = 10)
    static constexpr int MAX_IPM = 1000; // graph vertical axis max in inputs-per-minute
    static constexpr int IPM_FLAME = 700; // IPM level to trigger flame animation

    int bucket_counts[ROLLING_BUCKETS] = {0}; // raw event counts per bucket
    int ipm_buffer[ROLLING_BUCKETS] = {0}; // rolling sum (total IPM) snapshot at each bucket boundary for plotting
    int ipm_index = 0; // circular buffer index
    int events_this_bucket = 0; // events counted in the current 0.25s bucket
    uint32_t last_bucket_ms = 0; // last bucket timestamp in ms
    int rolling_sum = 0; // sum of counts in buffer
    int inputs_per_minute = 0; // computed IPM (scaled from WINDOW_SECONDS)
    int max_inputs_per_minute = 0; // track peak IPM
    
public:
    virtual const char* MenuName() override { return "IPM"; }
    virtual void Draw(
        const Buttons& buttons,
        const Buttons& previous_buttons,
        const PhobConfig& config,
        Settings& settings,
        Adafruit_SSD1306& display,
        uint32_t now_ms) override
    {
        // log new inputs
        CaptureInputEvents(buttons, previous_buttons, now_ms);

        IpmViewIndex ipm_view_index = settings.Screen.ipm_view_index;
        if (ipm_view_index == IpmViewIndex::MINIMAL_NUMBERS)
        {
            // Minimal: show only IPM label and numeric value
            display.clearDisplay();
            display.setTextSize(1);
            display.setTextColor(SSD1306_WHITE);
            display.setFont();
            display.setCursor(73, 4);
            display.print("Max:");
            display.setCursor(102, 4);
            display.print(max_inputs_per_minute);

            display.setFont(&FreeSansBoldOblique12pt7b);

            // Measure text width to center horizontally
            int16_t x1, y1;
            uint16_t w, h;
            char ipm_str[16];
            snprintf(ipm_str, sizeof(ipm_str), "%d", inputs_per_minute);
            display.getTextBounds(ipm_str, 0, 0, &x1, &y1, &w, &h);

            // Center x and position y
            int text_x = (SCREEN_WIDTH - w) / 2;
            display.setCursor(text_x, 40);
            display.print(ipm_str);

            if (inputs_per_minute > IPM_FLAME)
            {
                static int flame_frame = 0;
                display.drawBitmap(0, 12, epd_bitmap_allArray_flame[flame_frame], 128, 64, SSD1306_WHITE);
                flame_frame = (flame_frame + 1) % 157;
            }

            display.display();
        }
        else if (ipm_view_index == IpmViewIndex::GRAPH)
        {
            display.clearDisplay();

            // Header: IPM value (full view)
            display.setTextSize(1);
            display.setTextColor(SSD1306_WHITE);
            display.setFont();
            display.setCursor(2, 4);
            display.print("IPM:");
            display.setCursor(32, 4);
            display.print(inputs_per_minute);
            display.setCursor(73, 4);
            display.print("Max:");
            display.setCursor(102, 4);
            display.print(max_inputs_per_minute);

            if (inputs_per_minute > IPM_FLAME)
            {
                static int flame_frame = 0;
                display.drawBitmap(0, 12, epd_bitmap_allArray_flame[flame_frame], 128, 64, SSD1306_WHITE);
                flame_frame = (flame_frame + 1) % 157;
            }

            // Small moving bar graph of per-bucket counts
            const int graph_x = 0;
            const int graph_y = 12;
            const int graph_w = 128;
            const int graph_h = 52;
            const int buckets = ROLLING_BUCKETS; // should be 24
            int bar_w = graph_w / buckets;       // integer width per bar

            // Fixed scaling: graph axis is directly in IPM (0 to MAX_IPM)
            float scale = (float)graph_h / (float)MAX_IPM; // pixels per IPM

            // Draw border for graph area at screen edges
            display.drawRect(0, 12, 128, 52, SSD1306_WHITE);

            // Draw connected line plot: oldest at left (ipm_index is next write slot)
            int prev_x = 0;
            int prev_y = 0;
            bool has_prev = false;
            for (int k = 0; k < buckets; ++k)
            {
                int buf_idx = (ipm_index + k) % buckets;
                int v = ipm_buffer[buf_idx]; // v is in raw event counts
                // Convert to IPM for scaling
                int v_ipm = v * IPM_SCALE;
                // center x of the bucket
                int x = graph_x + k * bar_w + (bar_w / 2);
                // y coordinate: invert so larger values are higher on screen
                int y = graph_y + graph_h - (int)(v_ipm * scale + 0.5f);

                // clamp y within graph bounds
                if (y < graph_y)
                    y = graph_y;
                if (y > graph_y + graph_h)
                    y = graph_y + graph_h;

                if (has_prev)
                {
                    display.drawLine(prev_x, prev_y, x, y, SSD1306_WHITE);
                }
                // draw a pixel/point at the sample
                display.drawPixel(x, y, SSD1306_WHITE);
                prev_x = x;
                prev_y = y;
                has_prev = true;
            }

            display.display();
        }
    }

    virtual void ToggleSubMenu(SubMenuNavDirection direction, Settings& settings) override
    {
        IpmViewIndex& ipm_view_index = settings.Screen.ipm_view_index;
        if (direction == SubMenuNavDirection::DOWN)
        {
            ipm_view_index = static_cast<IpmViewIndex>((ipm_view_index + 1) % IpmViewIndex::IPM_VIEW_MAX);
        }
        else
        {
            ipm_view_index = static_cast<IpmViewIndex>((ipm_view_index - 1 + IpmViewIndex::IPM_VIEW_MAX) % IpmViewIndex::IPM_VIEW_MAX);
        }

        settings.Save();
    }

    virtual void DrawMenuSwitch(Adafruit_SSD1306& display) override
    {
        display.drawBitmap(38, -4, ipm_bmp, 50, 50, 1);
    }

private:
    void CaptureInputEvents(const Buttons& buttons, const Buttons& previous_buttons, uint32_t now_ms)
    {
        if (buttons.A && !previous_buttons.A)
            events_this_bucket++;
        if (buttons.B && !previous_buttons.B)
            events_this_bucket++;
        if (buttons.X && !previous_buttons.X)
            events_this_bucket++;
        if (buttons.Y && !previous_buttons.Y)
            events_this_bucket++;
        if (buttons.L && !previous_buttons.L)
            events_this_bucket++;
        if (buttons.R && !previous_buttons.R)
            events_this_bucket++;
        if (buttons.Z && !previous_buttons.Z)
            events_this_bucket++;

        if ((buttons.Ax - ORG >= 23 && previous_buttons.Ax - ORG < 23) || 
            (abs(buttons.Ax - ORG) < 23 && abs(previous_buttons.Ax - ORG) >= 23) || 
            (buttons.Ax - ORG <= -23 && previous_buttons.Ax - ORG > -23))
        {
            events_this_bucket++;
        }
            
        if ((buttons.Ay - ORG >= 23 && previous_buttons.Ay - ORG < 23) || 
            (abs(buttons.Ay - ORG) < 23 && abs(previous_buttons.Ay - ORG) >= 23) || 
            (buttons.Ay - ORG <= -23 && previous_buttons.Ay - ORG > -23))
        {
            events_this_bucket++;
        }
            
        if ((buttons.Cx - ORG >= 23 && previous_buttons.Cx - ORG < 23) || 
            (abs(buttons.Cx - ORG) < 23 && abs(previous_buttons.Cx - ORG) >= 23) || 
            (buttons.Cx - ORG <= -23 && previous_buttons.Cx - ORG > -23))
        {
            events_this_bucket++;
        }
            
        if ((buttons.Cy - ORG >= 23 && previous_buttons.Cy - ORG < 23) || 
            (abs(buttons.Cy - ORG) < 23 && abs(previous_buttons.Cy - ORG) >= 23) || 
            (buttons.Cy - ORG <= -23 && previous_buttons.Cy - ORG > -23))
        {
            events_this_bucket++;
        }

        // Update rolling buffer at bucket boundaries (every BUCKET_MS)
        unsigned long now_bucket = now_ms / BUCKET_MS;
        unsigned long last_bucket = last_bucket_ms / BUCKET_MS;
        if (now_bucket != last_bucket)
        {
            // Subtract outgoing bucket count from rolling sum
            rolling_sum -= bucket_counts[ipm_index];
            // Store new bucket event count
            bucket_counts[ipm_index] = events_this_bucket;
            // Add incoming bucket count to rolling sum
            rolling_sum += bucket_counts[ipm_index];
            // Store rolling sum (in IPM units) for plotting
            ipm_buffer[ipm_index] = rolling_sum;
            ipm_index = (ipm_index + 1) % ROLLING_BUCKETS;

            // compute IPM (which is already the rolling_sum)
            inputs_per_minute = rolling_sum * IPM_SCALE;

            // update max IPM if current exceeds it
            if (inputs_per_minute > max_inputs_per_minute)
            {
                max_inputs_per_minute = inputs_per_minute;
            }

            // reset counter for new bucket and update timestamp
            events_this_bucket = 0;
            last_bucket_ms = now_ms;
        }
    }
};