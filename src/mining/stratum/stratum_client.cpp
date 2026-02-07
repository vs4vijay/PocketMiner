#include "stratum_client.h"
#include <WiFi.h>
#include <esp_system.h>
#include <esp_timer.h>

StratumClient::StratumClient() :
    _poolPort(0),
    _client(nullptr),
    _connected(false),
    _useSSL(false),
    _subscribed(false),
    _authorized(false),
    _extranonce2Size(4),
    _currentDifficulty(1),
    _lastPingTime(0),
    _lastReceiveTime(0),
    _messageId(1),
    _autoReconnect(true),
    _maxReconnectAttempts(10),
    _reconnectAttempts(0),
    _reconnectDelay(5000),
    _lastReconnectAttempt(0) {
}

StratumClient::~StratumClient() {
    disconnect();
    if (_client) {
        delete _client;
    }
}

bool StratumClient::begin(const std::string& host, int port, const std::string& wallet, const std::string& agent) {
    _poolHost = host;
    _poolPort = port;
    _walletAddress = wallet;
    _agent = agent;
    
    // Determine if SSL is needed
    _useSSL = (port == 443 || port == 3333);
    
    // Initialize client
    if (_client) {
        delete _client;
    }
    _client = new WiFiClientSecure();
    
    if (_useSSL) {
        // For SSL connections, we might want to skip certificate verification for mining pools
        _client->setInsecure();
    }
    
    // Initialize stats
    _stats.poolHost = _poolHost;
    _stats.poolPort = _poolPort;
    _stats.walletAddress = _walletAddress;
    _stats.currentDifficulty = _currentDifficulty;
    
    Serial.printf("[Stratum] Initialized for %s:%d, wallet: %s\n", 
                  _poolHost.c_str(), _poolPort, _walletAddress.c_str());
    
    return true;
}

void StratumClient::update() {
    if (!_client) {
        return;
    }
    
    // Check connection health
    checkConnectionHealth();
    
    // Handle received data
    if (_connected && _client->available()) {
        std::string message;
        while (_client->available()) {
            char c = _client->read();
            if (c == '\n') {
                if (!message.empty()) {
                    parseMessage(message);
                    message.clear();
                }
            } else if (c != '\r') {
                message += c;
            }
        }
    }
    
    // Send periodic ping
    if (_connected && (millis() - _lastPingTime) > 30000) {
        sendPing();
    }
    
    // Update statistics
    updateStats();
    
    // Handle reconnection
    if (!_connected && _autoReconnect) {
        attemptReconnect();
    }
}

bool StratumClient::connect() {
    Serial.printf("[Stratum] Connecting to %s:%d...\n", _poolHost.c_str(), _poolPort);
    
    if (!_client) {
        Serial.println("[Stratum] Client not initialized");
        return false;
    }
    
    // Connect to pool
    if (!_client->connect(_poolHost.c_str(), _poolPort)) {
        Serial.println("[Stratum] Connection failed");
        _connected = false;
        return false;
    }
    
    _connected = true;
    _lastReceiveTime = millis();
    triggerEvent(StratumEvent::CONNECTED, "Connected to pool");
    
    Serial.println("[Stratum] Connected successfully");
    
    // Subscribe to mining notifications
    if (!subscribe()) {
        Serial.println("[Stratum] Subscription failed");
        disconnect();
        return false;
    }
    
    // Authorize with wallet address
    if (!authorize()) {
        Serial.println("[Stratum] Authorization failed");
        disconnect();
        return false;
    }
    
    _reconnectAttempts = 0;
    _stats.reconnectCount = 0;
    
    return true;
}

void StratumClient::disconnect() {
    if (_client && _connected) {
        _client->stop();
    }
    
    _connected = false;
    _subscribed = false;
    _authorized = false;
    triggerEvent(StratumEvent::DISCONNECTED, "Disconnected from pool");
    
    Serial.println("[Stratum] Disconnected");
}

MiningJob StratumClient::getCurrentJob() const {
    return _currentJob;
}

bool StratumClient::submitShare(const std::string& jobId, const std::string& extranonce2, 
                               const std::string& ntime, const std::string& nonce) {
    if (!isReady()) {
        return false;
    }
    
    String message = "{\"id\": " + String(_messageId++) + ", \"method\": \"mining.submit\", \"params\": [\"" +
                   String(_walletAddress.c_str()) + "\", \"" + String(jobId.c_str()) + "\", \"" +
                   String(extranonce2.c_str()) + "\", \"" + String(ntime.c_str()) + "\", \"" +
                   String(nonce.c_str()) + "\"]}";
    
    return sendMessage(message.c_str());
}

bool StratumClient::submitShare(const ShareResult& share) {
    if (!isReady()) {
        return false;
    }
    
    String message = "{\"id\": " + String(_messageId++) + ", \"method\": \"mining.submit\", \"params\": [\"" +
                   String(_walletAddress.c_str()) + "\", \"" + String(_currentJob.jobId.c_str()) + 
                   "\", \"extranonce2\", \"ntime\", \"nonce\"]}";
    
    return sendMessage(message.c_str());
}

