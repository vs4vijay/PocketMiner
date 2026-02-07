/*
 * PocketMiner - Device Manager
 * Centralized device detection and management
 */

#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include <Arduino.h>
#include <vector>
#include "../core/config.h"
#include "device_registry.h"

class DeviceManager {
private:
    bool _initialized;
    Device* _currentDevice;
    DeviceType _detectedType;
    std::vector<Device*> _availableDevices;
    
    // Device detection methods
    DeviceType detectDeviceType();
    bool isESP32Geek();
    bool isM5StickCPlus2();
    bool isLilygoTDisplayS3();
    bool isCYD2432S028();
    
    // GPIO detection patterns
    bool checkGPIOPattern(const std::vector<uint8_t>& pins, const std::vector<bool>& expected);
    uint16_t readADCValue(uint8_t pin);
    
    // I2C device detection
    bool detectI2CDevice(uint8_t address);
    std::vector<uint8_t> scanI2CDevices();

public:
    DeviceManager();
    ~DeviceManager();
    
    // Initialization
    bool begin();
    void end();
    bool isInitialized() const { return _initialized; }
    
    // Device detection
    DeviceType detectDevice();
    bool autoDetectAndConfigure();
    bool setDeviceType(DeviceType type);
    
    // Device access
    Device* getCurrentDevice() const { return _currentDevice; }
    DeviceType getCurrentDeviceType() const { return _detectedType; }
    const char* getCurrentDeviceName() const;
    
    // Device capabilities
    DeviceCapabilities getDeviceCapabilities() const;
    bool hasCapability(const char* capability) const;
    bool hasDisplay() const;
    bool hasTouch() const;
    bool hasButtons() const;
    bool hasLEDs() const;
    bool hasBattery() const;
    bool hasWiFi() const;
    
    // Device configuration
    bool configureDevice(const PocketMiner::DeviceConfig& config);
    bool resetDevice();
    
    // Device information
    void printDeviceInfo() const;
    String getDeviceInfoJSON() const;
    
    // Device registry management
    std::vector<Device*> getAvailableDevices() const { return _availableDevices; }
    bool registerDevice(Device* device);
    bool unregisterDevice(Device* device);
    
    // Device-specific operations
    bool initializeDisplay();
    bool initializeTouch();
    bool initializeButtons();
    bool initializeLEDs();
    bool initializeBattery();
    
    // Power management
    bool setPowerMode(PowerMode mode);
    bool setCPUDrequency(uint8_t frequencyMHz);
    bool enableDeepSleep(uint32_t durationMs);
    bool enableLightSleep(uint32_t durationMs);
    
    // Display operations
    bool setDisplayBrightness(uint8_t brightness);
    bool setDisplayRotation(uint8_t rotation);
    bool setDisplayInvert(bool invert);
    
    // Input operations
    bool isButtonPressed(uint8_t button);
    bool getTouchPoint(uint16_t* x, uint16_t* y);
    uint8_t getButtonCount() const;
    
    // LED operations
    bool setLEDColor(uint8_t r, uint8_t g, uint8_t b);
    bool setLEDBrightness(uint8_t brightness);
    bool enableLED(bool enable);
    
    // Battery operations
    uint16_t getBatteryVoltage();
    uint8_t getBatteryPercentage();
    bool isCharging();
    
    // Temperature operations
    int8_t getTemperature();
    bool isOverheating();
    
    // System operations
    void restart();
    void shutdown();
    uint32_t getUptime() const;
    
    // Factory operations
    bool factoryReset();
    bool updateFirmware(const char* firmwareURL);
    
    // Debug and diagnostics
    void printDiagnostics() const;
    bool runSelfTest();
    String getDiagnosticsJSON() const;
};

// Global device manager instance
extern DeviceManager* g_deviceManager;

#endif // DEVICE_MANAGER_H