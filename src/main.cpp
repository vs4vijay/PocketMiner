/*
 * PocketMiner - Main Application Entry Point
 * Multi-cryptocurrency ESP32 miner with device abstraction
 * 
 * Features:
 * - Runtime cryptocurrency switching (Bitcoin initially)
 * - Multi-device support with automatic detection
 * - Web-based configuration and OTA updates
 * - High-performance SHA256 mining
 * - Comprehensive statistics and monitoring
 */

#include <Arduino.h>
#include <WiFi.h>
#include <esp_task_wdt.h>
#include <esp_system.h>

// Core systems
#include "core/config_manager.h"
#include "core/task_manager.h"
#include "core/power_manager.h"
#include "devices/device_registry.h"

// Mining system
#include "mining/miner_interface.h"
#include "mining/bitcoin_miner.h"

// Network system (will be implemented)
// #include "network/wifi_manager.h"
// #include "network/web_server.h"
// #include "network/ota_manager.h"

// Display system (will be implemented)
// #include "display/display_interface.h"

// Application state
typedef enum {
    APP_STATE_INIT = 0,
    APP_STATE_DEVICE_DETECT = 1,
    APP_STATE_CONFIG_LOAD = 2,
    APP_STATE_WIFI_CONNECT = 3,
    APP_STATE_MINING_START = 4,
    APP_STATE_MINING = 5,
    APP_STATE_ERROR = 6,
    APP_STATE_SHUTDOWN = 7
} ApplicationState;

// Global state
ApplicationState g_appState = APP_STATE_INIT;
bool g_systemReady = false;
uint64_t g_startTime = 0;

// Task handles
TaskHandle_t g_mainTaskHandle = nullptr;
TaskHandle_t g_statusTaskHandle = nullptr;

// Forward declarations
void mainTask(void* parameter);
void statusTask(void* parameter);
void printSystemInfo();
bool initializeHardware();
bool initializeSoftware();
void setupMining();
void handleButtonPress();
void emergencyShutdown();

/**
 * Arduino setup - runs once at boot
 */
void setup() {
    // Initialize serial communication
    Serial.begin(115200);
    delay(3000);  // Wait for serial connection
    
    Serial.println();
    Serial.println("╔══════════════════════════════════════════╗");
    Serial.println("║           PocketMiner v1.0.0              ║");
    Serial.println("║      Multi-Cryptocurrency ESP32 Miner       ║");
    Serial.println("║           Learning & Fun Project             ║");
    Serial.println("╚══════════════════════════════════════════╝");
    Serial.println();
    
    // Record start time
    g_startTime = millis();
    
    // Disable watchdog temporarily
    esp_task_wdt_deinit();
    
    // Initialize core systems
    if (!initializeHardware()) {
        Serial.println("[ERROR] Hardware initialization failed");
        g_appState = APP_STATE_ERROR;
        return;
    }
    
    if (!initializeSoftware()) {
        Serial.println("[ERROR] Software initialization failed");
        g_appState = APP_STATE_ERROR;
        return;
    }
    
    // Create main task
    BaseType_t result = xTaskCreatePinnedToCore(
        mainTask,
        "MainTask",
        8192,  // Stack size
        nullptr, // Parameters
        5,      // Priority
        &g_mainTaskHandle,
        1       // Core 1
    );
    
    if (result != pdPASS) {
        Serial.println("[ERROR] Failed to create main task");
        g_appState = APP_STATE_ERROR;
        return;
    }
    
    // Create status monitoring task
    result = xTaskCreatePinnedToCore(
        statusTask,
        "StatusTask",
        4096,   // Stack size
        nullptr, // Parameters
        2,      // Priority
        &g_statusTaskHandle,
        0       // Core 0
    );
    
    if (result != pdPASS) {
        Serial.println("[ERROR] Failed to create status task");
        g_appState = APP_STATE_ERROR;
        return;
    }
    
    Serial.println("[INIT] PocketMiner initialization complete");
    g_appState = APP_STATE_DEVICE_DETECT;
}

/**
 * Arduino loop - minimal work, tasks handle everything
 */
void loop() {
    // Let FreeRTOS handle everything
    vTaskDelay(pdMS_TO_TICKS(1000));
}

/**
 * Main application task
 */
