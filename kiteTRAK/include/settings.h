#pragma once

#include <EEPROM.h>
#include <Arduino.h>
#include <cstddef>
#include <type_traits>

#include "startupAnimations.h"
#include "shared_types.h"

// when this changes, all settings are reset to default on next boot. 
// this should be changed whenever the memory layout of settings changes
constexpr uint64_t CURRENT_VERSION = 4;

// Automatically persisted settings related to menu screens
struct ScreenSettings {
public:
  uint32_t magic;

  // Current display mode
  DisplayMode disp_mode;

  // Stored view sub-indices
  InputViewIndex input_view_index;
  IpmViewIndex ipm_view_index;
  AnimationsViewIndex anim_view_index;
  CalibrationViewIndex cal_view_index;
  SettingsViewIndex settings_view_index;

public:
  // Defaults
  ScreenSettings() : 
    magic(SCREEN_SETTINGS_MAGIC), 
    disp_mode(DisplayMode(0)), 
    input_view_index(InputViewIndex(0)), 
    ipm_view_index(IpmViewIndex(0)), 
    anim_view_index(AnimationsViewIndex(0)), 
    cal_view_index(CalibrationViewIndex(0)), 
    settings_view_index(SettingsViewIndex(0)) { }

  bool Validate() {
    return magic == SCREEN_SETTINGS_MAGIC &&
      disp_mode           >= 0 && disp_mode           < DisplayMode::NUM_MODES &&
      input_view_index    >= 0 && input_view_index    < InputViewIndex::INPUT_VIEW_MAX &&
      ipm_view_index      >= 0 && ipm_view_index      < IpmViewIndex::IPM_VIEW_MAX &&
      anim_view_index     >= 0 && anim_view_index     < AnimationsViewIndex::ANIMATIONS_VIEW_MAX &&
      cal_view_index      >= 0 && cal_view_index      < CalibrationViewIndex::CALIBRATION_VIEW_MAX &&
      settings_view_index >= 0 && settings_view_index < SettingsViewIndex::SETTINGS_VIEW_MAX;
  }

private:
  static const uint32_t SCREEN_SETTINGS_MAGIC = 0x4B54524B;
};

// User-visible settings, configurable from the Settings menu
struct KTSettings {
public:
  uint32_t magic;
  uint8_t startup_animation_slot;
  DisplayMode startup_menu;

public:
  KTSettings() :
    magic(KT_SETTINGS_MAGIC),
    startup_animation_slot(0),
    startup_menu(DisplayMode(0)) { }

  bool Validate() {
    return magic == KT_SETTINGS_MAGIC &&
      startup_animation_slot >= 0 && startup_animation_slot < STARTUP_ANIMATION_COUNT &&
      startup_menu           >= 0 && startup_menu           < NUM_MODES + 1;
  }

private:
  static const uint32_t KT_SETTINGS_MAGIC = 0x4B545354;
};

// The global settings manager. Handles initialization and migration.
struct Settings {
private:
  inline static bool save_pending = false;
  inline static unsigned long last_save_ms = 0;

public:
  // memory layout:
  uint64_t Version;
  ScreenSettings Screen;
  KTSettings KT;

public:
  void Initialize() {
    EEPROM.begin(sizeof(Settings));

    EEPROM.get(offsetof(Settings, Version), Version);
    if (Version == CURRENT_VERSION) {
      // Initialize KT settings
      EEPROM.get(offsetof(Settings, KT), KT);
      if (!KT.Validate()) {
        KT = KTSettings();
      }

      // Initialize screen settings
      EEPROM.get(offsetof(Settings, Screen), Screen);
      if (!Screen.Validate()) {
        Screen = ScreenSettings();
      }
    } else {
      // New settings version - reset to defaults
      Version = CURRENT_VERSION;
      Screen = ScreenSettings();
      KT = KTSettings();
    }

    if (KT.startup_menu != DisplayMode::NUM_MODES) {
      Screen = ScreenSettings();
      Screen.disp_mode = KT.startup_menu;
    }

    Save();
  }

  // called every loop, debounces settings writes
  void Update() {
    if (save_pending && millis() - last_save_ms >= 1000) {
      if (EEPROM.commit()) {
        save_pending = false;
      } else {
        last_save_ms = millis(); // retry in 1s
      }
    }
  }

  void Save() {
    save_pending = true;
    last_save_ms = millis();

    EEPROM.put(0, *this);
  }
};

static_assert(sizeof(Settings) == offsetof(Settings, KT) + sizeof(KTSettings));
static_assert(std::is_standard_layout_v<Settings>);
static_assert(std::is_trivially_copyable_v<Settings>);