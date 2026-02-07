/*
 * PocketMiner - Device Manager Implementation
 */

#include "device_manager.h"
#include "esp32_geek.h"
#include "m5stickc_plus2.h"
#include "device_registry.h"
#include <esp_adc_cal.h>
#include <Wire.h>

// Global instance
DeviceManager* g_deviceManager = nullptr;

DeviceManager::DeviceManager() : _initialized(false), _currentDevice(nullptr), 
                                 _detectedType(PocketMiner::DeviceType::UNKNOWN) {
}

DeviceManager::~DeviceManager() {
    end();
}

bool DeviceManager::begin() {
    if (_initialized) {
        return true;
    }
    
    Serial.println("[DEVICE] Device manager initializing...");
    
    // Initialize device registry
    if (!DeviceRegistry::begin()) {
        Serial.println("[DEVICE] Failed to initialize device registry");
        return false;
    }
    
    // Detect device type
    _detectedType = detectDevice();
    
    // Create device instance
    _currentDevice = DeviceRegistry::createDevice(_detectedType);
    if (!_currentDevice) {
        Serial.println("[DEVICE] Failed to create device instance");
        return false;
    }
    
    // Initialize device
    if (!_currentDevice->begin()) {
        Serial.println("[DEVICE] Failed to initialize device");
        return false;
    }
    
    _initialized = true;
    Serial.printf("[DEVICE] Device manager initialized with %s\\n", getCurrentDeviceName());
    return true;
}

void DeviceManager::end() {
    if (!_initialized) {
        return;
    }
    
    if (_currentDevice) {
        _currentDevice->end();
        delete _currentDevice;
        _currentDevice = nullptr;
    }
    
    DeviceRegistry::end();
    _initialized = false;
    Serial.println("[DEVICE] Device manager stopped");
}

PocketMiner::DeviceType DeviceManager::detectDevice() {
    Serial.println("[DEVICE] Detecting device type...");
    
    // Check for known devices in order of specificity
    if (isM5StickCPlus2()) {
        Serial.println("[DEVICE] Detected M5StickC Plus2");
        return PocketMiner::DeviceType::M5STICKC_PLUS2;
    }
    
    if (isLilygoTDisplayS3()) {
        Serial.println("[DEVICE] Detected Lilygo T-Display S3");
        return PocketMiner::DeviceType::LILYGO_TDISPLAY_S3;
    }
    
    if (isCYD2432S028()) {
        Serial.println("[DEVICE] Detected CYD-2432S028");
        return PocketMiner::DeviceType::CYD_2432S028;
    }
    
    if (isESP32Geek()) {
        Serial.println("[DEVICE] Detected ESP32 Geek");
        return PocketMiner::DeviceType::ESP32_GEEK;
    }
    
    Serial.println("[DEVICE] Unknown device type detected");
    return PocketMiner::DeviceType::UNKNOWN;
}

bool DeviceManager::isESP32Geek() {
    // Check for ESP32 Geek specific characteristics
    // This is a generic ESP32 board, so we check for known patterns
    return (ESP.getChipModel() == ESP32 && ESP.getFlashChipSize() == 4 * 1024 * 1024);
}

bool DeviceManager::isM5StickCPlus2() {
    // Check for M5StickC Plus2 specific characteristics
    // Look for AXP192 power management IC on I2C
    return detectI2CDevice(0x34); // AXP192 address
}

bool DeviceManager::isLilygoTDisplayS3() {
    // Check for Lilygo T-Display S3 specific characteristics
    // Look for specific GPIO configuration and display controller
    return (ESP.getChipModel() == ESP32S3 && detectI2CDevice(0x48)); // LM75A temperature sensor
}

bool DeviceManager::isCYD2432S028() {
    // Check for CYD-2432S028 specific characteristics
    // Look for FT6236 touch controller
    return detectI2CDevice(0x38); // FT6236 touch controller address
}

bool DeviceManager::checkGPIOPattern(const std::vector<uint8_t>& pins, const std::vector<bool>& expected) {
    if (pins.size() != expected.size()) {
        return false;
    }
    
    for (size_t i = 0; i < pins.size(); i++) {
        pinMode(pins[i], INPUT_PULLUP);
        delay(10);
        bool state = (digitalRead(pins[i]) == HIGH);
        if (state != expected[i]) {
            return false;
        }
    }
    
    return true;
}

uint16_t DeviceManager::readADCValue(uint8_t pin) {
    analogRead(pin);
    delay(10);
    return analogRead(pin);
}

bool DeviceManager::detectI2CDevice(uint8_t address) {
    Wire.beginTransmission(address);
    return (Wire.endTransmission() == 0);
}

