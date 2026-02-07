#include "wifi_manager.h"
#include <ArduinoJson.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <lwip/dns.h>

NetworkManager::NetworkManager() :
    _status(NetworkStatus::DISCONNECTED),
    _wifiManager(nullptr),
    _server(nullptr),
    _hostname("PocketMiner"),
    _otaEnabled(false),
    _lastConnectTime(0),
    _reconnectAttempts(0),
    _lastReconnectAttempt(0),
    _autoReconnect(true) {
}

NetworkManager::~NetworkManager() {
    if (_wifiManager) {
        delete _wifiManager;
    }
    if (_server) {
        delete _server;
    }
}

bool NetworkManager::begin() {
    Serial.println("[Network] Initializing Network Manager...");
    
    // Set hostname
    WiFi.setHostname(_hostname.c_str());
    
    // Setup WiFi events
    setupWiFiEvents();
    
    // Initialize WiFi manager
    _wifiManager = new WiFiManager();
    _wifiManager->setDebugOutput(false);
    _wifiManager->setTimeout(300);
    _wifiManager->setConfigPortalTimeout(300);
    
    // Add custom parameters
    WiFiManagerParameter custom_hostname("hostname", "Hostname", _hostname.c_str(), 32);
    _wifiManager->addParameter(&custom_hostname);
    
    // Initialize web server
    _server = new WebServer(80);
    setupWebServer();
    
    // Try to connect to saved WiFi
    if (_wifiManager->autoConnect("PocketMiner", "pocketminer")) {
        _status = NetworkStatus::CONNECTED;
        _lastConnectTime = millis();
        _lastSSID = WiFi.SSID();
        triggerEvent(NetworkEvent::CONNECTED, WiFi.SSID());
        triggerEvent(NetworkEvent::IP_ASSIGNED, WiFi.localIP().toString());
        Serial.printf("[Network] Connected to WiFi: %s, IP: %s\n", 
                     WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
        
        // Start web server
        _server->begin();
        
        // Initialize OTA
        beginOTA();
    } else {
        Serial.println("[Network] Failed to connect to WiFi");
        _status = NetworkStatus::DISCONNECTED;
    }
    
    return _status == NetworkStatus::CONNECTED;
}

void NetworkManager::update() {
    // Handle web server
    if (_server) {
        _server->handleClient();
    }
    
    // Handle OTA
    handleOTA();
    
    // Update status
    updateStatus();
    
    // Auto reconnect logic
    if (_autoReconnect && _status == NetworkStatus::DISCONNECTED) {
        attemptReconnect();
    }
}

bool NetworkManager::connect(const String& ssid, const String& password) {
    Serial.printf("[Network] Connecting to WiFi: %s\n", ssid.c_str());
    
    _status = NetworkStatus::CONNECTING;
    _lastSSID = ssid;
    _lastPassword = password;
    
    WiFi.begin(ssid.c_str(), password.c_str());
    
    // Wait for connection
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        attempts++;
        Serial.print(".");
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        _status = NetworkStatus::CONNECTED;
        _lastConnectTime = millis();
        _reconnectAttempts = 0;
        triggerEvent(NetworkEvent::CONNECTED, ssid);
        triggerEvent(NetworkEvent::IP_ASSIGNED, WiFi.localIP().toString());
        Serial.printf("\n[Network] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
        
        if (!_server) {
            _server = new WebServer(80);
            setupWebServer();
        }
        _server->begin();
        
        beginOTA();
        return true;
    } else {
        _status = NetworkStatus::DISCONNECTED;
        Serial.println("\n[Network] Failed to connect");
        return false;
    }
}

bool NetworkManager::startHotspot(const String& ssid, const String& password) {
    Serial.println("[Network] Starting hotspot...");
    
    String hotspotSSID = ssid.isEmpty() ? "PocketMiner-" + String(ESP.getChipId(), HEX) : ssid;
    
    bool success;
    if (password.isEmpty()) {
        success = WiFi.softAP(hotspotSSID.c_str());
    } else {
        success = WiFi.softAP(hotspotSSID.c_str(), password.c_str());
    }
    
    if (success) {
        _status = NetworkStatus::HOTSPOT;
        IPAddress ip = WiFi.softAPIP();
        Serial.printf("[Network] Hotspot started: %s, IP: %s\n", hotspotSSID.c_str(), ip.toString().c_str());
        
        if (!_server) {
            _server = new WebServer(80);
            setupWebServer();
        }
        _server->begin();
        
        triggerEvent(NetworkEvent::HOTSPOT_STARTED, hotspotSSID);
        return true;
    } else {
        Serial.println("[Network] Failed to start hotspot");
        return false;
    }
}

void NetworkManager::stopHotspot() {
    if (isHotspotActive()) {
        WiFi.softAPdisconnect(true);
        _status = NetworkStatus::DISCONNECTED;
        Serial.println("[Network] Hotspot stopped");
        triggerEvent(NetworkEvent::HOTSPOT_STOPPED, "");
    }
}

String NetworkManager::getLocalIP() const {
    if (isHotspotActive()) {
        return WiFi.softAPIP().toString();
    } else if (isConnected()) {
        return WiFi.localIP().toString();
    }
    return "0.0.0.0";
}

String NetworkManager::getMACAddress() const {
    return WiFi.macAddress();
}

int NetworkManager::getRSSI() const {
    if (isConnected()) {
        return WiFi.RSSI();
    }
    return -100;
}

bool NetworkManager::isConnected() const {
    return _status == NetworkStatus::CONNECTED && WiFi.status() == WL_CONNECTED;
}

bool NetworkManager::isHotspotActive() const {
    return _status == NetworkStatus::HOTSPOT && WiFi.softAPgetStationNum() > -1;
}

void NetworkManager::setEventCallback(NetworkEventCallback callback) {
    _eventCallback = callback;
}

bool NetworkManager::beginOTA(const String& hostname) {
    if (!isConnected()) {
        return false;
    }
    
    _hostname = hostname;
    ArduinoOTA.setHostname(_hostname.c_str());
    
    // OTA callbacks
    ArduinoOTA.onStart([this]() {
        triggerEvent(NetworkEvent::OTA_START, "");
        Serial.println("[OTA] Update starting");
    });
    
    ArduinoOTA.onProgress([this](unsigned int progress, unsigned int total) {
        int percent = (progress / (total / 100));
        String progressStr = String(percent) + "%";
        triggerEvent(NetworkEvent::OTA_PROGRESS, progressStr);
        Serial.printf("[OTA] Progress: %u%%\r", percent);
    });
    
    ArduinoOTA.onEnd([this]() {
        triggerEvent(NetworkEvent::OTA_END, "");
        Serial.println("\n[OTA] Update complete");
    });
    
    ArduinoOTA.onError([this](ota_error_t error) {
        String errorMsg;
        switch (error) {
            case OTA_AUTH_ERROR: errorMsg = "Auth Failed"; break;
            case OTA_BEGIN_ERROR: errorMsg = "Begin Failed"; break;
            case OTA_CONNECT_ERROR: errorMsg = "Connect Failed"; break;
            case OTA_RECEIVE_ERROR: errorMsg = "Receive Failed"; break;
            case OTA_END_ERROR: errorMsg = "End Failed"; break;
            default: errorMsg = "Unknown Error"; break;
        }
        triggerEvent(NetworkEvent::OTA_ERROR, errorMsg);
        Serial.printf("[OTA] Error: %s\n", errorMsg.c_str());
    });
    
    ArduinoOTA.begin();
    _otaEnabled = true;
    Serial.println("[OTA] Ready");
    return true;
}

void NetworkManager::handleOTA() {
    if (_otaEnabled && isConnected()) {
        ArduinoOTA.handle();
    }
}

NetworkManager::NetworkStats NetworkManager::getStats() const {
    NetworkStats stats;
    stats.status = _status;
    stats.ssid = isHotspotActive() ? "HOTSPOT" : (isConnected() ? WiFi.SSID() : "");
    stats.localIP = getLocalIP();
    stats.macAddress = getMACAddress();
    stats.rssi = getRSSI();
    stats.uptime = millis();
    stats.lastConnectTime = _lastConnectTime;
    stats.reconnectAttempts = _reconnectAttempts;
    return stats;
}

void NetworkManager::setupWebServer() {
    _server->on("/", std::bind(&NetworkManager::handleRoot, this));
    _server->on("/api/status", std::bind(&NetworkManager::handleStatus, this));
    _server->on("/api/config", std::bind(&NetworkManager::handleConfig, this));
    _server->on("/api/scan", std::bind(&NetworkManager::handleScan, this));
    _server->on("/api/reset", std::bind(&NetworkManager::handleReset, this));
    _server->on("/api/ota", HTTP_POST, std::bind(&NetworkManager::handleOTAUpdate, this));
    _server->on("/api/ota", HTTP_PUT, std::bind(&NetworkManager::handleOTAPhase, this));
    _server->onNotFound(std::bind(&NetworkManager::handleNotFound, this));
    
    // Enable CORS
    _server->sendHeader("Access-Control-Allow-Origin", "*");
    _server->sendHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    _server->sendHeader("Access-Control-Allow-Headers", "Content-Type, Authorization");
}

void NetworkManager::setupWiFiEvents() {
    WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t info) {
        onWiFiEvent(event);
    });
}

