/*
 * PocketMiner - UI Manager Implementation
 * Screen management and user interface components
 */

#include <Arduino.h>
#include <string.h>
#include <stdlib.h>
#include "ui_manager.h"
#include "../core/task_manager.h"
#include "../devices/device_registry.h"
#include "../core/config_manager.h"
#include "../mining/miner_interface.h"

// Color schemes
const ColorScheme UIManager::DARK_THEME = {
    .primary = 0x667eea,
    .secondary = 0x1a202c,
    .text = 0xf5f5f7,
    .accent = 0x4ade80,
    .warning = 0xfbbf24,
    .error = 0xf87171,
    .success = 0x34d399,
    .darkMode = true
};

const ColorScheme UIManager::LIGHT_THEME = {
    .primary = 0x4285f4,
    .secondary = 0xf5f5f7,
    .text = 0x1a202c,
    .accent = 0x16a34a,
    .warning = 0xf59e0b,
    .error = 0xef4444,
    .success = 0x22c55e,
    .darkMode = false
};

UIManager::UIManager(DisplayInterface* display, ConfigManager* config, MiningManager* mining) 
    : _display(display), _config(config), _mining(mining),
      _currentScreen(SCREEN_MINING), _currentState(UI_STATE_NORMAL),
      _initialized(false), _hasTouchscreen(false),
      _needsRedraw(true), _lastUpdateTime(0), _touchPressed(false),
      _screenData(nullptr) {
    
    // Initialize button states
    for (int i = 0; i < 3; i++) {
        _buttons[i].x = 0;
        _buttons[i].y = 0;
        _buttons[i].pressed = false;
        _buttons[i].pressTime = 0;
        _buttons[i].lastClickTime = 0;
        _buttons[i].clickCount = 0;
    }
    
    // Initialize mining data
    memset(&_miningData, 0, sizeof(_miningData));
}

UIManager::~UIManager() {
    shutdown();
}

bool UIManager::initialize() {
    if (!_display || !_config || !_mining) {
        return false;
    }
    
    // Initialize display
    if (!_display->initialize()) {
        return false;
    }
    
    // Detect input capabilities
    detectInputCapabilities();
    
    // Initialize color scheme
    initializeColorScheme();
    
    // Set initial screen
    _currentScreen = SCREEN_MINING;
    _needsRedraw = true;
    
    _initialized = true;
    return true;
}

void UIManager::shutdown() {
    if (_display) {
        _display->shutdown();
    }
    _initialized = false;
}

void UIManager::detectInputCapabilities() {
    // Check if device has touchscreen
    const DeviceConfig& device = DeviceRegistry::getCurrentConfig();
    _hasTouchscreen = (device.input_type == INPUT_TOUCHSCREEN || 
                        device.input_type == INPUT_TOUCH_CAPACITIVE);
}

void UIManager::initializeColorScheme() {
    // Use user preference or auto-detect
    if (_config->isInverted()) {
        _colors = LIGHT_THEME;
    } else {
        _colors = DARK_THEME;
    }
}

void UIManager::setColorScheme(const ColorScheme& colors) {
    _colors = colors;
    _needsRedraw = true;
}

void UIManager::toggleDarkMode() {
    _colors.darkMode = !_colors.darkMode;
    _colors = _colors.darkMode ? DARK_THEME : LIGHT_THEME;
    _needsRedraw = true;
    
    // Save preference
    _config->setDisplayPreferences(0, 128, _colors.darkMode);
}

void UIManager::switchScreen(ScreenType screen) {
    if (_currentScreen == screen) return;
    
    startScreenTransition(_currentScreen, screen);
    _currentScreen = screen;
    _needsRedraw = true;
    
    // Clean up screen-specific data
    if (_screenData) {
        free(_screenData);
        _screenData = nullptr;
    }
}

