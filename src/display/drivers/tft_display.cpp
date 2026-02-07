#include "tft_display.h"
#include <Arduino.h>

TFTDisplay::TFTDisplay(int16_t width, int16_t height) :
    _tft(nullptr),
    _width(width),
    _height(height),
    _rotation(0),
    _initialized(false),
    _brightness(100),
    _textColor(0xFFFF),
    _textBgColor(0x0000),
    _textSize(1),
    _cursorX(0),
    _cursorY(0) {
}

TFTDisplay::~TFTDisplay() {
    if (_tft) {
        delete _tft;
    }
}

bool TFTDisplay::initialize() {
    Serial.println("[TFT] Initializing TFT display...");
    
    // Create TFT instance
    _tft = new TFT_eSPI();
    
    // Initialize TFT
    _tft->init();
    
    // Set rotation based on physical orientation
    setRotation(_rotation);
    
    // Clear screen
    _tft->fillScreen(TFT_BLACK);
    
    _initialized = true;
    
    Serial.printf("[TFT] Display initialized (%dx%d)\n", _width, _height);
    return true;
}

DisplayCapabilities TFTDisplay::getCapabilities() const {
    DisplayCapabilities caps;
    caps.type = DisplayType::TFT;
    caps.width = _width;
    caps.height = _height;
    caps.colorDepth = 16; // RGB565
    caps.hasTouch = false;
    caps.hasBacklight = true;
    caps.supportsRotation = true;
    caps.bufferSize = _width * _height * 2; // RGB565
    caps.maxFPS = 30;
    caps.hasHardwareAcceleration = true;
    caps.supportsPartialUpdate = true;
    
    return caps;
}

void TFTDisplay::clear(uint32_t color) {
    if (!_initialized || !_tft) return;
    _tft->fillScreen((uint16_t)color);
}

void TFTDisplay::setPower(bool on) {
    if (!_initialized || !_tft) return;
    
    if (on) {
        _tft->writecommand(0x29); // Display on
        setBrightness(_brightness);
    } else {
        _tft->writecommand(0x28); // Display off
    }
}

void TFTDisplay::setBrightness(uint8_t brightness) {
    if (!_initialized || !_tft) return;
    
    _brightness = brightness;
    
    // Map brightness to PWM value (0-255)
    uint8_t pwmValue = (brightness * 255) / 100;
    
    // Set backlight PWM (implementation depends on hardware)
    // This would need to be implemented based on the specific board
    Serial.printf("[TFT] Brightness set to %d%%\n", brightness);
}

void TFTDisplay::drawPixel(uint16_t x, uint16_t y, uint32_t color) {
    if (!_initialized || !_tft) return;
    
    // Check bounds
    if (x >= (uint16_t)_width || y >= (uint16_t)_height) return;
    
    _tft->drawPixel((int16_t)x, (int16_t)y, (uint16_t)color);
}

void TFTDisplay::drawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint32_t color) {
    if (!_initialized || !_tft) return;
    _tft->drawLine((int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2, (uint16_t)color);
}

void TFTDisplay::drawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color, uint16_t thickness) {
    if (!_initialized || !_tft) return;
    
    for (uint16_t i = 0; i < thickness; i++) {
        _tft->drawRect((int16_t)(x - i), (int16_t)(y - i), (int16_t)(w + 2 * i), (int16_t)(h + 2 * i), (uint16_t)color);
    }
}

