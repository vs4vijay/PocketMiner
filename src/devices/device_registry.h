/*
 * PocketMiner - Device Registry and Configuration
 * Device abstraction layer for multiple ESP32 boards
 * 
 * Features:
 * - Generic device interface
 * - Board-specific configurations
 * - Pin mapping and hardware features
 * - Display and input capabilities
 */

#ifndef DEVICE_REGISTRY_H
#define DEVICE_REGISTRY_H

#include <Arduino.h>
#include <stdint.h>

// Display types
typedef enum {
    DISPLAY_NONE = 0,
    DISPLAY_TFT_ILI9341 = 1,
    DISPLAY_TFT_ST7789 = 2,
    DISPLAY_OLED_SSD1306 = 3,
    DISPLAY_EINK = 4
} DisplayType;

// Input types
typedef enum {
    INPUT_NONE = 0,
    INPUT_BUTTON_SINGLE = 1,
    INPUT_BUTTON_DOUBLE = 2,
    INPUT_TOUCHSCREEN = 3,
    INPUT_TOUCH_CAPACITIVE = 4
} InputType;

// LED types
typedef enum {
    LED_NONE = 0,
    LED_SINGLE = 1,
    LED_RGB = 2,
    LED_WS2812B = 3
} LedType;

// SHA acceleration types
typedef enum {
    SHA_SOFTWARE = 0,
    SHA_HARDWARE = 1,
    SHA_HARDWARE_REGISTER = 2
} SHAType;

// WiFi capabilities
typedef enum {
    WIFI_STANDARD = 0,
    WIFI_DUAL_ANTENNA = 1,
    WIFI_EXTERNAL_ANTENNA = 2
} WiFiCapability;

// Device capabilities flags
#define CAP_DISPLAY        (1 << 0)
#define CAP_TOUCHSCREEN    (1 << 1)
#define CAP_BUTTONS        (1 << 2)
#define CAP_RGB_LED        (1 << 3)
#define CAP_LED_SINGLE     (1 << 4)
#define CAP_WIFI           (1 << 5)
#define CAP_BLUETOOTH      (1 << 6)
#define CAP_SD_CARD        (1 << 7)
#define CAP_ETHERNET       (1 << 8)
#define CAP_BATTERY        (1 << 9)
#define CAP_5V_OUTPUT      (1 << 10)
#define CAP_PS_RAM         (1 << 11)

// Pin configuration structure
struct PinConfig {
    // Display pins
    int tft_mosi;
    int tft_sclk;
    int tft_cs;
    int tft_dc;
    int tft_rst;
    int tft_bl;
    int tft_wr;
    int tft_rd;
    int tft_d[8];  // For parallel displays
    
    // Touch pins
    int touch_cs;
    int touch_irq;
    int touch_sda;
    int touch_scl;
    
    // Button pins
    int button1;
    int button2;
    int button3;
    
    // LED pins
    int led_r;
    int led_g;
    int led_b;
    int led_single;
    int rgb_led;
    
    // SD card pins
    int sd_cs;
    int sd_mosi;
    int sd_miso;
    int sd_sclk;
    
    // Power pins
    int enable_5v;
    int battery_adc;
    
    // I2C pins
    int i2c_sda;
    int i2c_scl;
};

// Display configuration
struct DisplayConfig {
    DisplayType type;
    uint16_t width;
    uint16_t height;
    bool parallel;      // 8-bit parallel interface
    bool inverted;       // Color inversion
    uint16_t rotation;  // Default rotation
    uint32_t spi_freq;  // SPI frequency
    uint8_t brightness_channels;
};

// Device configuration structure
struct DeviceConfig {
    // Identification
    const char* name;
    const char* manufacturer;
    const char* model;
    uint16_t device_id;
    
    // Hardware
    uint32_t cpu_freq;
    uint8_t cpu_cores;
    uint32_t flash_size;
    uint32_t ram_size;
    SHAType sha_type;
    WiFiCapability wifi_capability;
    
    // Display
    DisplayConfig display;
    
    // Input
    InputType input_type;
    uint8_t button_count;
    
    // LEDs
    LedType led_type;
    uint8_t led_count;
    
    // Capabilities
    uint32_t capabilities;
    
    // Pin mapping
    PinConfig pins;
    
    // Performance characteristics
    uint16_t max_hashrate_khs;  // Expected maximum KH/s
    float power_consumption;     // Watts at full load
    bool thermal_throttling;    // Has thermal issues
    
    // Default configuration
    uint8_t default_brightness;
    uint8_t default_rotation;
    bool default_inverted;
};

// Device class interface
class Device {
public:
    virtual ~Device() = default;
    
