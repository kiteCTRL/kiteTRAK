#pragma once

#include "menu.h"
#include "settings.h"

#include <cmath>
#include <algorithm>
#include "Picopixel.h"
#include "draw_helpers.h"
#include "bitmaps.h"

// Display PhobGCC Settings / QR Code for Calibration
struct CalibrationMenu : Menu
{
private:
    struct StickWaveSample 
    {
        uint32_t timestamp_us;
        int16_t ax;
        int16_t ay;
        int16_t cx;
        int16_t cy;
    };
    static constexpr uint32_t WAVE_HISTORY_SIZE = 256;
    static constexpr uint32_t WAVE_CAPTURE_SIZE = 256;
    static constexpr uint32_t WAVE_PRETRIGGER_US = 50000;
    static constexpr uint32_t WAVE_POSTTRIGGER_US = 150000;
    static constexpr uint32_t WAVE_WINDOW_US = WAVE_PRETRIGGER_US + WAVE_POSTTRIGGER_US;

    static inline StickWaveSample waveform_history[WAVE_HISTORY_SIZE] = {};
    static inline StickWaveSample waveform_capture[WAVE_CAPTURE_SIZE] = {};
    static inline uint32_t waveform_history_next = 0;
    static inline uint32_t waveform_history_count = 0;
    static inline uint32_t waveform_capture_count = 0;
    static inline bool waveform_stick_c = false;
    static inline bool waveform_axis_y = false;
    static inline bool waveform_armed = false;
    static inline bool waveform_capturing = false;
    static inline bool waveform_capture_done = false;
    static inline int waveform_initial_direction = 0;
    static inline int waveform_max_snapback = 0;
    static inline uint32_t waveform_trigger_us = 0;
    static inline bool waveform_prev_a = false;
    static inline bool waveform_prev_x = false;
    static inline bool waveform_prev_y = false;

public:
    virtual const char* MenuName() override { return "Cal. Guide"; };
    virtual void Draw(
        const Buttons& buttons,
        const Buttons& previous_buttons,
        const PhobConfig& config, 
        Settings& settings,
        Adafruit_SSD1306& display,
        uint32_t now_ms
    ) override
    {
        CalibrationViewIndex cal_view_index = settings.Screen.cal_view_index;

        // D-pad down opens help on stick calibration and waveform views.
        const bool active_stick_calibration = cal_view_index == 1 && config.calibration_step >= 0;
        const bool dpad_help_view = active_stick_calibration || cal_view_index == 2;
        const bool help_input = dpad_help_view
                                    ? buttons.Dd
                                    : cal_view_index != 0 && buttons.Cy_melee < -0.9f;
        const bool cal_help_menu = help_input && !buttons.Z && !config.safe_mode;

        display.clearDisplay();

        if (cal_view_index == CalibrationViewIndex::QR_GUIDE)
        {
            // Display calibration guide QR code
            display.drawBitmap(62, 0, guide_qr_bmp, 60, 60, SSD1306_WHITE);
            display.setFont(&Picopixel);
            display.setCursor(0, 6);
            display.println("Scan for PhobGCC");
            display.println("calibration");
            display.println("guide");
        }
        else if (config.safe_mode)
        {
            display.setTextSize(1);
            display.setTextColor(SSD1306_WHITE);
            display.drawBitmap(0, 0, alert_bmp, 9, 8, 1);
            display.setFont();
            display.setCursor(11, 1);
            display.println("To configure or ");
            display.println("calibrate PhobGCC,");
            display.println("disable Safe-Mode by");
            display.println("holding A+X+Y+Start");
            display.println("for 3 seconds.");
        }
        else if (cal_view_index == CalibrationViewIndex::STICK_CALIBRATION && !config.safe_mode)
        {
            DrawStickCalibration(buttons, config, display, now_ms);
        }
        else if (cal_view_index == CalibrationViewIndex::WAVEFORM)
        {
            DrawWaveform(display);
        }
        else if (cal_view_index == CalibrationViewIndex::A_STICK_SETTINGS)
        {
            // Display A-Stick settings
            display.setTextSize(1);
            display.setTextColor(SSD1306_WHITE);
            display.setFont();
            display.setCursor(0, 0);
            display.println("A-Stick Settings:");
            display.println();
            display.printf("Snapback : %2d,%2d \n", config.xSnapback, config.ySnapback);
            display.printf("Waveshape: %2d,%2d \n", config.axWaveshaping, config.ayWaveshaping);
            display.printf("Smoothing: %2d,%2d \n", config.axSmoothing, config.aySmoothing);
            display.println();
            display.printf("Scaling: %d \n", config.astickAnalogScaler);
            display.printf("Car. Snapping: %d", config.astickCardinalSnapping);
            display.setFont(&Picopixel);
            display.setCursor(73, 13);
            display.print("X");
            display.drawLine(72, 14, 76, 14, 1);
            display.setCursor(91, 13);
            display.print("Y");
            display.drawLine(90, 14, 94, 14, 1);
        }
        else if (cal_view_index == CalibrationViewIndex::C_STICK_SETTINGS)
        {
            // Display C-Stick settings
            display.setTextSize(1);
            display.setTextColor(SSD1306_WHITE);
            display.setFont();
            display.setCursor(0, 0);
            display.println("C-Stick Settings:");
            display.println();
            display.printf("Snapback : %2d,%2d \n", config.cxSmoothing, config.cySmoothing);
            display.printf("Waveshape: %2d,%2d \n", config.cxWaveshaping, config.cyWaveshaping);
            display.println();
            display.printf("Scaling: %d \n", config.cstickAnalogScaler);
            display.printf("Car. Snapping: %d", config.cstickCardinalSnapping);
            display.setFont(&Picopixel);
            display.setCursor(73, 13);
            display.print("X");
            display.drawLine(72, 14, 76, 14, 1);
            display.setCursor(91, 13);
            display.print("Y");
            display.drawLine(90, 14, 94, 14, 1);
        }
        else if (cal_view_index == CalibrationViewIndex::TRIGGER_SETTINGS)
        {
            // Display Trigger settings
            display.setTextSize(1);
            display.setTextColor(SSD1306_WHITE);
            display.setFont();
            display.setCursor(0, 0);
            display.println("Trigger Settings:");
            display.println();
            display.printf("L Mode  : %d \n", config.lConfig + 1);
            display.printf("L Offset: %d \n", config.lTriggerOffset);
            display.println();
            display.printf("R Mode  : %d \n", config.rConfig + 1);
            display.printf("R Offset: %d", config.rTriggerOffset);
        }
        else if (cal_view_index == CalibrationViewIndex::BUTTON_REMAPS)
        {
            // Button remaps
            display.setTextSize(1);
            display.setTextColor(SSD1306_WHITE);
            display.setFont();
            display.setCursor(0, 0);
            display.println("Button Remaps:");
            display.println();

            // Helper lambda to get button name from bitmask
            auto get_button_name = [](uint8_t mask) -> const char *
            {
                if (mask & (1 << 0))
                    return "A";
                if (mask & (1 << 1))
                    return "B";
                if (mask & (1 << 2))
                    return "Du";
                if (mask & (1 << 3))
                    return "L";
                if (mask & (1 << 4))
                    return "R";
                if (mask & (1 << 5))
                    return "X";
                if (mask & (1 << 6))
                    return "Y";
                if (mask & (1 << 7))
                    return "Z";
                return "-";
            };

            // Display all button remaps across two compact columns.
            // display.setFont(&Picopixel);
            display.setCursor(0, 16);
            display.printf("A<->%s", get_button_name(config.aRemap));
            display.setCursor(54, 16);
            display.printf("B<->%s", get_button_name(config.bRemap));
            display.setCursor(0, 26);
            display.printf("Du<->%s", get_button_name(config.dRemap));
            display.setCursor(54, 26);
            display.printf("L<->%s", get_button_name(config.lRemap));
            display.setCursor(0, 36);
            display.printf("R<->%s", get_button_name(config.rRemap));
            display.setCursor(54, 36);
            display.printf("X<->%s", get_button_name(config.xRemap));
            display.setCursor(0, 46);
            display.printf("Y<->%s", get_button_name(config.yRemap));
            display.setCursor(54, 46);
            display.printf("Z<->%s", get_button_name(config.zRemap));
        }
        else if (cal_view_index == CalibrationViewIndex::OTHER_SETTINGS)
        {
            // Other settings
            display.setTextSize(1);
            display.setTextColor(SSD1306_WHITE);
            display.setFont();
            display.setCursor(0, 0);
            display.println("Other Settings:");
            display.println();
            display.printf("Auto Initialize: %s \n", config.autoInit ? "On" : "Off");
            display.printf("Tournament Mode: %d \n", config.tournamentToggle + 1);
            display.printf("Rumble Strength: %d", config.rumble);
        }

        // Display help menu overlay if active
        if (cal_help_menu)
        {
            display.fillRect(0, 0, 128, 64, SSD1306_BLACK);
            display.setTextSize(1);
            display.setTextColor(SSD1306_WHITE);
            display.setFont();

            // Display help text based on current view and state
            if (cal_view_index == CalibrationViewIndex::STICK_CALIBRATION)
            {
                // Stick calibration help
                display.setCursor(0, 0);

                if (config.calibration_step < 0)
                {
                    display.setFont();
                    display.println("Stick Calibration:");
                    display.setFont(&Picopixel);
                    display.println();
                    display.println("This allows you to calibrate");
                    display.println("the A-Stick or C-Stick by assigning");
                    display.println("and adjusting  your controller");
                    display.println("notch positions.");
                }
                else if (config.calibration_step >= 0 && config.calibration_step < 16)
                {
                    display.setFont();
                    display.println("Notch Calibration:");
                    display.setFont(&Picopixel);
                    display.println();
                    display.println("Move the stick being calibrated into");
                    display.println("the center position or notch shown");
                    display.println("on opposite stick, then press");
                    display.println("A/L/R to confirm position.");
                }
                else if (config.calibration_step >= 16 && config.calibration_step < 32)
                {
                    display.setFont();
                    display.println("Custom Notches:");
                    display.setFont(&Picopixel);
                    display.println();
                    display.println("Continue following the same");
                    display.println("steps to calibrate custom notches.");
                    display.println();
                    display.println("If you do not have custom notches,");
                    display.println("leave the stick centered and");
                    display.println("press A/L/R to skip.");
                }
                else if (config.calibration_step >= 32)
                {
                    display.setFont();
                    display.println("Notch Adjustment:");
                    display.setFont(&Picopixel);
                    display.println();
                    display.println("Move stick to shown notch position");
                    display.println("and adjust CW and CCW by pressing");
                    display.println("X and Y respectively and A/L/R");
                    display.println("to confirm.");
                    display.setCursor(0, 54);
                    display.println("NE: ( 0.70,  0.70), NW: (-0.70,  0.70)");
                    display.println("SE: (-0.70, -0.70), SW: ( 0.70, -0.70)");
                }
            }
            else if (cal_view_index == CalibrationViewIndex::WAVEFORM)
            {
                display.setCursor(0, 0);
                display.println("Snapback Inputs:");
                display.println();
                display.println("Change Direction: X/Y");
                display.println("Change Stick: A");
            }
            else if (cal_view_index == CalibrationViewIndex::A_STICK_SETTINGS)
            {
                // A-Stick settings help
                display.setCursor(0, 0);
                display.println("A-Stick Commands:");
                display.println();
                display.println("Snpback: A+X/Y+Du/Dd");
                display.println("Wvshape: L+X/Y+Du/Dd");
                display.println("Smooth : R+X/Y+Du/Dd");
                display.println();
                display.println("Scaling : L+A+Du/Dd");
                display.println("Snapping: R+A+Du/Dd");
            }
            else if (cal_view_index == CalibrationViewIndex::C_STICK_SETTINGS)
            {
                // C-Stick settings help
                display.setCursor(0, 0);
                display.println("C-Stick Commands:");
                display.println();
                display.println("Snpback: AZ+X/Y+Du/Dd");
                display.println("Wvshape: LZ+X/Y+Du/Dd");
                display.println();
                display.println("Scaling : L+A+Z+Du/Dd");
                display.println("Snapping: R+A+Z+Du/Dd");
            }
            else if (cal_view_index == CalibrationViewIndex::TRIGGER_SETTINGS)
            {
                // Trigger settings help
                display.setCursor(0, 0);
                display.println("Trigger Commands:");
                display.println();
                display.println("L Mode  : AB+L");
                display.println("L Offset: B+L+Du/Dd");
                display.println();
                display.println("R Mode  : AB+R");
                display.println("R Offset: B+R+Du/Dd");
            }
            else if (cal_view_index == CalibrationViewIndex::BUTTON_REMAPS)
            {
                // Button remaps help
                display.setCursor(0, 0);
                display.println("Btn Remap Commands:");
                display.println();
                display.println("Start Remap: B+X+Y");
                display.setFont(&Picopixel);
                display.println("Then press A,B,Du,L,R,X,Y,Z");
                display.println("in the order you want them remapped.");
                display.println();
                display.println("Example: Remap X<->Z");
                display.println("Press A,B,Du,L,R,Z,Y,X");
            }
            else if (cal_view_index == CalibrationViewIndex::OTHER_SETTINGS)
            {
                // Other settings help
                display.setCursor(0, 0);
                display.println("Other Commands:");
                display.println();
                display.println("Auto Init : A+X+Y+Z");
                display.println("Tourn Mode: Z+Strt+Du");
                display.println("Rumble Str: AB+Du/Dd");
            }
        }

        display.display();
    }

