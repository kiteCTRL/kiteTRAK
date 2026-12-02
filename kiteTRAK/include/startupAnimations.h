#pragma once

#include "pico/stdlib.h"
#include <Adafruit_SSD1306.h>
#include <string_view>

#include "drifloon_animation.h"
#include "eyes_animation.h"

using StartupAnimation = void (*)(Adafruit_SSD1306&);
struct StartupAnimationSlot {
    const StartupAnimation Animation;
    const std::string_view Name;
};

static constexpr StartupAnimationSlot STARTUP_ANIMATIONS[] = {
    { DrifloonStartupAnimation, "Default" },
    { EyesStartupAnimation, "Eyes" },
    // Add animations here
    { +[](Adafruit_SSD1306&) {}, "None" }
};
constexpr size_t STARTUP_ANIMATION_COUNT = count_of(STARTUP_ANIMATIONS);
