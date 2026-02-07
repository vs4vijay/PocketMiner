#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <cmath>

namespace PocketMiner {

// System version
#define POCKETMINER_VERSION_MAJOR 1
#define POCKETMINER_VERSION_MINOR 0
#define POCKETMINER_VERSION_PATCH 0
#define POCKETMINER_VERSION_STRING "1.0.0"

// Network configuration
struct NetworkConfig {
    String wifiSSID = "";
    String wifiPassword = "";
    String poolHost = "";
    uint16_t poolPort = 3333;
    String walletAddress = "";
    bool useDHCP = true;
    IPAddress staticIP;
    IPAddress gateway;
    IPAddress subnet;
    IPAddress dns1;
    IPAddress dns2;
    uint32_t connectionTimeout = 30000;
    bool autoReconnect = true;
};

// Mining configuration
struct MiningConfig {
    String algorithm = "SHA256";
    uint8_t miningIntensity = 75;  // 0-100%
    uint32_t maxHashesPerJob = 4294967295U;  // UINT32_MAX
    bool autoDifficulty = true;
    uint32_t fixedDifficulty = 512;
    uint32_t updateInterval = 5000;  // ms
    bool enableStats = true;
    uint8_t workerThreads = 1;
    uint32_t shareTimeout = 60000;  // ms
};

// Display configuration
struct DisplayConfig {
    bool enabled = true;
    uint8_t brightness = 80;  // 0-100%
    uint16_t rotation = 0;
    bool invertColors = false;
    uint32_t screensaverTimeout = 60000;  // ms, 0 = disabled
    bool showStats = true;
    bool showPoolInfo = true;
    bool showNetworkInfo = true;
    bool showPowerInfo = true;
    uint16_t refreshRate = 30;  // FPS
};

// Power configuration
struct PowerConfig {
    bool enablePowerSaving = false;
    uint16_t batteryLowThreshold = 3300;  // mV
    uint16_t batteryCriticalThreshold = 3000;  // mV
    uint8_t temperatureHighThreshold = 75;  // °C
    uint8_t temperatureCriticalThreshold = 85;  // °C
    uint32_t sleepDelay = 300000;  // ms (5 minutes)
    bool enableWatchdog = true;
    bool enableDeepSleep = true;
    uint8_t cpuFreqMHz = 240;  // CPU frequency
};

// Device configuration
struct DeviceConfig {
    String deviceType = "auto";
    bool autoDetect = true;
    bool enableTouch = true;
    bool enableLEDs = true;
    bool enableButtons = true;
    bool enableVibration = false;
    uint16_t touchThreshold = 40;
    uint16_t longPressDelay = 1000;  // ms
};

// Statistics
struct MiningStats {
    uint64_t totalHashes = 0;
    double hashrate = 0.0;
    uint32_t acceptedShares = 0;
    uint32_t rejectedShares = 0;
    uint32_t totalShares = 0;
    uint32_t currentDifficulty = 0;
    uint32_t uptime = 0;
    double bestDifficulty = 0.0;
    uint32_t blocksFound = 0;
    uint64_t workUnits = 0;
};

struct NetworkStats {
    bool connected = false;
    String localIP = "";
    String gatewayIP = "";
    int32_t rssi = 0;
    uint32_t connectionTime = 0;
    uint32_t bytesReceived = 0;
    uint32_t bytesSent = 0;
    uint32_t reconnects = 0;
};

struct PowerStats {
    uint16_t batteryVoltage = 0;  // mV
    uint8_t batteryPercent = 0;
    int8_t temperature = 0;  // °C
    bool powerSaving = false;
    bool charging = false;
    uint32_t uptime = 0;
    uint16_t current_mA = 0;
    uint32_t powerConsumption_mWh = 0;
};

// Enums
enum class NetworkStatus {
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    ERROR
};

enum class NetworkEvent {
    CONNECTED,
    DISCONNECTED,
    IP_ASSIGNED,
    CONNECTION_FAILED,
    OTA_START,
    OTA_PROGRESS,
    OTA_END,
    OTA_ERROR
};

enum class MiningStatus {
    STOPPED,
    STARTING,
    RUNNING,
    STOPPING,
    ERROR
};

enum class StratumEvent {
    CONNECTED,
    DISCONNECTED,
    AUTHORIZED,
    AUTHORIZATION_FAILED,
    NEW_JOB,
    SHARE_ACCEPTED,
    SHARE_REJECTED,
    ERROR,
    KEEPALIVE
};

enum class PowerEvent {
    LOW_BATTERY,
    CRITICAL_BATTERY,
    TEMPERATURE_HIGH,
    TEMPERATURE_CRITICAL,
    POWER_SAVING_ENTER,
    POWER_SAVING_EXIT,
    SLEEP_ENTER,
    SLEEP_EXIT
};

enum class DisplayEvent {
    TOUCH_PRESSED,
    TOUCH_RELEASED,
    BUTTON_PRESSED,
    BUTTON_RELEASED,
    SCREEN_ROTATED,
    BRIGHTNESS_CHANGED
};

enum class DeviceType {
    UNKNOWN,
    ESP32_GEEK,
    M5STICKC_PLUS2,
    LILYGO_TDISPLAY_S3,
    CYD_2432S028
};

enum class TaskPriority {
    LOW = 1,
    NORMAL = 2,
    HIGH = 3,
    CRITICAL = 4
};

enum class PowerMode {
    NORMAL,
    POWER_SAVING,
    PERFORMANCE,
    SLEEP,
    DEEP_SLEEP
};

enum class Algorithm {
    SHA256,
    SCRYPT,
    X11,
    ETHASH,
    KAWPOW
};

// Mining job structure
struct MiningJob {
    uint8_t* data;
    size_t dataLength;
    uint32_t target;
    uint32_t jobId;
    String jobIdStr;
    bool isValid;
    uint64_t startTime;
    