    virtual void ToggleSubMenu(SubMenuNavDirection direction, Settings& settings) override
    {
        CalibrationViewIndex& cal_view_index = settings.Screen.cal_view_index;
        if (direction == SubMenuNavDirection::DOWN)
        {
            cal_view_index = static_cast<CalibrationViewIndex>((cal_view_index + 1) % CalibrationViewIndex::CALIBRATION_VIEW_MAX);
        }
        else
        {
            cal_view_index = static_cast<CalibrationViewIndex>((cal_view_index - 1 + CalibrationViewIndex::CALIBRATION_VIEW_MAX) % CalibrationViewIndex::CALIBRATION_VIEW_MAX);
        }

        settings.Save();
    }

    virtual void DrawMenuSwitch(Adafruit_SSD1306& display) override
    {
        display.drawBitmap(56, 14, guide_icon_bmp, 17, 16, 1);
    }

private:
    void DrawStickCalibration(const Buttons& buttons, const PhobConfig& config, Adafruit_SSD1306& display, uint32_t now_ms)
    {
        // Display stick calibration
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setFont();
        display.setCursor(0, 0);

        if (config.calibration_step < 0)
        {
            display.println("Stick Calibration:");
            display.setFont();

            display.println();
            display.setFont(&Picopixel);
            display.println("Hold the inputs below for 1 second");
            display.println("to enter stick calibration mode:");
            display.setFont();
            display.println();
            display.println("For A-Stick: A+X+Y+L");
            display.println("For C-Stick: A+X+Y+R");
        }
        else if (config.calibration_step >= 0 && config.whichStick == 0)
        {
            display_stick(display, buttons, "a");
            display_stick(display, buttons, "c");
            display.setCursor(0, 46);
            display.printf("Ax:% 7.4f", buttons.Ax_melee);
            display.setCursor(0, 55);
            display.printf("Ay:% 7.4f", buttons.Ay_melee);
            if (config.calibration_step >= 0)
            {
                display.setFont(&Picopixel);
                display.setCursor(62, 15);
                display.println("Move A-Stick here:");

                // Flash help text at key calibration steps
                bool show_help_text = true;
                if (config.calibration_step == 0 || config.calibration_step == 16 || config.calibration_step == 32)
                {
                    // Toggle every 500ms
                    show_help_text = ((now_ms / 500) % 2) == 0;
                }

                if (show_help_text)
                {
                    display.setCursor(62, 6);
                    display.print("Dpad down for help.");
                }
            }
        }
        else if (config.calibration_step >= 0 && config.whichStick == 1)
        {
            display_stick(display, buttons, "a");
            display_stick(display, buttons, "c");
            display.setCursor(68, 0);
            display.printf("Cx:% 7.4f", buttons.Cx_melee);
            display.setCursor(68, 9);
            display.printf("Cy:% 7.4f", buttons.Cy_melee);
            if (config.calibration_step >= 0)
            {
                display.setFont(&Picopixel);
                display.setCursor(0, 51);
                display.println("Move C-Stick here:");

                // Flash help text at key calibration steps
                bool show_help_text = true;
                if (config.calibration_step == 0 || config.calibration_step == 16 || config.calibration_step == 32)
                {
                    // Toggle every 500ms
                    show_help_text = ((now_ms / 500) % 2) == 0;
                }

                if (show_help_text)
                {
                    display.setCursor(0, 60);
                    display.print("Dpad down for help.");
                }
            }
        }
    }

