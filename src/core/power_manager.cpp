/*
 * PocketMiner - Power Manager Implementation
 */

#include "power_manager.h"
#include "../core/config.h"
#include <esp_pm.h>
#include <esp_timer.h>
#include <esp_sleep.h>
#include <driver/adc.h>
#include <driver/temperature_sensor.h>

// Global instance
PowerManager* g_powerManager = nullptr;

PowerManager::PowerManager() : _initialized(false), _currentMode(PocketMiner::PowerMode::NORMAL),
                               _cpuFrequency(240), _temperature(0), _batteryVoltage(0),
                               _batteryPercent(0), _isCharging(false), _powerSaving(false),
                               _watchdogEnabled(false), _ledBrightness(128) {
    
    // Initialize mutex
    _statsMutex = xSemaphoreCreateMutex();
    
    // Initialize power management lock
    esp_pm_lock_create(&esp_pm_lock_name_t::ESP_PM_NO_LIGHT_SLEEP, 0, "pocketminer", &_pmLock);
}

PowerManager::~PowerManager() {
    end();
    
    if (_statsMutex) {
        vSemaphoreDelete(_statsMutex);
    }
    
    if (_pmLock) {
        esp_pm_lock_delete(_pmLock);
    }
}

bool PowerManager::begin() {
    if (_initialized) {
        return true;
    }
    
    Serial.println("[POWER] Power manager initializing...");
    
    // Initialize temperature sensor
    if (!initializeTemperatureSensor()) {
        Serial.println("[POWER] Warning: Temperature sensor initialization failed");
    }
    
    // Initialize battery monitoring
    if (!initializeBatteryMonitoring()) {
        Serial.println("[POWER] Warning: Battery monitoring initialization failed");
    }
    
    // Initialize LED control
    if (!initializeLEDControl()) {
        Serial.println("[POWER] Warning: LED control initialization failed");
    }
    
    // Set initial power mode
    setPowerMode(PocketMiner::PowerMode::NORMAL);
    
    // Initialize watchdog
    if (_watchdogEnabled) {
        initializeWatchdog();
    }
    
    _initialized = true;
    Serial.println("[POWER] Power manager initialized");
    return true;
}

void PowerManager::end() {
    if (!_initialized) {
        return;
    }
    
    // Clean up resources
    deinitializeTemperatureSensor();
    deinitializeBatteryMonitoring();
    deinitializeLEDControl();
    deinitializeWatchdog();
    
    _initialized = false;
    Serial.println("[POWER] Power manager stopped");
}

bool PowerManager::setPowerMode(PocketMiner::PowerMode mode) {
    if (!_initialized) {
        return false;
    }
    
    PocketMiner::PowerMode oldMode = _currentMode;
    _currentMode = mode;
    
    switch (mode) {
        case PocketMiner::PowerMode::NORMAL:
            setCPUDrequency(240);
            disableLightSleep();
            break;
            
        case PocketMiner::PowerMode::POWER_SAVING:
            setCPUDrequency(160);
            enableLightSleep(1000);
            break;
            
        case PocketMiner::PowerMode::PERFORMANCE:
            setCPUDrequency(240);
            disableLightSleep();
            break;
            
        case PocketMiner::PowerMode::SLEEP:
            enterLightSleep();
            break;
            
        case PocketMiner::PowerMode::DEEP_SLEEP:
            enterDeepSleep();
            break;
    }
    
    _powerSaving = (mode == PocketMiner::PowerMode::POWER_SAVING);
    
    Serial.printf("[POWER] Power mode changed: %d -> %d\\n", (int)oldMode, (int)mode);
    return true;
}

PocketMiner::PowerMode PowerManager::getPowerMode() const {
    return _currentMode;
}

bool PowerManager::setCPUDrequency(uint8_t frequencyMHz) {
    if (frequencyMHz < 10 || frequencyMHz > 240) {
        return false;
    }
    
    bool success = ESP.setCpuFreqMhz(frequencyMHz);
    if (success) {
        _cpuFrequency = frequencyMHz;
        Serial.printf("[POWER] CPU frequency set to %u MHz\\n", frequencyMHz);
    }
    
    return success;
}

uint8_t PowerManager::getCPUDrequency() const {
    return _cpuFrequency;
}

bool PowerManager::enableLightSleep(uint32_t timeoutMs) {
    if (!_pmLock) {
        return false;
    }
    
    // Configure light sleep
    esp_sleep_enable_timer_wakeup(timeoutMs * 1000);
    
    Serial.printf("[POWER] Light sleep enabled (timeout: %u ms)\\n", timeoutMs);
    return true;
}

