/*
 * PocketMiner - Display Interface Implementation
 */

#include "display_interface.h"
#include "../core/config.h"

// Display factory implementation
DisplayInterface* DisplayFactory::createDisplay(PocketMiner::DisplayType type) {
    switch (type) {
        case PocketMiner::DisplayType::TFT:
            // Create TFT display
            return new TFTDisplay();
            
        case PocketMiner::DisplayType::OLED:
            // OLED not implemented yet
            return nullptr;
            
        case PocketMiner::DisplayType::EINK:
            // E-Ink not implemented yet
            return nullptr;
            
        default:
            return nullptr;
    }
}

bool DisplayFactory::isSupported(PocketMiner::DisplayType type) {
    return type == PocketMiner::DisplayType::TFT; // Only TFT supported for now
}

std::vector<PocketMiner::DisplayType> DisplayFactory::getSupportedTypes() {
    std::vector<PocketMiner::DisplayType> types;
    types.push_back(PocketMiner::DisplayType::TFT);
    return types;
}

// Color conversion utilities
uint16_t DisplayInterface::color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

uint32_t DisplayInterface::rgb565to888(uint16_t rgb565) {
    uint8_t r = ((rgb565 >> 11) & 0x1F) * 255 / 31;
    uint8_t g = ((rgb565 >> 5) & 0x3F) * 255 / 63;
    uint8_t b = (rgb565 & 0x1F) * 255 / 31;
    
    return (r << 16) | (g << 8) | b;
}

void DisplayInterface::rgb565to888(uint16_t rgb565, uint8_t* r, uint8_t* g, uint8_t* b) {
    *r = ((rgb565 >> 11) & 0x1F) * 255 / 31;
    *g = ((rgb565 >> 5) & 0x3F) * 255 / 63;
    *b = (rgb565 & 0x1F) * 255 / 31;
}

// Base DisplayInterface implementation
DisplayInterface::DisplayInterface() : _type(PocketMiner::DisplayType::UNKNOWN), 
                                   _width(0), _height(0), _colorDepth(0),
                                   _hasTouchSupport(false), _hasBacklightSupport(false),
                                   _power(false), _brightness(128),
                                   _rotation(0), _inverted(false) {
}

DisplayInterface::~DisplayInterface() {
}

bool DisplayInterface::begin() {
    _power = true;
    return true;
}

void DisplayInterface::end() {
    _power = false;
}

bool DisplayInterface::clear() {
    return true;
}

bool DisplayInterface::drawPixel(int16_t x, int16_t y, uint16_t color) {
    return true;
}

bool DisplayInterface::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
    return true;
}

bool DisplayInterface::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    return true;
}

bool DisplayInterface::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    return true;
}

bool DisplayInterface::drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color) {
    return true;
}

bool DisplayInterface::fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color) {
    return true;
}

bool DisplayInterface::drawText(int16_t x, int16_t y, const char* text, uint16_t color, uint16_t bgColor) {
    return true;
}

bool DisplayInterface::drawBitmap(int16_t x, int16_t y, const uint8_t* bitmap, int16_t w, int16_t h, uint16_t color) {
    return true;
}

PocketMiner::DisplayType DisplayInterface::getType() const {
    return _type;
}

int16_t DisplayInterface::getWidth() const {
    return _width;
}

int16_t DisplayInterface::getHeight() const {
    return _height;
}

uint16_t DisplayInterface::getColorDepth() const {
    return _colorDepth;
}

bool DisplayInterface::hasTouch() const {
    return _hasTouchSupport;
}

bool DisplayInterface::hasBacklight() const {
    return _hasBacklightSupport;
}

bool DisplayInterface::setRotation(uint8_t rotation) {
    _rotation = rotation % 4;
    return true;
}

uint8_t DisplayInterface::getRotation() const {
    return _rotation;
}

bool DisplayInterface::setBrightness(uint8_t brightness) {
    _brightness = brightness;
    return true;
}

uint8_t DisplayInterface::getBrightness() const {
    return _brightness;
}

bool DisplayInterface::setInvert(bool invert) {
    _inverted = invert;
    return true;
}

bool DisplayInterface::isInverted() const {
    return _inverted;
}

bool DisplayInterface::setPower(bool power) {
    _power = power;
    return true;
}

bool DisplayInterface::isPowered() const {
    return _power;
}

bool DisplayInterface::getTouchPoint(uint16_t* x, uint16_t* y) {
    if (!hasTouch() || !x || !y) {
        return false;
    }
    return false;
}

bool DisplayInterface::isTouchPressed() {
    if (!hasTouch()) {
        return false;
    }
    return false;
}

uint8_t DisplayInterface::getTouchPoints() const {
    return hasTouch() ? 1 : 0;
}

bool DisplayInterface::setTouchThreshold(uint16_t threshold) {
    return true;
}

bool DisplayInterface::beginUpdate() {
    return true;
}

bool DisplayInterface::endUpdate() {
    return true;
}

bool DisplayInterface::flush() {
    return true;
}

bool DisplayInterface::enableAnimation(bool enable) {
    return true;
}

bool DisplayInterface::setFPS(uint8_t fps) {
    return true;
}

bool DisplayInterface::isAnimating() const {
    return false;
}

uint32_t DisplayInterface::getFrameTime() const {
    return 0;
}

uint32_t DisplayInterface::getDrawTime() const {
    return 0;
}

uint32_t DisplayInterface::getTotalFrames() const {
    return 0;
}

bool DisplayInterface::setTextColor(uint16_t color, uint16_t bgColor) {
    return true;
}

bool DisplayInterface::setTextSize(uint8_t size) {
    return true;
}

bool DisplayInterface::setFont(const uint8_t* font) {
    return true;
}

bool DisplayInterface::setTextWrap(bool wrap) {
    return true;
}

bool DisplayInterface::setCursor(int16_t x, int16_t y) {
    return true;
}

void DisplayInterface::update() {
}

bool DisplayInterface::handleEvents() {
    return true;
}

void DisplayInterface::powerSave() {
    setBrightness(50);
}

void DisplayInterface::wakeUp() {
    setBrightness(255);
}

bool DisplayInterface::selfTest() {
    return true;
}

String DisplayInterface::getDiagnosticsJSON() const {
    String json = "{";
    json += "\"type\":" + String((int)_type) + ",";
    json += "\"width\":" + String(_width) + ",";
    json += "\"height\":" + String(_height) + ",";
    json += "\"color_depth\":" + String(_colorDepth) + ",";
    json += "\"touch\":" + String(hasTouch() ? "true" : "false") + ",";
    json += "\"backlight\":" + String(hasBacklight() ? "true" : "false") + ",";
    json += "\"power\":" + String(_power ? "true" : "false") + ",";
    json += "\"brightness\":" + String(_brightness) + ",";
    json += "\"rotation\":" + String(_rotation) + ",";
    json += "\"inverted\":" + String(_inverted ? "true" : "false") + "";
    json += "}";
    return json;
}