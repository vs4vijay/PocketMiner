/*
 * PocketMiner - Network Manager
 */

#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include "../core/config.h"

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

struct NetworkStats {
    NetworkStatus status;
    String localIP;
    String gatewayIP;
    int32_t rssi;
    uint32_t connectionTime;
    uint32_t bytesReceived;
    uint32_t bytesSent;
    uint32_t reconnects;
};

typedef std::function<void(NetworkEvent, const String&)> NetworkEventCallback;

class NetworkManager {
private:
    bool _initialized;
    NetworkStats _stats;
    NetworkEventCallback _eventCallback;
    PocketMiner::NetworkConfig _config;
    
    void updateStats();
    void checkConnection();

public:
    NetworkManager();
    ~NetworkManager();
    
    bool begin();
    void end();
    bool isInitialized() const { return _initialized; }
    
    bool connect();
    bool disconnect();
    bool isConnected() const;
    
    NetworkStats getStats() const;
    bool setConfig(const PocketMiner::NetworkConfig& config);
    PocketMiner::NetworkConfig getConfig() const { return _config; }
    
    void setEventCallback(NetworkEventCallback callback);
    void update();
    
    bool startAP(const char* ssid, const char* password = nullptr);
    bool stopAP();
    
    String getLocalIP() const;
    String getMacAddress() const;
    int32_t getRSSI() const;
    
    void printStats() const;
};

// Global instance
extern NetworkManager* g_networkManager;

#endif // NETWORK_MANAGER_H