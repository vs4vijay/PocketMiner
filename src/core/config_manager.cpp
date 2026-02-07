/*
 * PocketMiner - Configuration Manager Implementation
 */

#include "config_manager.h"
#include <WiFi.h>
#include <esp_system.h>

// NVS namespace
const char* ConfigManager::NAMESPACE = "pocketminer";

// NVS keys
const char* ConfigManager::VERSION_KEY = "version";
const char* ConfigManager::FIRST_BOOT_KEY = "first_boot";
const char* ConfigManager::DEVICE_NAME_KEY = "device_name";
const char* ConfigManager::SSID_KEY = "ssid";
const char* ConfigManager::PASSWORD_KEY = "password";
const char* ConfigManager::POOL_URL_KEY = "pool_url";
const char* ConfigManager::POOL_PORT_KEY = "pool_port";
const char* ConfigManager::WALLET_KEY = "wallet";
const char* ConfigManager::WORKER_KEY = "worker_name";
const char* ConfigManager::CRYPTO_KEY = "cryptocurrency";
const char* ConfigManager::DISPLAY_ROTATION_KEY = "display_rotation";
const char* ConfigManager::DISPLAY_BRIGHTNESS_KEY = "display_brightness";
const char* ConfigManager::DISPLAY_INVERT_KEY = "display_invert";

ConfigManager::ConfigManager() : _initialized(false) {
    memset(&_config, 0, sizeof(_config));
}

bool ConfigManager::begin() {
    if (_initialized) {
        return true;
    }
    
    if (!_prefs.begin(NAMESPACE, false)) {
        Serial.println("[CONFIG] Failed to open NVS namespace");
        return false;
    }
    
    // Load configuration
    if (!load()) {
        Serial.println("[CONFIG] Loading defaults");
        reset();
        save();
    }
    
    _initialized = true;
    Serial.println("[CONFIG] Configuration manager initialized");
    return true;
}

void ConfigManager::end() {
    if (_initialized) {
        _prefs.end();
        _initialized = false;
    }
}

