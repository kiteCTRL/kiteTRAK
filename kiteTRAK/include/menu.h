#pragma once

#include <Adafruit_SSD1306.h>
#include <cstdint>
#include "shared_types.h"

struct Settings;

enum SubMenuNavDirection
{
    UP,
    DOWN
};

struct Menu {
// required
public:
    // Visible menu name
    virtual const char* MenuName() = 0;

    // Main draw loop
    virtual void Draw(
        const Buttons& buttons,
        const Buttons& previous_buttons,
        const PhobConfig& config, 
        Settings& settings,
        Adafruit_SSD1306& display,
        uint32_t now_ms
    ) = 0;

// optional
public:
    // Handle submenu navigation (Z+Dpad up/down)
    virtual void ToggleSubMenu(SubMenuNavDirection direction, Settings& settings) { }
    
    // Draw additional graphics during menu switch
    virtual void DrawMenuSwitch(Adafruit_SSD1306& display) { }
};

// Settings needs this to get the menu name for display, but we'll get circular references
// unless we move the impl to a .cpp file, thus the forward declaration.
namespace menus {
    inline Menu& GetMenu(DisplayMode mode);
}