std::vector<uint8_t> DeviceManager::scanI2CDevices() {
    std::vector<uint8_t> devices;
    
    for (uint8_t addr = 1; addr < 127; addr++) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) {
            devices.push_back(addr);
        }
        delay(1);
    }
    
    return devices;
}

bool DeviceManager::autoDetectAndConfigure() {
    if (!detectDevice()) {
        return false;
    }
    
    return configureDevice(PocketMiner::DeviceConfig());
}

bool DeviceManager::setDeviceType(PocketMiner::DeviceType type) {
    if (_currentDevice) {
        _currentDevice->end();
        delete _currentDevice;
        _currentDevice = nullptr;
    }
    
    _detectedType = type;
    _currentDevice = DeviceRegistry::createDevice(type);
    
    if (!_currentDevice) {
        return false;
    }
    
    return _currentDevice->begin();
}

const char* DeviceManager::getCurrentDeviceName() const {
    if (!_currentDevice) {
        return "Unknown";
    }
    
    return _currentDevice->getName();
}

PocketMiner::DeviceCapabilities DeviceManager::getDeviceCapabilities() const {
    if (!_currentDevice) {
        PocketMiner::DeviceCapabilities caps;
        memset(&caps, 0, sizeof(caps));
        return caps;
    }
    
    return _currentDevice->getCapabilities();
}

bool DeviceManager::hasCapability(const char* capability) const {
    PocketMiner::DeviceCapabilities caps = getDeviceCapabilities();
    
    if (strcmp(capability, "wifi") == 0) return caps.hasWiFi;
    if (strcmp(capability, "bluetooth") == 0) return caps.hasBluetooth;
    if (strcmp(capability, "display") == 0) return caps.hasDisplay;
    if (strcmp(capability, "touch") == 0) return caps.hasTouch;
    if (strcmp(capability, "buttons") == 0) return caps.hasButtons;
    if (strcmp(capability, "leds") == 0) return caps.hasLEDs;
    if (strcmp(capability, "battery") == 0) return caps.hasBattery;
    if (strcmp(capability, "temperature") == 0) return caps.hasTemperatureSensor;
    if (strcmp(capability, "vibration") == 0) return caps.hasVibration;
    if (strcmp(capability, "sdcard") == 0) return caps.hasSDCard;
    
    return false;
}

bool DeviceManager::hasDisplay() const {
    return hasCapability("display");
}

bool DeviceManager::hasTouch() const {
    return hasCapability("touch");
}

bool DeviceManager::hasButtons() const {
    return hasCapability("buttons");
}

bool DeviceManager::hasLEDs() const {
    return hasCapability("leds");
}

bool DeviceManager::hasBattery() const {
    return hasCapability("battery");
}

bool DeviceManager::hasWiFi() const {
    return hasCapability("wifi");
}

bool DeviceManager::configureDevice(const PocketMiner::DeviceConfig& config) {
    if (!_currentDevice) {
        return false;
    }
    
    // Configure device settings
    if (hasDisplay()) {
        setDisplayBrightness(config.brightness);
        setDisplayRotation(config.rotation);
    }
    
    // Configure input methods
    if (hasTouch()) {
        initializeTouch();
    }
    
    if (hasButtons()) {
        initializeButtons();
    }
    
    if (hasLEDs()) {
        initializeLEDs();
        enableLED(config.enableLEDs);
    }
    
    if (hasBattery()) {
        initializeBattery();
    }
    
    Serial.println("[DEVICE] Device configured successfully");
    return true;
}

bool DeviceManager::resetDevice() {
    if (!_currentDevice) {
        return false;
    }
    
    return _currentDevice->reset();
}

void DeviceManager::printDeviceInfo() const {
    Serial.println("\\n=== Device Information ===");
    Serial.printf("Device: %s\\n", getCurrentDeviceName());
    Serial.printf("Chip Model: %s\\n", ESP.getChipModel());
    Serial.printf("CPU Cores: %u\\n", ESP.getChipCores());
    Serial.printf("CPU Frequency: %u MHz\\n", ESP.getCpuFreqMHz());
    Serial.printf("Flash Size: %u KB\\n", ESP.getFlashChipSize() / 1024);
    Serial.printf("Free Heap: %u KB\\n", ESP.getFreeHeap() / 1024);
    
    PocketMiner::DeviceCapabilities caps = getDeviceCapabilities();
    Serial.println("\\nCapabilities:");
    Serial.printf("  WiFi: %s\\n", caps.hasWiFi ? "Yes" : "No");
    Serial.printf("  Bluetooth: %s\\n", caps.hasBluetooth ? "Yes" : "No");
    Serial.printf("  Display: %s\\n", caps.hasDisplay ? "Yes" : "No");
    Serial.printf("  Touch: %s\\n", caps.hasTouch ? "Yes" : "No");
    Serial.printf("  Buttons: %s\\n", caps.hasButtons ? "Yes" : "No");
    Serial.printf("  LEDs: %s\\n", caps.hasLEDs ? "Yes" : "No");
    Serial.printf("  Battery: %s\\n", caps.hasBattery ? "Yes" : "No");
    Serial.printf("  Temperature: %s\\n", caps.hasTemperatureSensor ? "Yes" : "No");
    
    if (caps.hasDisplay) {
        Serial.printf("  Display Size: %dx%d\\n", caps.displayWidth, caps.displayHeight);
    }
    
    Serial.println("=========================\\n");
}

