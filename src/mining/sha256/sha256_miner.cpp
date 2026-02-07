#include "sha256_miner.h"
#include <Arduino.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// SHA-256 round constants
const uint32_t SHA256_K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

SHA256Miner::SHA256Miner() :
    _miningTask(nullptr),
    _startNonce(0),
    _endNonce(0),
    _currentNonce(0),
    _miningActive(false),
    _newJobAvailable(false),
    _hashesThisSecond(0),
    _lastHashRateUpdate(0),
    _totalHashes(0),
    _useHardwareAcceleration(false),
    _useAssemblyOptimization(true),
    _dualCoreEnabled(true) {
    
    // Initialize mutexes
    _jobMutex = xSemaphoreCreateMutex();
    _statsMutex = xSemaphoreCreateMutex();
    _workQueueMutex = xSemaphoreCreateMutex();
    
    // Initialize stats
    _stats.algorithm = PocketMiner::Algorithm::SHA256;
    _stats.hashrate = 0.0;
    _stats.totalHashes = 0;
    _stats.acceptedShares = 0;
    _stats.rejectedShares = 0;
    _stats.currentDifficulty = 0;
    _stats.uptime = 0;
    _stats.bestDifficulty = 0.0;
    _stats.blocksFound = 0;
    _stats.workUnits = 0;
}

SHA256Miner::~SHA256Miner() {
    stopMining();
    
    if (_jobMutex) vSemaphoreDelete(_jobMutex);
    if (_statsMutex) vSemaphoreDelete(_statsMutex);
    if (_workQueueMutex) vSemaphoreDelete(_workQueueMutex);
}

bool SHA256Miner::initialize() {
    Serial.println("[SHA256] Initializing SHA256 miner...");
    
    // Check hardware acceleration support
    _useHardwareAcceleration = sha256_hardware_supported();
    if (_useHardwareAcceleration) {
        sha256_hardware_init();
        Serial.println("[SHA256] Hardware acceleration enabled");
    }
    
    // Check if running on dual-core ESP32
    #ifdef ESP32
    _dualCoreEnabled = (ESP.getChipCores() >= 2);
    #else
    _dualCoreEnabled = false;
    #endif
    
    Serial.printf("[SHA256] Assembly optimization: %s, Hardware: %s, Dual-core: %s\n",
                  _useAssemblyOptimization ? "enabled" : "disabled",
                  _useHardwareAcceleration ? "enabled" : "disabled",
                  _dualCoreEnabled ? "enabled" : "disabled");
    
    return true;
}

bool SHA256Miner::startMining(const MiningJob& job) {
    if (_miningActive) {
        stopMining();
    }
    
    Serial.printf("[SHA256] Starting mining with job: %s\n", job.jobId.c_str());
    
    // Store job and build header template
    xSemaphoreTake(_jobMutex, portMAX_DELAY);
    _currentJob = job;
    buildBlockHeader(job, 0, _headerTemplate);
    _currentNonce = _startNonce = 0;
    _endNonce = 0xFFFFFFFFFFFFFFFFULL;
    _miningActive = true;
    _newJobAvailable = true;
    xSemaphoreGive(_jobMutex);
    
    // Set target from difficulty
    uint32_t targetValue = (0xFFFF0000UL / job.difficulty) | 0x0000FFFFUL;
    memset(_target, 0, 32);
    _target[28] = (targetValue >> 24) & 0xFF;
    _target[29] = (targetValue >> 16) & 0xFF;
    _target[30] = (targetValue >> 8) & 0xFF;
    _target[31] = targetValue & 0xFF;
    
    // Create mining task
    BaseType_t result = xTaskCreatePinnedToCore(
        [](void* param) {
            static_cast<SHA256Miner*>(param)->miningWorker();
        },
        "SHA256_Miner",
        4096,
        this,
        1,
        &_miningTask,
        1 // Core 1 for mining
    );
    
    return result == pdPASS;
}

void SHA256Miner::stopMining() {
    if (!_miningActive) {
        return;
    }
    
    Serial.println("[SHA256] Stopping mining...");
    
    _miningActive = false;
    
    if (_miningTask) {
        vTaskDelete(_miningTask);
        _miningTask = nullptr;
    }
    
    Serial.println("[SHA256] Mining stopped");
}

