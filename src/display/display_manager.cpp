/*
 * PocketMiner - Display Manager Implementation
 */

#include "display_manager.h"
#include "drivers/tft_display.h"
#include <cstring>

// Global instance
DisplayManager* g_displayManager = nullptr;

DisplayManager::DisplayManager() : _initialized(false), _currentDisplay(nullptr) {
}

DisplayManager::~DisplayManager() {
    end();
}

bool DisplayManager::begin() {
    if (_initialized) {
        return true;
    }
    
    Serial.println("[DISPLAY] Display manager initializing...");
    
    // Auto-detect display type
    if (!autoDetectDisplay()) {
        Serial.println("[DISPLAY] No display detected, running in headless mode");
        _initialized = true;
        return true;
    }
    
    // Initialize display
    if (!initializeDisplay()) {
        Serial.println("[DISPLAY] Failed to initialize display");
        return false;
    }
    
    _initialized = true;
    Serial.printf("[DISPLAY] Display manager initialized with %s\\n", getCurrentDisplayName());
    return true;
}

void DisplayManager::end() {
    if (!_initialized) {
        return;
    }
    
    cleanupDisplay();
    _initialized = false;
    Serial.println("[DISPLAY] Display manager stopped");
}

bool DisplayManager::autoDetectDisplay() {
    PocketMiner::DisplayType detectedType = detectDisplayType();
    
    if (detectedType == PocketMiner::DisplayType::UNKNOWN) {
        return false;
    }
    
    return setDisplayType(detectedType);
}

PocketMiner::DisplayType DisplayManager::detectDisplayType() {
    Serial.println("[DISPLAY] Detecting display type...");
    
    // Check for known display types
    if (isTFTDisplay()) {
        Serial.println("[DISPLAY] TFT display detected");
        return PocketMiner::DisplayType::TFT;
    }
    
    if (isOLEDDisplay()) {
        Serial.println("[DISPLAY] OLED display detected");
        return PocketMiner::DisplayType::OLED;
    }
    
    if (isEInkDisplay()) {
        Serial.println("[DISPLAY] E-Ink display detected");
        return PocketMiner::DisplayType::EINK;
    }
    
    Serial.println("[DISPLAY] Unknown display type");
    return PocketMiner::DisplayType::UNKNOWN;
}

bool DisplayManager::isTFTDisplay() {
    // Check for common TFT display controllers
    // This would involve I2C/SPI scanning for known controllers
    // For now, assume TFT if we have enough pins and common resolution
    return true; // Simplified for implementation
}

bool DisplayManager::isOLEDDisplay() {
    // Check for OLED displays (SSD1306, SH1106, etc.)
    return false; // Not implemented
}

bool DisplayManager::isEInkDisplay() {
    // Check for E-Ink displays
    return false; // Not implemented
}

bool DisplayManager::setDisplayType(PocketMiner::DisplayType type) {
    if (_currentDisplay) {
        cleanupDisplay();
    }
    
    _currentDisplay = createDisplay(type);
    if (!_currentDisplay) {
        return false;
    }
    
    Serial.printf("[DISPLAY] Display type set to: %d\\n", (int)type);
    return true;
}

bool DisplayManager::registerDisplay(DisplayInterface* display) {
    if (!display) {
        return false;
    }
    
    _availableDisplays.push_back(display);
    return true;
}

bool DisplayManager::unregisterDisplay(DisplayInterface* display) {
    for (auto it = _availableDisplays.begin(); it != _availableDisplays.end(); ++it) {
        if (*it == display) {
            _availableDisplays.erase(it);
            return true;
        }
    }
    return false;
}

PocketMiner::DisplayType DisplayManager::getCurrentDisplayType() const {
    if (!_currentDisplay) {
        return PocketMiner::DisplayType::UNKNOWN;
    }
    
    return _currentDisplay->getType();
}

const char* DisplayManager::getCurrentDisplayName() const {
    if (!_currentDisplay) {
        return "None";
    }
    
    return _currentDisplay->getName();
}

bool DisplayManager::setConfig(const PocketMiner::DisplayConfig& config) {
    _config = config;
    
    if (!_currentDisplay) {
        return false;
    }
    
    // Apply configuration
    setBrightness(config.brightness);
    setRotation(config.rotation);
    setInvert(config.invertColors);
    
    Serial.println("[DISPLAY] Configuration applied");
    return true;
}

bool DisplayManager::initializeDisplay() {
    if (!_currentDisplay) {
        return false;
    }
    
    if (!_currentDisplay->begin()) {
        return false;
    }
    
    // Apply initial configuration
    setBrightness(_config.brightness);
    setRotation(_config.rotation);
    setInvert(_config.invertColors);
    
    // Clear screen
    clear();
    
    return true;
}

void DisplayManager::cleanupDisplay() {
    if (_currentDisplay) {
        _currentDisplay->end();
        delete _currentDisplay;
        _currentDisplay = nullptr;
    }
}

// Display operations
bool DisplayManager::clear() {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->clear();
}

bool DisplayManager::fillScreen(uint16_t color) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->fillScreen(color);
}