    MiningJob() : data(nullptr), dataLength(0), target(0), jobId(0), isValid(false), startTime(0) {}
    
    ~MiningJob() {
        if (data) {
            free(data);
            data = nullptr;
        }
    }
    
    // Copy constructor
    MiningJob(const MiningJob& other) : dataLength(other.dataLength), target(other.target), 
                                       jobId(other.jobId), jobIdStr(other.jobIdStr), 
                                       isValid(other.isValid), startTime(other.startTime) {
        if (other.data && other.dataLength > 0) {
            data = (uint8_t*)malloc(other.dataLength);
            if (data) {
                memcpy(data, other.data, other.dataLength);
            }
        } else {
            data = nullptr;
        }
    }
    
    // Assignment operator
    MiningJob& operator=(const MiningJob& other) {
        if (this != &other) {
            if (data) {
                free(data);
            }
            
            dataLength = other.dataLength;
            target = other.target;
            jobId = other.jobId;
            jobIdStr = other.jobIdStr;
            isValid = other.isValid;
            startTime = other.startTime;
            
            if (other.data && other.dataLength > 0) {
                data = (uint8_t*)malloc(other.dataLength);
                if (data) {
                    memcpy(data, other.data, other.dataLength);
                }
            } else {
                data = nullptr;
            }
        }
        return *this;
    }
};

// Share submission result
struct ShareResult {
    bool accepted;
    uint32_t difficulty;
    uint64_t nonce;
    String error;
    uint64_t timestamp;
    
    ShareResult() : accepted(false), difficulty(0), nonce(0), timestamp(0) {}
};

// System capabilities
struct DeviceCapabilities {
    bool hasWiFi = false;
    bool hasBluetooth = false;
    bool hasDisplay = false;
    bool hasTouch = false;
    bool hasButtons = false;
    bool hasLEDs = false;
    bool hasBattery = false;
    bool hasTemperatureSensor = false;
    bool hasVibration = false;
    bool hasSDCard = false;
    uint16_t displayWidth = 0;
    uint16_t displayHeight = 0;
    uint8_t touchPoints = 0;
    uint8_t buttonCount = 0;
    uint16_t ramSizeKB = 0;
    uint16_t flashSizeKB = 0;
};

} // namespace PocketMiner