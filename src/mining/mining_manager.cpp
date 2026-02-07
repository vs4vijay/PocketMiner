/*
 * PocketMiner - Mining Manager Implementation
 * Coordinates mining operations and algorithm switching
 */

#include "miner_interface.h"
#include "mining/sha256/sha256_miner.h"
#include <Arduino.h>
#include <cstring>

// Global mining manager instance
MiningManager g_miningManager;

// Mining manager implementation
MiningManager::MiningManager() :
    _currentMiner(nullptr),
    _currentAlgorithm(ALGO_SHA256),
    _stats(),
    _initialized(false),
    _stateCallback(nullptr),
    _shareCallback(nullptr),
    _hashRateCallback(nullptr),
    _errorCallback(nullptr)
{
}

MiningManager::~MiningManager() {
    shutdown();
}

bool MiningManager::initialize() {
    if (_initialized) {
        return true;
    }
    
    // Create default miner (SHA256 for Bitcoin)
    _currentMiner = MiningFactory::createMiner(_currentAlgorithm);
    if (!_currentMiner) {
        if (_errorCallback) {
            _errorCallback("Failed to create miner");
        }
        return false;
    }
    
    // Initialize the miner
    if (!_currentMiner->initialize()) {
        if (_errorCallback) {
            _errorCallback("Failed to initialize miner");
        }
        delete _currentMiner;
        _currentMiner = nullptr;
        return false;
    }
    
    // Set up callbacks
    _currentMiner->setStateCallback([this](MiningState oldState, MiningState newState) {
        _stats.state = newState;
        if (_stateCallback) {
            _stateCallback(oldState, newState);
        }
    });
    
    _currentMiner->setShareCallback([this](const MiningShare& share) {
        // Update statistics
        switch (share.type) {
            case SHARE_VALID:
                _stats.validShares++;
                break;
            case SHARE_INVALID:
                _stats.invalidShares++;
                break;
            case SHARE_STALE:
                _stats.staleShares++;
                break;
            case SHARE_BLOCK:
                _stats.blockShares++;
                break;
            default:
                break;
        }
        
        if (_shareCallback) {
            _shareCallback(share);
        }
    });
    
    _currentMiner->setHashRateCallback([this](float hashRate) {
        _stats.currentHashRate = hashRate;
        if (_hashRateCallback) {
            _hashRateCallback(hashRate);
        }
    });
    
    _currentMiner->setErrorCallback([this](const char* error) {
        if (_errorCallback) {
            _errorCallback(error);
        }
    });
    
    _initialized = true;
    return true;
}

void MiningManager::shutdown() {
    if (_currentMiner) {
        _currentMiner->stopMining();
        _currentMiner->shutdown();
        delete _currentMiner;
        _currentMiner = nullptr;
    }
    _initialized = false;
}

bool MiningManager::switchAlgorithm(MiningAlgorithm algorithm) {
    if (!_initialized || algorithm == _currentAlgorithm) {
        return algorithm == _currentAlgorithm;
    }
    
    bool wasMining = _currentMiner && _currentMiner->isRunning();
    const MiningJob* currentJob = _currentMiner ? _currentMiner->getCurrentJob() : nullptr;
    
    // Stop current miner
    if (_currentMiner) {
        _currentMiner->stopMining();
        _currentMiner->shutdown();
        delete _currentMiner;
    }
    
    // Create new miner
    _currentMiner = MiningFactory::createMiner(algorithm);
    if (!_currentMiner) {
        if (_errorCallback) {
            _errorCallback("Failed to create new miner");
        }
        _initialized = false;
        return false;
    }
    
    // Initialize new miner
    if (!_currentMiner->initialize()) {
        if (_errorCallback) {
            _errorCallback("Failed to initialize new miner");
        }
        delete _currentMiner;
        _currentMiner = nullptr;
        _initialized = false;
        return false;
    }
    
    // Re-set callbacks
    _currentMiner->setStateCallback([this](MiningState oldState, MiningState newState) {
        _stats.state = newState;
        if (_stateCallback) {
            _stateCallback(oldState, newState);
        }
    });
    
    _currentMiner->setShareCallback([this](const MiningShare& share) {
        switch (share.type) {
            case SHARE_VALID:
                _stats.validShares++;
                break;
            case SHARE_INVALID:
                _stats.invalidShares++;
                break;
            case SHARE_STALE:
                _stats.staleShares++;
                break;
            case SHARE_BLOCK:
                _stats.blockShares++;
                break;
            default:
                break;
        }
        
        if (_shareCallback) {
            _shareCallback(share);
        }
    });
    
    _currentMiner->setHashRateCallback([this](float hashRate) {
        _stats.currentHashRate = hashRate;
        if (_hashRateCallback) {
            _hashRateCallback(hashRate);
        }
    });
    
    _currentMiner->setErrorCallback([this](const char* error) {
        if (_errorCallback) {
            _errorCallback(error);
        }
    });
    
    _currentAlgorithm = algorithm;
    _stats.currentAlgorithm = algorithm;
    
    // Resume mining if we were mining before
    if (wasMining && currentJob) {
        return startMining(*currentJob);
    }
    
    return true;
}

