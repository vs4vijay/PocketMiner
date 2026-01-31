/*
 * PocketMiner - ESP32 Geek Device Configuration
 * Headless high-performance ESP32 board optimized for mining
 * Maximum performance with minimal power consumption
 */

#ifndef ESP32_GEEK_H
#define ESP32_GEEK_H

#include "../devices/device_registry.h"

class ESP32Geek : public Device {
private:
    static const DeviceConfig _config;
    bool _initialized;

public:
    ESP32Geek();
    virtual ~ESP32Geek();

    // Device information
    const DeviceConfig& getConfig() const override { return _config; }
    const char* getName() const override { return "ESP32-Geek"; }
    const char* getManufacturer() const override { return "Generic"; }
    bool initialize() override;
    void shutdown() override;

    // Display functions (not implemented for headless)
    bool initializeDisplay() override;
    void setBrightness(uint8_t brightness) override {}
    void setRotation(uint8_t rotation) override {}
    void setInverted(bool inverted) override {}

    // Input functions
    bool initializeInput() override;
    bool isButtonPressed(uint8_t button) override;
    uint16_t getTouchX() override { return 0; }
    uint16_t getTouchY() override { return 0; }

    // LED functions (RGB LED status)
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
const DeviceConfig ESP32Geek::_config = {
    // Identification
    .name = "ESP32-Geek",
    .manufacturer = "Generic",
    .model = "ESP32-Dev-Headless",
    .device_id = 0x4553,      // "ESP" truncated
    
    // Hardware
    .cpu_freq = 240000000,
    .cpu_cores = 2,
    .flash_size = 4 * 1024 * 1024,  // 4MB
    .ram_size = 520 * 1024,          // 520KB
    .sha_type = SHA_HARDWARE_REGISTER,
    .wifi_capability = WIFI_STANDARD,
    
    // Display (headless)
    .display = {
        .type = DISPLAY_NONE,
        .width = 0,
        .height = 0,
        .parallel = false,
        .inverted = false,
        .rotation = 0,
        .spi_freq = 0,
        .brightness_channels = 0
    },
    
    // Input
    .input_type = INPUT_BUTTON_SINGLE,
    .button_count = 1,
    
    // LEDs
    .led_type = LED_WS2812B,
    .led_count = 1,
    
    // Capabilities
    .capabilities = CAP_BUTTONS | CAP_RGB_LED | CAP_WIFI,
    
    // Pin mapping
    .pins = {
        // Display pins (none for headless)
        .tft_mosi = -1,
        .tft_sclk = -1,
        .tft_cs = -1,
        .tft_dc = -1,
        .tft_rst = -1,
        .tft_bl = -1,
        .tft_wr = -1,
        .tft_rd = -1,
        .tft_d = {-1, -1, -1, -1, -1, -1, -1, -1},
        
        // Touch pins
        .touch_cs = -1,
        .touch_irq = -1,
        .touch_sda = -1,
        .touch_scl = -1,
        
        // Button pins
        .button1 = 0,
        .button2 = -1,
        .button3 = -1,
        
        // LED pins (WS2812B)
        .led_r = -1,
        .led_g = -1,
        .led_b = -1,
        .led_single = -1,
        .rgb_led = 2,
        
        // SD card pins
        .sd_cs = -1,
        .sd_mosi = -1,
        .sd_miso = -1,
        .sd_sclk = -1,
        
        // Power pins
        .enable_5v = -1,
        .battery_adc = -1,
        
        // I2C pins
        .i2c_sda = -1,
        .i2c_scl = -1
    },
    
    // Performance characteristics
    .max_hashrate_khs = 800,  // ~800 KH/s headless (no display overhead)
    .power_consumption = 2.0f, // ~2W at full load
    .thermal_throttling = false,
    
    // Default configuration
    .default_brightness = 0,     // No display
    .default_rotation = 0,
    .default_inverted = false
};

#endif // ESP32_GEEK_H