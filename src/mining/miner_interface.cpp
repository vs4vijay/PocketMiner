/*
 * PocketMiner - Mining Interface Implementation
 */

#include "miner_interface.h"
#include "../core/config.h"
#include <algorithm>
#include <cstring>

// Algorithm information
static const AlgorithmInfo ALGORITHM_INFO[] = {
    {Algorithm::SHA256, "SHA256", 256, false, 32, 4, 675, 1.0f},
    {Algorithm::SCRYPT, "Scrypt", 256, true, 32, 8, 1024, 0.1f},
    {Algorithm::X11, "X11", 256, false, 32, 4, 512, 0.3f},
    {Algorithm::ETHASH, "Ethash", 512, true, 64, 8, 2048, 0.05f},
    {Algorithm::KAWPOW, "KawPoW", 256, false, 32, 4, 1024, 0.2f}
};

// MiningManager implementation
MiningManager::MiningManager() : _currentMiner(nullptr), _algorithm(Algorithm::SHA256),
                                 _isMining(false), _currentJob(nullptr), _shareCallback(nullptr) {
}

MiningManager::~MiningManager() {
    stopMining();
}

bool MiningManager::begin() {
    Serial.println("[MINING] Mining manager initialized");
    return true;
}

void MiningManager::end() {
    stopMining();
    if (_currentMiner) {
        delete _currentMiner;
        _currentMiner = nullptr;
    }
}

bool MiningManager::setAlgorithm(Algorithm algo) {
    if (_isMining) {
        return false;
    }
    
    // Destroy current miner if algorithm changed
    if (_currentMiner && _algorithm != algo) {
        delete _currentMiner;
        _currentMiner = nullptr;
    }
    
    _algorithm = algo;
    
    // Create new miner if needed
    if (!_currentMiner) {
        _currentMiner = MiningFactory::createMiner(algo);
        if (!_currentMiner) {
            return false;
        }
    }
    
    return true;
}

Algorithm MiningManager::getAlgorithm() const {
    return _algorithm;
}

bool MiningManager::setConfig(const PocketMiner::MiningConfig& config) {
    if (!_currentMiner) {
        return false;
    }
    
    _config = config;
    return _currentMiner->setConfig(config);
}

PocketMiner::MiningConfig MiningManager::getConfig() const {
    return _config;
}

bool MiningManager::startMining(const MiningJob& job) {
    if (!_currentMiner || _isMining) {
        return false;
    }
    
    if (!_currentMiner->initialize()) {
        return false;
    }
    
    // Copy job data
    if (_currentJob) {
        delete _currentJob;
    }
    _currentJob = new MiningJob(job);
    
    _isMining = _currentMiner->startMining(*_currentJob);
    
    if (_isMining) {
        Serial.printf("[MINING] Started mining %s\\n", getAlgorithmName(_algorithm));
    }
    
    return _isMining;
}

bool MiningManager::stopMining() {
    if (!_currentMiner || !_isMining) {
        return false;
    }
    
    bool result = _currentMiner->stopMining();
    _isMining = false;
    
    if (_currentJob) {
        delete _currentJob;
        _currentJob = nullptr;
    }
    
    Serial.println("[MINING] Mining stopped");
    return result;
}

bool MiningManager::isMining() const {
    return _isMining;
}

bool MiningManager::pauseMining() {
    if (!_currentMiner || !_isMining) {
        return false;
    }
    
    return _currentMiner->pauseMining();
}

bool MiningManager::resumeMining() {
    if (!_currentMiner || !_isMining) {
        return false;
    }
    
    return _currentMiner->resumeMining();
}

MiningStats MiningManager::getStats() const {
    if (!_currentMiner) {
        PocketMiner::MiningStats emptyStats;
        memset(&emptyStats, 0, sizeof(emptyStats));
        return emptyStats;
    }
    
    return _currentMiner->getStats();
}

bool MiningManager::submitShare(const ShareResult& share) {
    if (!_currentMiner || !share.accepted) {
        return false;
    }
    
    return _currentMiner->submitShare(share);
}

bool MiningManager::setShareCallback(ShareCallback callback) {
    _shareCallback = callback;
    return true;
}

bool MiningManager::updateDifficulty(uint32_t difficulty) {
    if (!_currentMiner) {
        return false;
    }
    
    return _currentMiner->updateDifficulty(difficulty);
}