const char* MiningManager::getCurrentAlgorithmName() const {
    return MiningFactory::getAlgorithmName(_currentAlgorithm);
}

bool MiningManager::startMining(const MiningJob& job) {
    if (!_initialized || !_currentMiner) {
        return false;
    }
    
    return _currentMiner->startMining(job);
}

void MiningManager::stopMining() {
    if (_currentMiner) {
        _currentMiner->stopMining();
    }
}

void MiningManager::pauseMining() {
    if (_currentMiner) {
        _currentMiner->pauseMining();
    }
}

void MiningManager::resumeMining() {
    if (_currentMiner) {
        _currentMiner->resumeMining();
    }
}

bool MiningManager::isRunning() const {
    return _currentMiner ? _currentMiner->isRunning() : false;
}

MiningState MiningManager::getState() const {
    return _currentMiner ? _currentMiner->getState() : MINING_STOPPED;
}

bool MiningManager::setJob(const MiningJob& job) {
    if (!_initialized || !_currentMiner) {
        return false;
    }
    
    return _currentMiner->setJob(job);
}

const MiningJob* MiningManager::getCurrentJob() const {
    return _currentMiner ? _currentMiner->getCurrentJob() : nullptr;
}

bool MiningManager::setDifficulty(uint32_t difficulty) {
    if (!_initialized || !_currentMiner) {
        return false;
    }
    
    return _currentMiner->setDifficulty(difficulty);
}

bool MiningManager::setCoreUsage(uint8_t percentage) {
    if (!_initialized || !_currentMiner) {
        return false;
    }
    
    return _currentMiner->setCoreUsage(percentage);
}

bool MiningManager::setOptimizationLevel(uint8_t level) {
    if (!_initialized || !_currentMiner) {
        return false;
    }
    
    return _currentMiner->setOptimizationLevel(level);
}

void MiningManager::resetStatistics() {
    memset(&_stats, 0, sizeof(MiningStats));
    _stats.state = MINING_STOPPED;
    _stats.currentAlgorithm = _currentAlgorithm;
}

void MiningManager::updateStatistics() {
    if (_currentMiner) {
        _stats = _currentMiner->getStatistics();
        _stats.currentAlgorithm = _currentAlgorithm;
    }
}

void MiningManager::formatHashRate(float hashRate, char* buffer, size_t bufferSize) {
    if (hashRate >= 1000000.0f) {
        snprintf(buffer, bufferSize, "%.2f MH/s", hashRate / 1000000.0f);
    } else if (hashRate >= 1000.0f) {
        snprintf(buffer, bufferSize, "%.2f KH/s", hashRate / 1000.0f);
    } else {
        snprintf(buffer, bufferSize, "%.0f H/s", hashRate);
    }
}

void MiningManager::formatDifficulty(uint32_t difficulty, char* buffer, size_t bufferSize) {
    if (difficulty >= 1000000000) {
        snprintf(buffer, bufferSize, "%.2f B", difficulty / 1000000000.0f);
    } else if (difficulty >= 1000000) {
        snprintf(buffer, bufferSize, "%.2f M", difficulty / 1000000.0f);
    } else if (difficulty >= 1000) {
        snprintf(buffer, bufferSize, "%.2f K", difficulty / 1000.0f);
    } else {
        snprintf(buffer, bufferSize, "%u", difficulty);
    }
}

float MiningManager::calculateNetworkDifficulty(uint32_t bits) {
    // Bitcoin difficulty calculation from bits
    if (bits == 0) return 0.0f;
    
    uint32_t exponent = bits >> 24;
    uint32_t mantissa = bits & 0x007fffff;
    
    if (exponent <= 3) {
        return mantissa;
    }
    
    return (float)mantissa * pow(256.0f, exponent - 3);
}

uint32_t MiningManager::calculateBits(float difficulty) {
    if (difficulty <= 0.0f) return 0;
    
    // Calculate bits from difficulty (inverse of calculateNetworkDifficulty)
    int exponent = 0;
    float mantissa = difficulty;
    
    while (mantissa >= 16777216.0f && exponent < 255) { // 2^24
        mantissa /= 256.0f;
        exponent++;
    }
    
    while (mantissa < 0.0078125f && exponent > 3) { // 2^-7
        mantissa *= 256.0f;
        exponent--;
    }
    
    uint32_t mant = (uint32_t)(mantissa);
    if (exponent <= 3) {
        return mant;
    }
    
    return (exponent << 24) | (mant & 0x007fffff);
}