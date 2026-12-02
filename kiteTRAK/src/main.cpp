#include <atomic>
#include <cstring>
#include <EEPROM.h>
#include "hardware/spi.h"
#include "hardware/dma.h"
#include "pico/binary_info.h"
#include "pico/stdlib.h"

#include "Picopixel.h"
#include "shared_types.h"
#include "settings.h"
#include "menus.h"
#include "kiteTRAK.h"
#include "menu_calibration.h"

using namespace ktshared;

static Settings settings{};
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire1, OLED_RESET);

uint8_t in_buf[BUF_LEN]; // TODO convert to ktshared::KtData
uint8_t dma_buf[FRAME_LEN];

// DMA state for non-blocking SPI transfers
static int kt_dma_chan = -1;
static volatile bool kt_dma_busy = false;

struct ReceivedFrame {
  uint8_t payload[BUF_LEN];
  uint32_t timestamp_us;
};

constexpr uint32_t RX_QUEUE_SIZE = 64;
static ReceivedFrame rx_queue[RX_QUEUE_SIZE];
static std::atomic<uint32_t> rx_head{0};
static std::atomic<uint32_t> rx_tail{0};
static std::atomic<uint32_t> rx_dropped{0};
static std::atomic<uint32_t> rx_invalid{0};

// DMA IRQ handler forward declaration
static void kt_dma_irq_handler(void);

static void publish_received_frame(const uint8_t* payload) {
  const uint32_t head = rx_head.load(std::memory_order_relaxed);
  const uint32_t next_head = (head + 1) % RX_QUEUE_SIZE;
  if (next_head == rx_tail.load(std::memory_order_acquire)) {
    rx_dropped.fetch_add(1, std::memory_order_relaxed);
    return;
  }

  memcpy(rx_queue[head].payload, payload, BUF_LEN);
  rx_queue[head].timestamp_us = time_us_32();
  rx_head.store(next_head, std::memory_order_release);
}

static bool consume_received_frame(ReceivedFrame& frame) {
  const uint32_t tail = rx_tail.load(std::memory_order_relaxed);
  if (tail == rx_head.load(std::memory_order_acquire)) {
    return false;
  }

  frame = rx_queue[tail];
  rx_tail.store((tail + 1) % RX_QUEUE_SIZE, std::memory_order_release);
  return true;
}

// DMA IRQ handler: validates and publishes complete input frames.
static void kt_dma_irq_handler(void) {
  if (kt_dma_chan >= 0) {
    dma_hw->ints0 = 1u << kt_dma_chan; // clear IRQ for our channel
    // Copy received data from DMA buffer to temp buffer
    static uint8_t frame_buf[BUF_LEN];
    static int frame_buf_offset = -1;
    for (size_t i = 0; i < FRAME_LEN; ++i) {
      if (frame_buf_offset < 0) {
        // waiting for a frame to start
        if (dma_buf[i] == SOF_MARKER) {
          frame_buf_offset = 0; // new frame, start copying into frame_buf
        } else {
          // garbage data
        }
      } else {
        // writing a frame
        if (frame_buf_offset < BUF_LEN) {
          // copy to frame_buf
          frame_buf[frame_buf_offset++] = dma_buf[i];
        } else {
          // we've read BUF_LEN bytes into the buffer
          if (dma_buf[i] == EOF_MARKER) {
            // flush complete frame
            publish_received_frame(frame_buf);

            frame_buf_offset = -1;
          } else if (dma_buf[i] == SOF_MARKER) {
            // corrupted frame - try to begin a new frame
            rx_invalid.fetch_add(1, std::memory_order_relaxed);
            frame_buf_offset = 0;
          } else {
            // corrupted frame - we got SOF_MARKER, then BUF_LEN frames but they weren't followed by EOF_MARKER. drop the frame.
            rx_invalid.fetch_add(1, std::memory_order_relaxed);
            frame_buf_offset = -1;
          }
        }
      }
    }
  }

  kt_dma_busy = false;
}

// button state
Buttons btn;
Buttons oldButton;
PhobConfig phob_config; // PhobGCC configuration data

// menu state
bool down_pressed = false;
bool button_pressed = false;
bool disp_menu = false;

