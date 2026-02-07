#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// Core system components
#include "core/config.h"
#include "core/task_manager.h"
#include "core/power_manager.h"

// Device system
#include "devices/device_manager.h"

// Mining system
#include "mining/miner_interface.h"
#include "mining/sha256/sha256_miner.h"
#include "mining/stratum/stratum_client.h"

// Display system
#include "display/display_manager.h"
#include "display/ui_manager.h"

// Network system
#include "network/wifi_manager.h"

// Global instances
ConfigManager* g_config = nullptr;
TaskManager* g_taskManager = nullptr;
PowerManager* g_powerManager = nullptr;
DeviceManager* g_deviceManager = nullptr;
MiningInterface* g_miner = nullptr;
StratumClient* g_stratum = nullptr;
DisplayManager* g_displayManager = nullptr;
UIManager* g_uiManager = nullptr;
NetworkManager* g_networkManager = nullptr;

/**
 * @brief Initialize all system components
 */
bool initializeSystem() {
    Serial.println("\n=== PocketMiner Initialization ===");
    
    // Initialize core system
    g_config = new ConfigManager();
    if (!g_config->begin()) {
        Serial.println("Failed to initialize config manager");
        return false;
    }
    
    g_taskManager = new TaskManager();
    if (!g_taskManager->begin()) {
        Serial.println("Failed to initialize task manager");
        return false;
    }
    
    g_powerManager = new PowerManager();
    if (!g_powerManager->begin()) {
        Serial.println("Failed to initialize power manager");
        return false;
    }
    
    // Initialize device system
    g_deviceManager = new DeviceManager();
    if (!g_deviceManager->begin()) {
        Serial.println("Failed to initialize device manager");
        return false;
    }
    
    // Initialize mining system
    g_miner = new SHA256Miner();
    if (!g_miner->initialize()) {
        Serial.println("Failed to initialize miner");
        return false;
    }
    
    // Initialize network system
    g_networkManager = new NetworkManager();
    if (!g_networkManager->begin()) {
        Serial.println("Failed to initialize network manager");
        // Continue anyway - mining can work without network
    }
    
    // Initialize display system
    g_displayManager = new DisplayManager();
    if (!g_displayManager->begin()) {
        Serial.println("Failed to initialize display manager");
        // Continue anyway - headless mode is supported
    }
    
    // Initialize UI manager
    if (g_displayManager->getDisplay()) {
        g_uiManager = new UIManager(g_displayManager->getDisplay(), g_config, &g_miningManager);
        if (!g_uiManager->initialize()) {
            Serial.println("Failed to initialize UI manager");
        }
    } else {
        g_uiManager = nullptr;
    }
    
    // Initialize stratum client
    g_stratum = new StratumClient();
    
    Serial.println("System initialization complete");
    return true;
}

/**
 * @brief Setup event callbacks
 */
void setupEventCallbacks() {
    // Network events
    if (g_networkManager) {
        g_networkManager->setEventCallback([](NetworkEvent event, const String& data) {
            switch (event) {
                case NetworkEvent::CONNECTED:
                    Serial.printf("[Network] Connected to WiFi: %s\n", data.c_str());
                    break;
                case NetworkEvent::DISCONNECTED:
                    Serial.println("[Network] Disconnected from WiFi");
                    break;
                case NetworkEvent::IP_ASSIGNED:
                    Serial.printf("[Network] IP address: %s\n", data.c_str());
                    break;
                case NetworkEvent::OTA_START:
                    Serial.println("[Network] OTA update starting");
                    break;
                case NetworkEvent::OTA_END:
                    Serial.println("[Network] OTA update complete");
                    break;
                default:
                    break;
            }
            
            // Update UI if available
            if (g_uiManager) {
                g_uiManager->onNetworkEvent(event, data.c_str());
            }
        });
    }
    
    // Stratum events
    if (g_stratum) {
        g_stratum->setEventCallback([](StratumEvent event, const std::string& data) {
            switch (event) {
                case StratumEvent::CONNECTED:
                    Serial.println("[Stratum] Connected to pool");
                    break;
                case StratumEvent::DISCONNECTED:
                    Serial.println("[Stratum] Disconnected from pool");
                    break;
                case StratumEvent::AUTHORIZED:
                    Serial.println("[Stratum] Authorized with pool");
                    break;
                case StratumEvent::NEW_JOB:
                    Serial.printf("[Stratum] New job received: %s\n", data.c_str());
                    // Start mining with new job
                    if (g_miner && g_stratum) {
                        MiningJob job = g_stratum->getCurrentJob();
                        g_miner->startMining(job);
                    }
                    break;
                case StratumEvent::SHARE_ACCEPTED:
                    Serial.println("[Stratum] Share accepted");
                    break;
                case StratumEvent::SHARE_REJECTED:
                    Serial.printf("[Stratum] Share rejected: %s\n", data.c_str());
                    break;
                default:
                    break;
            }
            
            // Update UI if available
            if (g_uiManager) {
                g_uiManager->onStratumEvent(event, data.c_str());
            }
        });
    }
    
    // Power events
    if (g_powerManager) {
        g_powerManager->setEventCallback([](PowerEvent event, const String& data) {
            switch (event) {
                case PowerEvent::LOW_BATTERY:
                    Serial.println("[Power] Low battery warning");
                    break;
                case PowerEvent::TEMPERATURE_HIGH:
                    Serial.printf("[Power] High temperature: %s°C\n", data.c_str());
                    break;
                case PowerEvent::POWER_SAVING_ENTER:
                    Serial.println("[Power] Entering power saving mode");
                    break;
                case PowerEvent::POWER_SAVING_EXIT:
                    Serial.println("[Power] Exiting power saving mode");
                    break;
                default:
                    break;
            }
            
            // Update UI if available
            if (g_uiManager) {
                g_uiManager->onPowerEvent(event, data.c_str());
            }
        });
    }
}