void UIManager::update() {
    if (!_initialized) return;
    
    uint32_t currentTime = millis();
    
    // Update mining data
    updateMiningData();
    
    // Update input states
    updateInput();
    
    // Update screen transition
    if (_transition.isActive) {
        updateTransition();
        _needsRedraw = true;
    }
    
    // Redraw if needed
    if (_needsRedraw || (currentTime - _lastUpdateTime > 1000)) {
        _lastUpdateTime = currentTime;
        
        // Check if display is valid
        if (!_display) return;
        
        // Clear display
        _display->clear(_colors.secondary);
        
        // Draw based on current screen
        switch (_currentScreen) {
            case SCREEN_MINING:
                drawMiningScreen();
                break;
            case SCREEN_CONFIG:
                drawConfigScreen();
                break;
            case SCREEN_STATUS:
                drawStatusScreen();
                break;
            case SCREEN_ABOUT:
                drawAboutScreen();
                break;
        }
        
        // Handle active screen transition
        if (_transition.isActive) {
            drawTransitionEffect();
        }
        
        // Draw alert overlay if active
        if (_currentState == UI_STATE_ALERT) {
            drawAlertOverlay();
        }
        
        // Update display
        _display->update();
        _needsRedraw = false;
    }
}

void UIManager::updateMiningData() {
    MiningStats stats = _mining->getStatistics();
    
    _miningData.hashRate = stats.currentHashRate;
    _miningData.bestHashRate = stats.bestHashRate;
    _miningData.totalHashes = stats.totalHashes;
    _miningData.validShares = stats.validShares;
    _miningData.invalidShares = stats.invalidShares;
    _miningData.blockShares = stats.blockShares;
    _miningData.temperature = stats.temperature;
    _miningData.uptime = stats.runTime;
    _miningData.currentAlgorithm = _mining->getCurrentAlgorithmName();
    
    // Get pool info from config
    _miningData.currentPool = _config ? _config->getPoolUrl() : "Not configured";
}

void UIManager::updateInput() {
    // Update touch input if available
    if (_hasTouchscreen) {
        _touchX = _display->getTouchX();
        _touchY = _display->getTouchY();
        _touchPressed = (_touchX > 0 && _touchY > 0);
    }
    
    // Update button states
    updateButtonStates();
}

void UIManager::updateButtonStates() {
    const DeviceConfig& device = DeviceRegistry::getCurrentConfig();
    
    // Check each button
    for (int i = 0; i < 3; i++) {
        int buttonPin = -1;
        if (i == 0) buttonPin = device.pins.button1;
        else if (i == 1) buttonPin = device.pins.button2;
        else if (i == 2) buttonPin = device.pins.button3;
        
        if (buttonPin >= 0) {
            bool currentState = _display->isButtonPressed(i + 1);
            uint32_t currentTime = millis();
            
            // Detect press
            if (currentState && !_buttons[i].pressed) {
                _buttons[i].pressed = true;
                _buttons[i].pressTime = currentTime;
            }
            // Detect release
            else if (!currentState && _buttons[i].pressed) {
                _buttons[i].pressed = false;
                
                // Check for click (short press)
                if (currentTime - _buttons[i].pressTime < 500) {
                    // Check for double-click
                    if (currentTime - _buttons[i].lastClickTime < 300) {
                        _buttons[i].clickCount++;
                    } else {
                        _buttons[i].clickCount = 1;
                    }
                    _buttons[i].lastClickTime = currentTime;
                }
            }
        }
    }
}

bool UIManager::isButtonPressed(uint8_t button) const {
    if (button < 1 || button > 3) return false;
    return _buttons[button - 1].pressed;
}

