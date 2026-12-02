#pragma once

#include "menu.h"
#include "settings.h"

struct SettingsMenu : Menu
{
    virtual const char* MenuName() override { return "Settings"; };
    virtual void Draw(
        const Buttons& buttons,
        const Buttons& previous_buttons,
        const PhobConfig& config, 
        Settings& settings,
        Adafruit_SSD1306& display,
        uint32_t now_ms
    ) override
    {
        SettingsViewIndex settings_view_index = settings.Screen.settings_view_index;

        // dpad left/right to change selected setting
        if (!buttons.Z && (buttons.Dl || buttons.Dr) && !(previous_buttons.Dl || previous_buttons.Dr))
        {
            const int direction = buttons.Dl ? -1 : 1;
            if (settings_view_index == SettingsViewIndex::STARTUP_ANIMATION)
            {
                const int count = static_cast<int>(STARTUP_ANIMATION_COUNT);
                settings.KT.startup_animation_slot = (settings.KT.startup_animation_slot + direction + count) % count;
            }
            else if (settings_view_index == SettingsViewIndex::STARTUP_MENU)
            {
                const int count = NUM_MODES + 1; // +1 for last used
                settings.KT.startup_menu = static_cast<DisplayMode>((settings.KT.startup_menu + direction + count) % count);
            }

            settings.Save();
        }

        // play selected startup animation on c-down
        if (settings_view_index == SettingsViewIndex::STARTUP_ANIMATION && buttons.Cy_melee < -0.9f)
        {
            display.clearDisplay();
            STARTUP_ANIMATIONS[settings.KT.startup_animation_slot].Animation(display);
        }

        display.clearDisplay();
        display.setFont();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setTextWrap(false);
        display.setCursor(0, 0);
        display.println("Settings");
        display.drawFastHLine(0, 10, SCREEN_WIDTH, SSD1306_WHITE);

        // TODO if we add more settings, we'll need to figure out scrolling and change this up a bit
        DrawRow(
            display, 
            settings_view_index == SettingsViewIndex::STARTUP_ANIMATION, 
            14, 
            "Startup animation:", 
            STARTUP_ANIMATIONS[settings.KT.startup_animation_slot].Name.data());
        DrawRow(
            display, 
            settings_view_index == SettingsViewIndex::STARTUP_MENU, 
            34, 
            "Startup menu:", 
            settings.KT.startup_menu == DisplayMode::NUM_MODES ? "Last used" : menus::GetMenu(settings.KT.startup_menu).MenuName());

        display.display();
    }

    virtual void ToggleSubMenu(SubMenuNavDirection direction, Settings& settings) override
    {
        SettingsViewIndex& settings_view_index = settings.Screen.settings_view_index;
        if (direction == SubMenuNavDirection::DOWN)
        {
            settings_view_index = static_cast<SettingsViewIndex>((settings_view_index + 1) % SettingsViewIndex::SETTINGS_VIEW_MAX);
        }
        else
        {
            settings_view_index = static_cast<SettingsViewIndex>((settings_view_index - 1 + SettingsViewIndex::SETTINGS_VIEW_MAX) % SettingsViewIndex::SETTINGS_VIEW_MAX);
        }

        settings.Save();
    }

    virtual void DrawMenuSwitch(Adafruit_SSD1306& display) override
    {
        display.drawCircle(64, 23, 9, SSD1306_WHITE);
        display.drawCircle(64, 23, 3, SSD1306_WHITE);
        display.fillRect(62, 10, 5, 5, SSD1306_WHITE);
        display.fillRect(62, 32, 5, 5, SSD1306_WHITE);
        display.fillRect(51, 21, 5, 5, SSD1306_WHITE);
        display.fillRect(73, 21, 5, 5, SSD1306_WHITE);
        display.drawLine(55, 14, 59, 18, SSD1306_WHITE);
        display.drawLine(69, 28, 73, 32, SSD1306_WHITE);
        display.drawLine(55, 32, 59, 28, SSD1306_WHITE);
        display.drawLine(69, 18, 73, 14, SSD1306_WHITE);
    }

private:
    void DrawRow(Adafruit_SSD1306& display, bool rowSelected, int y, const char* label, const char* value)
    {
        display.setCursor(0, y);
        display.print(label);
        display.setCursor(6, y + 9);
        if (rowSelected)
        {
            display.print("< ");
        }
        display.print(value);
        if (rowSelected)
        {
            display.print(" >");
        }
    }
};