// Idle display timeout (2 minutes = 120000 ms)
const unsigned long DISPLAY_TIMEOUT_MS = 120000;
unsigned long last_input_ms = 0;
bool display_is_off = false;

// Safe-mode overlay handling
unsigned long sm_show_until = 0; // timestamp (ms) until which to show overlay
bool sm_state_to_show = false;    // which graphic to show when overlay active
bool sm_initialized = false;     // avoid triggering overlay on first sample
bool prev_safe_mode = false;     // last seen safe_mode state

// Core 0 SPI Setup and Loop
//===============================================================//

void setup() {
  spi_init(spi0, SPI_BAUD_RATE);
  spi_set_slave(spi0, true);

  gpio_set_function(4, GPIO_FUNC_SPI); // MISO (Rx)
  gpio_set_function(6, GPIO_FUNC_SPI); // SCK
  gpio_set_function(3, GPIO_FUNC_SPI); // MOSI (Tx)
  gpio_set_function(5, GPIO_FUNC_SPI); // CS

  // Initialize DMA channel for SPI RX (only once)
  if (kt_dma_chan < 0) {
    kt_dma_chan = dma_claim_unused_channel(true);
    dma_channel_config c = dma_channel_get_default_config(kt_dma_chan);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_read_increment(&c, false);  // SPI DR is fixed address
    channel_config_set_write_increment(&c, true);  // Write incrementally to buffer
    channel_config_set_dreq(&c, DREQ_SPI0_RX);    // Use SPI0 RX DMA request
    
    dma_channel_set_config(kt_dma_chan, &c, false);
    dma_channel_set_irq0_enabled(kt_dma_chan, true);
    irq_set_exclusive_handler(DMA_IRQ_0, kt_dma_irq_handler);
    irq_set_enabled(DMA_IRQ_0, true);
  }

  for(size_t i = 0; i < BUF_LEN; ++i) {
    in_buf[i] = 0;
  }
  for(size_t i = 0; i < FRAME_LEN; ++i) {
    dma_buf[i] = 0;
  }
}

void loop() {
  if (spi_is_readable(spi0)) {
    // If DMA available and not busy, kick off a non-blocking DMA transfer
    if (kt_dma_chan >= 0 && !kt_dma_busy) {
      kt_dma_busy = true;
      
      // Configure and start DMA transfer: read from SPI0 DR, write to dma_buf
      dma_channel_config c = dma_channel_get_default_config(kt_dma_chan);
      channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
      channel_config_set_read_increment(&c, false);   // SPI DR is fixed address
      channel_config_set_write_increment(&c, true);   // Write incrementally to buffer
      channel_config_set_dreq(&c, DREQ_SPI0_RX);      // Use SPI0 RX DMA request
      
      dma_channel_configure(kt_dma_chan, &c,
                            dma_buf,                // destination: DMA buffer
                            &spi_get_hw(spi0)->dr,  // source: SPI data register
                            FRAME_LEN,              // transfer count
                            true);                  // start immediately
    }
  }
}

// Core 1 Display Setup and Loop
//===============================================================//

void setup1() {
  busy_wait_ms(150);
  display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS);
  display.clearDisplay();

  // load settings from storage
  settings.Initialize();

  // Initialize last input time
  last_input_ms = to_ms_since_boot(get_absolute_time());

  // play the configured boot animation
  STARTUP_ANIMATIONS[settings.KT.startup_animation_slot].Animation(display);
}