bool ConfigManager::load() {
    _config.version = _prefs.getUInt(VERSION_KEY, 0);
    
    // Check if this is first boot
    if (_config.version == 0) {
        _config.firstBoot = true;
        return false;
    }
    
    // Load system config
    _config.firstBoot = _prefs.getBool(FIRST_BOOT_KEY, true);
    strlcpy(_config.deviceName, _prefs.getString(DEVICE_NAME_KEY, "PocketMiner").c_str(), 
             sizeof(_config.deviceName));
    
    // Load WiFi config
    strlcpy(_config.ssid, _prefs.getString(SSID_KEY, "").c_str(), sizeof(_config.ssid));
    strlcpy(_config.password, _prefs.getString(PASSWORD_KEY, "").c_str(), sizeof(_config.password));
    
    _config.staticIP = _prefs.getBool("static_ip", false);
    _config.ipAddress = _prefs.getUInt("ip_address", 0);
    _config.gateway = _prefs.getUInt("gateway", 0);
    _config.subnet = _prefs.getUInt("subnet", 0);
    _config.dns1 = _prefs.getUInt("dns1", 0);
    _config.dns2 = _prefs.getUInt("dns2", 0);
    
    // Load pool config
    strlcpy(_config.pool.url, _prefs.getString(POOL_URL_KEY, "public-pool.io").c_str(), 
             sizeof(_config.pool.url));
    _config.pool.port = _prefs.getUShort(POOL_PORT_KEY, 21496);
    strlcpy(_config.pool.wallet, _prefs.getString(WALLET_KEY, "").c_str(), 
             sizeof(_config.pool.wallet));
    strlcpy(_config.pool.workerName, _prefs.getString(WORKER_KEY, "PocketMiner").c_str(), 
             sizeof(_config.pool.workerName));
    strlcpy(_config.pool.password, _prefs.getString("pool_password", "x").c_str(), 
             sizeof(_config.pool.password));
    
    // Backup pool
    strlcpy(_config.pool.backupUrl, _prefs.getString("backup_pool_url", "").c_str(), 
             sizeof(_config.pool.backupUrl));
    _config.pool.backupPort = _prefs.getUShort("backup_pool_port", 21496);
    strlcpy(_config.pool.backupWallet, _prefs.getString("backup_wallet", "").c_str(), 
             sizeof(_config.pool.backupWallet));
    strlcpy(_config.pool.backupPassword, _prefs.getString("backup_pool_password", "x").c_str(), 
             sizeof(_config.pool.backupPassword));
    
    // Load display config
    _config.display.rotation = _prefs.getUChar(DISPLAY_ROTATION_KEY, 0);
    _config.display.brightness = _prefs.getUChar(DISPLAY_BRIGHTNESS_KEY, 128);
    _config.display.invertColors = _prefs.getBool(DISPLAY_INVERT_KEY, false);
    _config.display.screenTimeout = _prefs.getUChar("screen_timeout", 5);
    _config.display.foregroundColor = _prefs.getUInt("fg_color", 0xFFFF);
    _config.display.backgroundColor = _prefs.getUInt("bg_color", 0x0000);
    
    // Load mining config
    _config.mining.currentCrypto = (Cryptocurrency)_prefs.getUChar(CRYPTO_KEY, CRYPTO_BITCOIN);
    _config.mining.difficulty = _prefs.getDouble("difficulty", 1.0);
    _config.mining.autoSwitch = _prefs.getBool("auto_switch", false);
    _config.mining.maxHashRate = _prefs.getUInt("max_hashrate", 0);
    _config.mining.coreUsage = _prefs.getUChar("core_usage", 100);
    _config.mining.enableStats = _prefs.getBool("enable_stats", true);
    
    Serial.printf("[CONFIG] Loaded configuration for %s\\n", _config.deviceName);
    return true;
}

bool ConfigManager::save() {
    if (!_initialized) {
        return false;
    }
    
    // System config
    _prefs.putUInt(VERSION_KEY, _config.version);
    _prefs.putBool(FIRST_BOOT_KEY, _config.firstBoot);
    _prefs.putString(DEVICE_NAME_KEY, _config.deviceName);
    
    // WiFi config
    _prefs.putString(SSID_KEY, _config.ssid);
    _prefs.putString(PASSWORD_KEY, _config.password);
    _prefs.putBool("static_ip", _config.staticIP);
    _prefs.putUInt("ip_address", _config.ipAddress);
    _prefs.putUInt("gateway", _config.gateway);
    _prefs.putUInt("subnet", _config.subnet);
    _prefs.putUInt("dns1", _config.dns1);
    _prefs.putUInt("dns2", _config.dns2);
    
    // Pool config
    _prefs.putString(POOL_URL_KEY, _config.pool.url);
    _prefs.putUShort(POOL_PORT_KEY, _config.pool.port);
    _prefs.putString(WALLET_KEY, _config.pool.wallet);
    _prefs.putString(WORKER_KEY, _config.pool.workerName);
    _prefs.putString("pool_password", _config.pool.password);
    
    // Backup pool
    _prefs.putString("backup_pool_url", _config.pool.backupUrl);
    _prefs.putUShort("backup_pool_port", _config.pool.backupPort);
    _prefs.putString("backup_wallet", _config.pool.backupWallet);
    _prefs.putString("backup_pool_password", _config.pool.backupPassword);
    
    // Display config
    _prefs.putUChar(DISPLAY_ROTATION_KEY, _config.display.rotation);
    _prefs.putUChar(DISPLAY_BRIGHTNESS_KEY, _config.display.brightness);
    _prefs.putBool(DISPLAY_INVERT_KEY, _config.display.invertColors);
    _prefs.putUChar("screen_timeout", _config.display.screenTimeout);
    _prefs.putUInt("fg_color", _config.display.foregroundColor);
    _prefs.putUInt("bg_color", _config.display.backgroundColor);
    
    // Mining config
    _prefs.putUChar(CRYPTO_KEY, (uint8_t)_config.mining.currentCrypto);
    _prefs.putDouble("difficulty", _config.mining.difficulty);
    _prefs.putBool("auto_switch", _config.mining.autoSwitch);
    _prefs.putUInt("max_hashrate", _config.mining.maxHashRate);
    _prefs.putUChar("core_usage", _config.mining.coreUsage);
    _prefs.putBool("enable_stats", _config.mining.enableStats);
    
    Serial.println("[CONFIG] Configuration saved");
    return true;
}

