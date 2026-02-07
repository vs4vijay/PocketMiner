/*
 * PocketMiner - Power Manager
 * Power management, watchdog timer, and performance optimization
 * 
 * Features:
 * - Watchdog timer management
 * - CPU frequency control
 * - Power saving modes
 * - Thermal monitoring
 * - Performance optimization
 */

#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include <Arduino.h>
#include <esp_task_wdt.h>
#include <esp_pm.h>
#include <esp_timer.h>
#include <esp_sleep.h>
#include <driver/ledc.h>
#include <soc/rtc.h>

// Power modes
typedef enum {
    POWER_MODE_PERFORMANCE = 0,  // Maximum performance, full power
    POWER_MODE_BALANCED = 1,      // Balanced performance/power
    POWER_MODE_EFFICIENT = 2,     // Power efficient
    POWER_MODE_SLEEP = 3          // Deep sleep mode
} PowerMode;

// CPU frequencies
#define CPU_FREQ_240MHZ 240000000
#define CPU_FREQ_160MHZ 160000000
#define CPU_FREQ_80MHZ  80000000

// Watchdog timeouts (milliseconds)
#define WDT_TIMEOUT_5S    5000
#define WDT_TIMEOUT_10S   10000
#define WDT_TIMEOUT_30S   30000
#define WDT_TIMEOUT_60S   60000

// Temperature thresholds (Celsius)
#define TEMP_WARNING_THRESHOLD  70.0f
#define TEMP_CRITICAL_THRESHOLD 85.0f
#define TEMP_SHUTDOWN_THRESHOLD 95.0f

// LED PWM configuration
#define LED_PWM_FREQ     5000
#define LED_PWM_RES      8
#define LED_PWM_MAX      255

// Power statistics
struct PowerStats {
    float currentTemp;
    float maxTemp;
    uint32_t uptime;
    uint32_t activeTime;
    uint32_t sleepTime;
    float avgPowerConsumption;
    uint32_t wdtResets;
    uint32_t thermalThrottles;
    PowerMode currentMode;
    uint32_t cpuFrequency;
};

class PowerManager {
private:
    bool _initialized;
    PowerMode _currentMode;
    uint32_t _cpuFrequency;
    bool _wdtEnabled;
    uint32_t _wdtTimeout;
    bool _powerManagementDisabled;
    
    // Temperature monitoring
    float _currentTemp;
    float _maxTemp;
    bool _thermalMonitoring;
    uint64_t _lastTempRead;
    
    // LED brightness control
    bool _ledControlEnabled;
    uint8_t _ledChannels[3];
    uint8_t _currentBrightness;
    
    // Performance tracking
    uint64_t _startTime;
    uint32_t _wdtResets;
    uint32_t _thermalThrottles;
    
    // Power management lock
    esp_pm_lock_handle_t _pmLock;
    
    // Timer for periodic operations
    esp_timer_handle_t _monitorTimer;
    
    // Callback function for temperature alerts
    void (*_tempCallback)(float temperature, bool critical);

public:
    PowerManager();
    ~PowerManager();
    
    // Initialization
    bool begin();
    void end();
    bool isInitialized() const { return _initialized; }
    
    // Power mode management
    bool setPowerMode(PowerMode mode);
    PowerMode getPowerMode() const { return _currentMode; }
    const char* getPowerModeName() const;
    
    // CPU frequency control
    bool setCPUFrequency(uint32_t frequency);
    uint32_t getCPUFrequency() const { return _cpuFrequency; }
    bool overclock();
    bool underclock();
    bool resetCPUFrequency();
    
    // Watchdog timer management
    bool enableWatchdog(uint32_t timeoutMs = WDT_TIMEOUT_30S);
    bool disableWatchdog();
    bool addTaskToWatchdog(TaskHandle_t task);
    bool removeTaskFromWatchdog(TaskHandle_t task);
    void feedWatchdog();
    uint32_t getWatchdogTimeout() const { return _wdtTimeout; }
    
    // Power management (disable sleep/light sleep)
    bool disablePowerManagement();
    bool enablePowerManagement();
    bool isPowerManagementDisabled() const { return _powerManagementDisabled; }
    
    // Temperature monitoring
    bool enableTemperatureMonitoring();
    bool disableTemperatureMonitoring();
    float getTemperature() const { return _currentTemp; }
    float getMaxTemperature() const { return _maxTemp; }
    bool isOverheated() const;
    void setTemperatureCallback(void (*callback)(float, bool));
    
    // LED brightness control
    bool enableLEDControl(uint8_t rPin, uint8_t gPin, uint8_t bPin);
    bool setBrightness(uint8_t brightness);
    uint8_t getBrightness() const { return _currentBrightness; }
    bool setColor(uint8_t r, uint8_t g, uint8_t b);
    bool setLEDState(bool on);
    
    // Performance optimization
    void optimizeForMining();
    void optimizeForDisplay();
    void optimizeForNetwork();
    void optimizeForBattery();
    
    // Sleep management
    bool enterLightSleep(uint32_t durationMs);
    bool enterDeepSleep(uint32_t durationMs);
    void setupWakeUpSources();
    uint64_t getWakeupReason();
    
    // Statistics and monitoring
    PowerStats getStatistics() const;
    void updateStatistics();
    void printStatistics();
    void resetStatistics();
    
    // Diagnostics
    bool runDiagnostics();
    void printSystemInfo();
    uint32_t getFreeHeap();
    uint32_t getMinFreeHeap();
    float getCPUUsage();
    
    // Advanced features
    bool enableDynamicFrequencyScaling();
    bool disableDynamicFrequencyScaling();
    bool setThermalPolicy(bool aggressive);
    
    // Battery monitoring (if available)
    float getBatteryVoltage();
    uint8_t getBatteryPercentage();
    bool isBatteryLow();
    
    // Emergency procedures
    void emergencyShutdown();
    void thermalShutdown();
    void forceRestart();

private:
    bool initializeWatchdog();
    bool initializePowerManagement();
    bool initializeLEDControl();
    bool initializeTemperatureMonitoring();
    void monitorTimerCallback(void* arg);
    
    float readInternalTemperature();
    void handleThermalEvent(float temperature, bool critical);
    void updatePowerStats();
    
    // LED helper functions
    bool setupLEDPWM(uint8_t pin, uint8_t channel);
    void updateLED();
    
    // Frequency scaling helpers
    bool applyCPUFrequency(uint32_t frequency);
    uint32_t getMaximumStableFrequency();
    
    // Temperature helpers
    bool isTemperatureValid(float temp);
    void logTemperature(float temp);
    
    // Power helpers
    void disableSleepModes();
    void enableSleepModes();
};

// Global power manager instance
extern PowerManager* g_powerManager;

// Convenience macros
#define SET_POWER_MODE(mode) g_powerManager.setPowerMode(mode)
#define OPTIMIZE_FOR_MINING() g_powerManager.optimizeForMining()
#define OPTIMIZE_FOR_DISPLAY() g_powerManager.optimizeForDisplay()
#define FEED_WATCHDOG() g_powerManager.feedWatchdog()
#define SET_BRIGHTNESS(brightness) g_powerManager.setBrightness(brightness)
#define IS_OVERHEATED() g_powerManager.isOverheated()

#endif // POWER_MANAGER_H