void loop1() {
  static bool buttons_initialized = false;
  ReceivedFrame received_frame;
  while (consume_received_frame(received_frame)) {
    memcpy(in_buf, received_frame.payload, BUF_LEN);
    assign_buttons(btn, in_buf);
    parse_phob_config(phob_config, in_buf);
    if (!buttons_initialized) {
      oldButton = btn;
      buttons_initialized = true;
    }
    
    // TODO we could probably constrain this to only capture while the menu is active, and make all menus get an optional hook for frames
    const bool waveform_controls_active =
      settings.Screen.disp_mode == MODE_CALIBRATION && settings.Screen.cal_view_index == CalibrationViewIndex::WAVEFORM &&
      !disp_menu && !phob_config.safe_mode;
    CalibrationMenu::process_waveform(btn, received_frame.timestamp_us, waveform_controls_active);
  }

  // Check for any input activity to track idle timeout
  unsigned long now_ms = to_ms_since_boot(get_absolute_time());

  // Give settings a chance to save if requested
  settings.Update();
  
  // Check for controller being idle
  if (btn.A == 1 || btn.B == 1 || btn.X == 1 || 
      btn.Y == 1 || btn.Z == 1 || btn.S == 1 ||
      btn.L == 1 || btn.R == 1 || btn.Dl == 1 ||
      btn.Dr == 1 || btn.Du == 1 || btn.Dd == 1) {
    last_input_ms = now_ms;
    display_is_off = false;
  }
  
  // Check if display should be turned off due to inactivity
  if (!display_is_off && (now_ms - last_input_ms) > DISPLAY_TIMEOUT_MS) {
    display_is_off = true;
  }
  
  // If display is off, show black screen and return early
  if (display_is_off) {
    display.ssd1306_command(SSD1306_DISPLAYOFF);
    oldButton = btn; // Still update oldButton to detect when input resumes
    return;
  } else {
    display.ssd1306_command(SSD1306_DISPLAYON);
  }

  // Detect safe_mode changes and trigger 2s overlay when changed
  if (!sm_initialized) {
    prev_safe_mode = phob_config.safe_mode;
    sm_initialized = true;
  } else if (phob_config.safe_mode != prev_safe_mode) {
    // record which graphic to show and show for 2 seconds
    sm_state_to_show = phob_config.safe_mode; // true => enabled, false => disabled
    sm_show_until = now_ms + 2000;
    prev_safe_mode = phob_config.safe_mode;
  }

  // Check if safe-mode overlay should be shown
  bool show_sm_overlay = (now_ms < sm_show_until && !disp_menu);

  // If overlay is active, skip normal rendering and show overlay
  if (show_sm_overlay) {
    display.clearDisplay();
    if (show_sm_overlay && sm_state_to_show) {
      draw_sm_enabled(display);
    } else {
      draw_sm_disabled(display);
    }
    display.display();
    oldButton = btn; // Still update oldButton
    return; // Skip normal display mode rendering
  }

  // Display Modes
  //=============================================================//

  DisplayMode& disp_mode = settings.Screen.disp_mode; // don't forget to call settings.Save() when updating this
  if (!btn.Dd && !btn.Du) {
    down_pressed = false;
  }

  // Display Mode Switching Menu
  if (btn.Dl && btn.Z && !button_pressed) {
    disp_mode = static_cast<DisplayMode>(disp_mode - 1);

    if (disp_mode < 0) {
      disp_mode = DisplayMode(NUM_MODES - 1);
    }

    settings.Save();
  } else if (btn.Dr && btn.Z && !button_pressed) {
    disp_mode = static_cast<DisplayMode>(disp_mode + 1);

    if (disp_mode >= NUM_MODES) {
      disp_mode = DisplayMode(0);
    }

    settings.Save();
  }
  button_pressed = btn.Dl || btn.Dr;

  // Show menu when Z + Dpad left/right are pressed, hide when Z is released or Z + up/down
  if (btn.Z && (btn.Dl || btn.Dr)) {
    disp_menu = true;
  } else if (!btn.Z || (btn.Z && (btn.Du || btn.Dd))) {
    if (disp_menu && btn.Z && (btn.Du || btn.Dd)) {
      // Consume the D-pad press used to dismiss the menu.
      down_pressed = true;
    }
    disp_menu = false;
  }

  // draw
  Menu& currentMenu = menus::GetMenu(disp_mode);
  display.clearDisplay();
  if (!disp_menu) {
    // draw the current menu
    if (btn.Z && !down_pressed && (btn.Dd || btn.Du)) {
      currentMenu.ToggleSubMenu(btn.Dd ? DOWN : UP, settings);
      down_pressed = true;
    }

    currentMenu.Draw(btn, oldButton, phob_config, settings, display, now_ms);
  } else {
    display_menu(display, currentMenu, btn.Dl, btn.Dr, btn.Z);
    if (phob_config.safe_mode) {
      display.drawBitmap(121, 0, lock_bmp, 7, 8, 1);
    } else {
      display.drawBitmap(121, 0, unlock_bmp, 7, 8, 1);
    }
    display.display();
  }

  oldButton = btn;
}