void ConfigManager::reset() {
    memset(&_config, 0, sizeof(_config));
    
    // Set defaults
    _config.version = 1;
    _config.firstBoot = true;
    strlcpy(_config.deviceName, "PocketMiner", sizeof(_config.deviceName));
    
    // Pool defaults
    strlcpy(_config.pool.url, "public-pool.io", sizeof(_config.pool.url));
    _config.pool.port = 21496;
    strlcpy(_config.pool.workerName, "PocketMiner", sizeof(_config.pool.workerName));
    strlcpy(_config.pool.password, "x", sizeof(_config.pool.password));
    
    // Display defaults
    _config.display.rotation = 0;
    _config.display.brightness = 128;
    _config.display.invertColors = false;
    _config.display.screenTimeout = 5;
    _config.display.foregroundColor = 0xFFFF;
    _config.display.backgroundColor = 0x0000;
    
    // Mining defaults
    _config.mining.currentCrypto = CRYPTO_BITCOIN;
    _config.mining.difficulty = 1.0;
    _config.mining.autoSwitch = false;
    _config.mining.maxHashRate = 0;
    _config.mining.coreUsage = 100;
    _config.mining.enableStats = true;
    
    Serial.println("[CONFIG] Reset to defaults");
}

bool ConfigManager::setWiFiCredentials(const char* ssid, const char* password) {
    if (!ssid || strlen(ssid) == 0 || strlen(ssid) > MAX_SSID_LENGTH) {
        return false;
    }
    
    strlcpy(_config.ssid, ssid, sizeof(_config.ssid));
    if (password && strlen(password) <= MAX_PASSWORD_LENGTH) {
        strlcpy(_config.password, password, sizeof(_config.password));
    }
    
    return save();
}

bool ConfigManager::setPoolConfig(const char* url, uint16_t port, const char* wallet, 
                                const char* worker) {
    if (!url || strlen(url) == 0 || strlen(url) > MAX_POOL_URL_LENGTH) {
        return false;
    }
    
    if (!wallet || strlen(wallet) == 0 || strlen(wallet) > MAX_WALLET_LENGTH) {
        return false;
    }
    
    strlcpy(_config.pool.url, url, sizeof(_config.pool.url));
    _config.pool.port = port;
    strlcpy(_config.pool.wallet, wallet, sizeof(_config.pool.wallet));
    
    if (worker) {
        strlcpy(_config.pool.workerName, worker, sizeof(_config.pool.workerName));
    } else {
        strlcpy(_config.pool.workerName, "PocketMiner", sizeof(_config.pool.workerName));
    }
    
    return save();
}

bool ConfigManager::setCryptocurrency(Cryptocurrency crypto) {
    if (crypto >= CRYPTO_COUNT) {
        return false;
    }
    
    _config.mining.currentCrypto = crypto;
    return save();
}

bool ConfigManager::setDisplayPreferences(uint8_t rotation, uint8_t brightness, bool invert) {
    _config.display.rotation = rotation % 4;
    _config.display.brightness = brightness;
    _config.display.invertColors = invert;
    
    return save();
}

bool ConfigManager::isValidWiFi() const {
    return strlen(_config.ssid) > 0;
}

