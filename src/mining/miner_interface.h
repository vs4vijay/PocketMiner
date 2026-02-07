/*
 * PocketMiner - Mining Interface
 * Abstract mining interface for multiple cryptocurrencies
 * 
 * Features:
 * - Algorithm-agnostic mining interface
 * - Runtime cryptocurrency switching
 * - Performance monitoring
 * - Share validation and submission
 */

#ifndef MINING_INTERFACE_H
#define MINING_INTERFACE_H

#include <Arduino.h>
#include <stdint.h>

// Mining algorithms
typedef enum {
    ALGO_SHA256 = 0,      // Bitcoin, Bitcoin Cash, etc.
    ALGO_SCRYPT = 1,      // Litecoin, Dogecoin, etc.
    ALGO_ETHASH = 2,      // Ethereum, Ethereum Classic, etc.
    ALGO_KAWPOW = 3,      // Ravencoin, etc.
    ALGO_RANDOMX = 4,     // Monero, etc.
    ALGO_COUNT
} MiningAlgorithm;

// Alternative algorithm type enum for backward compatibility
typedef enum {
    SHA256 = 0,
    SCRYPT = 1,
    ETHASH = 2,
    KAWPOW = 3,
    RANDOMX = 4
} AlgorithmType;

// Mining states
typedef enum {
    MINING_STOPPED = 0,
    MINING_STARTING = 1,
    MINING_RUNNING = 2,
    MINING_PAUSED = 3,
    MINING_ERROR = 4
} MiningState;

// Share types
typedef enum {
    SHARE_VALID = 0,
    SHARE_INVALID = 1,
    SHARE_DUPLICATE = 2,
    SHARE_STALE = 3,
    SHARE_BLOCK = 4    // Found a block!
} ShareType;

// Mining job structure (algorithm-agnostic)
struct MiningJob {
    char jobId[64];
    uint8_t data[128];        // Job data (varies by algorithm)
    size_t dataLength;
    uint32_t target;          // Difficulty target
    uint32_t ntime;           // Timestamp
    bool cleanJobs;           // Clean previous jobs
    MiningAlgorithm algorithm; // Target algorithm
    uint64_t extraNonce;       // Extra nonce for pool
    void* algorithmData;      // Algorithm-specific data
};

// Mining share structure
struct MiningShare {
    MiningJob* job;          // Reference to original job
    uint32_t nonce;          // Found nonce
    uint8_t hash[32];       // Resulting hash
    uint32_t difficulty;     // Share difficulty
    ShareType type;         // Share validity
    uint64_t timestamp;      // When share was found
};

// Mining statistics
struct MiningStats {
    // Basic stats
    MiningState state;
    MiningAlgorithm currentAlgorithm;
    uint64_t totalHashes;
    uint64_t validShares;
    uint64_t invalidShares;
    uint64_t staleShares;
    uint64_t blockShares;     // Blocks found!
    
    // Performance
    float currentHashRate;    // KH/s
    float averageHashRate;    // KH/s (1 minute average)
    float bestHashRate;       // Best KH/s seen
    uint64_t bestDifficulty;  // Best share difficulty
    
    // Timing
    uint64_t startTime;       // When mining started
    uint64_t runTime;        // Total run time in seconds
    uint64_t sharesPerSecond;
    
    // System
    uint32_t cpuUsage;
    float temperature;
    uint32_t coreUsage;
    
    MiningStats() {
        memset(this, 0, sizeof(MiningStats));
        state = MINING_STOPPED;
        currentAlgorithm = ALGO_SHA256;
    }
};

// Mining callback types
typedef void (*MiningStateCallback)(MiningState oldState, MiningState newState);
typedef void (*ShareCallback)(const MiningShare& share);
typedef void (*HashRateCallback)(float hashRate);
typedef void (*ErrorCallback)(const char* error);

// Forward declarations
struct MiningConfig;

// Base mining implementation class
class MiningImplementation {
public:
    virtual ~MiningImplementation() = default;
    
    // Basic mining operations
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual bool startMining(const MiningJob& job) = 0;
    virtual void stopMining() = 0;
    virtual bool isMining() const = 0;
    
    // Statistics and configuration
    virtual MiningStats getStats() const = 0;
    virtual void setConfig(const MiningConfig& config) = 0;
    virtual bool processHash(const uint8_t* header, uint64_t nonce, uint8_t* hash) = 0;
    virtual double getHashRate() const = 0;
    virtual const char* getAlgorithmName() const = 0;
    virtual AlgorithmType getAlgorithmType() const = 0;
};

// Abstract mining interface
class MiningInterface {
public:
    virtual ~MiningInterface() = default;
    
    // Algorithm information
    virtual MiningAlgorithm getAlgorithm() const = 0;
    virtual const char* getAlgorithmName() const = 0;
    virtual const char* getCurrencyName() const = 0;
    virtual const char* getCurrencySymbol() const = 0;
    virtual bool supportsDifficulty() const = 0;
    virtual bool supportsMidstate() const = 0;
    
