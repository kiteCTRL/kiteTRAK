#pragma once

#include <cstdint>

#define ORG 127             // Origin point for stick calibration

#define SCREEN_WIDTH 128    // OLED display width, in pixels
#define SCREEN_HEIGHT 64    // OLED display height, in pixels

#define OLED_RESET -1       // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3D // Address; 0x3D for 128x64, 0x3C for 128x32

struct Buttons {
    uint8_t A;
    uint8_t B;
    uint8_t X;
    uint8_t Y;
    uint8_t S;

    uint8_t Dl;
    uint8_t Dr;
    uint8_t Dd;
    uint8_t Du;
    uint8_t Z;
    uint8_t R;
    uint8_t L;

    uint8_t Ax;
    uint8_t Ay;
    uint8_t Cx;
    uint8_t Cy;

    uint8_t La;
    uint8_t Ra;

    float Ax_melee; // Melee-calibrated Ax
    float Ay_melee; // Melee-calibrated Ay
    float Cx_melee; // Melee-calibrated Cx
    float Cy_melee; // Melee-calibrated Cy
};

// PhobGCC Configuration data received from master
struct PhobConfig {
    int calibration_step;      // Current calibration step (-1 = not calibrating, 0-47+ = step number)
    uint8_t aRemap;            // A button remap (bitmask)
    uint8_t bRemap;            // B button remap (bitmask)
    uint8_t dRemap;            // D-pad remap (bitmask)
    uint8_t lRemap;            // L button remap (bitmask)
    uint8_t rRemap;            // R button remap (bitmask)
    uint8_t xRemap;            // X button remap (bitmask)
    uint8_t yRemap;            // Y button remap (bitmask)
    uint8_t zRemap;            // Z button remap (bitmask)
    uint8_t lConfig;           // L trigger mode (0-6)
    uint8_t rConfig;           // R trigger mode (0-6)
    uint8_t lTriggerOffset;    // L trigger offset (49-227)
    uint8_t rTriggerOffset;    // R trigger offset (49-227)
    uint8_t rumble;            // Rumble strength (0-11)
    uint8_t autoInit;          // Auto-initialize setting (0-1)
    int8_t xSnapback;          // A-stick X snapback (-10 to 10)
    int8_t ySnapback;          // A-stick Y snapback (-10 to 10)
    int8_t cxSmoothing;        // C-stick X snapback (?)
    int8_t cySmoothing;        // C-stick Y snapback (?)
    uint8_t axSmoothing;       // A-stick X smoothing (0-9)
    uint8_t aySmoothing;       // A-stick Y smoothing (0-9)
    uint8_t axWaveshaping;     // A-stick X waveshaping (0-15)
    uint8_t ayWaveshaping;     // A-stick Y waveshaping (0-15)
    uint8_t cxWaveshaping;     // C-stick X waveshaping (0-15)
    uint8_t cyWaveshaping;     // C-stick Y waveshaping (0-15)
    int8_t astickCardinalSnapping;  // A-stick cardinal snapping (-1 to 6)
    int8_t cstickCardinalSnapping;  // C-stick cardinal snapping (-1 to 6)
    uint8_t astickAnalogScaler;     // A-stick analog scaler (82-125)
    uint8_t cstickAnalogScaler;     // C-stick analog scaler (82-125)
    uint8_t tournamentToggle;       // Tournament toggle mode (0-5)
    uint8_t whichStick;        // Which stick being calibrated (0=ASTICK, 1=CSTICK)
    bool safe_mode;            // Safe mode enabled/disabled
};

// keep these 1:1 with the menu registration ordering in menus.h
enum DisplayMode : int32_t {
    MODE_INPUT,
    MODE_IPM,
    MODE_CLOCK,
    MODE_ANIMATIONS,
    MODE_CALIBRATION,
    MODE_SETTINGS,

    NUM_MODES
};

// Menu view indices
enum InputViewIndex : uint32_t
{
    STICKS,
    BUTTONS,
    DASHBOARD,

    INPUT_VIEW_MAX
};

enum IpmViewIndex : uint32_t
{
    MINIMAL_NUMBERS,
    GRAPH,

    IPM_VIEW_MAX
};

enum AnimationsViewIndex : uint32_t
{
    RAIN,
    FLAME,
    RIPPLE,

    ANIMATIONS_VIEW_MAX
};

enum CalibrationViewIndex : uint32_t
{
    QR_GUIDE,
    STICK_CALIBRATION,
    WAVEFORM,
    A_STICK_SETTINGS,
    C_STICK_SETTINGS,
    TRIGGER_SETTINGS,
    BUTTON_REMAPS,
    OTHER_SETTINGS,

    CALIBRATION_VIEW_MAX
};

enum SettingsViewIndex : uint32_t
{
    STARTUP_ANIMATION,
    STARTUP_MENU,

    SETTINGS_VIEW_MAX
};