    // Device information
    virtual const DeviceConfig& getConfig() const = 0;
    virtual const char* getName() const = 0;
    virtual const char* getManufacturer() const = 0;
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    
    // Display functions
    virtual bool initializeDisplay() = 0;
    virtual void setBrightness(uint8_t brightness) = 0;
    virtual void setRotation(uint8_t rotation) = 0;
    virtual void setInverted(bool inverted) = 0;
    
    // Input functions
    virtual bool initializeInput() = 0;
    virtual bool isButtonPressed(uint8_t button) = 0;
    virtual uint16_t getTouchX() = 0;
    virtual uint16_t getTouchY() = 0;
    
    // LED functions
    virtual bool initializeLEDs() = 0;
    virtual void setLED(uint8_t r, uint8_t g, uint8_t b) = 0;
    virtual void setLEDState(bool on) = 0;
    virtual void setBrightness(uint8_t channel, uint8_t value) = 0;
    
    // Power functions
    virtual bool set5VPower(bool enabled) = 0;
    virtual float getBatteryVoltage() = 0;
    virtual uint8_t getBatteryPercentage() = 0;
    
    // Diagnostics
    virtual bool runDiagnostics() = 0;
    virtual void printInfo() = 0;
};

// Device registry class
class DeviceRegistry {
private:
    static Device* _currentDevice;
    static const DeviceConfig* _currentConfig;
    static bool _initialized;

public:
    // Initialization
    static bool initialize();
    static void shutdown();
    static bool isInitialized() { return _initialized; }
    
    // Device management
    static bool registerDevice(Device* device);
    static bool selectDevice(const char* name);
    static bool detectDevice();
    
    // Accessors
    static Device* getCurrentDevice() { return _currentDevice; }
    static const DeviceConfig& getCurrentConfig() { return *_currentConfig; }
    static const char* getCurrentDeviceName();
    
    // Capabilities
    static bool hasCapability(uint32_t capability);
    static bool hasDisplay();
    static bool hasTouchscreen();
    static bool hasButtons();
    static bool hasRGBLED();
    static bool hasWiFi();
    static bool hasBluetooth();
    static bool hasSDCard();
    static bool hasEthernet();
    static bool hasBattery();
    static bool has5VOutput();
    static bool hasPSRAM();
    
    // Device information
    static const char* getDeviceName();
    static const char* getManufacturer();
    static const char* getModel();
    static uint16_t getDeviceID();
    
    // Performance
    static uint16_t getMaxHashRate();
    static float getPowerConsumption();
    static uint32_t getCPUFrequency();
    static uint8_t getCPUCount();
    
    // Configuration helpers
    static bool applyDefaults();
    static void printDeviceInfo();
    static void printCapabilities();

private:
    static bool validateDevice(const DeviceConfig& config);
    static bool initializePins(const PinConfig& pins);
    static bool detectHardware();
};

// Global device registry instance (extern declaration)
extern DeviceRegistry g_deviceRegistry;

// Convenience macros
#define HAS_DISPLAY()         DeviceRegistry::hasDisplay()
#define HAS_TOUCHSCREEN()     DeviceRegistry::hasTouchscreen()
#define HAS_BUTTONS()         DeviceRegistry::hasButtons()
#define HAS_RGB_LED()         DeviceRegistry::hasRGBLED()
#define HAS_WIFI()            DeviceRegistry::hasWiFi()
#define HAS_SD_CARD()         DeviceRegistry::hasSDCard()
#define HAS_BATTERY()         DeviceRegistry::hasBattery()
#define HAS_5V_OUTPUT()       DeviceRegistry::has5VOutput()
#define HAS_PSRAM()           DeviceRegistry::hasPSRAM()

#define GET_DEVICE()          DeviceRegistry::getCurrentDevice()
#define GET_CONFIG()          DeviceRegistry::getCurrentConfig()
#define GET_DEVICE_NAME()      DeviceRegistry::getDeviceName()
#define GET_MAX_HASHRATE()    DeviceRegistry::getMaxHashRate()

// Device-specific include guards (set by platformio.ini)
#ifdef DEVICE_CYD_2432S028
    #include "devices/cyd_2432s028.h"
#endif

#ifdef DEVICE_LILYGO_TDISPLAY_S3
    #include "devices/lilygo_tdisplay_s3.h"
#endif

#ifdef DEVICE_M5STICKC_PLUS2
    #include "devices/m5stickc_plus2.h"
#endif

#ifdef DEVICE_ESP32_GEEK
    #include "devices/esp32_geek.h"
#endif

#endif // DEVICE_REGISTRY_H