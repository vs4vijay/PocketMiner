#pragma once

#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <vector>
#include "../core/config.h"
#include "../core/task_manager.h"

/**
 * @brief Stratum mining subscription status
 */
enum class SubscriptionStatus {
    NONE,
    SUBSCRIBING,
    SUBSCRIBED,
    ERROR
};

/**
 * @brief Stratum authorization status
 */
enum class AuthStatus {
    NONE,
    AUTHORIZING,
    AUTHORIZED,
    ERROR
};

/**
 * @brief Mining job structure
 */
struct MiningJob {
    std::string jobId;
    std::string prevHash;
    std::string coinbase1;
    std::string coinbase2;
    std::vector<std::string> merkleBranches;
    std::string version;
    std::string nbits;
    std::string ntime;
    bool cleanJobs;
    uint32_t difficulty;
    uint32_t target;
    uint64_t jobIdNum;
    uint64_t extranonce1;
    uint32_t extranonce2Size;
    uint64_t timestamp;
    
    MiningJob() : cleanJobs(true), difficulty(1), target(0), jobIdNum(0), 
                 extranonce1(0), extranonce2Size(4), timestamp(0) {}
};

/**
 * @brief Share submission result
 */
struct ShareResult {
    bool accepted;
    bool stale;
    bool lowDifficulty;
    bool duplicate;
    std::string reason;
    uint64_t difficulty;
    uint64_t nonce;
    uint32_t timestamp;
    
    ShareResult() : accepted(false), stale(false), lowDifficulty(false), 
                    duplicate(false), difficulty(0), nonce(0), timestamp(0) {}
};

/**
 * @brief Stratum statistics
 */
struct StratumStats {
    std::string poolHost;
    int poolPort;
    std::string walletAddress;
    SubscriptionStatus subscriptionStatus;
    AuthStatus authStatus;
    uint64_t totalShares;
    uint64_t acceptedShares;
    uint64_t rejectedShares;
    uint64_t staleShares;
    uint64_t currentDifficulty;
    double hashrate;
    uint64_t uptime;
    uint64_t lastShareTime;
    uint64_t lastJobTime;
    int reconnectCount;
    
    StratumStats() : poolPort(0), subscriptionStatus(SubscriptionStatus::NONE),
                    authStatus(AuthStatus::NONE), totalShares(0), acceptedShares(0),
                    rejectedShares(0), staleShares(0), currentDifficulty(0),
                    hashrate(0.0), uptime(0), lastShareTime(0), lastJobTime(0),
                    reconnectCount(0) {}
};

/**
 * @brief Stratum event types
 */
enum class StratumEvent {
    CONNECTED,
    DISCONNECTED,
    SUBSCRIBED,
    AUTHORIZED,
    NEW_JOB,
    SHARE_ACCEPTED,
    SHARE_REJECTED,
    ERROR,
    DIFFICULTY_CHANGED
};

/**
 * @brief Stratum event callback function type
 */
typedef std::function<void(StratumEvent, const std::string&)> StratumEventCallback;

/**
 * @brief Stratum client class for Bitcoin mining
 */
class StratumClient {
public:
    StratumClient();
    ~StratumClient();

    /**
     * @brief Initialize stratum client
     */
    bool begin(const std::string& host, int port, const std::string& wallet, const std::string& agent = "PocketMiner/1.0");

    /**
     * @brief Update stratum client (call in main loop)
     */
    void update();

    /**
     * @brief Connect to mining pool
     */
    bool connect();

    /**
     * @brief Disconnect from mining pool
     */
    void disconnect();

    /**
     * @brief Check if connected to pool
     */
    bool isConnected() const { return _connected; }

    /**
     * @brief Check if authorized and subscribed
     */
    bool isReady() const { return _connected && _authorized && _subscribed; }

    /**
     * @brief Get current mining job
     */
    MiningJob getCurrentJob() const;

