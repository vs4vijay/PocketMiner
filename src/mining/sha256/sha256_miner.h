#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <vector>
#include <string>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include "../miner_interface.h"
#include "../../core/config.h"

/**
 * @brief SHA-256 mining implementation
 */
class SHA256Miner : public MiningInterface {
public:
    SHA256Miner();
    ~SHA256Miner() override;

    /**
     * @brief Initialize SHA256 miner
     */
    bool initialize() override;

    /**
     * @brief Start mining process
     */
    bool startMining(const MiningJob& job) override;

    /**
     * @brief Stop mining process
     */
    void stopMining() override;

    /**
     * @brief Check if mining is active
     */
    bool isMining() const override;

    /**
     * @brief Get mining statistics
     */
    MiningStats getStats() const override;

    /**
     * @brief Set mining configuration
     */
    void setConfig(const MiningConfig& config) override;

    /**
     * @brief Process a single hash
     */
    bool processHash(const uint8_t* header, uint64_t nonce, uint8_t* hash) override;

    /**
     * @brief Get hash rate in H/s
     */
    double getHashRate() const override;

    /**
     * @brief Get algorithm name
     */
    const char* getAlgorithmName() const override { return "SHA256"; }

    /**
     * @brief Get algorithm ID
     */
    AlgorithmType getAlgorithmType() const override { return AlgorithmType::SHA256; }

private:
    /**
     * @brief Mining worker thread
     */
    void miningWorker();

    /**
     * @brief Optimized SHA-256 double hash with hardware acceleration
     */
    void sha256_double_hash(const uint8_t* data, size_t len, uint8_t* hash);

    /**
     * @brief Software SHA-256 implementation
     */
    void sha256_software(const uint8_t* data, size_t len, uint8_t* hash);

    /**
     * @brief Hardware-accelerated SHA-256
     */
    bool sha256_hardware(const uint8_t* data, size_t len, uint8_t* hash);

    /**
     * @brief Assembly-optimized SHA-256
     */
    void sha256_assembly(const uint8_t* data, size_t len, uint8_t* hash);

    /**
     * @brief Build block header for mining
     */
    void buildBlockHeader(const MiningJob& job, uint64_t nonce, uint8_t* header);

    /**
     * @brief Check if hash meets target difficulty
     */
    bool checkTarget(const uint8_t* hash, const uint8_t* target);

    /**
     * @brief Convert hex string to bytes
     */
    bool hexToBytes(const std::string& hex, uint8_t* bytes, size_t maxLen);

    /**
     * @brief Reverse byte order for little-endian
     */
    void reverseBytes(uint8_t* data, size_t len);

    /**
     * @brief Mining task handle
     */
    TaskHandle_t _miningTask;

    /**
     * @brief Current mining job
     */
    MiningJob _currentJob;

    /**
     * @brief Mining configuration
     */
    MiningConfig _config;

    /**
     * @brief Mining statistics
     */
    MiningStats _stats;

    /**
     * @brief Current nonce range
     */
    uint64_t _startNonce;
    uint64_t _endNonce;
    uint64_t _currentNonce;

    /**
     * @brief Target difficulty
     */
    uint8_t _target[32];

    /**
     * @brief Block header template
     */
    uint8_t _headerTemplate[80];

    /**
     * @brief Mining state
     */
    bool _miningActive;
    bool _newJobAvailable;

    /**
     * @brief Performance counters
     */
    uint64_t _hashesThisSecond;
    uint64_t _lastHashRateUpdate;
    uint64_t _totalHashes;

    /**
     * @brief Optimization flags
     */
    bool _useHardwareAcceleration;
    bool _useAssemblyOptimization;
    bool _dualCoreEnabled;

    /**
     * @brief Thread synchronization
     */
    SemaphoreHandle_t _jobMutex;
    SemaphoreHandle_t _statsMutex;

    /**
     * @brief Work queue for multiple cores
     */
    struct WorkItem {
        uint64_t startNonce;
        uint64_t endNonce;
        uint8_t header[80];
        uint8_t target[32];
    };

    std::vector<WorkItem> _workQueue;
    SemaphoreHandle_t _workQueueMutex;
};

/**
 * @brief SHA-256 hash structure
 */
struct SHA256_CTX {
    uint32_t h[8];
    uint32_t total[2];
    uint32_t buflen;
    uint8_t buf[64];
};

/**
 * @brief SHA-256 constants
 */
extern const uint32_t SHA256_K[64];

/**
 * @brief SHA-256 round constants
 */
#define SHA256_ROTR(a,b) (((a) >> (b)) | ((a) << (32-(b))))

#define SHA256_CH(x,y,z) (((x) & (y)) ^ (~(x) & (z)))
#define SHA256_MAJ(x,y,z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))

#define SHA256_SIGMA0(x) (SHA256_ROTR(x,2) ^ SHA256_ROTR(x,13) ^ SHA256_ROTR(x,22))
#define SHA256_SIGMA1(x) (SHA256_ROTR(x,6) ^ SHA256_ROTR(x,11) ^ SHA256_ROTR(x,25))

#define SHA256_SIGMA3(x) (SHA256_ROTR(x,17) ^ SHA256_ROTR(x,19) ^ ((x) >> 10))
#define SHA256_SIGMA2(x) (SHA256_ROTR(x,7) ^ SHA256_ROTR(x,18) ^ ((x) >> 3))

/**
 * @brief SHA-256 functions
 */
void sha256_init(SHA256_CTX* ctx);
void sha256_update(SHA256_CTX* ctx, const uint8_t* data, size_t len);
void sha256_final(SHA256_CTX* ctx, uint8_t* hash);
void sha256_transform(uint32_t* state, const uint8_t* block);

/**
 * @brief Optimized functions
 */
void sha256_double_hash_optimized(const uint8_t* data, size_t len, uint8_t* hash);
bool sha256_hardware_supported();
void sha256_hardware_init();

/**
 * @nonce Assembly-optimized functions (ARM)
 */
extern "C" {
    void sha256_transform_arm(uint32_t* state, const uint8_t* block);
    void sha256_double_hash_arm(const uint8_t* data, size_t len, uint8_t* hash);
}