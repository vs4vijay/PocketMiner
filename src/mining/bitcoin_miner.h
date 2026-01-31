/*
 * PocketMiner - Bitcoin SHA256 Mining Implementation
 * High-performance SHA256 mining for Bitcoin
 * 
 * Features:
 * - Hardware SHA256 acceleration (ESP32-S3/C3)
 * - Optimized software SHA256 (ESP32)
 * - Assembly optimizations where available
 * - Midstate optimization
 * - Dual-core mining
 */

#ifndef BITCOIN_MINER_H
#define BITCOIN_MINER_H

#include "miner_interface.h"
#include "../devices/device_registry.h"

// Bitcoin-specific constants
#define BITCOIN_BLOCK_HEADER_SIZE 80
#define BITCOIN_HASH_SIZE 32
#define BITCOIN_MERKLE_ROOT_OFFSET 36
#define BITCOIN_TIMESTAMP_OFFSET 68
#define BITCOIN_DIFFICULTY_BITS_OFFSET 72
#define BITCOIN_NONCE_OFFSET 76

// SHA256 optimization levels
#define SHA256_OPT_SOFTWARE 0
#define SHA256_OPT_HARDWARE 1
#define SHA256_OPT_ASSEMBLY 2

// Bitcoin mining task configuration
struct BitcoinMiningConfig {
    uint8_t optimization;      // SHA256 optimization level
    uint8_t threadCount;       // Number of mining threads
    uint8_t coreUsage;         // Core usage percentage
    bool useMidstate;         // Use midstate optimization
    uint32_t startNonce;      // Starting nonce
    uint32_t nonceRange;      // Nonce range per iteration
    uint16_t hashesPerBatch;   // Hashes per mining batch
};

// Bitcoin mining job
struct BitcoinJob {
    // Job identification
    char jobId[64];
    
    // Block header data (little-endian)
    uint32_t version;
    uint8_t prevBlockHash[32];
    uint8_t merkleRoot[32];
    uint32_t timestamp;
    uint32_t bits;
    uint32_t nonce;
    
    // Pool data
    char extraNonce1[16];
    size_t extraNonce1Length;
    uint8_t extraNonce2[8];
    size_t extraNonce2Length;
    
    // Derived data
    uint8_t coinbase[128];
    size_t coinbaseLength;
    uint8_t merkleBranches[32][32];  // Up to 32 branches
    size_t merkleBranchCount;
    
    // Performance data
    uint32_t difficulty;
    uint64_t target;
    bool cleanJobs;
};

// Bitcoin mining share
struct BitcoinShare {
    BitcoinJob* job;
    uint32_t nonce;
    uint8_t hash[32];
    uint32_t difficulty;
    ShareType type;
    uint64_t timestamp;
    
    // Submission data
    char extraNonce2Hex[16];
};

// SHA256 context for Bitcoin mining
struct SHA256Context {
    uint32_t state[8];
    uint32_t count[2];
    uint8_t buffer[64];
    bool isFinalized;
};

class BitcoinMiner : public MiningInterface {
private:
    BitcoinMiningConfig _config;
    BitcoinJob* _currentJob;
    BitcoinShare _currentShare;
    MiningStats _stats;
    MiningState _state;
    bool _initialized;
    
    // Hardware optimization
    bool _hasHardwareSHA;
    uint8_t _shaOptimization;
    
    // Task management
    TaskHandle_t _miningTasks[2];
    uint8_t _activeTasks;
    volatile bool _shouldMine;
    volatile uint32_t _currentNonce;
    volatile uint32_t _hashCount;
    volatile uint32_t _foundShares;
    
    // Timing
    uint64_t _startTime;
    uint64_t _lastHashRateUpdate;
    uint32_t _lastHashCount;
    
    // Callbacks
    MiningStateCallback _stateCallback;
    ShareCallback _shareCallback;
    HashRateCallback _hashRateCallback;
    ErrorCallback _errorCallback;

public:
    BitcoinMiner();
    virtual ~BitcoinMiner();
    
    // MiningInterface implementation
    MiningAlgorithm getAlgorithm() const override { return ALGO_SHA256; }
    const char* getAlgorithmName() const override { return "SHA256"; }
    const char* getCurrencyName() const override { return "Bitcoin"; }
    const char* getCurrencySymbol() const override { return "BTC"; }
    bool supportsDifficulty() const override { return true; }
    bool supportsMidstate() const override { return true; }
    