    /**
     * @brief Submit share to pool
     */
    bool submitShare(const std::string& jobId, const std::string& extranonce2, 
                    const std::string& ntime, const std::string& nonce);

    /**
     * @brief Submit share with full job details
     */
    bool submitShare(const ShareResult& share);

    /**
     * @brief Set stratum event callback
     */
    void setEventCallback(StratumEventCallback callback);

    /**
     * @brief Get stratum statistics
     */
    StratumStats getStats() const;

    /**
     * @brief Get connection pool info
     */
    std::string getPoolHost() const { return _poolHost; }
    int getPoolPort() const { return _poolPort; }
    std::string getWalletAddress() const { return _walletAddress; }

    /**
     * @brief Set target difficulty
     */
    void setDifficulty(uint32_t difficulty);

    /**
     * @brief Get current difficulty
     */
    uint32_t getCurrentDifficulty() const { return _currentDifficulty; }

    /**
     * @brief Request new job
     */
    void requestNewJob();

    /**
     * @brief Configure reconnection settings
     */
    void setReconnectSettings(bool autoReconnect, int maxAttempts, unsigned long retryDelay);

private:
    // Connection
    std::string _poolHost;
    int _poolPort;
    std::string _walletAddress;
    std::string _agent;
    WiFiClientSecure* _client;
    bool _connected;
    bool _useSSL;

    // Subscription and authorization
    bool _subscribed;
    bool _authorized;
    std::string _sessionId;
    std::string _extranonce1;
    std::string _extranonce2;
    uint32_t _extranonce2Size;

    // Mining
    MiningJob _currentJob;
    uint32_t _currentDifficulty;
    std::vector<MiningJob> _jobQueue;

    // Statistics
    StratumStats _stats;
    unsigned long _lastPingTime;
    unsigned long _lastReceiveTime;
    int _messageId;

    // Reconnection
    bool _autoReconnect;
    int _maxReconnectAttempts;
    int _reconnectAttempts;
    unsigned long _reconnectDelay;
    unsigned long _lastReconnectAttempt;

    // Callbacks
    StratumEventCallback _eventCallback;

    /**
     * @brief Send message to pool
     */
    bool sendMessage(const std::string& message);

    /**
     * @brief Receive message from pool
     */
    bool receiveMessage(std::string& message);

    /**
     * @brief Parse received message
     */
    void parseMessage(const std::string& message);

    /**
     * @brief Handle mining.notify message
     */
    void handleMiningNotify(const JsonDocument& doc);

    /**
     * @brief Handle mining.set_difficulty message
     */
    void handleMiningSetDifficulty(const JsonDocument& doc);

    /**
     * @brief Handle mining.set_extranonce message
     */
    void handleMiningSetExtranonce(const JsonDocument& doc);

    /**
     * @brief Handle mining.submit response
     */
    void handleMiningSubmitResponse(const JsonDocument& doc);

    /**
     * @brief Subscribe to mining notifications
     */
    bool subscribe();

    /**
     * @brief Authorize with mining pool
     */
    bool authorize();

    /**
     * @brief Send ping message
     */
    void sendPing();

    /**
     * @brief Check connection health
     */
    void checkConnectionHealth();

    /**
     * @brief Attempt to reconnect
     */
    void attemptReconnect();

    /**
     * @brief Update statistics
     */
    void updateStats();

    /**
     * @brief Trigger stratum event
     */
    void triggerEvent(StratumEvent event, const std::string& data = "");

    /**
     * @brief Generate unique message ID
     */
    std::string generateMessageId();

    /**
     * @brief Validate job data
     */
    bool validateJob(const MiningJob& job);

    /**
     * @brief Convert hex string to bytes
     */
    std::vector<uint8_t> hexToBytes(const std::string& hex);

    /**
     * @brief Convert bytes to hex string
     */
    std::string bytesToHex(const std::vector<uint8_t>& bytes);

    /**
     * @brief Reverse byte order for little-endian
     */
    std::string reverseBytes(const std::string& input);
};