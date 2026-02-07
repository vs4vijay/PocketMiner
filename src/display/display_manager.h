/*
 * PocketMiner - Display Manager
 * Centralized display management with multiple display support
 */

#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Arduino.h>
#include <vector>
#include "../core/config.h"
#include "display_interface.h"

class DisplayManager {
private:
    bool _initialized;
    DisplayInterface* _currentDisplay;
    PocketMiner::DisplayConfig _config;
    std::vector<DisplayInterface*> _availableDisplays;
    
    // Display detection methods
    PocketMiner::DisplayType detectDisplayType();
    bool isTFTDisplay();
    bool isOLEDDisplay();
    bool isEInkDisplay();
    
    // Display lifecycle
    bool initializeDisplay();
    void cleanupDisplay();

public:
    DisplayManager();
    ~DisplayManager();
    
    // Initialization
    bool begin();
    void end();
    bool isInitialized() const { return _initialized; }
    
    // Display management
    bool autoDetectDisplay();
    bool setDisplayType(PocketMiner::DisplayType type);
    bool registerDisplay(DisplayInterface* display);
    bool unregisterDisplay(DisplayInterface* display);
    
    // Display access
    DisplayInterface* getDisplay() const { return _currentDisplay; }
    PocketMiner::DisplayType getCurrentDisplayType() const;
    const char* getCurrentDisplayName() const;
    
    // Configuration
    bool setConfig(const PocketMiner::DisplayConfig& config);
    PocketMiner::DisplayConfig getConfig() const { return _config; }
    
    // Display operations
    bool clear();
    bool fillScreen(uint16_t color);
    bool drawPixel(int16_t x, int16_t y, uint16_t color);
    bool drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
    bool drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    bool fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    bool drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
    bool fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
    bool drawText(int16_t x, int16_t y, const char* text, uint16_t color, uint16_t bgColor = 0xFFFF);
    bool drawBitmap(int16_t x, int16_t y, const uint8_t* bitmap, int16_t w, int16_t h, uint16_t color);
    
    // Display properties
    int16_t getWidth() const;
    int16_t getHeight() const;
    uint16_t getColorDepth() const;
    bool hasTouch() const;
    bool hasBacklight() const;
    
    // Display configuration
    bool setRotation(uint8_t rotation);
    bool setBrightness(uint8_t brightness);
    bool setInvert(bool invert);
    bool setContrast(uint8_t contrast);
    bool setPower(bool power);
    
    // Touch operations
    bool getTouchPoint(uint16_t* x, uint16_t* y);
    bool isTouchPressed();
    uint8_t getTouchPoints() const;
    bool setTouchThreshold(uint16_t threshold);
    
    // Batch operations
    bool beginUpdate();
    bool endUpdate();
    bool flush();
    
    // Animation support
    bool enableAnimation(bool enable);
    bool setFPS(uint8_t fps);
    bool isAnimating() const;
    
    // Performance monitoring
    uint32_t getFrameTime() const;
    uint32_t getDrawTime() const;
    uint32_t getTotalFrames() const;
    
    // Display information
    void printDisplayInfo() const;
    String getDisplayInfoJSON() const;
    
    // Screen capture (if supported)
    bool captureScreen(uint8_t* buffer, size_t* bufferSize);
    bool saveScreenBMP(const char* filename);
    
    // Text rendering
    bool setTextColor(uint16_t color, uint16_t bgColor = 0xFFFF);
    bool setTextSize(uint8_t size);
    bool setFont(const uint8_t* font);
    bool setTextWrap(bool wrap);
    bool setCursor(int16_t x, int16_t y);
    
    // Graphics utilities
    uint16_t color565(uint8_t r, uint8_t g, uint8_t b);
    uint16_t rgb888to565(uint32_t rgb888);
    uint32_t rgb565to888(uint16_t rgb565);
    void rgb565to888(uint16_t rgb565, uint8_t* r, uint8_t* g, uint8_t* b);
    
    // Display modes
    bool setDisplayMode(PocketMiner::DisplayMode mode);
    PocketMiner::DisplayMode getDisplayMode() const;
    
    // Backlight control
    bool setBacklightPower(bool power);
    bool setBacklightBrightness(uint8_t brightness);
    bool enableBacklightDimming(bool enable);
    bool setBacklightTimeout(uint32_t timeoutMs);
    
    // System integration
    void update();
    bool handleEvents();
    void powerSave();
    void wakeUp();
    
    // Debug and diagnostics
    void printDiagnostics() const;
    bool runSelfTest();
    String getDiagnosticsJSON() const;
    
    // Factory methods
    static DisplayInterface* createDisplay(PocketMiner::DisplayType type);
    static std::vector<PocketMiner::DisplayType> getSupportedDisplays();
    static bool isSupported(PocketMiner::DisplayType type);
};

// Global display manager instance
extern DisplayManager* g_displayManager;

#endif // DISPLAY_MANAGER_H