    bool initialize() override;
    void shutdown() override;
    bool startMining(const MiningJob& job) override;
    void stopMining() override;
    void pauseMining() override;
    void resumeMining() override;
    
    bool setJob(const MiningJob& job) override;
    const MiningJob* getCurrentJob() const override;
    void clearJobs() override;
    
    bool setDifficulty(uint32_t difficulty) override;
    bool setCoreUsage(uint8_t percentage) override;
    bool setThreadCount(uint8_t threads) override;
    bool setOptimizationLevel(uint8_t level) override;
    
    MiningStats getStatistics() const override;
    void resetStatistics() override;
    bool isRunning() const override;
    MiningState getState() const override;
    
    void setStateCallback(MiningStateCallback callback) override;
    void setShareCallback(ShareCallback callback) override;
    void setHashRateCallback(HashRateCallback callback) override;
    void setErrorCallback(ErrorCallback callback) override;
    
    bool runSelfTest() override;
    void printDiagnostics() override;
    uint32_t getExpectedHashRate() const override;
    float getPowerEfficiency() const override;

private:
    // Initialization
    bool detectHardwareCapabilities();
    bool initializeSHA256();
    void setupMiningTasks();
    void cleanupMiningTasks();
    
    // Job processing
    bool processJob(const MiningJob& genericJob);
    bool validateJob(const BitcoinJob& job);
    void buildCoinbase(const BitcoinJob& job);
    void calculateMerkleRoot(const BitcoinJob& job);
    
    // SHA256 implementations
    void sha256Software(const uint8_t* data, size_t length, uint8_t* hash);
    void sha256Hardware(const uint8_t* data, size_t length, uint8_t* hash);
    void sha256Assembly(const uint8_t* data, size_t length, uint8_t* hash);
    
    // Mining functions
    void miningTaskCore0(void* parameter);
    void miningTaskCore1(void* parameter);
    void mineBatch(uint32_t startNonce, uint32_t count, uint8_t coreId);
    bool checkNonce(uint32_t nonce, uint8_t* hash);
    bool submitShare(uint32_t nonce, const uint8_t* hash);
    
    // Bitcoin-specific calculations
    void buildBlockHeader(const BitcoinJob& job, uint32_t nonce, uint8_t* header);
    void calculateHash(const uint8_t* header, uint8_t* hash);
    bool isValidHash(const uint8_t* hash);
    uint32_t getShareDifficulty(const uint8_t* hash);
    
    // Performance monitoring
    void updateHashRate();
    void updateStatistics();
    void notifyStateChange(MiningState newState);
    void notifyShare(const BitcoinShare& share);
    void notifyError(const char* error);
    
    // Utility functions
    void byteswap32(uint32_t* value);
    void byteswap64(uint64_t* value);
    void hexToBytes(const char* hex, uint8_t* bytes, size_t length);
    void bytesToHex(const uint8_t* bytes, char* hex, size_t length);
    uint32_t reverseBytes32(uint32_t value);
    uint64_t reverseBytes64(uint64_t value);
    
    // Bitcoin difficulty conversion
    static double bitsToDifficulty(uint32_t bits);
    static uint32_t difficultyToBits(double difficulty);
    static bool isValidDifficulty(double difficulty);
    
    // Mining optimization
    void optimizeForDevice();
    void setOptimalParameters();
    uint8_t getOptimalThreadCount();
    uint8_t getOptimalCoreUsage();
};

// Bitcoin mining factory function
MiningInterface* createBitcoinMiner();

// Helper functions
extern "C" {
    // Assembly SHA256 functions (if available)
    void sha256_transform_asm(uint32_t* state, const uint8_t* data);
    void sha256_block_asm(const uint8_t* data, size_t length, uint8_t* hash);
}

// Bitcoin constants
namespace BitcoinConstants {
    extern const uint8_t GENESIS_BLOCK_HASH[32];
    extern const char* GENESIS_BLOCK_HASH_HEX;
    extern const uint32_t GENESIS_NONCE;
    extern const uint32_t STARTING_DIFFICULTY_BITS;
    extern const double STARTING_DIFFICULTY;
    extern const uint32_t BLOCK_INTERVAL;
    extern const uint32_t DIFFICULTY_ADJUSTMENT_PERIOD;
    extern const uint32_t MAX_BLOCK_SIZE;
    extern const uint32_t COINBASE_MATURITY;
}

#endif // BITCOIN_MINER_H