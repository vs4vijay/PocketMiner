/*
 * PocketMiner - Simple Test Compilation
 * This file tests basic compilation without all features
 */

#include <Arduino.h>
#include <WiFi.h>
#include <vector>

// Basic test function
void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("PocketMiner Test Starting...");
    
    // Test basic functionality
    Serial.printf("Chip Model: %s\\n", ESP.getChipModel());
    Serial.printf("CPU Cores: %u\\n", ESP.getChipCores());
    Serial.printf("CPU Frequency: %u MHz\\n", ESP.getCpuFreqMHz());
    Serial.printf("Flash Size: %u MB\\n", ESP.getFlashChipSize() / (1024 * 1024));
    Serial.printf("Free Heap: %u KB\\n", ESP.getFreeHeap() / 1024);
    
    Serial.println("PocketMiner Test Complete!");
}

void loop() {
    delay(1000);
    Serial.printf("Uptime: %lu ms, Free Heap: %u bytes\\n", 
                millis(), ESP.getFreeHeap());
}