void UIManager::drawMiningScreen() {
    // Draw header
    drawHeader("PocketMiner - Mining");
    
    // Mining statistics section
    uint16_t y = CONTENT_Y;
    
    // Hash rate display
    char hashRateStr[32];
    formatHashRate(_miningData.hashRate, hashRateStr, sizeof(hashRateStr));
    drawCenteredText("Current Hash Rate", DISPLAY_WIDTH / 2, y, 2);
    y += 25;
    drawCenteredText(hashRateStr, DISPLAY_WIDTH / 2, y, 3);  // Large text
    y += 40;
    
    // Best hash rate
    char bestHashRateStr[32];
    formatHashRate(_miningData.bestHashRate, bestHashRateStr, sizeof(bestHashRateStr));
    drawText("Best Rate:", SCREEN_MARGIN, y, 1);
    drawText(bestHashRateStr, SCREEN_MARGIN + 70, y, 1);
    y += 25;
    
    // Statistics
    char totalHashesStr[32];
    char sharesStr[32];
    formatLargeNumber(_miningData.totalHashes, totalHashesStr, sizeof(totalHashesStr));
    snprintf(sharesStr, sizeof(sharesStr), "V:%u I:%u B:%u", 
             _miningData.validShares, _miningData.invalidShares, _miningData.blockShares);
    
    drawText("Total Hashes:", SCREEN_MARGIN, y, 1);
    drawText(totalHashesStr, SCREEN_MARGIN + 100, y, 1);
    y += 20;
    drawText("Shares:", SCREEN_MARGIN, y, 1);
    drawText(sharesStr, SCREEN_MARGIN + 70, y, 1);
    y += 25;
    
    // Algorithm and pool info
    char algoInfo[64];
    snprintf(algoInfo, sizeof(algoInfo), "Algorithm: %s", _miningData.currentAlgorithm);
    drawText(algoInfo, SCREEN_MARGIN, y, 1);
    y += 20;
    
    drawText("Pool:", SCREEN_MARGIN, y, 1);
    drawText(_miningData.currentPool, SCREEN_MARGIN + 50, y, 1);
    y += 25;
    
    // Temperature gauge
    drawText("Temperature:", SCREEN_MARGIN, y, 1);
    drawTemperatureGauge(_miningData.temperature, DISPLAY_WIDTH - 80, y + 10, 30);
    
    // Uptime
    char uptimeStr[32];
    formatUptime(_miningData.uptime, uptimeStr, sizeof(uptimeStr));
    y += 40;
    drawText("Uptime:", SCREEN_MARGIN, y, 1);
    drawText(uptimeStr, SCREEN_MARGIN + 70, y, 1);
    
    // Draw footer
    drawFooter();
}

void UIManager::drawConfigScreen() {
    drawHeader("Configuration");
    
    uint16_t y = CONTENT_Y;
    drawConfigNavigation();
    
    // Configuration content area
    drawConfigContent();
    
    drawFooter();
}

void UIManager::drawConfigNavigation() {
    // Simple navigation buttons
    uint16_t y = CONTENT_Y;
    
    drawButton("WiFi Settings", SCREEN_MARGIN, y, BUTTON_WIDTH, BUTTON_HEIGHT);
    drawButton("Pool Settings", SCREEN_MARGIN + BUTTON_WIDTH + BUTTON_MARGIN, y, 
               BUTTON_WIDTH, BUTTON_HEIGHT);
    y += BUTTON_HEIGHT + BUTTON_MARGIN;
    
    drawButton("Mining Settings", SCREEN_MARGIN, y, BUTTON_WIDTH, BUTTON_HEIGHT);
    drawButton("Device Settings", SCREEN_MARGIN + BUTTON_WIDTH + BUTTON_MARGIN, y, 
               BUTTON_WIDTH, BUTTON_HEIGHT);
}

void UIManager::drawConfigContent() {
    // This would be expanded based on navigation selection
    // For now, show basic info
    uint16_t y = CONTENT_Y + 100;
    
    const char* ssid = _config->getSSID();
    const char* wallet = _config->getWallet();
    const char* cryptoName = _config->getCryptoName();
    
    drawText("Current WiFi:", SCREEN_MARGIN, y, 1);
    drawText(ssid, SCREEN_MARGIN + 100, y, 1);
    y += 25;
    
    drawText("Wallet:", SCREEN_MARGIN, y, 1);
    drawText(wallet, SCREEN_MARGIN + 100, y, 1);
    y += 25;
    
    drawText("Cryptocurrency:", SCREEN_MARGIN, y, 1);
    drawText(cryptoName, SCREEN_MARGIN + 100, y, 1);
}

void UIManager::drawStatusScreen() {
    drawHeader("Device Status");
    
    uint16_t y = CONTENT_Y;
    
    // Device info
    drawDeviceInfo();
    y += 80;
    
    // Network status
    drawNetworkStatus();
    y += 60;
    
    // Thermal status
    drawThermalStatus();
    
    drawFooter();
}

