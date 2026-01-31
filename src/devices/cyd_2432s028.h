/*
 * PocketMiner - CYD 2432S028 Device Configuration
 * Cheap Yellow Display 2.8" (ESP32 + ILI9341)
 * Most popular ESP32 display board with touchscreen and RGB LED
 */

#ifndef CYD_2432S028_H
#define CYD_2432S028_H

#include "../devices/device_registry.h"

class CYD2432S028 : public Device {
private:
    static const DeviceConfig _config;
    bool _initialized;

public:
    CYD2432S028();
    virtual ~CYD2432S028();

    // Device information
    const DeviceConfig& getConfig() const override { return _config; }
    const char* getName() const override { return "CYD-2432S028"; }
    const char* getManufacturer() const override { return "Cheap Yellow Display"; }
    bool initialize() override;
    void shutdown() override;

    // Display functions
    bool initializeDisplay() override;
    void setBrightness(uint8_t brightness) override;
    void setRotation(uint8_t rotation) override;
    void setInverted(bool inverted) override;

    // Input functions
    bool initializeInput() override;
    bool isButtonPressed(uint8_t button) override;
    uint16_t getTouchX() override;
    uint16_t getTouchY() override;

    // LED functions
    bool initializeLEDs() override;
    void setLED(uint8_t r, uint8_t g, uint8_t b) override;
    void setLEDState(bool on) override;
    void setBrightness(uint8_t channel, uint8_t value) override;

    // Power functions
    bool set5VPower(bool enabled) override;
    float getBatteryVoltage() override;
    uint8_t getBatteryPercentage() override;

    // Diagnostics
    bool runDiagnostics() override;
    void printInfo() override;
};

// Static device configuration
const DeviceConfig CYD2432S028::_config = {
    // Identification
    .name = "CYD-2432S028",
    .manufacturer = "Cheap Yellow Display",
    .model = "ESP32-2432S028",
    .device_id = 0x43594400,  // "CYD"
    
    // Hardware
    .cpu_freq = 240000000,
    .cpu_cores = 2,
    .flash_size = 4 * 1024 * 1024,  // 4MB
    .ram_size = 520 * 1024,          // 520KB
    .sha_type = SHA_HARDWARE_REGISTER,
    .wifi_capability = WIFI_STANDARD,
    
    // Display
    .display = {
        .type = DISPLAY_TFT_ILI9341,
        .width = 320,
        .height = 240,
        .parallel = false,
        .inverted = true,
        .rotation = 1,  // Landscape
        .spi_freq = 55000000,
        .brightness_channels = 1
    },
    
    // Input
    .input_type = INPUT_TOUCHSCREEN,
    .button_count = 1,
    
    // LEDs
    .led_type = LED_RGB,
    .led_count = 1,
    
    // Capabilities
    .capabilities = CAP_DISPLAY | CAP_TOUCHSCREEN | CAP_BUTTONS | 
                   CAP_RGB_LED | CAP_WIFI | CAP_SD_CARD | CAP_5V_OUTPUT,
    
    // Pin mapping
    .pins = {
        // Display pins
        .tft_mosi = 13,
        .tft_sclk = 14,
        .tft_cs = 15,
        .tft_dc = 2,
        .tft_rst = 12,
        .tft_bl = 21,
        .tft_wr = -1,
        .tft_rd = -1,
        .tft_d = {-1, -1, -1, -1, -1, -1, -1, -1},
        
        // Touch pins
        .touch_cs = 33,
        .touch_irq = 36,
        .touch_sda = -1,
        .touch_scl = -1,
        
        // Button pins
        .button1 = 0,
        .button2 = -1,
        .button3 = -1,
        
        // LED pins
        .led_r = 4,
        .led_g = 16,
        .led_b = 17,
        .led_single = -1,
        .rgb_led = -1,
        
        // SD card pins
        .sd_cs = 5,
        .sd_mosi = 23,
        .sd_miso = 19,
        .sd_sclk = 18,
        
        // Power pins
        .enable_5v = -1,  // No 5V enable pin on CYD
        .battery_adc = -1,
        
        // I2C pins
        .i2c_sda = 21,
        .i2c_scl = 22
    },
    
    // Performance characteristics
    .max_hashrate_khs = 600,  // ~600 KH/s with hardware SHA
    .power_consumption = 2.5f, // ~2.5W at full load
    .thermal_throttling = false,
    
    // Default configuration
    .default_brightness = 180,
    .default_rotation = 1,
    .default_inverted = true
};

#endif // CYD_2432S028_H