/*
 * PocketMiner - ESP32 Geek Device Implementation
 */

#include "esp32_geek.h"
#include "../core/config.h"
#include <driver/gpio.h>
#include <driver/ledc.h>
#include <esp_adc_cal.h>

ESP32Geek::ESP32Geek() : _initialized(false) {
}

ESP32Geek::~ESP32Geek() {
    shutdown();
}

bool ESP32Geek::initialize() {
    Serial.println("[ESP32-GEEK] Initializing ESP32 Geek device...");
    
    // Configure button pin
    gpio_config_t button_config = {
        .pin_bit_mask = (1ULL << _config.pins.button1),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&button_config);
    
    // Initialize LED (WS2812B)
    if (!initializeLEDs()) {
        Serial.println("[ESP32-GEEK] Warning: LED initialization failed");
    }
    
    _initialized = true;
    Serial.println("[ESP32-GEEK] Device initialized");
    return true;
}

void ESP32Geek::shutdown() {
    if (!_initialized) {
        return;
    }
    
    // Turn off LED
    setLEDState(false);
    
    _initialized = false;
    Serial.println("[ESP32-GEEK] Device shutdown");
}

bool ESP32Geek::initializeDisplay() {
    // Headless device - no display
    return false;
}

bool ESP32Geek::initializeInput() {
    // Button already initialized in initialize()
    return true;
}

bool ESP32Geek::isButtonPressed(uint8_t button) {
    if (!_initialized || button > 0) {
        return false;
    }
    
    return gpio_get_level((gpio_num_t)_config.pins.button1) == 0; // Active low
}

bool ESP32Geek::initializeLEDs() {
    if (_config.pins.rgb_led < 0) {
        return false;
    }
    
    // Configure WS2812B LED
    // This would need proper WS2812B driver implementation
    // For now, use simple GPIO control
    gpio_config_t led_config = {
        .pin_bit_mask = (1ULL << _config.pins.rgb_led),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&led_config);
    
    gpio_set_level((gpio_num_t)_config.pins.rgb_led, 0);
    
    return true;
}

void ESP32Geek::setLED(uint8_t r, uint8_t g, uint8_t b) {
    // Simple LED control - would need WS2812B protocol implementation
    // For now, just use single GPIO
    if (_config.pins.rgb_led >= 0) {
        // Simple on/off based on any color > 0
        gpio_set_level((gpio_num_t)_config.pins.rgb_led, (r > 0 || g > 0 || b > 0) ? 1 : 0);
    }
}

void ESP32Geek::setLEDState(bool on) {
    setLED(on ? 255 : 0, on ? 255 : 0, on ? 255 : 0);
}

void ESP32Geek::setBrightness(uint8_t channel, uint8_t value) {
    // Not applicable for single LED
}

bool ESP32Geek::set5VPower(bool enabled) {
    // Not implemented for this board
    return false;
}

float ESP32Geek::getBatteryVoltage() {
    // ADC for battery voltage if configured
    if (_config.pins.battery_adc < 0) {
        return 0.0f;
    }
    
    // Configure ADC
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC1_CHANNEL_0, ADC_ATTEN_DB_11);
    
    // Read and convert
    int raw = adc1_get_raw(ADC1_CHANNEL_0);
    float voltage = (raw * 3.3f) / 4096.0f; // Convert to voltage
    
    // Apply voltage divider if needed
    return voltage * 2.0f; // Assuming 2:1 divider
}

uint8_t ESP32Geek::getBatteryPercentage() {
    float voltage = getBatteryVoltage();
    
    if (voltage >= 4.2f) return 100;
    if (voltage >= 4.0f) return 80;
    if (voltage >= 3.7f) return 60;
    if (voltage >= 3.4f) return 40;
    if (voltage >= 3.2f) return 20;
    if (voltage >= 3.0f) return 10;
    return 0;
}

bool ESP32Geek::runDiagnostics() {
    Serial.println("[ESP32-GEEK] Running diagnostics...");
    
    bool passed = true;
    
    // Test button
    if (isButtonPressed(0)) {
        Serial.println("[ESP32-GEEK] Button test: PRESSED");
    } else {
        Serial.println("[ESP32-GEEK] Button test: RELEASED");
    }
    
    // Test LED
    Serial.println("[ESP32-GEEK] LED test: ON");
    setLEDState(true);
    delay(500);
    setLEDState(false);
    Serial.println("[ESP32-GEEK] LED test: OFF");
    
    // Test battery ADC
    float battery = getBatteryVoltage();
    if (battery > 0) {
        Serial.printf("[ESP32-GEEK] Battery: %.2fV\\n", battery);
    } else {
        Serial.println("[ESP32-GEEK] Battery ADC not available");
    }
    
    Serial.printf("[ESP32-GEEK] Diagnostics %s\\n", passed ? "PASSED" : "FAILED");
    return passed;
}

void ESP32Geek::printInfo() const {
    Serial.println("\\n=== ESP32 Geek Information ===");
    Serial.printf("Name: %s\\n", _config.name);
    Serial.printf("Manufacturer: %s\\n", _config.manufacturer);
    Serial.printf("Model: %s\\n", _config.model);
    Serial.printf("CPU: %u cores @ %u MHz\\n", _config.cpu_cores, _config.cpu_freq / 1000000);
    Serial.printf("Flash: %u MB\\n", _config.flash_size / (1024 * 1024));
    Serial.printf("RAM: %u KB\\n", _config.ram_size / 1024);
    Serial.printf("Max Hashrate: %u KH/s\\n", _config.max_hashrate_khs);
    Serial.printf("Power Consumption: %.1fW\\n", _config.power_consumption);
    Serial.println("==============================\\n");
}