void UIManager::drawDeviceInfo() {
    // Simplified device info without DeviceRegistry dependency
    char infoStr[64];
    snprintf(infoStr, sizeof(infoStr), "Device: PocketMiner v%s", POCKETMINER_VERSION);
    drawText(infoStr, SCREEN_MARGIN, CONTENT_Y, 1);
    
    // Standard device capabilities
    char capabilitiesStr[64];
    snprintf(capabilitiesStr, sizeof(capabilitiesStr), "Expected Hash Rate: 800 KH/s");
    drawText(capabilitiesStr, SCREEN_MARGIN, CONTENT_Y + 20, 1);
    
    // Power efficiency
    snprintf(infoStr, sizeof(infoStr), "Power Efficiency: 400 KH/s/W");
    drawText(infoStr, SCREEN_MARGIN, CONTENT_Y + 40, 1);
}

void UIManager::drawNetworkStatus() {
    // Network connectivity status
    drawText("Network:", SCREEN_MARGIN, CONTENT_Y + 80, 1);
    
    // Check if we have valid WiFi config
    if (_config->isValidWiFi()) {
        drawStatusIcon(true, DISPLAY_WIDTH - 40, CONTENT_Y + 80, 20);
        drawText("Connected", DISPLAY_WIDTH - 80, CONTENT_Y + 80, 1);
    } else {
        drawStatusIcon(false, DISPLAY_WIDTH - 40, CONTENT_Y + 80, 20);
        drawText("Not Configured", DISPLAY_WIDTH - 80, CONTENT_Y + 80, 1);
    }
}

void UIManager::drawThermalStatus() {
    // Thermal monitoring
    drawText("System:", SCREEN_MARGIN, CONTENT_Y + 140, 1);
    
    if (_miningData.temperature > TEMP_WARNING_THRESHOLD) {
        drawText("WARNING", DISPLAY_WIDTH - 80, CONTENT_Y + 140, 1);
        drawStatusIcon(false, DISPLAY_WIDTH - 120, CONTENT_Y + 140, 20);
    } else {
        drawText("Normal", DISPLAY_WIDTH - 80, CONTENT_Y + 140, 1);
        drawStatusIcon(true, DISPLAY_WIDTH - 120, CONTENT_Y + 140, 20);
    }
}

void UIManager::drawAboutScreen() {
    drawHeader("About PocketMiner");
    
    uint16_t y = CONTENT_Y;
    const char* version = POCKETMINER_VERSION;
    
    // Product info
    drawCenteredText("PocketMiner", DISPLAY_WIDTH / 2, y, 3);
    y += 30;
    drawCenteredText("Multi-Cryptocurrency ESP32 Miner", DISPLAY_WIDTH / 2, y, 1);
    y += 20;
    
    // Version info
    char versionStr[64];
    snprintf(versionStr, sizeof(versionStr), "Version: %s", version);
    drawCenteredText(versionStr, DISPLAY_WIDTH / 2, y, 1);
    y += 30;
    
    // Device info
    const DeviceConfig& device = DeviceRegistry::getCurrentConfig();
    char deviceStr[64];
    snprintf(deviceStr, sizeof(deviceStr), "Device: %s %s", 
             device.manufacturer, device.name);
    drawCenteredText(deviceStr, DISPLAY_WIDTH / 2, y, 1);
    y += 30;
    
    // Hash rate capability
    char hashRateStr[64];
    snprintf(hashRateStr, sizeof(hashRateStr), "Expected: %u KH/s", device.max_hashrate_khs);
    drawCenteredText(hashRateStr, DISPLAY_WIDTH / 2, y, 1);
    
    drawFooter();
}

void UIManager::drawHeader(const char* title) {
    // Clear header area
    fillRect(0, 0, DISPLAY_WIDTH, HEADER_HEIGHT, _colors.primary);
    
    // Draw title
    drawCenteredText(title, DISPLAY_WIDTH / 2, 10, 2);
    
    // Draw separator line
    drawLine(0, HEADER_HEIGHT - 1, DISPLAY_WIDTH, HEADER_HEIGHT - 1, _colors.accent);
}

