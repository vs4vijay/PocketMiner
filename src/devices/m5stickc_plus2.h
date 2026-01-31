/*
 * PocketMiner - M5StickC Plus2 Device Configuration
 * Compact handheld device with small IPS LCD display
 * Perfect for portable mining demonstrations
 */

#ifndef M5STICKC_PLUS2_H
#define M5STICKC_PLUS2_H

#include "../devices/device_registry.h"

class M5StickCPlus2 : public Device {
private:
    static const DeviceConfig _config;
    bool _initialized;

public:
    M5StickCPlus2();
    virtual ~M5StickCPlus2();

    // Device information
    const DeviceConfig& getConfig() const override { return _config; }
    const char* getName() const override { return "M5StickC-Plus2"; }
    const char* getManufacturer() const override { return "M5Stack"; }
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
const DeviceConfig M5StickCPlus2::_config = {
    // Identification
    .name = "M5StickC-Plus2",
    .manufacturer = "M5Stack",
    .model = "M5StickC Plus2",
    .device_id = 0x4D353432,  // "M5S2"
    
    // Hardware
    .cpu_freq = 240000000,
    .cpu_cores = 2,
    .flash_size = 16 * 1024 * 1024,  // 16MB
    .ram_size = 520 * 1024,          // 520KB
    .sha_type = SHA_HARDWARE_REGISTER,
    .wifi_capability = WIFI_STANDARD,
    
    // Display
    .display = {
        .type = DISPLAY_TFT_ST7789,
        .width = 135,
        .height = 240,
        .parallel = false,
        .inverted = false,
        .rotation = 1,  // Portrait
        .spi_freq = 40000000,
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
                   CAP_WIFI | CAP_BATTERY,
    
    // Pin mapping
    .pins = {
        // Display pins (SPI)
        .tft_mosi = 23,
        .tft_sclk = 18,
        .tft_cs = 5,
        .tft_dc = 13,
        .tft_rst = -1,
        .tft_bl = 10,
        .tft_wr = -1,
        .tft_rd = -1,
        .tft_d = {-1, -1, -1, -1, -1, -1, -1, -1},
        
        // Touch pins
        .touch_cs = -1,
        .touch_irq = -1,
        .touch_sda = -1,
        .touch_scl = -1,
        
        // Button pins
        .button1 = 37,
        .button2 = 39,
        .button3 = -1,
        
        // LED pins
        .led_r = -1,
        .led_g = -1,
        .led_b = -1,
        .led_single = 10,
        .rgb_led = -1,
        
        // SD card pins
        .sd_cs = -1,
        .sd_mosi = -1,
        .sd_miso = -1,
        .sd_sclk = -1,
        
        // Power pins
        .enable_5v = -1,
        .battery_adc = 35,  // Built-in battery monitoring
        
        // I2C pins
        .i2c_sda = 21,
        .i2c_scl = 22
    },
    
    // Performance characteristics
    .max_hashrate_khs = 500,  // ~500 KH/s compact form factor
    .power_consumption = 1.5f, // ~1.5W at full load
    .thermal_throttling = true,   // Small form factor
    
    // Default configuration
    .default_brightness = 150,
    .default_rotation = 1,
    .default_inverted = false
};

#endif // M5STICKC_PLUS2_H