void mainTask(void* parameter) {
    Serial.println("[MAIN] Main task started");
    
    while (true) {
        switch (g_appState) {
            case APP_STATE_DEVICE_DETECT:
                Serial.println("[MAIN] Detecting device...");
                if (g_deviceRegistry.initialize()) {
                    Serial.printf("[MAIN] Device detected: %s\n", 
                               g_deviceRegistry.getCurrentDeviceName());
                    g_deviceRegistry.printDeviceInfo();
                    g_appState = APP_STATE_CONFIG_LOAD;
                } else {
                    Serial.println("[ERROR] Device detection failed");
                    g_appState = APP_STATE_ERROR;
                }
                break;
                
            case APP_STATE_CONFIG_LOAD:
                Serial.println("[MAIN] Loading configuration...");
                if (g_configManager.begin()) {
                    g_configManager.exportConfig(Serial);  // Debug output
                    
                    // Validate configuration
                    if (!g_configManager.isValidConfig()) {
                        Serial.println("[WARN] Invalid configuration, using defaults");
                        g_configManager.reset();
                        g_configManager.save();
                    }
                    
                    g_appState = APP_STATE_WIFI_CONNECT;
                } else {
                    Serial.println("[ERROR] Configuration load failed");
                    g_appState = APP_STATE_ERROR;
                }
                break;
                
            case APP_STATE_WIFI_CONNECT:
                Serial.println("[MAIN] Connecting to WiFi...");
                
                // TODO: Implement WiFi manager
                // For now, check if we have valid WiFi config
                if (g_configManager.isValidWiFi()) {
                    Serial.printf("[MAIN] Connecting to: %s\n", 
                               g_configManager.getSSID());
                    
                    // TODO: Actual WiFi connection
                    
                    g_appState = APP_STATE_MINING_START;
                } else {
                    Serial.println("[WARN] No WiFi configuration");
                    Serial.println("[MAIN] Starting in offline mode");
                    g_appState = APP_STATE_MINING_START;
                }
                break;
                
            case APP_STATE_MINING_START:
                Serial.println("[MAIN] Starting mining subsystem...");
                setupMining();
                if (g_miningManager.isInitialized()) {
                    g_appState = APP_STATE_MINING;
                    g_systemReady = true;
                    Serial.println("[MAIN] System ready - mining active");
                } else {
                    Serial.println("[ERROR] Mining initialization failed");
                    g_appState = APP_STATE_ERROR;
                }
                break;
                
            case APP_STATE_MINING:
                // Normal mining operation
                // Status task will handle monitoring
                vTaskDelay(pdMS_TO_TICKS(5000));
                break;
                
            case APP_STATE_ERROR:
                Serial.println("[ERROR] System in error state");
                Serial.println("[MAIN] Attempting emergency shutdown...");
                emergencyShutdown();
                vTaskDelete(nullptr);
                break;
                
            default:
                Serial.println("[WARN] Unknown application state");
                g_appState = APP_STATE_ERROR;
                break;
        }
        
        // Check for system shutdown
        if (g_appState == APP_STATE_SHUTDOWN) {
            break;
        }
        
        // Yield to other tasks
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    
    Serial.println("[MAIN] Main task exiting");
    vTaskDelete(nullptr);
}

/**
 * Status monitoring task
 */
void statusTask(void* parameter) {
    Serial.println("[STATUS] Status monitoring task started");
    
    uint32_t lastStatsUpdate = 0;
    const uint32_t STATS_INTERVAL = 10000;  // 10 seconds
    
    while (true) {
        if (g_systemReady) {
            uint32_t currentTime = millis();
            
            // Update statistics every interval
            if (currentTime - lastStatsUpdate >= STATS_INTERVAL) {
                lastStatsUpdate = currentTime;
                
                // Print mining statistics
                MiningStats stats = g_miningManager.getStatistics();
                
                Serial.printf("[STATS] State: %d | Algorithm: %s | Hashes: %llu\n",
                           stats.state,
                           g_miningManager.getCurrentAlgorithmName(),
                           stats.totalHashes);
                
                Serial.printf("[STATS] Hash Rate: %.2f KH/s | Valid: %llu | Invalid: %llu\n",
                           stats.currentHashRate,
                           stats.validShares,
                           stats.invalidShares);
                
                // Print power statistics
                PowerStats powerStats = g_powerManager.getStatistics();
                Serial.printf("[STATS] Temp: %.1f°C | CPU: %u MHz | Free Heap: %u bytes\n",
                           powerStats.currentTemp,
                           powerStats.cpuFrequency,
                           powerStats.freeHeap);
                
                Serial.println();  // Empty line for readability
            }
        }
        
        // Check system health
        if (g_powerManager.isOverheated()) {
            Serial.println("[WARN] System overheating - pausing mining");
            PAUSE_MINING();
            vTaskDelay(pdMS_TO_TICKS(30000));  // Wait 30 seconds
            if (g_powerManager.isOverheated()) {
                Serial.println("[ERROR] Still overheating - emergency shutdown");
                emergencyShutdown();
            }
            RESUME_MINING();
        }
        
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    
    Serial.println("[STATUS] Status task exiting");
    vTaskDelete(nullptr);
}

/**
 * Initialize hardware components
 */
bool initializeHardware() {
    Serial.println("[HW] Initializing hardware...");
    
    // Initialize power management
    if (!g_powerManager.begin()) {
        Serial.println("[ERROR] Power manager initialization failed");
        return false;
    }
    
    // Optimize power for mining
    g_powerManager.optimizeForMining();
    
    // Initialize device registry
    if (!g_deviceRegistry.begin()) {
        Serial.println("[ERROR] Device registry initialization failed");
        return false;
    }
    
    Serial.println("[HW] Hardware initialization complete");
    return true;
}

/**
 * Initialize software components
 */
bool initializeSoftware() {
    Serial.println("[SW] Initializing software...");
    
    // Initialize task manager
    if (!g_taskManager.begin()) {
        Serial.println("[ERROR] Task manager initialization failed");
        return false;
    }
    
    // Initialize configuration manager
    if (!g_configManager.begin()) {
        Serial.println("[ERROR] Configuration manager initialization failed");
        return false;
    }
    
    // Initialize mining manager
    if (!g_miningManager.initialize()) {
        Serial.println("[ERROR] Mining manager initialization failed");
        return false;
    }
    
    Serial.println("[SW] Software initialization complete");
    return true;
}

/**
 * Setup mining subsystem
 */
void setupMining() {
    Serial.println("[MINING] Setting up mining...");
    
    // Initialize Bitcoin miner (for now)
    MiningInterface* miner = createBitcoinMiner();
    if (!miner) {
        Serial.println("[ERROR] Failed to create Bitcoin miner");
        return;
    }
    
    // Configure miner
    miner->setDifficulty(1);  // Default difficulty
    miner->setCoreUsage(100);  // Full core usage
    miner->setOptimizationLevel(3);  // High optimization
    
    // Set up callbacks
    miner->setStateCallback([](MiningState oldState, MiningState newState) {
        Serial.printf("[MINING] State change: %d -> %d\n", oldState, newState);
    });
    
    miner->setShareCallback([](const MiningShare& share) {
        if (share.type == SHARE_BLOCK) {
            Serial.println("🎉 BLOCK FOUND! 🎉");
        } else if (share.type == SHARE_VALID) {
            Serial.printf("[MINING] Valid share submitted: %08x\n", share.nonce);
        } else {
            Serial.printf("[MINING] Invalid share: %08x\n", share.nonce);
        }
    });
    
    // Create a test job (will be replaced by stratum client)
    MiningJob testJob;
    memset(&testJob, 0, sizeof(testJob));
    strcpy(testJob.jobId, "test");
    testJob.algorithm = ALGO_SHA256;
    testJob.target = 0x00000000;  // Very easy difficulty for testing
    testJob.cleanJobs = true;
    
    // Start mining with test job
    if (miner->startMining(testJob)) {
        Serial.println("[MINING] Mining started successfully");
    } else {
        Serial.println("[ERROR] Failed to start mining");
    }
}

/**
 * Print system information
 */
void printSystemInfo() {
    Serial.println("[SYSTEM] System Information:");
    Serial.printf("  Chip Model: %s\n", ESP.getChipModel());
    Serial.printf("  Chip Revision: %d\n", ESP.getChipRevision());
    Serial.printf("  CPU Frequency: %u MHz\n", ESP.getCpuFreqMHz());
    Serial.printf("  Flash Size: %u bytes\n", ESP.getFlashChipSize());
    Serial.printf("  Free Heap: %u bytes\n", ESP.getFreeHeap());
    Serial.printf("  SDK Version: %s\n", ESP.getSdkVersion());
    
    const DeviceConfig& device = g_deviceRegistry.getCurrentConfig();
    Serial.printf("  Device: %s %s\n", device.manufacturer, device.name);
    Serial.printf("  Max Hash Rate: %u KH/s\n", device.max_hashrate_khs);
    Serial.printf("  Power Consumption: %.1f W\n", device.power_consumption);
}

/**
 * Emergency shutdown procedure
 */
void emergencyShutdown() {
    Serial.println("[EMERGENCY] Emergency shutdown initiated");
    
    // Stop mining
    STOP_MINING();
    
    // Save any pending data
    g_configManager.save();
    
    // Print final statistics
    Serial.println("[EMERGENCY] Final system statistics:");
    printSystemInfo();
    
    // Wait a moment for messages to be sent
    delay(1000);
    
    // Restart system
    Serial.println("[EMERGENCY] Restarting system...");
    ESP.restart();
    
    // This should never be reached
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}