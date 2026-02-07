/*
 * PocketMiner - Configuration Manager
 * NVS-based persistent configuration with runtime crypto switching support
 * 
 * Features:
 * - Device-agnostic configuration storage
 * - Runtime cryptocurrency switching
 * - WiFi credentials management
 * - Pool configuration with backup
 * - Display preferences
 */

#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Arduino.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "../core/config.h"

// Basic type definitions for compatibility
#ifndef uint8_t
#define uint8_t unsigned char
#endif
#ifndef uint16_t
#define uint16_t unsigned short
#endif
#ifndef uint32_t
#define uint32_t unsigned int
#endif
#ifndef uint64_t
#define uint64_t unsigned long long
#endif

// Configuration limits
#define MAX_SSID_LENGTH 63
#define MAX_PASSWORD_LENGTH 64
#define MAX_WALLET_LENGTH 120
#define MAX_POOL_URL_LENGTH 80
#define MAX_POOL_PASSWORD_LENGTH 80
#define MAX_WORKER_NAME_LENGTH 32

// Use Algorithm enum from config.h instead
using Cryptocurrency = PocketMiner::Algorithm;
#define CRYPTO_BITCOIN PocketMiner::Algorithm::SHA256
#define CRYPTO_LITECOIN PocketMiner::Algorithm::SCRYPT  
#define CRYPTO_MONERO PocketMiner::Algorithm::X11
#define CRYPTO_COUNT 4

const char* CRYPTO_NAMES[] = {
    "Bitcoin",
    "Litecoin", 
    "Monero"
};

const char* CRYPTO_SYMBOLS[] = {
    "BTC",
    "LTC",
    "XMR"
};

// Pool configuration
struct PoolConfig {
    char url[MAX_POOL_URL_LENGTH + 1];
    uint16_t port;
    char wallet[MAX_WALLET_LENGTH + 1];
    char password[MAX_POOL_PASSWORD_LENGTH + 1];
    char workerName[MAX_WORKER_NAME_LENGTH + 1];
    
    // Backup pool
    char backupUrl[MAX_POOL_URL_LENGTH + 1];
    uint16_t backupPort;
    char backupWallet[MAX_WALLET_LENGTH + 1];
    char backupPassword[MAX_POOL_PASSWORD_LENGTH + 1];
};

// Display configuration
struct DisplayConfig {
    uint8_t rotation;        // 0, 90, 180, 270 degrees
    uint8_t brightness;      // 0-255
    bool invertColors;        // Dark/light theme
    uint8_t screenTimeout;    // Minutes before dim (0 = never)
    uint32_t foregroundColor;
    uint32_t backgroundColor;
};

// Mining configuration
struct MiningConfig {
    Cryptocurrency currentCrypto;
    double difficulty;         // Minimum difficulty for shares
    bool autoSwitch;         // Auto-switch based on profitability
    uint32_t maxHashRate;    // Max KH/s (0 = unlimited)
    uint8_t coreUsage;      // Core usage percentage
    bool enableStats;        // Enable detailed statistics
};

// Complete configuration
struct PocketMinerConfig {
    // System
    uint32_t version;
    bool firstBoot;
    char deviceName[32];
    
    // Network
    char ssid[MAX_SSID_LENGTH + 1];
    char password[MAX_PASSWORD_LENGTH + 1];
    bool staticIP;
    uint32_t ipAddress;
    uint32_t gateway;
    uint32_t subnet;
    uint32_t dns1;
    uint32_t dns2;
    
    // Pool
    PoolConfig pool;
    
    // Display
    DisplayConfig display;
    
    // Mining
    MiningConfig mining;
};

class ConfigManager {
private:
    Preferences _prefs;
    PocketMinerConfig _config;
    bool _initialized;
    
    // NVS keys
    static const char* NAMESPACE;
    static const char* VERSION_KEY;
    static const char* FIRST_BOOT_KEY;
    static const char* DEVICE_NAME_KEY;
    static const char* SSID_KEY;
    static const char* PASSWORD_KEY;
    static const char* POOL_URL_KEY;
    static const char* POOL_PORT_KEY;
    static const char* WALLET_KEY;
    static const char* WORKER_KEY;
    static const char* CRYPTO_KEY;
    static const char* DISPLAY_ROTATION_KEY;
    static const char* DISPLAY_BRIGHTNESS_KEY;
    static const char* DISPLAY_INVERT_KEY;

public:
    ConfigManager();
    
    // Initialization
    bool begin();
    void end();
    bool isInitialized() const { return _initialized; }
    
    // Configuration management
    bool load();
    bool save();
    void reset();
    void exportConfig(JsonDocument& doc);
    bool importConfig(const JsonDocument& doc);
    
    // Accessors
    const PocketMinerConfig* getConfig() const { return &_config; }
    PocketMinerConfig* getConfig() { return &_config; }
    
    // New config structures for main.cpp compatibility
    PocketMiner::NetworkConfig getNetworkConfig() const;
    PocketMiner::MiningConfig getMiningConfig() const;
    PocketMiner::DisplayConfig getDisplayConfig() const;
    PocketMiner::PowerConfig getPowerConfig() const;
    PocketMiner::DeviceConfig getDeviceConfig() const;
    
    // Convenience methods
    const char* getSSID() const { return _config.ssid; }
    const char* getPassword() const { return _config.password; }
    const char* getWallet() const { return _config.pool.wallet; }
    const char* getPoolUrl() const { return _config.pool.url; }
    uint16_t getPoolPort() const { return _config.pool.port; }
    Cryptocurrency getCurrentCrypto() const { return _config.mining.currentCrypto; }
    uint8_t getBrightness() const { return _config.display.brightness; }
    uint8_t getRotation() const { return _config.display.rotation; }
    bool isInverted() const { return _config.display.invertColors; }
    
    // Setters
    bool setWiFiCredentials(const char* ssid, const char* password);
    bool setPoolConfig(const char* url, uint16_t port, const char* wallet, 
                      const char* worker = "PocketMiner");
    bool setCryptocurrency(Cryptocurrency crypto);
    bool setDisplayPreferences(uint8_t rotation, uint8_t brightness, bool invert);
    
    // Validation
    bool isValidWiFi() const;
    bool isValidPool() const;
    bool isValidConfig() const;
    
    // Crypto switching
    bool switchCryptocurrency(Cryptocurrency newCrypto);
    const char* getCryptoName() const;
    const char* getCryptoSymbol() const;
    
    // Factory reset
    bool factoryReset();
    
    // Statistics
    void updateStats(const char* key, uint32_t value);
    uint32_t getStat(const char* key);
    void clearStats();
};

#endif // CONFIG_MANAGER_H