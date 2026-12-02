#pragma once

#include "pico/stdlib.h"
#include "shared_types.h"
#include "menu.h"

// individual menu includes
#include "menu_input.h"
#include "menu_ipm.h"
#include "menu_clock.h"
#include "menu_animations.h"
#include "menu_calibration.h"
#include "menu_settings.h"

namespace menus 
{
    inline InputMenu input;
    inline IpmMenu ipm;
    inline ClockMenu clock;
    inline AnimationsMenu animations;
    inline CalibrationMenu calibration;
    inline SettingsMenu settings;

    inline constexpr Menu* MENUS[] = 
    {
        &input,
        &ipm,
        &clock,
        &animations,
        &calibration,
        &settings,
        // register a menu here - don't forget to update DisplayMode
    };

    inline constexpr size_t MENU_COUNT = count_of(MENUS);
    static_assert(MENU_COUNT == NUM_MODES);

    inline Menu& GetMenu(DisplayMode mode) {
        return *MENUS[static_cast<size_t>(mode)];
    }
}
