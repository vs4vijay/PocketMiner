/*
 * PocketMiner - Display Interface Implementation (TFT)
 * Abstract display interface for TFT displays
 * 
 * Features:
 * - Drawing primitives and text rendering
 * - Touch and button input handling
 * - Performance optimizations
 */

#ifndef TFT_DISPLAY_H
#define TFT_DISPLAY_H

#include <Arduino.h>
#include <SPI.h>
#include "../display/display_interface.h"

// TFT specific constants
#define TFT_SPI_CLK_HZ 25000000
#define TFT_SPI_MOSI 4000000
#define TFT_BACKLIGHT_ON HIGH

// ILI9341 display driver (reusing from existing miners)
#define ILI9341_BLACK 0x0000
#define ILI9341_WHITE 0xFFFF
#define ILI9341_RED 0xF800
#define ILI9341_GREEN 0x07E0
#define ILI9341_BLUE 0x001F
#define ILI9341_YELLOW 0xFFE0

// ST7789 display driver
#define ST7789_BLACK 0x0000
#define ST7789_WHITE 0xFFFF
#define ST789_MAGENTA 0xF800
#define ST7_CYAN 0x07FF
#define ST79_YELLOW 0xFFE0

// Pin configuration for TFT displays
struct TFTPins {
    // SPI pins
    uint8_t cs;
    uint8_t dc;
    uint8_t rst;
    uint8_t mosi;
    uint8_t miso;
    uint8_t sclk;
    
    // Backlight
    int8_t bl;
    
    // Touch (if available)
    uint8_t touch_cs;
    int16_t touch_irq;
    uint8_t touch_sda;
    uint8_t touch_scl;
    
    // Buttons (if available)
    uint8_t button1;
    uint8_t button2;
    uint8_t button3;
    
    // Additional pins
    int8_t enable_5v;
};

class TFTDisplay : public DisplayInterface {
private:
    SPIClass* _spi;
    TFTPins _pins;
    
    // Display properties
    uint16_t _width;
    uint16_t _height;
    bool _useParallel;
    uint8_t _rotation;
    uint8_t _brightness;
    bool _inverted;
    
    // Input handling
    bool _hasTouchscreen;
    bool _hasButtons;
    uint8_t _buttonCount;
    
    // Performance
    uint16_t _textColor;
    uint32_t _backgroundColor;
    
    // Error handling
    char _lastError[64];
    
    // Low-level hardware functions
    void writeCommand(uint8_t command, uint8_t data);
    void writeData(uint8_t* data);
    void readData(uint8_t* buffer, size_t length);
    void writeRegister(uint8_t reg, uint8_t data);
    uint8_t readRegister(uint8_t reg);
    
    // Frame buffer for performance
    uint8_t* _frameBuffer;
    uint32_t _frameBufferSize;
    uint32_t _frameBufferIndex;

public:
    TFTDisplay(const TFTPins& pins);
    virtual ~TFTDisplay();
    
    // DisplayInterface implementation
    bool initialize() override;
    void shutdown() override;
    bool isInitialized() const { return _initialized; }
    DisplayType getType() const override { return DISPLAY_TYPE_TFT; }
    const char* getTypeName() const override { return "TFT Display"; }
    DisplayCapabilities getCapabilities() const override;
    
    // Display control
    void clear(uint32_t color = 0x000000) override;
    void update() override;
    void setBrightness(uint8_t brightness) override;
    void setRotation(uint8_t rotation) override;
    void setInverted(bool inverted) override;
    void sleep() override;
    void wake() override;
    