String DeviceManager::getDeviceInfoJSON() const {
    PocketMiner::DeviceCapabilities caps = getDeviceCapabilities();
    
    String json = "{";
    json += "\"device\":\"" + String(getCurrentDeviceName()) + "\",";
    json += "\"chip_model\":\"" + String(ESP.getChipModel()) + "\",";
    json += "\"cpu_cores\":" + String(ESP.getChipCores()) + ",";
    json += "\"cpu_freq\":" + String(ESP.getCpuFreqMHz()) + ",";
    json += "\"flash_size\":" + String(ESP.getFlashChipSize()) + ",";
    json += "\"free_heap\":" + String(ESP.getFreeHeap()) + ",";
    json += "\"capabilities\":{";
    json += "\"wifi\":" + String(caps.hasWiFi ? "true" : "false") + ",";
    json += "\"bluetooth\":" + String(caps.hasBluetooth ? "true" : "false") + ",";
    json += "\"display\":" + String(caps.hasDisplay ? "true" : "false") + ",";
    json += "\"touch\":" + String(caps.hasTouch ? "true" : "false") + ",";
    json += "\"buttons\":" + String(caps.hasButtons ? "true" : "false") + ",";
    json += "\"leds\":" + String(caps.hasLEDs ? "true" : "false") + ",";
    json += "\"battery\":" + String(caps.hasBattery ? "true" : "false") + ",";
    json += "\"temperature\":" + String(caps.hasTemperatureSensor ? "true" : "false");
    json += "}";
    
    if (caps.hasDisplay) {
        json += ",\"display\":{\"width\":" + String(caps.displayWidth) + ",\"height\":" + String(caps.displayHeight) + "}";
    }
    
    json += "}";
    return json;
}

bool DeviceManager::registerDevice(Device* device) {
    if (!device) {
        return false;
    }
    
    _availableDevices.push_back(device);
    return true;
}

bool DeviceManager::unregisterDevice(Device* device) {
    for (auto it = _availableDevices.begin(); it != _availableDevices.end(); ++it) {
        if (*it == device) {
            _availableDevices.erase(it);
            return true;
        }
    }
    return false;
}

bool DeviceManager::initializeDisplay() {
    if (!_currentDevice || !hasDisplay()) {
        return false;
    }
    
    return _currentDevice->initializeDisplay();
}

bool DeviceManager::initializeTouch() {
    if (!_currentDevice || !hasTouch()) {
        return false;
    }
    
    return _currentDevice->initializeTouch();
}

bool DeviceManager::initializeButtons() {
    if (!_currentDevice || !hasButtons()) {
        return false;
    }
    
    return _currentDevice->initializeButtons();
}

bool DeviceManager::initializeLEDs() {
    if (!_currentDevice || !hasLEDs()) {
        return false;
    }
    
    return _currentDevice->initializeLEDs();
}

bool DeviceManager::initializeBattery() {
    if (!_currentDevice || !hasBattery()) {
        return false;
    }
    
    return _currentDevice->initializeBattery();
}

bool DeviceManager::setPowerMode(PowerMode mode) {
    if (!_currentDevice) {
        return false;
    }
    
    return _currentDevice->setPowerMode((PocketMiner::PowerMode)mode);
}

bool DeviceManager::setCPUDrequency(uint8_t frequencyMHz) {
    return ESP.setCpuFreqMhz(frequencyMHz);
}

bool DeviceManager::enableDeepSleep(uint32_t durationMs) {
    esp_sleep_enable_timer_wakeup(durationMs * 1000);
    esp_deep_sleep_start();
    return true; // This line won't be reached
}

bool DeviceManager::enableLightSleep(uint32_t durationMs) {
    esp_sleep_enable_timer_wakeup(durationMs * 1000);
    return esp_light_sleep_start() == ESP_OK;
}