bool DisplayManager::drawPixel(int16_t x, int16_t y, uint16_t color) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->drawPixel(x, y, color);
}

bool DisplayManager::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->drawLine(x0, y0, x1, y1, color);
}

bool DisplayManager::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->drawRect(x, y, w, h, color);
}

bool DisplayManager::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->fillRect(x, y, w, h, color);
}

bool DisplayManager::drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->drawCircle(x0, y0, r, color);
}

bool DisplayManager::fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->fillCircle(x0, y0, r, color);
}

bool DisplayManager::drawText(int16_t x, int16_t y, const char* text, uint16_t color, uint16_t bgColor) {
    if (!_currentDisplay || !text) {
        return false;
    }
    
    return _currentDisplay->drawText(x, y, text, color, bgColor);
}

bool DisplayManager::drawBitmap(int16_t x, int16_t y, const uint8_t* bitmap, int16_t w, int16_t h, uint16_t color) {
    if (!_currentDisplay || !bitmap) {
        return false;
    }
    
    return _currentDisplay->drawBitmap(x, y, bitmap, w, h, color);
}

// Display properties
int16_t DisplayManager::getWidth() const {
    if (!_currentDisplay) {
        return 0;
    }
    
    return _currentDisplay->getWidth();
}

int16_t DisplayManager::getHeight() const {
    if (!_currentDisplay) {
        return 0;
    }
    
    return _currentDisplay->getHeight();
}

uint16_t DisplayManager::getColorDepth() const {
    if (!_currentDisplay) {
        return 0;
    }
    
    return _currentDisplay->getColorDepth();
}

bool DisplayManager::hasTouch() const {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->hasTouch();
}

bool DisplayManager::hasBacklight() const {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->hasBacklight();
}

// Display configuration
bool DisplayManager::setRotation(uint8_t rotation) {
    if (!_currentDisplay) {
        return false;
    }
    
    _config.rotation = rotation % 4;
    return _currentDisplay->setRotation(_config.rotation);
}

bool DisplayManager::setBrightness(uint8_t brightness) {
    if (!_currentDisplay) {
        return false;
    }
    
    _config.brightness = brightness;
    return _currentDisplay->setBrightness(brightness);
}

bool DisplayManager::setInvert(bool invert) {
    if (!_currentDisplay) {
        return false;
    }
    
    _config.invertColors = invert;
    return _currentDisplay->setInvert(invert);
}

bool DisplayManager::setContrast(uint8_t contrast) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->setContrast(contrast);
}

bool DisplayManager::setPower(bool power) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->setPower(power);
}

// Touch operations
bool DisplayManager::getTouchPoint(uint16_t* x, uint16_t* y) {
    if (!_currentDisplay || !hasTouch() || !x || !y) {
        return false;
    }
    
    return _currentDisplay->getTouchPoint(x, y);
}

bool DisplayManager::isTouchPressed() {
    if (!_currentDisplay || !hasTouch()) {
        return false;
    }
    
    return _currentDisplay->isTouchPressed();
}

uint8_t DisplayManager::getTouchPoints() const {
    if (!_currentDisplay || !hasTouch()) {
        return 0;
    }
    
    return _currentDisplay->getTouchPoints();
}

bool DisplayManager::setTouchThreshold(uint16_t threshold) {
    if (!_currentDisplay || !hasTouch()) {
        return false;
    }
    
    return _currentDisplay->setTouchThreshold(threshold);
}

// Batch operations
bool DisplayManager::beginUpdate() {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->beginUpdate();
}

bool DisplayManager::endUpdate() {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->endUpdate();
}

bool DisplayManager::flush() {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->flush();
}

// Animation support
bool DisplayManager::enableAnimation(bool enable) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->enableAnimation(enable);
}

bool DisplayManager::setFPS(uint8_t fps) {
    if (!_currentDisplay) {
        return false;
    }
    
    _config.refreshRate = fps;
    return _currentDisplay->setFPS(fps);
}

bool DisplayManager::isAnimating() const {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->isAnimating();
}

// Performance monitoring
uint32_t DisplayManager::getFrameTime() const {
    if (!_currentDisplay) {
        return 0;
    }
    
    return _currentDisplay->getFrameTime();
}

uint32_t DisplayManager::getDrawTime() const {
    if (!_currentDisplay) {
        return 0;
    }
    
    return _currentDisplay->getDrawTime();
}

uint32_t DisplayManager::getTotalFrames() const {
    if (!_currentDisplay) {
        return 0;
    }
    
    return _currentDisplay->getTotalFrames();
}

// Display information
void DisplayManager::printDisplayInfo() const {
    Serial.println("\\n=== Display Information ===");
    Serial.printf("Display: %s\\n", getCurrentDisplayName());
    Serial.printf("Resolution: %dx%d\\n", getWidth(), getHeight());
    Serial.printf("Color Depth: %u bits\\n", getColorDepth());
    Serial.printf("Touch: %s\\n", hasTouch() ? "Yes" : "No");
    Serial.printf("Backlight: %s\\n", hasBacklight() ? "Yes" : "No");
    Serial.printf("Rotation: %u\\n", _config.rotation);
    Serial.printf("Brightness: %u%%\\n", _config.brightness);
    Serial.printf("Inverted: %s\\n", _config.invertColors ? "Yes" : "No");
    Serial.println("=========================\\n");
}