    // Mining control
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual bool startMining(const MiningJob& job) = 0;
    virtual void stopMining() = 0;
    virtual void pauseMining() = 0;
    virtual void resumeMining() = 0;
    
    // Job management
    virtual bool setJob(const MiningJob& job) = 0;
    virtual const MiningJob* getCurrentJob() const = 0;
    virtual void clearJobs() = 0;
    
    // Configuration
    virtual bool setDifficulty(uint32_t difficulty) = 0;
    virtual bool setCoreUsage(uint8_t percentage) = 0;
    virtual bool setThreadCount(uint8_t threads) = 0;
    virtual bool setOptimizationLevel(uint8_t level) = 0;  // 0=conservative, 5=maximum
    
    // Monitoring
    virtual MiningStats getStatistics() const = 0;
    virtual void resetStatistics() = 0;
    virtual bool isRunning() const = 0;
    virtual MiningState getState() const = 0;
    
    // Callbacks
    virtual void setStateCallback(MiningStateCallback callback) = 0;
    virtual void setShareCallback(ShareCallback callback) = 0;
    virtual void setHashRateCallback(HashRateCallback callback) = 0;
    virtual void setErrorCallback(ErrorCallback callback) = 0;
    
    // Diagnostics
    virtual bool runSelfTest() = 0;
    virtual void printDiagnostics() = 0;
    virtual uint32_t getExpectedHashRate() const = 0;  // KH/s
    virtual float getPowerEfficiency() const = 0;       // KH/s per Watt
};

// Mining factory
class MiningFactory {
public:
    // Create mining instance for specific algorithm
    static MiningInterface* createMiner(MiningAlgorithm algorithm);
    
    // Algorithm information
    static const char* getAlgorithmName(MiningAlgorithm algorithm);
    static const char* getCurrencyName(MiningAlgorithm algorithm);
    static bool isAlgorithmSupported(MiningAlgorithm algorithm);
    
    // List all supported algorithms
    static void listSupportedAlgorithms();
    static MiningAlgorithm getDefaultAlgorithm();
};

// Mining manager - coordinates multiple miners
class MiningManager {
private:
    MiningInterface* _currentMiner;
    MiningAlgorithm _currentAlgorithm;
    MiningStats _stats;
    bool _initialized;
    
    // Callbacks
    MiningStateCallback _stateCallback;
    ShareCallback _shareCallback;
    HashRateCallback _hashRateCallback;
    ErrorCallback _errorCallback;

public:
    MiningManager();
    ~MiningManager();
    
    // Initialization
    bool initialize();
    void shutdown();
    bool isInitialized() const { return _initialized; }
    
    // Algorithm management
    bool switchAlgorithm(MiningAlgorithm algorithm);
    MiningAlgorithm getCurrentAlgorithm() const { return _currentAlgorithm; }
    const char* getCurrentAlgorithmName() const;
    
    // Mining control
    bool startMining(const MiningJob& job);
    void stopMining();
    void pauseMining();
    void resumeMining();
    bool isRunning() const;
    MiningState getState() const;
    
    // Job management
    bool setJob(const MiningJob& job);
    const MiningJob* getCurrentJob() const;
    
    // Configuration
    bool setDifficulty(uint32_t difficulty);
    bool setCoreUsage(uint8_t percentage);
    bool setOptimizationLevel(uint8_t level);
    
    // Statistics
    MiningStats getStatistics() const { return _stats; }
    void resetStatistics();
    void updateStatistics();
    
    // Callbacks
    void setStateCallback(MiningStateCallback callback) { _stateCallback = callback; }
    void setShareCallback(ShareCallback callback) { _shareCallback = callback; }
    void setHashRateCallback(HashRateCallback callback) { _hashRateCallback = callback; }
    void setErrorCallback(ErrorCallback callback) { _errorCallback = callback; }
    
    // Utilities
    static void formatHashRate(float hashRate, char* buffer, size_t bufferSize);
    static void formatDifficulty(uint32_t difficulty, char* buffer, size_t bufferSize);
    static float calculateNetworkDifficulty(uint32_t bits);
    static uint32_t calculateBits(float difficulty);
};

// Global mining manager instance
extern MiningManager g_miningManager;

// Convenience macros
#define START_MINING(job) g_miningManager.startMining(job)
#define STOP_MINING() g_miningManager.stopMining()
#define PAUSE_MINING() g_miningManager.pauseMining()
#define RESUME_MINING() g_miningManager.resumeMining()
#define SET_DIFFICULTY(diff) g_miningManager.setDifficulty(diff)
#define GET_MINING_STATS() g_miningManager.getStatistics()
#define IS_MINING() g_miningManager.isRunning()

#endif // MINING_INTERFACE_H