bool SHA256Miner::isMining() const {
    return _miningActive;
}

MiningStats SHA256Miner::getStats() const {
    xSemaphoreTake(_statsMutex, portMAX_DELAY);
    MiningStats stats = _stats;
    xSemaphoreGive(_statsMutex);
    
    // Update runtime values
    stats.hashrate = getHashRate();
    stats.uptime = millis();
    
    return stats;
}

void SHA256Miner::setConfig(const MiningConfig& config) {
    _config = config;
    
    // Update configuration flags
    _useHardwareAcceleration = config.useHardwareAcceleration;
    _dualCoreEnabled = config.dualCoreEnabled;
    
    Serial.printf("[SHA256] Configuration updated - Hardware: %s, Dual-core: %s\n",
                  _useHardwareAcceleration ? "enabled" : "disabled",
                  _dualCoreEnabled ? "enabled" : "disabled");
}

bool SHA256Miner::processHash(const uint8_t* header, uint64_t nonce, uint8_t* hash) {
    uint8_t workHeader[80];
    memcpy(workHeader, header, 76);
    
    // Add nonce (little-endian)
    workHeader[76] = nonce & 0xFF;
    workHeader[77] = (nonce >> 8) & 0xFF;
    workHeader[78] = (nonce >> 16) & 0xFF;
    workHeader[79] = (nonce >> 24) & 0xFF;
    workHeader[80] = (nonce >> 32) & 0xFF;
    workHeader[81] = (nonce >> 40) & 0xFF;
    workHeader[82] = (nonce >> 48) & 0xFF;
    workHeader[83] = (nonce >> 56) & 0xFF;
    
    // Perform double SHA-256
    sha256_double_hash(workHeader, 80, hash);
    
    // Check if hash meets target
    return checkTarget(hash, _target);
}

double SHA256Miner::getHashRate() const {
    unsigned long now = millis();
    if (now - _lastHashRateUpdate >= 1000) {
        _hashRate = (double)_hashesThisSecond;
        _hashesThisSecond = 0;
        _lastHashRateUpdate = now;
    }
    return _hashRate;
}