    // Drawing primitives
    void drawPixel(uint16_t x, uint16_t y, uint32_t color) override;
    void drawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint32_t color) override;
    void drawRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color, 
             bool filled = false) override;
    void fillRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color) override;
    void drawCircle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color, 
             bool filled = false) override;
    void fillCircle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color) override;
    void drawArc(uint16_t cx, uint16_t cy, uint16_t radius, uint16_t startAngle, uint16_t endAngle, uint32_t color) override;
    void fillArc(uint16_t cx, uint16_t cy, uint16_t radius, uint16_t startAngle, uint16_t endAngle, uint32_t color) override;
    
    // Text rendering
    void drawText(const char* text, uint16_t x, uint16_t y, uint32_t color, 
             uint8_t size = 1) override;
    void drawCenteredText(const char* text, uint16_t cx, uint16_t cy, uint32_t color, 
             uint8_t size = 1) override;
    uint16_t getTextWidth(const char* text, uint8_t size = 1) override;
    uint16_t getTextHeight(uint8_t size = 1) override;
    
    // Input handling
    bool isButtonPressed(uint8_t button) const override;
    uint16_t getTouchX() const override;
    uint16_t getTouchY() const override;
    bool isTouchPressed() const override;
    
    // Utility functions
    uint16_t getWidth() const override { return _width; }
    uint16_t getHeight() const override { return _height; }
    uint8_t getCurrentBrightness() const override { return _brightness; }
    uint8_t getCurrentRotation() const override { return _rotation; }
    bool isInverted() const { return _inverted; }
    
    // Error handling
    const char* getLastError() const override { return _lastError; }
    void clearError() override;
    
    // Advanced features
    void drawBitmap(uint16_t x, uint16_t y, const uint8_t* bitmap, uint16_t width, uint16_t height) override;
    void drawCharacter(char c, uint16_t x, uint16_t y, uint32_t color, uint8_t size = 1) override;
    void setCursor(uint16_t x, uint16_t y) override;
    void setTextColor(uint32_t color) override;
    void setTextSize(uint8_t size) override;
    void setTextWrap(bool wrap) override;
    void setDrawingSpeed(uint8_t speed) override;
    void beginUpdate() override;
    void endUpdate() override;

private:
    // ILI9341 initialization
    bool initILI9341();
    
    // ST7789 initialization  
    bool initST7789();
    
    // Common initialization
    void resetDisplay();
    void initSPI();
    void initDisplayHardware();
    void initDisplayRegisters();
    void setDisplayOrientation();
    
    // Low-level drawing functions
    void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
    void setAddress(uint16_t x, uint16_t y);
    void setColumn(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
    
    // Frame buffer management
    void allocateFrameBuffer();
    void freeFrameBuffer();
    
    // Display initialization helpers
    bool detectDisplayType();
    void initDisplayHardware();
    void initDisplayRegisters();
    void setDisplayOrientation();
    
    // Color conversion utilities
    uint32_t color565(uint8_t r, uint8_t g, uint8_t b);
    uint8_t getR(uint32_t color);
    uint8_t getG(uint32_t color);
    uint8_t getB(uint32_t color);
    uint32_t to565(uint16_t color);
    uint32_t from565(uint16_t color);

public:
    static DisplayInterface* create(const TFTPins& pins, const char* name, 
                                    uint16_t width = 320, uint16_t height = 240);
    static DisplayInterface* createParallel(const TFTPins& pins, const char* name,
                                          uint16_t width = 320, uint16_t height = 240);
    static DisplayInterface* createHeadless(); // For headless devices
    
    // Factory method for creating displays
    static void destroyDisplay(DisplayInterface* display);
};

#endif // TFT_DISPLAY_H

class TFTDisplay : public DisplayInterface {
private:
    SPIClass* _spi;
    TFTPins _pins;
    
    // Display properties
    uint16_t _width;
    uint16_t _height;
    bool _useParallel;
    uint8_t _rotation;
    uint8_t _brightness;
    bool _inverted;
    
    // Input handling
    bool _hasTouchscreen;
    bool _hasButtons;
    uint8_t _buttonCount;
    
    // Performance
    uint16_t _textColor;
    uint32_t _backgroundColor;
    
    // Error handling
    char _lastError[64];
    
    // Low-level hardware functions
    void writeCommand(uint8_t command, uint8_t data);
    void writeData(uint8_t data);
    void readData(uint8_t* buffer, size_t length);
    void writeRegister(uint8_t reg, uint8_t data);
    uint8_t readRegister(uint8_t reg);
    
    // Frame buffer for performance
    uint8_t* _frameBuffer;
    uint32_t _frameBufferSize;
    uint16_t _frameBufferIndex;

public:
    TFTDisplay(const TFTPins& pins);
    virtual ~TFTDisplay();
    
    // DisplayInterface implementation
    bool initialize() override;
    void shutdown() override;
    bool isInitialized() const override;
    DisplayType getType() const override { return DISPLAY_TYPE_TFT; }
    const char* getTypeName() const override { return "TFT Display"; }
    DisplayCapabilities getCapabilities() const override;
    
    // Display control
    void clear(uint32_t color = 0x000000) override;
    void update() override;
    void setBrightness(uint8_t brightness) override;
    void setRotation(uint8_t rotation) override;
    void setInverted(bool inverted) override;
    void sleep() override;
    void wake() override;
    