void TFTDisplay::fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color) {
    if (!_initialized || !_tft) return;
    _tft->fillRect((int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, (uint16_t)color);
}

void TFTDisplay::drawCircle(uint16_t x, uint16_t y, uint16_t r, uint32_t color, uint16_t thickness) {
    if (!_initialized || !_tft) return;
    
    for (uint16_t i = 0; i < thickness; i++) {
        _tft->drawCircle((int16_t)x, (int16_t)y, (int16_t)(r + i), (uint16_t)color);
    }
}

void TFTDisplay::fillCircle(uint16_t x, uint16_t y, uint16_t r, uint32_t color) {
    if (!_initialized || !_tft) return;
    _tft->fillCircle((int16_t)x, (int16_t)y, (int16_t)r, (uint16_t)color);
}

void TFTDisplay::drawText(uint16_t x, uint16_t y, const char* text, uint32_t color, uint8_t size, uint8_t font) {
    if (!_initialized || !_tft || !text) return;
    
    _tft->setTextSize((int16_t)size);
    _tft->setTextColor((uint16_t)color);
    _tft->setCursor((int16_t)x, (int16_t)y);
    _tft->print(text);
}

void TFTDisplay::getTextBounds(const char* text, int16_t x, int16_t y, int16_t* x1, int16_t* y1, int16_t* w, int16_t* h) {
    if (!_initialized || !_tft || !text) return;
    
    _tft->getTextBounds(text, x, y, x1, y1, w, h);
}

void TFTDisplay::drawBitmap(uint16_t x, uint16_t y, const uint8_t* bitmap, uint16_t w, uint16_t h, uint32_t color) {
    if (!_initialized || !_tft || !bitmap) return;
    _tft->drawBitmap((int16_t)x, (int16_t)y, bitmap, (int16_t)w, (int16_t)h, (uint16_t)color);
}

void TFTDisplay::setCursor(uint16_t x, uint16_t y) {
    if (!_initialized || !_tft) return;
    
    _cursorX = (int16_t)x;
    _cursorY = (int16_t)y;
    _tft->setCursor(_cursorX, _cursorY);
}

void TFTDisplay::setTextSize(uint8_t size) {
    if (!_initialized || !_tft) return;
    
    _textSize = size;
    _tft->setTextSize(size);
}

void TFTDisplay::setTextColor(uint32_t color) {
    if (!_initialized || !_tft) return;
    
    _textColor = (uint16_t)color;
    _tft->setTextColor(_textColor);
}

void TFTDisplay::setTextColor(uint32_t color, uint32_t bg) {
    if (!_initialized || !_tft) return;
    
    _textColor = (uint16_t)color;
    _textBgColor = (uint16_t)bg;
    _tft->setTextColor(_textColor, _textBgColor);
}

size_t TFTDisplay::print(const char* text) {
    if (!_initialized || !_tft || !text) return 0;
    return _tft->print(text);
}

size_t TFTDisplay::println(const char* text) {
    if (!_initialized || !_tft) return 0;
    
    if (text) {
        _tft->println(text);
    } else {
        _tft->println();
    }
    
    return strlen(text ? text : "") + 1; // +1 for newline
}

void TFTDisplay::display() {
    // TFT displays don't need a separate display() call
    // They update immediately when drawing functions are called
}

void TFTDisplay::setRotation(uint8_t rotation) {
    if (!_initialized || !_tft) return;
    
    _rotation = rotation % 4;
    _tft->setRotation(_rotation);
    
    // Update dimensions based on rotation
    if (_rotation == 1 || _rotation == 3) {
        // Swap width and height for portrait orientations
        int16_t temp = _width;
        _width = _height;
        _height = temp;
    }
}

uint16_t TFTDisplay::rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

uint16_t TFTDisplay::getColor(const char* colorName) {
    if (!colorName) return 0x0000;
    
    String name = String(colorName);
    name.toLowerCase();
    
    if (name == "black") return 0x0000;
    if (name == "white") return 0xFFFF;
    if (name == "red") return rgb565(255, 0, 0);
    if (name == "green") return rgb565(0, 255, 0);
    if (name == "blue") return rgb565(0, 0, 255);
    if (name == "yellow") return rgb565(255, 255, 0);
    if (name == "cyan") return rgb565(0, 255, 255);
    if (name == "magenta") return rgb565(255, 0, 255);
    if (name == "orange") return rgb565(255, 165, 0);
    if (name == "purple") return rgb565(128, 0, 128);
    if (name == "gray") return rgb565(128, 128, 128);
    if (name == "grey") return rgb565(128, 128, 128);
    
    return 0x0000; // Default to black
}