bool ConfigManager::isValidPool() const {
    return strlen(_config.pool.url) > 0 && strlen(_config.pool.wallet) > 0;
}

bool ConfigManager::isValidConfig() const {
    return isValidWiFi() && isValidPool();
}

bool ConfigManager::switchCryptocurrency(Cryptocurrency newCrypto) {
    if (newCrypto >= CRYPTO_COUNT) {
        return false;
    }
    
    Cryptocurrency oldCrypto = _config.mining.currentCrypto;
    _config.mining.currentCrypto = newCrypto;
    
    if (save()) {
        Serial.printf("[CONFIG] Switched from %s to %s\\n", 
                    getCryptoName(), getCryptoName());
        return true;
    } else {
        _config.mining.currentCrypto = oldCrypto;
        return false;
    }
}

const char* ConfigManager::getCryptoName() const {
    if (_config.mining.currentCrypto < CRYPTO_COUNT) {
        return CRYPTO_NAMES[_config.mining.currentCrypto];
    }
    return "Unknown";
}

const char* ConfigManager::getCryptoSymbol() const {
    if (_config.mining.currentCrypto < CRYPTO_COUNT) {
        return CRYPTO_SYMBOLS[_config.mining.currentCrypto];
    }
    return "???";
}

bool ConfigManager::factoryReset() {
    if (!_initialized) {
        return false;
    }
    
    // Clear all NVS data
    _prefs.clear();
    reset();
    save();
    
    // Also clear WiFi settings
    WiFi.disconnect(true, true);
    
    Serial.println("[CONFIG] Factory reset completed");
    return true;
}

void ConfigManager::exportConfig(JsonDocument& doc) {
    doc["version"] = _config.version;
    doc["device_name"] = _config.deviceName;
    doc["first_boot"] = _config.firstBoot;
    
    // Network
    JsonObject network = doc.createNestedObject("network");
    network["ssid"] = _config.ssid;
    network["static_ip"] = _config.staticIP;
    
    // Pool
    JsonObject pool = doc.createNestedObject("pool");
    pool["url"] = _config.pool.url;
    pool["port"] = _config.pool.port;
    pool["wallet"] = _config.pool.wallet;
    pool["worker"] = _config.pool.workerName;
    pool["backup_url"] = _config.pool.backupUrl;
    pool["backup_port"] = _config.pool.backupPort;
    
    // Display
    JsonObject display = doc.createNestedObject("display");
    display["rotation"] = _config.display.rotation;
    display["brightness"] = _config.display.brightness;
    display["invert"] = _config.display.invertColors;
    
    // Mining
    JsonObject mining = doc.createNestedObject("mining");
    mining["cryptocurrency"] = _config.mining.currentCrypto;
    mining["crypto_name"] = getCryptoName();
    mining["difficulty"] = _config.mining.difficulty;
    mining["auto_switch"] = _config.mining.autoSwitch;
}