uint32_t MiningManager::getCurrentDifficulty() const {
    if (!_currentMiner) {
        return 0;
    }
    
    return _currentMiner->getCurrentDifficulty();
}

bool MiningManager::setIntensity(uint8_t intensity) {
    if (!_currentMiner || intensity > 100) {
        return false;
    }
    
    return _currentMiner->setIntensity(intensity);
}

uint8_t MiningManager::getIntensity() const {
    if (!_currentMiner) {
        return 0;
    }
    
    return _currentMiner->getIntensity();
}

void MiningManager::update() {
    if (_currentMiner && _isMining) {
        _currentMiner->update();
        
        // Check for shares
        ShareResult share;
        while (_currentMiner->getShare(share)) {
            if (_shareCallback) {
                _shareCallback(share);
            }
        }
    }
}

void MiningManager::printStats() const {
    PocketMiner::MiningStats stats = getStats();
    
    Serial.println("\\n=== Mining Statistics ===");
    Serial.printf("Algorithm: %s\\n", getAlgorithmName(_algorithm));
    Serial.printf("Status: %s\\n", _isMining ? "Mining" : "Stopped");
    Serial.printf("Hashrate: %.2f H/s\\n", stats.hashrate);
    Serial.printf("Total Hashes: %llu\\n", stats.totalHashes);
    Serial.printf("Accepted Shares: %u\\n", stats.acceptedShares);
    Serial.printf("Rejected Shares: %u\\n", stats.rejectedShares);
    Serial.printf("Share Ratio: %.2f%%\\n", 
                stats.totalShares > 0 ? (float)stats.acceptedShares * 100.0f / stats.totalShares : 0.0f);
    Serial.printf("Current Difficulty: %u\\n", stats.currentDifficulty);
    Serial.printf("Best Difficulty: %.2f\\n", stats.bestDifficulty);
    Serial.printf("Blocks Found: %u\\n", stats.blocksFound);
    Serial.printf("Uptime: %u seconds\\n", stats.uptime);
    Serial.println("========================\\n");
}

// MiningFactory implementation
std::unique_ptr<MiningInterface> MiningFactory::createMiner(Algorithm algorithm) {
    switch (algorithm) {
        case Algorithm::SHA256:
            return std::make_unique<SHA256Miner>();
        case Algorithm::SCRYPT:
            // Scrypt miner not implemented yet
            Serial.println("[MINING] Scrypt miner not implemented");
            return nullptr;
        case Algorithm::X11:
            // X11 miner not implemented yet
            Serial.println("[MINING] X11 miner not implemented");
            return nullptr;
        case Algorithm::ETHASH:
            // Ethash miner not implemented yet
            Serial.println("[MINING] Ethash miner not implemented");
            return nullptr;
        case Algorithm::KAWPOW:
            // KawPoW miner not implemented yet
            Serial.println("[MINING] KawPoW miner not implemented");
            return nullptr;
        default:
            Serial.println("[MINING] Unknown algorithm");
            return nullptr;
    }
}

std::vector<Algorithm> MiningFactory::getSupportedAlgorithms() {
    std::vector<Algorithm> algorithms;
    algorithms.push_back(Algorithm::SHA256);
    // Add other algorithms as they are implemented
    return algorithms;
}

bool MiningFactory::isSupported(Algorithm algorithm) {
    auto supported = getSupportedAlgorithms();
    return std::find(supported.begin(), supported.end(), algorithm) != supported.end();
}

// Algorithm information functions
const AlgorithmInfo* MiningFactory::getAlgorithmInfo(Algorithm algorithm) {
    for (const auto& info : ALGORITHM_INFO) {
        if (info.algorithm == algorithm) {
            return &info;
        }
    }
    return nullptr;
}

const char* MiningFactory::getAlgorithmName(Algorithm algorithm) {
    const AlgorithmInfo* info = getAlgorithmInfo(algorithm);
    return info ? info->name : "Unknown";
}

uint8_t MiningFactory::getAlgorithmHashSize(Algorithm algorithm) {
    const AlgorithmInfo* info = getAlgorithmInfo(algorithm);
    return info ? info->hashSize : 0;
}

bool MiningFactory::isMemoryHard(Algorithm algorithm) {
    const AlgorithmInfo* info = getAlgorithmInfo(algorithm);
    return info ? info->memoryHard : false;
}