void NetworkManager::onWiFiEvent(WiFiEvent_t event) {
    switch (event) {
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            Serial.println("[WiFi] Connected to AP");
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            Serial.println("[WiFi] Disconnected from AP");
            _status = NetworkStatus::DISCONNECTED;
            triggerEvent(NetworkEvent::DISCONNECTED, "");
            break;
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            Serial.printf("[WiFi] Got IP: %s\n", WiFi.localIP().toString().c_str());
            triggerEvent(NetworkEvent::IP_ASSIGNED, WiFi.localIP().toString());
            break;
        default:
            break;
    }
}

void NetworkManager::attemptReconnect() {
    unsigned long now = millis();
    
    // Wait 5 seconds between reconnection attempts
    if (now - _lastReconnectAttempt < 5000) {
        return;
    }
    
    _lastReconnectAttempt = now;
    _reconnectAttempts++;
    
    Serial.printf("[Network] Reconnection attempt %d\n", _reconnectAttempts);
    
    if (_reconnectAttempts > 10) {
        // Start hotspot after too many failed attempts
        startHotspot();
        return;
    }
    
    if (!_lastSSID.isEmpty()) {
        WiFi.begin(_lastSSID.c_str(), _lastPassword.c_str());
    }
}

void NetworkManager::updateStatus() {
    if (WiFi.status() == WL_CONNECTED && _status != NetworkStatus::CONNECTED) {
        _status = NetworkStatus::CONNECTED;
        _reconnectAttempts = 0;
        triggerEvent(NetworkEvent::CONNECTED, WiFi.SSID());
    } else if (WiFi.status() != WL_CONNECTED && _status == NetworkStatus::CONNECTED) {
        _status = NetworkStatus::DISCONNECTED;
        triggerEvent(NetworkEvent::DISCONNECTED, "");
    }
}