bool ConfigManager::importConfig(const JsonDocument& doc) {
    bool changed = false;
    
    // Update configuration from JSON
    if (doc.containsKey("device_name")) {
        strlcpy(_config.deviceName, doc["device_name"], sizeof(_config.deviceName));
        changed = true;
    }
    
    if (doc.containsKey("network")) {
        JsonObject network = doc["network"];
        if (network.containsKey("ssid")) {
            strlcpy(_config.ssid, network["ssid"], sizeof(_config.ssid));
            changed = true;
        }
        if (network.containsKey("password")) {
            strlcpy(_config.password, network["password"], sizeof(_config.password));
            changed = true;
        }
    }
    
    if (doc.containsKey("pool")) {
        JsonObject pool = doc["pool"];
        if (pool.containsKey("url")) {
            strlcpy(_config.pool.url, pool["url"], sizeof(_config.pool.url));
            changed = true;
        }
        if (pool.containsKey("port")) {
            _config.pool.port = pool["port"];
            changed = true;
        }
        if (pool.containsKey("wallet")) {
            strlcpy(_config.pool.wallet, pool["wallet"], sizeof(_config.pool.wallet));
            changed = true;
        }
        if (pool.containsKey("worker")) {
            strlcpy(_config.pool.workerName, pool["worker"], sizeof(_config.pool.workerName));
            changed = true;
        }
    }
    
    if (doc.containsKey("display")) {
        JsonObject display = doc["display"];
        if (display.containsKey("rotation")) {
            _config.display.rotation = display["rotation"];
            changed = true;
        }
        if (display.containsKey("brightness")) {
            _config.display.brightness = display["brightness"];
            changed = true;
        }
        if (display.containsKey("invert")) {
            _config.display.invertColors = display["invert"];
            changed = true;
        }
    }
    
    if (doc.containsKey("mining")) {
        JsonObject mining = doc["mining"];
        if (mining.containsKey("cryptocurrency")) {
            _config.mining.currentCrypto = (Cryptocurrency)(int)mining["cryptocurrency"];
            changed = true;
        }
        if (mining.containsKey("difficulty")) {
            _config.mining.difficulty = mining["difficulty"];
            changed = true;
        }
    }
    
    return changed ? save() : true;
}

void ConfigManager::updateStats(const char* key, uint32_t value) {
    _prefs.putUInt(key, value);
}

uint32_t ConfigManager::getStat(const char* key) {
    return _prefs.getUInt(key, 0);
}

void ConfigManager::clearStats() {
    // Common statistics keys
    const char* stats_keys[] = {
        "total_hashes", "accepted_shares", "rejected_shares",
        "uptime_seconds", "best_difficulty", "current_hashrate"
    };
    
    for (const char* key : stats_keys) {
        _prefs.remove(key);
    }
    
    Serial.println("[CONFIG] Statistics cleared");
}

PocketMiner::NetworkConfig ConfigManager::getNetworkConfig() const {
    PocketMiner::NetworkConfig config;
    config.wifiSSID = _config.ssid;
    config.wifiPassword = _config.password;
    config.poolHost = _config.pool.url;
    config.poolPort = _config.pool.port;
    config.walletAddress = _config.pool.wallet;
    config.useDHCP = !_config.staticIP;
    config.staticIP = IPAddress(_config.ipAddress);
    config.gateway = IPAddress(_config.gateway);
    config.subnet = IPAddress(_config.subnet);
    config.dns1 = IPAddress(_config.dns1);
    config.dns2 = IPAddress(_config.dns2);
    return config;
}

PocketMiner::MiningConfig ConfigManager::getMiningConfig() const {
    PocketMiner::MiningConfig config;
    config.algorithm = getCryptoName();
    config.miningIntensity = _config.mining.coreUsage;
    config.autoDifficulty = true;
    config.fixedDifficulty = (uint32_t)_config.mining.difficulty;
    config.enableStats = _config.mining.enableStats;
    config.workerThreads = 1;
    return config;
}

PocketMiner::DisplayConfig ConfigManager::getDisplayConfig() const {
    PocketMiner::DisplayConfig config;
    config.enabled = true;
    config.brightness = (uint8_t)(_config.display.brightness * 100.0 / 255.0);
    config.rotation = _config.display.rotation;
    config.invertColors = _config.display.invertColors;
    config.screensaverTimeout = _config.display.screenTimeout * 60000; // Convert to ms
    return config;
}

PocketMiner::PowerConfig ConfigManager::getPowerConfig() const {
    PocketMiner::PowerConfig config;
    config.enablePowerSaving = false;
    config.cpuFreqMHz = 240;
    config.enableWatchdog = true;
    config.enableDeepSleep = true;
    return config;
}

PocketMiner::DeviceConfig ConfigManager::getDeviceConfig() const {
    PocketMiner::DeviceConfig config;
    config.deviceType = "auto";
    config.autoDetect = true;
    config.enableTouch = true;
    config.enableLEDs = true;
    config.enableButtons = true;
    return config;
}