void StratumClient::setEventCallback(StratumEventCallback callback) {
    _eventCallback = callback;
}

StratumStats StratumClient::getStats() const {
    return _stats;
}

void StratumClient::setDifficulty(uint32_t difficulty) {
    _currentDifficulty = difficulty;
    _stats.currentDifficulty = difficulty;
    Serial.printf("[Stratum] Difficulty set to: %u\n", difficulty);
}

void StratumClient::requestNewJob() {
    if (!isReady()) {
        return;
    }
    
    String message = "{\"id\": " + String(_messageId++) + ", \"method\": \"mining.get_transactions\", \"params\": []}";
    sendMessage(message.c_str());
}

void StratumClient::setReconnectSettings(bool autoReconnect, int maxAttempts, unsigned long retryDelay) {
    _autoReconnect = autoReconnect;
    _maxReconnectAttempts = maxAttempts;
    _reconnectDelay = retryDelay;
}

bool StratumClient::sendMessage(const std::string& message) {
    if (!_connected || !_client) {
        return false;
    }
    
    Serial.printf("[Stratum] TX: %s\n", message.c_str());
    
    String msg = String(message.c_str()) + "\n";
    return _client->print(msg) > 0;
}

bool StratumClient::receiveMessage(std::string& message) {
    if (!_connected || !_client || !_client->available()) {
        return false;
    }
    
    message.clear();
    while (_client->available()) {
        char c = _client->read();
        if (c == '\n') {
            break;
        } else if (c != '\r') {
            message += c;
        }
    }
    
    return !message.empty();
}

void StratumClient::parseMessage(const std::string& message) {
    Serial.printf("[Stratum] RX: %s\n", message.c_str());
    
    DynamicJsonDocument doc(1024);
    DeserializationError error = deserializeJson(doc, message);
    
    if (error) {
        Serial.printf("[Stratum] JSON parse error: %s\n", error.c_str());
        return;
    }
    
    _lastReceiveTime = millis();
    
    // Handle method calls (notifications)
    if (doc.containsKey("method")) {
        String method = doc["method"];
        
        if (method == "mining.notify") {
            handleMiningNotify(doc);
        } else if (method == "mining.set_difficulty") {
            handleMiningSetDifficulty(doc);
        } else if (method == "mining.set_extranonce") {
            handleMiningSetExtranonce(doc);
        }
    }
    
    // Handle responses
    if (doc.containsKey("id") && doc.containsKey("result")) {
        int id = doc["id"];
        bool result = doc["result"];
        
        if (id == 1) { // Subscribe response
            _subscribed = result;
            if (result) {
                _stats.subscriptionStatus = SubscriptionStatus::SUBSCRIBED;
                triggerEvent(StratumEvent::SUBSCRIBED, "Subscribed to mining notifications");
            } else {
                _stats.subscriptionStatus = SubscriptionStatus::ERROR;
            }
        } else if (id == 2) { // Authorize response
            _authorized = result;
            if (result) {
                _stats.authStatus = AuthStatus::AUTHORIZED;
                triggerEvent(StratumEvent::AUTHORIZED, "Authorized successfully");
            } else {
                _stats.authStatus = AuthStatus::ERROR;
            }
        } else { // Submit share response
            handleMiningSubmitResponse(doc);
        }
    }
}

void StratumClient::handleMiningNotify(const JsonDocument& doc) {
    JsonArray params = doc["params"];
    
    MiningJob job;
    job.jobId = params[0].as<String>().c_str();
    job.prevHash = params[1].as<String>().c_str();
    job.coinbase1 = params[2].as<String>().c_str();
    job.coinbase2 = params[3].as<String>().c_str();
    
    // Parse merkle branches
    JsonArray branches = params[4];
    job.merkleBranches.clear();
    for (size_t i = 0; i < branches.size(); i++) {
        job.merkleBranches.push_back(branches[i].as<String>().c_str());
    }
    
    job.version = params[5].as<String>().c_str();
    job.nbits = params[6].as<String>().c_str();
    job.ntime = params[7].as<String>().c_str();
    job.cleanJobs = params[8];
    job.timestamp = millis();
    
    _currentJob = job;
    _stats.lastJobTime = job.timestamp;
    
    triggerEvent(StratumEvent::NEW_JOB, job.jobId);
    Serial.printf("[Stratum] New job: %s, clean: %s\n", job.jobId.c_str(), job.cleanJobs ? "yes" : "no");
}

void StratumClient::handleMiningSetDifficulty(const JsonDocument& doc) {
    JsonArray params = doc["params"];
    uint32_t difficulty = params[0];
    
    setDifficulty(difficulty);
    triggerEvent(StratumEvent::DIFFICULTY_CHANGED, String(difficulty).c_str());
}