/**
 * @brief Load configuration and connect to pool
 */
bool loadAndConnect() {
    // Load configuration
    MiningConfig miningConfig = g_config->getMiningConfig();
    NetworkConfig networkConfig = g_config->getNetworkConfig();
    DisplayConfig displayConfig = g_config->getDisplayConfig();
    
    // Apply configurations
    if (g_miner) {
        g_miner->setConfig(miningConfig);
    }
    
    if (g_displayManager) {
        g_displayManager->setConfig(displayConfig);
    }
    
    // Connect to mining pool
    if (g_stratum && !networkConfig.poolHost.isEmpty()) {
        Serial.printf("[Main] Connecting to pool: %s:%d\n", 
                     networkConfig.poolHost.c_str(), networkConfig.poolPort);
        
        if (g_stratum->begin(networkConfig.poolHost.c_str(), 
                            networkConfig.poolPort,
                            networkConfig.walletAddress.c_str(),
                            "PocketMiner/1.0")) {
            if (g_stratum->connect()) {
                Serial.println("[Main] Connected to mining pool");
                return true;
            }
        }
    }
    
    Serial.println("[Main] Pool connection failed - starting in offline mode");
    return false;
}

/**
 * @brief Main system update loop
 */
void systemUpdateLoop() {
    // Update all components
    if (g_networkManager) {
        g_networkManager->update();
    }
    
    if (g_stratum) {
        g_stratum->update();
    }
    
    if (g_displayManager) {
        g_displayManager->update();
    }
    
    if (g_uiManager) {
        g_uiManager->update();
    }
    
    if (g_powerManager) {
        g_powerManager->update();
    }
    
    if (g_taskManager) {
        g_taskManager->update();
    }
}

/**
 * @brief Display system status on serial
 */
void printSystemStatus() {
    static unsigned long lastPrint = 0;
    unsigned long now = millis();
    
    if (now - lastPrint < 10000) return; // Print every 10 seconds
    lastPrint = now;
    
    Serial.println("\n=== System Status ===");
    
    // Network status
    if (g_networkManager) {
        auto stats = g_networkManager->getStats();
        Serial.printf("Network: %s, IP: %s\n", 
                     stats.status == NetworkStatus::CONNECTED ? "Connected" : "Disconnected",
                     stats.localIP.c_str());
    }
    
    // Mining status
    if (g_stratum) {
        auto stats = g_stratum->getStats();
        Serial.printf("Stratum: %s, Shares: %u/%u, Diff: %u\n",
                     stats.authStatus == AuthStatus::AUTHORIZED ? "Authorized" : "Not Authorized",
                     stats.acceptedShares, stats.totalShares, stats.currentDifficulty);
    }
    
    if (g_miner) {
        MiningStats stats = g_miner->getStats();
        Serial.printf("Mining: %s, Hashrate: %.2f H/s, Total Hashes: %llu\n",
                     g_miner->isMining() ? "Active" : "Inactive",
                     stats.hashrate, stats.totalHashes);
    }
    
    // Power status
    if (g_powerManager) {
        PowerStats stats = g_powerManager->getStats();
        Serial.printf("Power: %.2fV, %u°C, %s\n",
                     stats.batteryVoltage, stats.temperature,
                     stats.powerSaving ? "Power Saving" : "Normal");
    }
    
    // Device info
    if (g_deviceManager) {
        Device* device = g_deviceManager->getCurrentDevice();
        if (device) {
            Serial.printf("Device: %s, CPU: %u MHz, Free RAM: %u KB\n",
                         device->getName(), ESP.getCpuFreqMHz(), ESP.getFreeHeap() / 1024);
        }
    }
    
    Serial.println("==================\n");
}

/**
 * @brief Arduino setup function
 */
void setup() {
    // Initialize serial
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    delay(1000);
    
    Serial.println("\n🚀 PocketMiner - ESP32 Cryptocurrency Miner");
    Serial.println("===============================================");
    
    // Initialize system
    if (!initializeSystem()) {
        Serial.println("❌ System initialization failed");
        ESP.restart();
    }
    
    // Setup event callbacks
    setupEventCallbacks();
    
    // Load configuration and connect
    loadAndConnect();
    
    Serial.println("✅ PocketMiner ready!");
    Serial.println("Access web interface at http://pocketminer.local or device IP");
}

/**
 * @brief Arduino main loop
 */
void loop() {
    // Update all system components
    systemUpdateLoop();
    
    // Print status periodically
    printSystemStatus();
    
    // Small delay to prevent watchdog issues
    delay(10);
}

/**
 * @brief Cleanup function called before restart
 */
void cleanup() {
    Serial.println("[Main] Cleaning up before restart...");
    
    if (g_miner) {
        g_miner->stopMining();
    }
    
    if (g_stratum) {
        g_stratum->disconnect();
    }
    
    if (g_networkManager) {
        g_networkManager->disconnect();
    }
    
    if (g_displayManager) {
        g_displayManager->setPower(false);
    }
    
    // Delete instances
    delete g_config;
    delete g_taskManager;
    delete g_powerManager;
    delete g_deviceManager;
    delete g_miner;
    delete g_stratum;
    delete g_displayManager;
    delete g_uiManager;
    delete g_networkManager;
    
    Serial.println("[Main] Cleanup complete");
}