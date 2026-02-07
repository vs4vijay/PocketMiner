#pragma once

#include <WiFi.h>
#include <WiFiManager.h>
#include <WebServer.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include "../core/config.h"
#include "../core/task_manager.h"

/**
 * @brief Network connection status
 */
enum class NetworkStatus {
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    HOTSPOT,
    ERROR
};

/**
 * @brief Network event types
 */
enum class NetworkEvent {
    CONNECTED,
    DISCONNECTED,
    IP_ASSIGNED,
    HOTSPOT_STARTED,
    HOTSPOT_STOPPED,
    OTA_START,
    OTA_PROGRESS,
    OTA_END,
    OTA_ERROR
};

/**
 * @brief Network event callback function type
 */
typedef std::function<void(NetworkEvent, const String&)> NetworkEventCallback;

/**
 * @brief Network manager class
 */
class NetworkManager {
public:
    NetworkManager();
    ~NetworkManager();

    /**
     * @brief Initialize network manager
     */
    bool begin();

    /**
     * @brief Update network manager (call in main loop)
     */
    void update();

    /**
     * @brief Connect to WiFi
     * @param ssid WiFi SSID
     * @param password WiFi password
     */
    bool connect(const String& ssid, const String& password);

    /**
     * @brief Start hotspot
     * @param ssid Hotspot SSID
     * @param password Hotspot password (empty for open)
     */
    bool startHotspot(const String& ssid = "", const String& password = "");

    /**
     * @brief Stop hotspot
     */
    void stopHotspot();

    /**
     * @brief Get network status
     */
    NetworkStatus getStatus() const { return _status; }

    /**
     * @brief Get local IP address
     */
    String getLocalIP() const;

    /**
     * @brief Get MAC address
     */
    String getMACAddress() const;

    /**
     * @brief Get WiFi signal strength (RSSI)
     */
    int getRSSI() const;

    /**
     * @brief Check if connected to WiFi
     */
    bool isConnected() const;

    /**
     * @brief Check if hotspot is active
     */
    bool isHotspotActive() const;

    /**
     * @brief Set network event callback
     */
    void setEventCallback(NetworkEventCallback callback);

    /**
     * @brief Get web server instance
     */
    WebServer* getWebServer() { return _server; }

    /**
     * @brief Initialize OTA updates
     */
    bool beginOTA(const String& hostname = "PocketMiner");

    /**
     * @brief Handle OTA update
     */
    void handleOTA();

    /**
     * @brief Get network statistics
     */
    struct NetworkStats {
        NetworkStatus status;
        String ssid;
        String localIP;
        String macAddress;
        int rssi;
        unsigned long uptime;
        unsigned long lastConnectTime;
        int reconnectAttempts;
    };
    
    NetworkStats getStats() const;

private:
    NetworkStatus _status;
    WiFiManager* _wifiManager;
    WebServer* _server;
    NetworkEventCallback _eventCallback;
    String _hostname;
    bool _otaEnabled;
    unsigned long _lastConnectTime;
    int _reconnectAttempts;
    unsigned long _lastReconnectAttempt;
    bool _autoReconnect;
    String _lastSSID;
    String _lastPassword;

    /**
     * @brief Setup web server
     */
    void setupWebServer();

    /**
     * @brief Setup WiFi event handlers
     */
    void setupWiFiEvents();

    /**
     * @brief Handle WiFi events
     */
    void onWiFiEvent(WiFiEvent_t event);

    /**
     * @brief Attempt to reconnect to WiFi
     */
    void attemptReconnect();

    /**
     * @brief Update network status
     */
    void updateStatus();

    /**
     * @brief Trigger network event
     */
    void triggerEvent(NetworkEvent event, const String& data = "");

    /**
     * @brief Web server handlers
     */
    void handleRoot();
    void handleStatus();
    void handleConfig();
    void handleScan();
    void handleReset();
    void handleOTAUpdate();
    void handleOTAPhase();
    void handleNotFound();

    /**
     * @brief Send response with headers
     */
    void sendResponse(int code, const String& type, const String& content);

    /**
     * @brief Send JSON response
     */
    void sendJSON(const String& json);
};