bool PowerManager::disableLightSleep() {
    if (!_pmLock) {
        return false;
    }
    
    // Acquire lock to prevent light sleep
    esp_pm_lock_acquire(_pmLock);
    
    Serial.println("[POWER] Light sleep disabled");
    return true;
}

bool PowerManager::enterLightSleep() {
    Serial.println("[POWER] Entering light sleep...");
    
    // Enable light sleep with short timeout for responsiveness
    esp_sleep_enable_timer_wakeup(1000000); // 1 second
    esp_light_sleep_start();
    
    return true;
}

bool PowerManager::enterDeepSleep() {
    Serial.println("[POWER] Entering deep sleep...");
    
    // Configure deep sleep wake-up sources
    esp_sleep_enable_timer_wakeup(60000000); // 1 minute
    
    esp_deep_sleep_start();
    return true; // This line won't be reached
}

bool PowerManager::enableWatchdog(uint32_t timeoutMs) {
    if (timeoutMs < 1000) {
        return false; // Minimum 1 second
    }
    
    _watchdogEnabled = true;
    _watchdogTimeout = timeoutMs;
    
    return initializeWatchdog();
}

bool PowerManager::disableWatchdog() {
    _watchdogEnabled = false;
    return deinitializeWatchdog();
}

bool PowerManager::feedWatchdog() {
    if (!_watchdogEnabled) {
        return false;
    }
    
    esp_task_wdt_reset();
    return true;
}

uint16_t PowerManager::getBatteryVoltage() {
    updateBatteryStatus();
    return _batteryVoltage;
}

uint8_t PowerManager::getBatteryPercentage() {
    updateBatteryStatus();
    return _batteryPercent;
}

bool PowerManager::isCharging() {
    updateBatteryStatus();
    return _isCharging;
}

int8_t PowerManager::getTemperature() {
    updateTemperature();
    return _temperature;
}

bool PowerManager::isOverheating() {
    int8_t temp = getTemperature();
    return temp > 75; // Over 75°C is considered overheating
}

bool PowerManager::setLEDBrightness(uint8_t brightness) {
    _ledBrightness = brightness;
    
    // This would depend on the specific LED hardware
    // For now, just store the value
    return true;
}

uint8_t PowerManager::getLEDBrightness() const {
    return _ledBrightness;
}

bool PowerManager::enableLED(bool enable) {
    // Enable/disable LED based on hardware
    // Implementation depends on specific hardware
    return true;
}

PocketMiner::PowerStats PowerManager::getStats() const {
    xSemaphoreTake(_statsMutex, portMAX_DELAY);
    
    PocketMiner::PowerStats stats;
    stats.batteryVoltage = _batteryVoltage;
    stats.batteryPercent = _batteryPercent;
    stats.temperature = _temperature;
    stats.powerSaving = _powerSaving;
    stats.charging = _isCharging;
    stats.uptime = millis();
    stats.current_mA = calculateCurrentUsage();
    stats.powerConsumption_mWh = calculatePowerConsumption();
    
    xSemaphoreGive(_statsMutex);
    
    return stats;
}

bool PowerManager::setEventCallback(PowerEventCallback callback) {
    _eventCallback = callback;
    return true;
}

void PowerManager::update() {
    if (!_initialized) {
        return;
    }
    
    // Update sensor readings
    updateTemperature();
    updateBatteryStatus();
    
    // Check for power-related events
    checkPowerEvents();
    
    // Feed watchdog if enabled
    if (_watchdogEnabled) {
        feedWatchdog();
    }
}

void PowerManager::printStats() const {
    PocketMiner::PowerStats stats = getStats();
    
    Serial.println("\\n=== Power Statistics ===");
    Serial.printf("Power Mode: %s\\n", getPowerModeName(_currentMode));
    Serial.printf("CPU Frequency: %u MHz\\n", _cpuFrequency);
    Serial.printf("Temperature: %d°C\\n", stats.temperature);
    Serial.printf("Battery: %u mV (%u%%)\\n", stats.batteryVoltage, stats.batteryPercent);
    Serial.printf("Charging: %s\\n", stats.charging ? "Yes" : "No");
    Serial.printf("Power Saving: %s\\n", stats.powerSaving ? "Yes" : "No");
    Serial.printf("Current Usage: %u mA\\n", stats.current_mA);
    Serial.printf("Power Consumption: %u mWh\\n", stats.powerConsumption_mWh);
    Serial.printf("Uptime: %u ms\\n", stats.uptime);
    Serial.println("========================\\n");
}

bool PowerManager::initializeTemperatureSensor() {
#ifdef ESP32
    temperature_sensor_config_t temp_sensor = TSENS_CONFIG_DEFAULT();
    temp_sensor.dac_offset = TSENS_DAC_DEFAULT; // DEFAULT: range: 10°C ~ 50°C
    
    esp_err_t err = temperature_sensor_install(&temp_sensor, &_tempSensorHandle);
    if (err != ESP_OK) {
        return false;
    }
    
    err = temperature_sensor_enable(_tempSensorHandle);
    return err == ESP_OK;
#else
    return false;
#endif
}