void UIManager::drawFooter() {
    // Footer area
    uint16_t footerY = DISPLAY_HEIGHT - FOOTER_HEIGHT;
    
    // Draw separator
    drawLine(0, footerY, DISPLAY_WIDTH, footerY, _colors.accent);
    
    // Screen navigation hints
    if (_hasTouchscreen) {
        drawText("Touch to navigate", SCREEN_MARGIN, footerY + 8, 1);
    } else {
        drawText("Buttons: Navigate/Back", SCREEN_MARGIN, footerY + 8, 1);
    }
    
    // Current screen indicator
    char screenStr[32];
    switch (_currentScreen) {
        case SCREEN_MINING: strcpy(screenStr, "Mining"); break;
        case SCREEN_CONFIG: strcpy(screenStr, "Config"); break;
        case SCREEN_STATUS: strcpy(screenStr, "Status"); break;
        case SCREEN_ABOUT: strcpy(screenStr, "About"); break;
    }
    drawText(screenStr, DISPLAY_WIDTH - 80, footerY + 8, 1);
}

void UIManager::formatHashRate(float hashRate, char* buffer, size_t bufferSize) {
    if (hashRate < 1000) {
        snprintf(buffer, bufferSize, "%.1f H/s", hashRate);
    } else {
        snprintf(buffer, bufferSize, "%.2f KH/s", hashRate / 1000.0f);
    }
}

void UIManager::formatLargeNumber(uint64_t number, char* buffer, size_t bufferSize) {
    if (number < 1000000) {
        snprintf(buffer, bufferSize, "%llu", number);
    } else if (number < 1000000000) {
        snprintf(buffer, bufferSize, "%.1fM", number / 1000000.0f);
    } else if (number < 1000000000000) {
        snprintf(buffer, bufferSize, "%.1fB", number / 1000000000.0f);
    } else {
        snprintf(buffer, bufferSize, "%.1fT", number / 1000000000000.0f);
    }
}

void UIManager::formatTime(uint32_t seconds, char* buffer, size_t bufferSize) {
    uint32_t hours = seconds / 3600;
    uint32_t minutes = (seconds % 3600) / 60;
    uint32_t secs = seconds % 60;
    
    snprintf(buffer, bufferSize, "%02u:%02u:%02u", hours, minutes, secs);
}

void UIManager::formatUptime(uint32_t uptime, char* buffer, size_t bufferSize) {
    uint32_t days = uptime / 86400;
    uint32_t hours = (uptime % 86400) / 3600;
    uint32_t minutes = (uptime % 3600) / 60;
    
    if (days > 0) {
        snprintf(buffer, bufferSize, "%ud %02uh %02um", days, hours, minutes);
    } else {
        snprintf(buffer, bufferSize, "%02uh %02um", hours, minutes);
    }
}

// Drawing primitives (delegated to display interface)
void UIManager::drawCenteredText(const char* text, uint16_t cx, uint16_t cy, uint8_t size) {
    _display->drawCenteredText(text, cx, cy, _colors.text, size);
}

void UIManager::drawText(const char* text, uint16_t x, uint16_t y, uint8_t size) {
    _display->drawText(text, x, y, _colors.text, size);
}

void UIManager::drawPixel(uint16_t x, uint16_t y, uint32_t color) {
    _display->drawPixel(x, y, color);
}

void UIManager::drawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint32_t color) {
    _display->drawLine(x1, y1, x2, y2, color);
}

void UIManager::drawRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color, bool filled) {
    if (filled) {
        fillRect(x, y, width, height, color);
    } else {
        _display->drawRect(x, y, width, height, color);
    }
}

void UIManager::fillRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color) {
    _display->fillRect(x, y, width, height, color);
}

void UIManager::drawCircle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color, bool filled) {
    if (filled) {
        _display->fillCircle(cx, cy, radius, color);
    } else {
        _display->drawCircle(cx, cy, radius, color);
    }
}

void UIManager::fillCircle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color) {
    _display->fillCircle(cx, cy, radius, color);
}

void UIManager::drawButton(const char* text, uint16_t x, uint16_t y, uint16_t width, uint16_t height, bool selected) {
    // Button background
    uint32_t bgColor = selected ? _colors.primary : _colors.secondary;
    uint32_t textColor = selected ? _colors.secondary : _colors.text;
    
    fillRect(x, y, width, height, bgColor);
    drawRect(x, y, width, height, _colors.text);
    
    // Button text
    _display->drawCenteredText(text, x + width / 2, y + height / 2, textColor, 1);
}

