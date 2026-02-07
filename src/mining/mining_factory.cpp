/*
 * PocketMiner - Mining Factory Implementation
 */

#include "miner_interface.h"
#include "sha256/sha256_miner.h"
#include <Arduino.h>

// MiningFactory implementation
MiningInterface* MiningFactory::createMiner(MiningAlgorithm algorithm) {
    switch (algorithm) {
        case ALGO_SHA256:
            return new SHA256Miner();
        case ALGO_SCRYPT:
            Serial.println("[MINING] Scrypt miner not implemented");
            return nullptr;
        case ALGO_ETHASH:
            Serial.println("[MINING] Ethash miner not implemented");
            return nullptr;
        case ALGO_KAWPOW:
            Serial.println("[MINING] KawPoW miner not implemented");
            return nullptr;
        case ALGO_RANDOMX:
            Serial.println("[MINING] RandomX miner not implemented");
            return nullptr;
        default:
            Serial.println("[MINING] Unknown algorithm");
            return nullptr;
    }
}

const char* MiningFactory::getAlgorithmName(MiningAlgorithm algorithm) {
    switch (algorithm) {
        case ALGO_SHA256:
            return "SHA256";
        case ALGO_SCRYPT:
            return "Scrypt";
        case ALGO_ETHASH:
            return "Ethash";
        case ALGO_KAWPOW:
            return "KawPoW";
        case ALGO_RANDOMX:
            return "RandomX";
        default:
            return "Unknown";
    }
}

const char* MiningFactory::getCurrencyName(MiningAlgorithm algorithm) {
    switch (algorithm) {
        case ALGO_SHA256:
            return "Bitcoin";
        case ALGO_SCRYPT:
            return "Litecoin";
        case ALGO_ETHASH:
            return "Ethereum";
        case ALGO_KAWPOW:
            return "Ravencoin";
        case ALGO_RANDOMX:
            return "Monero";
        default:
            return "Unknown";
    }
}

bool MiningFactory::isAlgorithmSupported(MiningAlgorithm algorithm) {
    return algorithm == ALGO_SHA256; // Only SHA256 is implemented for now
}

void MiningFactory::listSupportedAlgorithms() {
    Serial.println("[MINING] Supported algorithms:");
    for (int i = 0; i < ALGO_COUNT; i++) {
        MiningAlgorithm algo = static_cast<MiningAlgorithm>(i);
        if (isAlgorithmSupported(algo)) {
            Serial.printf("  %s - %s\n", getAlgorithmName(algo), getCurrencyName(algo));
        }
    }
}

MiningAlgorithm MiningFactory::getDefaultAlgorithm() {
    return ALGO_SHA256;
}