void PowerManager::deinitializeTemperatureSensor() {
#ifdef ESP32
    if (_tempSensorHandle) {
        temperature_sensor_disable(_tempSensorHandle);
        temperature_sensor_uninstall(_tempSensorHandle);
        _tempSensorHandle = nullptr;
    }
#endif
}

void PowerManager::updateTemperature() {
#ifdef ESP32
    if (_tempSensorHandle) {
        float temp_celsius = 0;
        esp_err_t err = temperature_sensor_get_celsius(_tempSensorHandle, &temp_celsius);
        if (err == ESP_OK) {
            _temperature = (int8_t)temp_celsius;
        }
    }
#else
    // Fallback: use internal temperature sensor
    _temperature = (int8_t)(temperatureRead() + 0.5f);
#endif
}

bool PowerManager::initializeBatteryMonitoring() {
    // Configure ADC for battery voltage monitoring
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC1_CHANNEL_0, ADC_ATTEN_DB_11);
    
    return true;
}

void PowerManager::deinitializeBatteryMonitoring() {
    // ADC cleanup if needed
}

void PowerManager::updateBatteryStatus() {
    // Read battery voltage (simplified)
    int rawValue = adc1_get_raw(ADC1_CHANNEL_0);
    
    // Convert raw ADC value to voltage (calibration dependent)
    // This is a simplified conversion
    _batteryVoltage = (uint16_t)((rawValue * 3300) / 4096); // mV
    
    // Calculate battery percentage (simplified curve)
    if (_batteryVoltage >= 4200) {
        _batteryPercent = 100;
    } else if (_batteryVoltage >= 3700) {
        _batteryPercent = 50 + ((_batteryVoltage - 3700) * 50) / 500;
    } else if (_batteryVoltage >= 3300) {
        _batteryPercent = ((_batteryVoltage - 3300) * 50) / 400;
    } else {
        _batteryPercent = 0;
    }
    
    // Detect charging status (simplified)
    _isCharging = (_batteryVoltage > 4100);
}

bool PowerManager::initializeLEDControl() {
    // Initialize LED GPIO pins
    // This depends on the specific hardware
    return true;
}

void PowerManager::deinitializeLEDControl() {
    // LED cleanup if needed
}

bool PowerManager::initializeWatchdog() {
    if (!_watchdogEnabled) {
        return false;
    }
    
    esp_task_wdt_init(_watchdogTimeout / 1000, true);
    
    // Add current task to watchdog
    esp_task_wdt_add(NULL);
    
    Serial.printf("[POWER] Watchdog initialized (timeout: %u ms)\\n", _watchdogTimeout);
    return true;
}

bool PowerManager::deinitializeWatchdog() {
    esp_task_wdt_deinit();
    Serial.println("[POWER] Watchdog disabled");
    return true;
}

void PowerManager::checkPowerEvents() {
    PocketMiner::PowerStats stats = getStats();
    
    // Check for low battery
    if (stats.batteryPercent < 20 && !_lowBatteryWarning) {
        _lowBatteryWarning = true;
        if (_eventCallback) {
            _eventCallback(PocketMiner::PowerEvent::LOW_BATTERY, String(stats.batteryVoltage));
        }
    } else if (stats.batteryPercent >= 25) {
        _lowBatteryWarning = false;
    }
    
    // Check for critical battery
    if (stats.batteryPercent < 10 && !_criticalBatteryWarning) {
        _criticalBatteryWarning = true;
        if (_eventCallback) {
            _eventCallback(PocketMiner::PowerEvent::CRITICAL_BATTERY, String(stats.batteryVoltage));
        }
    } else if (stats.batteryPercent >= 15) {
        _criticalBatteryWarning = false;
    }
    
    // Check for high temperature
    if (stats.temperature > 80 && !_highTempWarning) {
        _highTempWarning = true;
        if (_eventCallback) {
            _eventCallback(PocketMiner::PowerEvent::TEMPERATURE_HIGH, String(stats.temperature));
        }
    } else if (stats.temperature < 75) {
        _highTempWarning = false;
    }
    
    // Check for critical temperature
    if (stats.temperature > 90 && !_criticalTempWarning) {
        _criticalTempWarning = true;
        if (_eventCallback) {
            _eventCallback(PocketMiner::PowerEvent::TEMPERATURE_CRITICAL, String(stats.temperature));
        }
    } else if (stats.temperature < 85) {
        _criticalTempWarning = false;
    }
}