    void DrawWaveform(Adafruit_SSD1306& display)
    {
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setFont();
        display.setCursor(0, 0);
        display.printf("%c%c Snapback", waveform_stick_c ? 'C' : 'A', waveform_axis_y ? 'y' : 'x');
        display.setCursor(79, 0);
        if (waveform_capture_done)
        {
            display.printf("Max:%d", waveform_max_snapback);
        }
        else
        {
            display.print("Max:--");
        }
        const int graph_x = 0;
        const int graph_y = 12;
        const int graph_w = 128;
        const int graph_h = 52;
        const int center_y = graph_y + graph_h / 2;
        const float y_scale = (graph_h - 2) / 210.0f;
        display.drawRect(graph_x, graph_y, graph_w, graph_h, SSD1306_WHITE);

        for (int x = graph_x + 1; x < graph_x + graph_w - 1; x += 4)
        {
            display.drawPixel(x, center_y, SSD1306_WHITE);
        }
        const int deadzone_pixels = static_cast<int>(23 * y_scale + 0.5f);
        for (int x = graph_x + 1; x < graph_x + graph_w - 1; x += 4)
        {
            display.drawPixel(x, center_y - deadzone_pixels, SSD1306_WHITE);
            display.drawPixel(x, center_y + deadzone_pixels, SSD1306_WHITE);
        }

        const int trigger_x = graph_x + static_cast<int>(WAVE_PRETRIGGER_US * graph_w / WAVE_WINDOW_US);
        for (int y = graph_y + 1; y < graph_y + graph_h - 1; y += 4)
        {
            display.drawPixel(trigger_x, y, SSD1306_WHITE);
        }

        if (!waveform_capture_done)
        {
            return;
        }

        bool has_previous = false;
        int previous_x = 0;
        int previous_y = 0;
        for (uint32_t i = 0; i < waveform_capture_count; ++i)
        {
            const StickWaveSample &sample = waveform_capture[i];
            const int32_t relative_us = static_cast<int32_t>(sample.timestamp_us - waveform_trigger_us);
            const int32_t window_us = relative_us + static_cast<int32_t>(WAVE_PRETRIGGER_US);
            if (window_us < 0 || window_us > static_cast<int32_t>(WAVE_WINDOW_US))
            {
                continue;
            }

            const int x = graph_x + window_us * (graph_w - 1) / WAVE_WINDOW_US;
            const int16_t value = selected_wave_value(sample);
            int y = center_y - static_cast<int>(lroundf(value * y_scale));
            y = std::max(graph_y + 1, std::min(graph_y + graph_h - 2, y));
            if (has_previous)
            {
                display.drawLine(previous_x, previous_y, x, y, SSD1306_WHITE);
            }
            else
            {
                display.drawPixel(x, y, SSD1306_WHITE);
            }

            previous_x = x;
            previous_y = y;
            has_previous = true;
        }
    }

public:
    // main loop hook to process waveform inputs for all frames received
    static void process_waveform(const Buttons& buttons, uint32_t timestamp_us, bool waveform_controls_active)
    {
        bool waveform_selection_changed = false;
        if (waveform_controls_active)
        {
            if (buttons.A && !waveform_prev_a)
            {
                waveform_stick_c = !waveform_stick_c;
                waveform_selection_changed = true;
            }
            if (buttons.X && !waveform_prev_x)
            {
                waveform_axis_y = false;
                waveform_selection_changed = true;
            }
            if (buttons.Y && !waveform_prev_y)
            {
                waveform_axis_y = true;
                waveform_selection_changed = true;
            }
        }

        waveform_prev_a = buttons.A;
        waveform_prev_x = buttons.X;
        waveform_prev_y = buttons.Y;
        if (waveform_selection_changed)
        {
            reset_waveform_capture();
        }

        record_waveform_sample(buttons, timestamp_us, waveform_controls_active);
    }

// waveform processing helpers
private:
    static int16_t selected_wave_value(const StickWaveSample& sample) 
    {
        if (waveform_stick_c)
        {
            return waveform_axis_y ? sample.cy : sample.cx;
        }

        return waveform_axis_y ? sample.ay : sample.ax;
    }