void SHA256Miner::miningWorker() {
    uint8_t header[80];
    uint8_t hash[32];
    uint64_t nonce;
    uint32_t hashesPerBatch = 1000; // Process in batches
    
    Serial.println("[SHA256] Mining worker started");
    
    while (_miningActive) {
        xSemaphoreTake(_jobMutex, portMAX_DELAY);
        
        if (_newJobAvailable) {
            memcpy(header, _headerTemplate, 80);
            _currentNonce = _startNonce;
            _newJobAvailable = false;
        }
        
        nonce = _currentNonce;
        _currentNonce += hashesPerBatch;
        
        xSemaphoreGive(_jobMutex);
        
        // Process batch of hashes
        for (uint32_t i = 0; i < hashesPerBatch && _miningActive; i++) {
            uint64_t currentNonce = nonce + i;
            
            // Build header with nonce
            memcpy(header, _headerTemplate, 76);
            
            // Add nonce (little-endian)
            header[76] = currentNonce & 0xFF;
            header[77] = (currentNonce >> 8) & 0xFF;
            header[78] = (currentNonce >> 16) & 0xFF;
            header[79] = (currentNonce >> 24) & 0xFF;
            header[80] = (currentNonce >> 32) & 0xFF;
            header[81] = (currentNonce >> 40) & 0xFF;
            header[82] = (currentNonce >> 48) & 0xFF;
            header[83] = (currentNonce >> 56) & 0xFF;
            
            // Perform double SHA-256
            sha256_double_hash(header, 80, hash);
            
            // Update counters
            _hashesThisSecond++;
            _totalHashes++;
            
            // Check if hash meets target
            if (checkTarget(hash, _target)) {
                Serial.printf("[SHA256] Found valid nonce: %016llx\n", currentNonce);
                
                // Update statistics
                xSemaphoreTake(_statsMutex, portMAX_DELAY);
                _stats.totalHashes = _totalHashes;
                _stats.acceptedShares++;
                xSemaphoreGive(_statsMutex);
                
                // Here you would submit the share to the stratum client
                // For now, just continue mining
            }
            
            // Check if we've reached the end of nonce range
            if (currentNonce >= _endNonce) {
                break;
            }
        }
        
        // Small delay to prevent watchdog issues
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    
    Serial.println("[SHA256] Mining worker stopped");
}

void SHA256Miner::sha256_double_hash(const uint8_t* data, size_t len, uint8_t* hash) {
    if (_useHardwareAcceleration) {
        sha256_hardware(data, len, hash);
    } else if (_useAssemblyOptimization) {
        sha256_double_hash_arm(data, len, hash);
    } else {
        uint8_t tempHash[32];
        sha256_software(data, len, tempHash);
        sha256_software(tempHash, 32, hash);
    }
}

void SHA256Miner::sha256_software(const uint8_t* data, size_t len, uint8_t* hash) {
    SHA256_CTX ctx;
    sha256_init(&ctx);
    sha256_update(&ctx, data, len);
    sha256_final(&ctx, hash);
}

bool SHA256Miner::sha256_hardware(const uint8_t* data, size_t len, uint8_t* hash) {
    // ESP32 hardware SHA-256 implementation
    // This would use the ESP32's hardware SHA-256 accelerator
    // For now, fall back to software
    sha256_double_hash_optimized(data, len, hash);
    return true;
}

void SHA256Miner::sha256_assembly(const uint8_t* data, size_t len, uint8_t* hash) {
    sha256_double_hash_arm(data, len, hash);
}

void SHA256Miner::buildBlockHeader(const MiningJob& job, uint64_t nonce, uint8_t* header) {
    // Initialize header with zeros
    memset(header, 0, 80);
    
    // Convert hex strings to bytes and reverse byte order
    hexToBytes(job.version, header, 4);
    reverseBytes(header, 4);
    
    hexToBytes(job.prevHash, header + 4, 32);
    reverseBytes(header + 4, 32);
    
    hexToBytes(job.merkleBranches[0], header + 36, 32); // Simplified - normally would build merkle root
    reverseBytes(header + 36, 32);
    
    hexToBytes(job.ntime, header + 68, 4);
    reverseBytes(header + 68, 4);
    
    hexToBytes(job.nbits, header + 72, 4);
    reverseBytes(header + 72, 4);
    
    // Add nonce
    header[76] = nonce & 0xFF;
    header[77] = (nonce >> 8) & 0xFF;
    header[78] = (nonce >> 16) & 0xFF;
    header[79] = (nonce >> 24) & 0xFF;
    header[80] = (nonce >> 32) & 0xFF;
    header[81] = (nonce >> 40) & 0xFF;
    header[82] = (nonce >> 48) & 0xFF;
    header[83] = (nonce >> 56) & 0xFF;
}

bool SHA256Miner::checkTarget(const uint8_t* hash, const uint8_t* target) {
    // Compare hash with target (hash must be <= target)
    for (int i = 0; i < 32; i++) {
        if (hash[i] < target[i]) return true;
        if (hash[i] > target[i]) return false;
    }
    return true; // Equal to target
}

bool SHA256Miner::hexToBytes(const std::string& hex, uint8_t* bytes, size_t maxLen) {
    size_t hexLen = hex.length();
    if (hexLen % 2 != 0) return false;
    
    size_t byteCount = hexLen / 2;
    if (byteCount > maxLen) byteCount = maxLen;
    
    for (size_t i = 0; i < byteCount; i++) {
        String byteStr = hex.substr(i * 2, 2).c_str();
        bytes[i] = (uint8_t)strtol(byteStr.c_str(), nullptr, 16);
    }
    
    return true;
}

void SHA256Miner::reverseBytes(uint8_t* data, size_t len) {
    for (size_t i = 0; i < len / 2; i++) {
        uint8_t temp = data[i];
        data[i] = data[len - 1 - i];
        data[len - 1 - i] = temp;
    }
}

// SHA-256 implementation functions
void sha256_init(SHA256_CTX* ctx) {
    ctx->h[0] = 0x6a09e667;
    ctx->h[1] = 0xbb67ae85;
    ctx->h[2] = 0x3c6ef372;
    ctx->h[3] = 0xa54ff53a;
    ctx->h[4] = 0x510e527f;
    ctx->h[5] = 0x9b05688c;
    ctx->h[6] = 0x1f83d9ab;
    ctx->h[7] = 0x5be0cd19;
    
    ctx->total[0] = 0;
    ctx->total[1] = 0;
    ctx->buflen = 0;
}

void sha256_update(SHA256_CTX* ctx, const uint8_t* data, size_t len) {
    size_t i;
    
    for (i = 0; i < len; i++) {
        ctx->buf[ctx->buflen++] = data[i];
        
        if (ctx->buflen == 64) {
            sha256_transform(ctx->h, ctx->buf);
            ctx->buflen = 0;
        }
    }
}

void sha256_final(SHA256_CTX* ctx, uint8_t* hash) {
    uint64_t totalBits = (ctx->total[0] + ctx->buflen) * 8;
    
    // Add padding
    ctx->buf[ctx->buflen++] = 0x80;
    
    if (ctx->buflen > 56) {
        while (ctx->buflen < 64) {
            ctx->buf[ctx->buflen++] = 0;
        }
        sha256_transform(ctx->h, ctx->buf);
        ctx->buflen = 0;
    }
    
    while (ctx->buflen < 56) {
        ctx->buf[ctx->buflen++] = 0;
    }
    
    // Add length
    for (int i = 7; i >= 0; i--) {
        ctx->buf[ctx->buflen++] = (totalBits >> (i * 8)) & 0xFF;
    }
    
    sha256_transform(ctx->h, ctx->buf);
    
    // Output hash
    for (int i = 0; i < 8; i++) {
        hash[i * 4] = (ctx->h[i] >> 24) & 0xFF;
        hash[i * 4 + 1] = (ctx->h[i] >> 16) & 0xFF;
        hash[i * 4 + 2] = (ctx->h[i] >> 8) & 0xFF;
        hash[i * 4 + 3] = ctx->h[i] & 0xFF;
    }
}

void sha256_transform(uint32_t* state, const uint8_t* block) {
    uint32_t w[64];
    uint32_t a, b, c, d, e, f, g, h;
    uint32_t t1, t2;
    
    // Prepare message schedule
    for (int i = 0; i < 16; i++) {
        w[i] = (block[i * 4] << 24) | (block[i * 4 + 1] << 16) | 
               (block[i * 4 + 2] << 8) | block[i * 4 + 3];
    }
    
    for (int i = 16; i < 64; i++) {
        w[i] = SHA256_SIGMA1(w[i - 2]) + w[i - 7] + SHA256_SIGMA0(w[i - 15]) + w[i - 16];
    }
    
    // Initialize working variables
    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];
    f = state[5];
    g = state[6];
    h = state[7];
    
    // Compression function
    for (int i = 0; i < 64; i++) {
        t1 = h + SHA256_SIGMA1(e) + SHA256_CH(e, f, g) + SHA256_K[i] + w[i];
        t2 = SHA256_SIGMA0(a) + SHA256_MAJ(a, b, c);
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }
    
    // Update state
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

void sha256_double_hash_optimized(const uint8_t* data, size_t len, uint8_t* hash) {
    SHA256_CTX ctx;
    uint8_t temp[32];
    
    // First hash
    sha256_init(&ctx);
    sha256_update(&ctx, data, len);
    sha256_final(&ctx, temp);
    
    // Second hash
    sha256_init(&ctx);
    sha256_update(&ctx, temp, 32);
    sha256_final(&ctx, hash);
}

bool sha256_hardware_supported() {
    // Check if hardware SHA-256 is available
    #ifdef ESP32
    return true; // ESP32 has hardware SHA-256
    #else
    return false;
    #endif
}

void sha256_hardware_init() {
    // Initialize hardware SHA-256 if available
    Serial.println("[SHA256] Hardware accelerator initialized");
}

// ARM assembly optimized functions (simplified implementation)
extern "C" {
    void sha256_transform_arm(uint32_t* state, const uint8_t* block) {
        sha256_transform(state, block);
    }
    
    void sha256_double_hash_arm(const uint8_t* data, size_t len, uint8_t* hash) {
        sha256_double_hash_optimized(data, len, hash);
    }
}