uint16_t PowerManager::calculateCurrentUsage() const {
    // Simplified current calculation based on CPU frequency and activity
    uint16_t baseCurrent = 50; // Base current in mA
    uint16_t cpuCurrent = (_cpuFrequency * 150) / 240; // CPU current
    uint16_t displayCurrent = 20; // Display current
    uint16_t miningCurrent = _powerSaving ? 50 : 200; // Mining current
    
    return baseCurrent + cpuCurrent + displayCurrent + miningCurrent;
}

uint32_t PowerManager::calculatePowerConsumption() const {
    uint16_t current = calculateCurrentUsage();
    uint32_t voltage = _batteryVoltage;
    
    // Power = Voltage * Current (convert to mWh)
    return (voltage * current) / 1000;
}

const char* PowerManager::getPowerModeName(PocketMiner::PowerMode mode) const {
    switch (mode) {
        case PocketMiner::PowerMode::NORMAL: return "Normal";
        case PocketMiner::PowerMode::POWER_SAVING: return "Power Saving";
        case PocketMiner::PowerMode::PERFORMANCE: return "Performance";
        case PocketMiner::PowerMode::SLEEP: return "Sleep";
        case PocketMiner::PowerMode::DEEP_SLEEP: return "Deep Sleep";
        default: return "Unknown";
    }
}

void PowerManager::printDiagnostics() const {
    Serial.println("\\n=== Power Manager Diagnostics ===");
    Serial.printf("Initialized: %s\\n", _initialized ? "Yes" : "No");
    Serial.printf("Power Mode: %s\\n", getPowerModeName(_currentMode));
    Serial.printf("CPU Frequency: %u MHz\\n", _cpuFrequency);
    Serial.printf("Temperature: %d°C\\n", _temperature);
    Serial.printf("Battery: %u mV (%u%%)\\n", _batteryVoltage, _batteryPercent);
    Serial.printf("Charging: %s\\n", _isCharging ? "Yes" : "No");
    Serial.printf("Watchdog: %s\\n", _watchdogEnabled ? "Yes" : "No");
    Serial.printf("LED Brightness: %u\\n", _ledBrightness);
    
    PocketMiner::PowerStats stats = getStats();
    Serial.printf("Current Usage: %u mA\\n", stats.current_mA);
    Serial.printf("Power Consumption: %u mWh\\n", stats.powerConsumption_mWh);
    
    Serial.println("===============================\\n");
}

bool PowerManager::runSelfTest() {
    Serial.println("[POWER] Running power manager self-test...");
    
    bool result = true;
    
    // Test CPU frequency setting
    if (!setCPUDfrequency(160)) {
        Serial.println("[POWER] CPU frequency test failed");
        result = false;
    }
    
    // Test temperature sensor
    int8_t temp = getTemperature();
    if (temp < -40 || temp > 125) {
        Serial.println("[POWER] Temperature sensor test failed");
        result = false;
    }
    
    // Test battery monitoring
    uint16_t voltage = getBatteryVoltage();
    if (voltage == 0 || voltage > 5000) {
        Serial.println("[POWER] Battery monitoring test failed");
        result = false;
    }
    
    // Test power mode switching
    if (!setPowerMode(PocketMiner::PowerMode::POWER_SAVING)) {
        Serial.println("[POWER] Power mode test failed");
        result = false;
    }
    
    // Restore normal mode
    setPowerMode(PocketMiner::PowerMode::NORMAL);
    
    if (result) {
        Serial.println("[POWER] Self-test passed");
    } else {
        Serial.println("[POWER] Self-test failed");
    }
    
    return result;
}

String PowerManager::getDiagnosticsJSON() const {
    PocketMiner::PowerStats stats = getStats();
    
    String json = "{";
    json += "\"initialized\":" + String(_initialized ? "true" : "false") + ",";
    json += "\"power_mode\":\"" + String(getPowerModeName(_currentMode)) + "\",";
    json += "\"cpu_frequency\":" + String(_cpuFrequency) + ",";
    json += "\"temperature\":" + String(stats.temperature) + ",";
    json += "\"battery_voltage\":" + String(stats.batteryVoltage) + ",";
    json += "\"battery_percent\":" + String(stats.batteryPercent) + ",";
    json += "\"charging\":" + String(stats.charging ? "true" : "false") + ",";
    json += "\"watchdog\":" + String(_watchdogEnabled ? "true" : "false") + ",";
    json += "\"led_brightness\":" + String(_ledBrightness) + ",";
    json += "\"current_ma\":" + String(stats.current_mA) + ",";
    json += "\"power_mwh\":" + String(stats.powerConsumption_mWh) + ",";
    json += "\"uptime\":" + String(stats.uptime) + "";
    json += "}";
    
    return json;
}