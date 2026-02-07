/*
 * PocketMiner - Network Manager Implementation
 */

#include "network_manager.h"
#include <cstring>

// Global instance
NetworkManager* g_networkManager = nullptr;

NetworkManager::NetworkManager() : _initialized(false) {
    memset(&_stats, 0, sizeof(_stats));
}

NetworkManager::~NetworkManager() {
    end();
}

bool NetworkManager::begin() {
    Serial.println("[NETWORK] Network manager initializing...");
    
    WiFi.mode(WIFI_STA);
    
    _initialized = true;
    Serial.println("[NETWORK] Network manager initialized");
    return true;
}

void NetworkManager::end() {
    if (!_initialized) {
        return;
    }
    
    WiFi.disconnect(true);
    _initialized = false;
    Serial.println("[NETWORK] Network manager stopped");
}

bool NetworkManager::connect() {
    if (!_initialized) {
        return false;
    }
    
    if (_config.wifiSSID.isEmpty()) {
        Serial.println("[NETWORK] No WiFi credentials configured");
        return false;
    }
    
    Serial.printf("[NETWORK] Connecting to WiFi: %s\\n", _config.wifiSSID.c_str());
    
    WiFi.begin(_config.wifiSSID.c_str(), _config.wifiPassword.c_str());
    
    _stats.status = NetworkStatus::CONNECTING;
    
    return true;
}

bool NetworkManager::disconnect() {
    WiFi.disconnect(true);
    _stats.status = NetworkStatus::DISCONNECTED;
    
    if (_eventCallback) {
        _eventCallback(NetworkEvent::DISCONNECTED, "");
    }
    
    return true;
}

bool NetworkManager::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

NetworkStats NetworkManager::getStats() const {
    return _stats;
}

bool NetworkManager::setConfig(const PocketMiner::NetworkConfig& config) {
    _config = config;
    return true;
}

void NetworkManager::setEventCallback(NetworkEventCallback callback) {
    _eventCallback = callback;
}

void NetworkManager::update() {
    if (!_initialized) {
        return;
    }
    
    updateStats();
    checkConnection();
}

void NetworkManager::updateStats() {
    _stats.localIP = WiFi.localIP().toString();
    _stats.gatewayIP = WiFi.gatewayIP().toString();
    _stats.rssi = WiFi.RSSI();
    _stats.status = isConnected() ? NetworkStatus::CONNECTED : NetworkStatus::DISCONNECTED;
}

void NetworkManager::checkConnection() {
    static NetworkStatus lastStatus = NetworkStatus::DISCONNECTED;
    
    if (_stats.status != lastStatus) {
        if (_stats.status == NetworkStatus::CONNECTED) {
            _stats.connectionTime = millis();
            if (_eventCallback) {
                _eventCallback(NetworkEvent::CONNECTED, _config.wifiSSID);
                _eventCallback(NetworkEvent::IP_ASSIGNED, _stats.localIP);
            }
            Serial.printf("[NETWORK] Connected to WiFi: %s\\n", _config.wifiSSID.c_str());
            Serial.printf("[NETWORK] IP Address: %s\\n", _stats.localIP.c_str());
        }
        
        lastStatus = _stats.status;
    }
}

bool NetworkManager::startAP(const char* ssid, const char* password) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssid, password);
    Serial.printf("[NETWORK] AP started: %s\\n", ssid);
    return true;
}

bool NetworkManager::stopAP() {
    WiFi.softAPdisconnect(true);
    Serial.println("[NETWORK] AP stopped");
    return true;
}

String NetworkManager::getLocalIP() const {
    return WiFi.localIP().toString();
}

String NetworkManager::getMacAddress() const {
    return WiFi.macAddress();
}

int32_t NetworkManager::getRSSI() const {
    return WiFi.RSSI();
}

void NetworkManager::printStats() const {
    Serial.println("\\n=== Network Statistics ===");
    Serial.printf("Status: %s\\n", _stats.status == NetworkStatus::CONNECTED ? "Connected" : "Disconnected");
    Serial.printf("SSID: %s\\n", _config.wifiSSID.c_str());
    Serial.printf("Local IP: %s\\n", _stats.localIP.c_str());
    Serial.printf("Gateway: %s\\n", _stats.gatewayIP.c_str());
    Serial.printf("RSSI: %d dBm\\n", _stats.rssi);
    Serial.printf("Connection Time: %u ms\\n", _stats.connectionTime);
    Serial.println("=========================\\n");
}