    // Drawing primitives
    void drawPixel(uint16_t x, uint16_t y, uint32_t color) override;
    void drawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint32_t color) override;
    void drawRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color, 
             bool filled = false) override;
    void fillRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color) override;
    void drawCircle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color, 
             bool filled = false) override;
    void fillCircle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color) override;
    void drawArc(uint16_t cx, uint16_t cy, uint16_t radius, uint16_t startAngle, uint16_t endAngle, uint32_t color) override;
    void fillArc(uint16_t cx, uint16_t cy, uint16_t radius, uint16_t startAngle, uint16_t endAngle, uint32_t color) override;
    
    // Text rendering
    void drawText(const char* text, uint16_t x, uint16_t y, uint32_t color, 
             uint8_t size = 1) override;
    void drawCenteredText(const char* text, uint16_t cx, uint16_t cy, uint32_t color, 
             uint8_t size = 1) override;
    uint16_t getTextWidth(const char* text, uint8_t size = 1) override;
    uint16_t getTextHeight(uint8_t size = 1) override;
    
    // Input handling
    bool isButtonPressed(uint8_t button) override;
    uint16_t getTouchX() override;
    uint16_t getTouchY() override;
    bool isTouchPressed() override;
    
    // Utility functions
    uint16_t getWidth() const override { return _width; }
    uint16_t getHeight() const override { return _height; }
    uint8_t getCurrentBrightness() const override { return _brightness; }
    uint8_t getCurrentRotation() const override { return _rotation; }
    bool isInverted() const override { return _inverted; }
    
    // Error handling
    const char* getLastError() override { return _lastError; }
    void clearError() override;
    
    // Advanced features
    void drawBitmap(uint16_t x, uint16_t y, const uint8_t* bitmap, uint16_t width, 
             uint16_t height) override;
    void drawCharacter(char c, uint16_t x, uint16_t y, uint32_t color, uint8_t size = 1) override;
    void setCursor(uint16_t x, uint16_t y) override;
    void setTextColor(uint32_t color) override;
    void setTextSize(uint8_t size) override;
    void setTextWrap(bool wrap) override;
    void setDrawingSpeed(uint8_t speed) override;
    void beginUpdate() override;
    void endUpdate() override;

private:
    // ILI9341 initialization
    bool initILI9341();
    
    // ILI9341 command helpers
    void writeCommand(uint8_t command, uint8_t data);
    void writeData(uint8_t data);
    
    // ST7789 initialization  
    bool initST7789();
    
    // Display reset
    void hardReset();
    
    // Common initialization
    void resetDisplay();
    void initSPI();
    
    // Frame buffer management
    void allocateFrameBuffer();
    void freeFrameBuffer();
    
    // Display initialization helpers
    bool detectDisplayType();
    void initDisplayHardware();
    void initDisplayRegisters();
    void setDisplayOrientation();
    
    // Low-level drawing functions
    void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
    void setAddress(uint16_t x, uint16_t y);
    void setColumn(uint16_t x, uint16_t y0, uint16_t y1);
    void setRow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
    
    // Color conversion utilities
    uint32_t color565(uint8_t r, uint8_t g, uint8_t b);
    uint8_t getR(uint32_t color);
    uint8_t getG(uint32_t color);
    uint8_t getB(uint32_t color);
    uint32_t to565(uint16_t color);
    uint32_t from565(uint16_t color);

public:
    static DisplayInterface* createDisplay(const TFTPins& pins, DisplayType type, const char* name, 
                                    uint16_t width = 320, uint16_t height = 240);
    static DisplayInterface* createParallelDisplay(const TFTPins& pins, const char* name,
                                          uint16_t width = 320, uint16_t height = 240);
    static DisplayInterface* createSPIDisplay(const TFTPins& pins, const char* name);
    static DisplayInterface* createHeadlessDisplay();  // For devices without display
};

    // Factory method for creating displays
    static void destroyDisplay(DisplayInterface* display);
};

// Global color definitions (for TFT displays)
namespace TFTColors {
    extern const uint32_t BLACK;
    extern const uint32_t WHITE;
    extern const uint32_t RED;
    extern const uint32_t GREEN;
    extern const uint32_t BLUE;
    extern const uint32_t YELLOW;
    extern const uint32_t CYAN;
    extern const uint32_t MAGENTA;
    extern const uint32_t GRAY;
    extern const uint32_t ORANGE;
    extern const uint32_t PURPLE;
}

#endif // TFT_DISPLAY_H