bool DeviceManager::setDisplayBrightness(uint8_t brightness) {
    if (!_currentDevice || !hasDisplay()) {
        return false;
    }
    
    return _currentDevice->setBrightness(brightness);
}

bool DeviceManager::setDisplayRotation(uint8_t rotation) {
    if (!_currentDevice || !hasDisplay()) {
        return false;
    }
    
    return _currentDevice->setRotation(rotation);
}

bool DeviceManager::setDisplayInvert(bool invert) {
    if (!_currentDevice || !hasDisplay()) {
        return false;
    }
    
    return _currentDevice->setInvert(invert);
}

bool DeviceManager::isButtonPressed(uint8_t button) {
    if (!_currentDevice || !hasButtons()) {
        return false;
    }
    
    return _currentDevice->isButtonPressed(button);
}

bool DeviceManager::getTouchPoint(uint16_t* x, uint16_t* y) {
    if (!_currentDevice || !hasTouch() || !x || !y) {
        return false;
    }
    
    return _currentDevice->getTouchPoint(x, y);
}

uint8_t DeviceManager::getButtonCount() const {
    if (!_currentDevice || !hasButtons()) {
        return 0;
    }
    
    PocketMiner::DeviceCapabilities caps = getDeviceCapabilities();
    return caps.buttonCount;
}

bool DeviceManager::setLEDColor(uint8_t r, uint8_t g, uint8_t b) {
    if (!_currentDevice || !hasLEDs()) {
        return false;
    }
    
    return _currentDevice->setLEDColor(r, g, b);
}

bool DeviceManager::setLEDBrightness(uint8_t brightness) {
    if (!_currentDevice || !hasLEDs()) {
        return false;
    }
    
    return _currentDevice->setLEDBrightness(brightness);
}

bool DeviceManager::enableLED(bool enable) {
    if (!_currentDevice || !hasLEDs()) {
        return false;
    }
    
    return _currentDevice->enableLED(enable);
}

uint16_t DeviceManager::getBatteryVoltage() {
    if (!_currentDevice || !hasBattery()) {
        return 0;
    }
    
    return _currentDevice->getBatteryVoltage();
}

uint8_t DeviceManager::getBatteryPercentage() {
    if (!_currentDevice || !hasBattery()) {
        return 0;
    }
    
    return _currentDevice->getBatteryPercentage();
}

bool DeviceManager::isCharging() {
    if (!_currentDevice || !hasBattery()) {
        return false;
    }
    
    return _currentDevice->isCharging();
}

int8_t DeviceManager::getTemperature() {
    if (!_currentDevice) {
        return 0;
    }
    
    return _currentDevice->getTemperature();
}

bool DeviceManager::isOverheating() {
    int8_t temp = getTemperature();
    return temp > 75; // Over 75°C is considered overheating
}

void DeviceManager::restart() {
    ESP.restart();
}

void DeviceManager::shutdown() {
    esp_deep_sleep_start();
}

uint32_t DeviceManager::getUptime() const {
    return millis();
}

bool DeviceManager::factoryReset() {
    Serial.println("[DEVICE] Performing factory reset...");
    
    // Reset device to defaults
    if (_currentDevice) {
        _currentDevice->reset();
    }
    
    // Clear NVS
    // Note: This would need to be implemented based on specific requirements
    
    Serial.println("[DEVICE] Factory reset complete");
    return true;
}

bool DeviceManager::updateFirmware(const char* firmwareURL) {
    Serial.printf("[DEVICE] Firmware update not implemented: %s\\n", firmwareURL);
    return false;
}

void DeviceManager::printDiagnostics() const {
    Serial.println("\\n=== Device Diagnostics ===");
    printDeviceInfo();
    
    if (_currentDevice) {
        _currentDevice->printDiagnostics();
    }
    
    Serial.println("===========================\\n");
}

bool DeviceManager::runSelfTest() {
    if (!_currentDevice) {
        return false;
    }
    
    Serial.println("[DEVICE] Running self-test...");
    
    bool result = _currentDevice->selfTest();
    
    if (result) {
        Serial.println("[DEVICE] Self-test passed");
    } else {
        Serial.println("[DEVICE] Self-test failed");
    }
    
    return result;
}

String DeviceManager::getDiagnosticsJSON() const {
    String json = getDeviceInfoJSON();
    
    if (_currentDevice) {
        json += ",\"device_diagnostics\":" + _currentDevice->getDiagnosticsJSON();
    }
    
    json += ",\"uptime\":" + String(getUptime()) + "";
    json += ",\"overheating\":" + String(isOverheating() ? "true" : "false") + "";
    
    return json;
}