String DisplayManager::getDisplayInfoJSON() const {
    String json = "{";
    json += "\"display\":\"" + String(getCurrentDisplayName()) + "\",";
    json += "\"width\":" + String(getWidth()) + ",";
    json += "\"height\":" + String(getHeight()) + ",";
    json += "\"color_depth\":" + String(getColorDepth()) + ",";
    json += "\"touch\":" + String(hasTouch() ? "true" : "false") + ",";
    json += "\"backlight\":" + String(hasBacklight() ? "true" : "false") + ",";
    json += "\"rotation\":" + String(_config.rotation) + ",";
    json += "\"brightness\":" + String(_config.brightness) + ",";
    json += "\"inverted\":" + String(_config.invertColors ? "true" : "false") + "";
    json += "}";
    
    return json;
}

// Text rendering
bool DisplayManager::setTextColor(uint16_t color, uint16_t bgColor) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->setTextColor(color, bgColor);
}

bool DisplayManager::setTextSize(uint8_t size) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->setTextSize(size);
}

bool DisplayManager::setFont(const uint8_t* font) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->setFont(font);
}

bool DisplayManager::setTextWrap(bool wrap) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->setTextWrap(wrap);
}

bool DisplayManager::setCursor(int16_t x, int16_t y) {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->setCursor(x, y);
}

// Graphics utilities
uint16_t DisplayManager::color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

uint32_t DisplayManager::rgb565to888(uint16_t rgb565) {
    uint8_t r = ((rgb565 >> 11) & 0x1F) * 255 / 31;
    uint8_t g = ((rgb565 >> 5) & 0x3F) * 255 / 63;
    uint8_t b = (rgb565 & 0x1F) * 255 / 31;
    
    return (r << 16) | (g << 8) | b;
}

void DisplayManager::rgb565to888(uint16_t rgb565, uint8_t* r, uint8_t* g, uint8_t* b) {
    *r = ((rgb565 >> 11) & 0x1F) * 255 / 31;
    *g = ((rgb565 >> 5) & 0x3F) * 255 / 63;
    *b = (rgb565 & 0x1F) * 255 / 31;
}

// System integration
void DisplayManager::update() {
    if (_currentDisplay) {
        _currentDisplay->update();
    }
}

bool DisplayManager::handleEvents() {
    if (!_currentDisplay) {
        return false;
    }
    
    return _currentDisplay->handleEvents();
}

void DisplayManager::powerSave() {
    if (_currentDisplay) {
        _currentDisplay->powerSave();
    }
}

void DisplayManager::wakeUp() {
    if (_currentDisplay) {
        _currentDisplay->wakeUp();
    }
}

// Debug and diagnostics
void DisplayManager::printDiagnostics() const {
    Serial.println("\\n=== Display Diagnostics ===");
    printDisplayInfo();
    
    if (_currentDisplay) {
        _currentDisplay->printDiagnostics();
    }
    
    Serial.println("===========================\\n");
}

bool DisplayManager::runSelfTest() {
    if (!_currentDisplay) {
        return false;
    }
    
    Serial.println("[DISPLAY] Running display self-test...");
    
    bool result = _currentDisplay->selfTest();
    
    if (result) {
        Serial.println("[DISPLAY] Self-test passed");
    } else {
        Serial.println("[DISPLAY] Self-test failed");
    }
    
    return result;
}

String DisplayManager::getDiagnosticsJSON() const {
    String json = getDisplayInfoJSON();
    
    if (_currentDisplay) {
        json += ",\"display_diagnostics\":" + _currentDisplay->getDiagnosticsJSON();
    }
    
    return json;
}

// Factory methods
DisplayInterface* DisplayManager::createDisplay(PocketMiner::DisplayType type) {
    switch (type) {
        case PocketMiner::DisplayType::TFT:
            return new TFTDisplay();
        case PocketMiner::DisplayType::OLED:
            // OLED display not implemented yet
            Serial.println("[DISPLAY] OLED display not implemented");
            return nullptr;
        case PocketMiner::DisplayType::EINK:
            // E-Ink display not implemented yet
            Serial.println("[DISPLAY] E-Ink display not implemented");
            return nullptr;
        default:
            Serial.println("[DISPLAY] Unknown display type");
            return nullptr;
    }
}

std::vector<PocketMiner::DisplayType> DisplayManager::getSupportedDisplays() {
    std::vector<PocketMiner::DisplayType> types;
    types.push_back(PocketMiner::DisplayType::TFT);
    // Add other types as they are implemented
    return types;
}

bool DisplayManager::isSupported(PocketMiner::DisplayType type) {
    auto supported = getSupportedDisplays();
    return std::find(supported.begin(), supported.end(), type) != supported.end();
}