    static void reset_waveform_capture()
    {
        waveform_armed = false;
        waveform_capturing = false;
        waveform_capture_done = false;
        waveform_initial_direction = 0;
        waveform_max_snapback = 0;
        waveform_capture_count = 0;
    }

    static void record_waveform_sample(const Buttons& buttons, uint32_t timestamp_us, bool capture_enabled) 
    {
        StickWaveSample sample = {
            timestamp_us,
            static_cast<int16_t>(buttons.Ax - ORG),
            static_cast<int16_t>(buttons.Ay - ORG),
            static_cast<int16_t>(buttons.Cx - ORG),
            static_cast<int16_t>(buttons.Cy - ORG)
        };

        waveform_history[waveform_history_next] = sample;
        waveform_history_next = (waveform_history_next + 1) % WAVE_HISTORY_SIZE;
        if (waveform_history_count < WAVE_HISTORY_SIZE)
        {
            waveform_history_count++;
        }

        if (!capture_enabled || waveform_capturing)
        {
            if (waveform_capturing)
            {
                const uint32_t elapsed_us = timestamp_us - waveform_trigger_us;
                if (elapsed_us <= WAVE_POSTTRIGGER_US)
                {
                    if (waveform_capture_count < WAVE_CAPTURE_SIZE)
                    {
                        waveform_capture[waveform_capture_count++] = sample;
                    }

                    const int16_t value = selected_wave_value(sample);
                    const int opposite_excursion = waveform_initial_direction > 0
                                                       ? -value
                                                       : value;
                    waveform_max_snapback = std::max(waveform_max_snapback, std::max(0, opposite_excursion));
                }
                if (elapsed_us >= WAVE_POSTTRIGGER_US)
                {
                    waveform_capturing = false;
                    waveform_capture_done = true;
                    waveform_armed = false;
                }
            }

            return;
        }

        const int16_t value = selected_wave_value(sample);
        if (!waveform_armed)
        {
            if (abs(value) >= 80)
            {
                waveform_armed = true;
                waveform_initial_direction = value > 0 ? 1 : -1;
            }

            return;
        }

        if (abs(value) < 23)
        {
            waveform_trigger_us = timestamp_us;
            waveform_capture_count = 0;
            const uint32_t history_start = (waveform_history_next + WAVE_HISTORY_SIZE - waveform_history_count) % WAVE_HISTORY_SIZE;
            for (uint32_t i = 0; i < waveform_history_count; ++i)
            {
                const StickWaveSample &prior = waveform_history[(history_start + i) % WAVE_HISTORY_SIZE];
                const int32_t relative_us = static_cast<int32_t>(prior.timestamp_us - waveform_trigger_us);
                if (relative_us >= -static_cast<int32_t>(WAVE_PRETRIGGER_US) &&
                    relative_us <= 0 &&
                    waveform_capture_count < WAVE_CAPTURE_SIZE)
                {
                    waveform_capture[waveform_capture_count++] = prior;
                }
            }

            waveform_max_snapback = 0;
            waveform_capturing = true;
            waveform_capture_done = false;
        }
    }
};