void StratumClient::handleMiningSetExtranonce(const JsonDocument& doc) {
    JsonArray params = doc["params"];
    _extranonce1 = params[0].as<String>().c_str();
    _extranonce2Size = params[1];
    
    Serial.printf("[Stratum] Extranonce: %s, size: %u\n", _extranonce1.c_str(), _extranonce2Size);
}

void StratumClient::handleMiningSubmitResponse(const JsonDocument& doc) {
    bool result = doc["result"];
    
    _stats.totalShares++;
    if (result) {
        _stats.acceptedShares++;
        triggerEvent(StratumEvent::SHARE_ACCEPTED, "Share accepted");
    } else {
        _stats.rejectedShares++;
        triggerEvent(StratumEvent::SHARE_REJECTED, "Share rejected");
    }
    
    _stats.lastShareTime = millis();
}

bool StratumClient::subscribe() {
    String message = "{\"id\": 1, \"method\": \"mining.subscribe\", \"params\": [\"" + 
                   String(_agent.c_str()) + "\", null, null, \"PocketMiner\"]}";
    
    return sendMessage(message.c_str());
}

bool StratumClient::authorize() {
    String message = "{\"id\": 2, \"method\": \"mining.authorize\", \"params\": [\"" +
                   String(_walletAddress.c_str()) + "\", \"\"]}";
    
    return sendMessage(message.c_str());
}

void StratumClient::sendPing() {
    if (_connected) {
        String message = "{\"id\": " + String(_messageId++) + ", \"method\": \"mining.ping\", \"params\": []}";
        sendMessage(message.c_str());
        _lastPingTime = millis();
    }
}

void StratumClient::checkConnectionHealth() {
    unsigned long now = millis();
    
    // Check if connection is dead
    if (_connected && (now - _lastReceiveTime) > 60000) {
        Serial.println("[Stratum] Connection timeout, reconnecting...");
        disconnect();
        return;
    }
    
    // Check if client is still connected
    if (_connected && (!_client || !_client->connected())) {
        Serial.println("[Stratum] Connection lost");
        _connected = false;
    }
}

void StratumClient::attemptReconnect() {
    unsigned long now = millis();
    
    if (now - _lastReconnectAttempt < _reconnectDelay) {
        return;
    }
    
    if (_reconnectAttempts >= _maxReconnectAttempts) {
        Serial.println("[Stratum] Max reconnection attempts reached");
        _autoReconnect = false;
        return;
    }
    
    _lastReconnectAttempt = now;
    _reconnectAttempts++;
    _stats.reconnectCount++;
    
    Serial.printf("[Stratum] Reconnection attempt %d/%d\n", _reconnectAttempts, _maxReconnectAttempts);
    
    connect();
}

void StratumClient::updateStats() {
    _stats.uptime = millis();
    
    // Calculate hashrate (simplified - would need actual hash count from miner)
    if (_stats.lastShareTime > 0) {
        unsigned long timeSinceLastShare = millis() - _stats.lastShareTime;
        if (timeSinceLastShare > 0) {
            _stats.hashrate = (double)_stats.acceptedShares * 4294967296.0 / timeSinceLastShare;
        }
    }
}

void StratumClient::triggerEvent(StratumEvent event, const std::string& data) {
    if (_eventCallback) {
        _eventCallback(event, data);
    }
}

std::string StratumClient::generateMessageId() {
    return String(_messageId++).c_str();
}

bool StratumClient::validateJob(const MiningJob& job) {
    // Basic validation
    if (job.jobId.empty() || job.prevHash.empty() || 
        job.coinbase1.empty() || job.coinbase2.empty() ||
        job.version.empty() || job.nbits.empty() || job.ntime.empty()) {
        return false;
    }
    
    // Check hex strings length
    if (job.prevHash.length() != 64 || job.version.length() != 8 || 
        job.nbits.length() != 8 || job.ntime.length() != 8) {
        return false;
    }
    
    return true;
}

std::vector<uint8_t> StratumClient::hexToBytes(const std::string& hex) {
    std::vector<uint8_t> bytes;
    
    for (size_t i = 0; i < hex.length(); i += 2) {
        if (i + 1 < hex.length()) {
            String byteStr = hex.substr(i, 2).c_str();
            bytes.push_back((uint8_t)strtol(byteStr.c_str(), nullptr, 16));
        }
    }
    
    return bytes;
}

std::string StratumClient::bytesToHex(const std::vector<uint8_t>& bytes) {
    String hex = "";
    
    for (uint8_t byte : bytes) {
        hex += String(byte, HEX);
        if (byte < 16) {
            hex = "0" + hex;
        }
    }
    
    return hex.c_str();
}

std::string StratumClient::reverseBytes(const std::string& input) {
    std::string reversed = input;
    
    for (size_t i = 0; i < input.length(); i += 2) {
        if (i + 1 < input.length()) {
            size_t j = input.length() - i - 2;
            reversed[i] = input[j];
            reversed[i + 1] = input[j + 1];
        }
    }
    
    return reversed;
}