void NetworkManager::triggerEvent(NetworkEvent event, const String& data) {
    if (_eventCallback) {
        _eventCallback(event, data);
    }
}

void NetworkManager::handleRoot() {
    String html = R"(
<!DOCTYPE html>
<html>
<head>
    <title>PocketMiner Network</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        .status { background: #f0f0f0; padding: 10px; border-radius: 5px; }
        .button { background: #007bff; color: white; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer; }
        .button:hover { background: #0056b3; }
    </style>
</head>
<body>
    <h1>PocketMiner Network</h1>
    <div class="status">
        <h3>Network Status</h3>
        <p>Status: <span id="status">--</span></p>
        <p>IP: <span id="ip">--</span></p>
        <p>SSID: <span id="ssid">--</span></p>
        <p>RSSI: <span id="rssi">--</span></p>
    </div>
    <div>
        <button class="button" onclick="location.href='/api/scan'">Scan Networks</button>
        <button class="button" onclick="location.href='/api/reset'">Reset WiFi</button>
    </div>
    <script>
        fetch('/api/status')
            .then(response => response.json())
            .then(data => {
                document.getElementById('status').textContent = data.status;
                document.getElementById('ip').textContent = data.localIP;
                document.getElementById('ssid').textContent = data.ssid;
                document.getElementById('rssi').textContent = data.rssi + ' dBm';
            });
    </script>
</body>
</html>
)";
    sendResponse(200, "text/html", html);
}

void NetworkManager::handleStatus() {
    NetworkStats stats = getStats();
    
    String json;
    DynamicJsonDocument doc(1024);
    
    doc["status"] = (int)stats.status;
    doc["localIP"] = stats.localIP;
    doc["macAddress"] = stats.macAddress;
    doc["rssi"] = stats.rssi;
    doc["uptime"] = stats.uptime;
    doc["reconnectAttempts"] = stats.reconnectAttempts;
    
    if (isHotspotActive()) {
        doc["ssid"] = "HOTSPOT";
    } else if (isConnected()) {
        doc["ssid"] = WiFi.SSID();
    } else {
        doc["ssid"] = "";
    }
    
    serializeJson(doc, json);
    sendJSON(json);
}

void NetworkManager::handleConfig() {
    // Handle WiFi configuration
    if (_server->method() == HTTP_POST) {
        String ssid = _server->arg("ssid");
        String password = _server->arg("password");
        
        if (!ssid.isEmpty()) {
            if (connect(ssid, password)) {
                sendResponse(200, "application/json", "{\"success\": true}");
            } else {
                sendResponse(400, "application/json", "{\"success\": false, \"error\": \"Connection failed\"}");
            }
        } else {
            sendResponse(400, "application/json", "{\"success\": false, \"error\": \"Missing SSID\"}");
        }
    } else {
        sendResponse(405, "application/json", "{\"error\": \"Method not allowed\"}");
    }
}

void NetworkManager::handleScan() {
    String json;
    DynamicJsonDocument doc(2048);
    
    int n = WiFi.scanNetworks();
    JsonArray networks = doc.createNestedArray("networks");
    
    for (int i = 0; i < n; i++) {
        JsonObject network = networks.createNestedObject();
        network["ssid"] = WiFi.SSID(i);
        network["rssi"] = WiFi.RSSI(i);
        network["encryption"] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? "open" : "encrypted";
    }
    
    serializeJson(doc, json);
    sendJSON(json);
}

void NetworkManager::handleReset() {
    WiFi.disconnect(true);
    _wifiManager->resetSettings();
    sendResponse(200, "application/json", "{\"success\": true}");
    delay(1000);
    ESP.restart();
}

void NetworkManager::handleOTAUpdate() {
    // Handle OTA update request
    sendResponse(200, "application/json", "{\"message\": \"OTA endpoint ready\"}");
}

void NetworkManager::handleOTAPhase() {
    // Handle actual OTA upload
    HTTPUpload& upload = _server->upload();
    if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("[OTA] Update started: %s\n", upload.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
            Serial.printf("[OTA] Update successful: %u bytes\n", upload.totalSize);
            sendResponse(200, "application/json", "{\"success\": true, \"message\": \"Update successful\"}");
            delay(1000);
            ESP.restart();
        } else {
            Update.printError(Serial);
            sendResponse(500, "application/json", "{\"success\": false, \"error\": \"Update failed\"}");
        }
    }
}

void NetworkManager::handleNotFound() {
    sendResponse(404, "application/json", "{\"error\": \"Not found\"}");
}

void NetworkManager::sendResponse(int code, const String& type, const String& content) {
    _server->sendHeader("Access-Control-Allow-Origin", "*");
    _server->send(code, type, content);
}

void NetworkManager::sendJSON(const String& json) {
    sendResponse(200, "application/json", json);
}