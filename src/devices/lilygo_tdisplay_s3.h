/*
 * PocketMiner - LilyGo T-Display S3 Device Configuration
 * High-performance ESP32-S3 with 170x320 ST7789 display
 * Modern board with excellent build quality and performance
 */

#ifndef LILYGO_TDISPLAY_S3_H
#define LILYGO_TDISPLAY_S3_H

#include "../devices/device_registry.h"

class LilyGoTDisplayS3 : public Device {
private:
    static const DeviceConfig _config;
    bool _initialized;

public:
    LilyGoTDisplayS3();
    virtual ~LilyGoTDisplayS3();

    // Device information
    const DeviceConfig& getConfig() const override { return _config; }
    const char* getName() const override { return "LilyGO-T-Display-S3"; }
    const char* getManufacturer() const override { return "LilyGo"; }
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
const DeviceConfig LilyGoTDisplayS3::_config = {
    // Identification
    .name = "LilyGO-T-Display-S3",
    .manufacturer = "LilyGo",
    .model = "T-Display S3",
    .device_id = 0x4C495353,  // "LISS"
    
    // Hardware
    .cpu_freq = 240000000,
    .cpu_cores = 2,
    .flash_size = 16 * 1024 * 1024,  // 16MB
    .ram_size = 512 * 1024,          // 512KB SRAM + 8MB PSRAM
    .sha_type = SHA_HARDWARE_REGISTER,
    .wifi_capability = WIFI_STANDARD,
    
    // Display
    .display = {
        .type = DISPLAY_TFT_ST7789,
        .width = 170,
        .height = 320,
        .parallel = true,  // 8-bit parallel
        .inverted = true,
        .rotation = 3,  // Portrait
        .spi_freq = 27000000,  // Lower for parallel
        .brightness_channels = 1
    },
    
    // Input
    .input_type = INPUT_BUTTON_DOUBLE,
    .button_count = 2,
    
    // LEDs
    .led_type = LED_SINGLE,
    .led_count = 1,
    
    // Capabilities
    .capabilities = CAP_DISPLAY | CAP_BUTTONS | CAP_LED_SINGLE | 
                   CAP_WIFI | CAP_5V_OUTPUT | CAP_PS_RAM,
    
    // Pin mapping
    .pins = {
        // Display pins (8-bit parallel)
        .tft_mosi = -1,
        .tft_sclk = -1,
        .tft_cs = 6,
        .tft_dc = 7,
        .tft_rst = 5,
        .tft_bl = 38,
        .tft_wr = 8,
        .tft_rd = 9,
        .tft_d = {39, 40, 41, 42, 45, 46, 47, 48},
        
        // Touch pins (capacitive)
        .touch_cs = -1,
        .touch_irq = -1,
        .touch_sda = 1,
        .touch_scl = 3,
        
        // Button pins
        .button1 = 0,
        .button2 = 14,
        .button3 = -1,
        
        // LED pins
        .led_r = -1,
        .led_g = -1,
        .led_b = -1,
        .led_single = 4,
        .rgb_led = -1,
        
        // SD card pins
        .sd_cs = -1,
        .sd_mosi = -1,
        .sd_miso = -1,
        .sd_sclk = -1,
        
        // Power pins
        .enable_5v = 15,
        .battery_adc = 4,  // Built-in battery monitoring
        
        // I2C pins
        .i2c_sda = 5,
        .i2c_scl = 6
    },
    
    // Performance characteristics
    .max_hashrate_khs = 800,  // ~800 KH/s with ESP32-S3
    .power_consumption = 3.0f, // ~3W at full load
    .thermal_throttling = false,
    
    // Default configuration
    .default_brightness = 200,
    .default_rotation = 3,
    .default_inverted = true
};

#endif // LILYGO_TDISPLAY_S3_H