void UIManager::drawStatusIcon(bool success, uint16_t x, uint16_t y, uint16_t size) {
    uint32_t color = success ? _colors.success : _colors.error;
    
    // Draw a simple status indicator
    if (success) {
        // Checkmark
        drawLine(x, y + size/3, x + size/3, y + 2*size/3, color);
        drawLine(x, y + 2*size/3, x + 2*size/3, y + size, color);
        drawLine(x + 2*size/3, y + size, x + size, y + size, color);
        drawLine(x, y + size, x, y, color);
    } else {
        // X mark
        drawLine(x, y, x + size, y + size, color);
        drawLine(x + size, y, x, y + size, color);
    }
}

void UIManager::drawTemperatureGauge(float temperature, uint16_t x, uint16_t y, uint16_t radius) {
    // Draw gauge background
    drawCircle(x, y, radius, _colors.secondary);
    drawCircle(x, y, radius, _colors.text);
    
    // Determine color based on temperature
    uint32_t gaugeColor;
    if (temperature > TEMP_CRITICAL_THRESHOLD) {
        gaugeColor = _colors.error;
    } else if (temperature > TEMP_WARNING_THRESHOLD) {
        gaugeColor = _colors.warning;
    } else {
        gaugeColor = _colors.success;
    }
    
    // Draw gauge fill
    float tempRange = TEMP_CRITICAL_THRESHOLD - 0;  // Max reasonable temp
    float fillPercent = (temperature / tempRange) * 180;  // 180 degrees max
    
    if (fillPercent > 0 && fillPercent <= 180) {
        _display->fillArc(x, y, radius, 270, fillPercent, gaugeColor);
    }
    
    // Draw center text
    char tempStr[16];
    snprintf(tempStr, sizeof(tempStr), "%.1f°C", temperature);
    drawCenteredText(tempStr, x, y + radius + 10, _colors.text, 1);
}

void UIManager::drawAlertOverlay() {
    // Semi-transparent overlay
    fillRect(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, 0x80000000 | _colors.secondary);
    
    // Alert box
    uint16_t boxWidth = DISPLAY_WIDTH * 0.8;
    uint16_t boxHeight = DISPLAY_HEIGHT * 0.3;
    uint16_t boxX = (DISPLAY_WIDTH - boxWidth) / 2;
    uint16_t boxY = (DISPLAY_HEIGHT - boxHeight) / 2;
    
    fillRect(boxX, boxY, boxWidth, boxHeight, _colors.primary);
    drawRect(boxX, boxY, boxWidth, boxHeight, _colors.accent);
    
    // Alert text (placeholder - would be managed by alert system)
    drawCenteredText("Alert Message", DISPLAY_WIDTH / 2, boxY + boxHeight / 2, _colors.text, 2);
}

void UIManager::showAlert(const char* title, const char* message, uint32_t duration) {
    _currentState = UI_STATE_ALERT;
    _needsRedraw = true;
    // In full implementation, this would set a timer to hide the alert
}

void UIManager::hideAlert() {
    _currentState = UI_STATE_NORMAL;
    _needsRedraw = true;
}

void UIManager::startScreenTransition(ScreenType from, ScreenType to, uint32_t duration) {
    _transition.fromScreen = from;
    _transition.toScreen = to;
    _transition.startTime = millis();
    _transition.duration = duration;
    _transition.isActive = true;
}

void UIManager::updateTransition() {
    if (!_transition.isActive) return;
    
    uint32_t elapsed = millis() - _transition.startTime;
    if (elapsed >= _transition.duration) {
        _transition.isActive = false;
    }
}

void UIManager::drawTransitionEffect() {
    if (!_transition.isActive) return;
    
    uint32_t elapsed = millis() - _transition.startTime;
    uint8_t progress = (elapsed * 255) / _transition.duration;
    
    if (progress > 255) progress = 255;
    
    // Simple fade effect
    uint32_t overlayColor = (255 - progress) << 24;  // Alpha based on progress
    fillRect(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT, overlayColor);
}

void UIManager::forceRedraw() {
    _needsRedraw = true;
}