float MiningFactory::getEfficiencyFactor(Algorithm algorithm) {
    const AlgorithmInfo* info = getAlgorithmInfo(algorithm);
    return info ? info->efficiencyFactor : 0.0f;
}

uint32_t MiningFactory::getOptimalWorkSize(Algorithm algorithm) {
    const AlgorithmInfo* info = getAlgorithmInfo(algorithm);
    return info ? info->optimalWorkSize : 0;
}

uint8_t MiningFactory::getOptimalThreads(Algorithm algorithm) {
    const AlgorithmInfo* info = getAlgorithmInfo(algorithm);
    return info ? info->optimalThreads : 1;
}

// Utility functions
Algorithm MiningFactory::parseAlgorithm(const char* name) {
    if (!name) {
        return Algorithm::SHA256; // Default
    }
    
    String algoName(name);
    algoName.toUpperCase();
    
    if (algoName == "SHA256") {
        return Algorithm::SHA256;
    } else if (algoName == "SCRYPT") {
        return Algorithm::SCRYPT;
    } else if (algoName == "X11") {
        return Algorithm::X11;
    } else if (algoName == "ETHASH") {
        return Algorithm::ETHASH;
    } else if (algoName == "KAWPOW") {
        return Algorithm::KAWPOW;
    }
    
    return Algorithm::SHA256; // Default
}

const char* MiningFactory::formatHashrate(double hashrate) {
    static char buffer[32];
    
    if (hashrate >= 1000000000.0) {
        snprintf(buffer, sizeof(buffer), "%.2f GH/s", hashrate / 1000000000.0);
    } else if (hashrate >= 1000000.0) {
        snprintf(buffer, sizeof(buffer), "%.2f MH/s", hashrate / 1000000.0);
    } else if (hashrate >= 1000.0) {
        snprintf(buffer, sizeof(buffer), "%.2f KH/s", hashrate / 1000.0);
    } else {
        snprintf(buffer, sizeof(buffer), "%.2f H/s", hashrate);
    }
    
    return buffer;
}

double MiningFactory::calculateHashrate(const PocketMiner::MiningStats& stats) {
    if (stats.uptime == 0) {
        return 0.0;
    }
    
    return (double)stats.totalHashes / stats.uptime;
}

bool MiningFactory::isProfitable(Algorithm algorithm, double hashrate, double difficulty) {
    if (hashrate <= 0 || difficulty <= 0) {
        return false;
    }
    
    const AlgorithmInfo* info = getAlgorithmInfo(algorithm);
    if (!info) {
        return false;
    }
    
    // Simple profitability calculation based on efficiency factor
    double adjustedHashrate = hashrate * info->efficiencyFactor;
    double expectedSharesPerSecond = adjustedHashrate / (difficulty * 4294967296.0);
    
    return expectedSharesPerSecond > 0.0001; // At least 1 share expected every ~3 hours
}

// Mining interface base class implementation
MiningInterface::~MiningInterface() {
}

bool MiningInterface::setConfig(const PocketMiner::MiningConfig& config) {
    _config = config;
    return true;
}

PocketMiner::MiningConfig MiningInterface::getConfig() const {
    return _config;
}

bool MiningInterface::setIntensity(uint8_t intensity) {
    if (intensity > 100) {
        return false;
    }
    
    _intensity = intensity;
    return true;
}

uint8_t MiningInterface::getIntensity() const {
    return _intensity;
}

bool MiningInterface::updateDifficulty(uint32_t difficulty) {
    _currentDifficulty = difficulty;
    return true;
}

uint32_t MiningInterface::getCurrentDifficulty() const {
    return _currentDifficulty;
}

bool MiningInterface::getShare(ShareResult& share) {
    return false; // Base implementation doesn't generate shares
}

void MiningInterface::update() {
    // Base implementation does nothing
}

void MiningInterface::printStats() const {
    PocketMiner::MiningStats stats = getStats();
    
    Serial.printf("[MINING] Hashrate: %.2f H/s\\n", stats.hashrate);
    Serial.printf("[MINING] Total Hashes: %llu\\n", stats.totalHashes);
    Serial.printf("[MINING] Shares: %u/%u\\n", stats.acceptedShares, stats.totalShares);
}