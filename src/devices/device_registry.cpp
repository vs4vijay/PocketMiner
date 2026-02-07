/*
 * PocketMiner - Device Registry Implementation
 */

#include "device_registry.h"
#include "esp32_geek.h"
#include "../core/config.h"

std::vector<DeviceInfo> DeviceRegistry::_deviceDatabase = {
    {
        PocketMiner::DeviceType::ESP32_GEEK,
        "ESP32-Geek",
        "Generic",
        "ESP32-Dev-Headless",
        0x4553, // "ESP"
        240000000,
        2,
        4 * 1024 * 1024,
        520 * 1024,
        PocketMiner::Algorithm::SHA256,
        true
    }
};

bool DeviceRegistry::begin() {
    Serial.println("[REGISTRY] Device registry initialized");
    return true;
}

void DeviceRegistry::end() {
    Serial.println("[REGISTRY] Device registry stopped");
}

std::vector<DeviceInfo> DeviceRegistry::getAllDevices() {
    return _deviceDatabase;
}

DeviceInfo* DeviceRegistry::getDeviceInfo(PocketMiner::DeviceType type) {
    for (auto& device : _deviceDatabase) {
        if (device.type == type) {
            return &device;
        }
    }
    return nullptr;
}

bool DeviceRegistry::isSupported(PocketMiner::DeviceType type) {
    return getDeviceInfo(type) != nullptr;
}

PocketMiner::DeviceType DeviceRegistry::detectDevice() {
    // Try to detect device based on hardware characteristics
    uint32_t flashSize = ESP.getFlashChipSize();
    uint8_t cores = ESP.getChipCores();
    const char* model = ESP.getChipModel();
    
    Serial.printf("[REGISTRY] Flash: %u, Cores: %u, Model: %s\\n", flashSize, cores, model);
    
    // ESP32 Geek: 4MB flash, 2 cores, basic ESP32
    if (flashSize == 4 * 1024 * 1024 && cores == 2 && strcmp(model, "ESP32") == 0) {
        return PocketMiner::DeviceType::ESP32_GEEK;
    }
    
    return PocketMiner::DeviceType::UNKNOWN;
}

Device* DeviceRegistry::createDevice(PocketMiner::DeviceType type) {
    switch (type) {
        case PocketMiner::DeviceType::ESP32_GEEK:
            return new ESP32Geek();
        
        case PocketMiner::DeviceType::M5STICKC_PLUS2:
            // TODO: Implement M5StickC Plus2
            Serial.println("[REGISTRY] M5StickC Plus2 not implemented yet");
            return nullptr;
            
        case PocketMiner::DeviceType::LILYGO_TDISPLAY_S3:
            // TODO: Implement Lilygo T-Display S3
            Serial.println("[REGISTRY] Lilygo T-Display S3 not implemented yet");
            return nullptr;
            
        case PocketMiner::DeviceType::CYD_2432S028:
            // TODO: Implement CYD-2432S028
            Serial.println("[REGISTRY] CYD-2432S028 not implemented yet");
            return nullptr;
            
        default:
            Serial.println("[REGISTRY] Unknown device type");
            return nullptr;
    }
}

bool DeviceRegistry::destroyDevice(Device* device) {
    if (!device) {
        return false;
    }
    
    delete device;
    return true;
}

PocketMiner::DeviceCapabilities DeviceRegistry::getDeviceCapabilities(PocketMiner::DeviceType type) {
    DeviceInfo* info = getDeviceInfo(type);
    if (!info) {
        PocketMiner::DeviceCapabilities caps;
        memset(&caps, 0, sizeof(caps));
        return caps;
    }
    
    PocketMiner::DeviceCapabilities caps;
    caps.hasWiFi = true;
    caps.hasBluetooth = false;
    caps.hasDisplay = false; // Most mining boards are headless
    caps.hasTouch = false;
    caps.hasButtons = true;
    caps.hasLEDs = true;
    caps.hasBattery = true;
    caps.hasTemperatureSensor = true;
    caps.hasVibration = false;
    caps.hasSDCard = false;
    caps.displayWidth = 0;
    caps.displayHeight = 0;
    caps.touchPoints = 0;
    caps.buttonCount = 1;
    caps.ramSizeKB = info->ramSize / 1024;
    caps.flashSizeKB = info->flashSize / 1024;
    
    return caps;
}

const char* DeviceRegistry::getDeviceName(PocketMiner::DeviceType type) {
    DeviceInfo* info = getDeviceInfo(type);
    return info ? info->name : "Unknown";
}

const char* DeviceRegistry::getDeviceManufacturer(PocketMiner::DeviceType type) {
    DeviceInfo* info = getDeviceInfo(type);
    return info ? info->manufacturer : "Unknown";
}

bool DeviceRegistry::registerDevice(const DeviceInfo& deviceInfo) {
    _deviceDatabase.push_back(deviceInfo);
    Serial.printf("[REGISTRY] Registered device: %s\\n", deviceInfo.name);
    return true;
}

bool DeviceRegistry::unregisterDevice(PocketMiner::DeviceType type) {
    for (auto it = _deviceDatabase.begin(); it != _deviceDatabase.end(); ++it) {
        if (it->type == type) {
            _deviceDatabase.erase(it);
            Serial.printf("[REGISTRY] Unregistered device type: %d\\n", (int)type);
            return true;
        }
    }
    return false;
}

void DeviceRegistry::printDeviceDatabase() const {
    Serial.println("\\n=== Device Registry ===");
    for (const auto& device : _deviceDatabase) {
        Serial.printf("Type: %d, Name: %s, Manufacturer: %s\\n",
                    (int)device.type, device.name, device.manufacturer);
        Serial.printf("  CPU: %u MHz (%u cores)\\n", device.cpuFreq / 1000000, device.cpuCores);
        Serial.printf("  Flash: %u MB, RAM: %u KB\\n", 
                    device.flashSize / (1024 * 1024), device.ramSize / 1024);
    }
    Serial.println("=====================\\n");
}