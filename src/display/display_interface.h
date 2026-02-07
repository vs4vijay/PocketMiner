/*
 * PocketMiner - Display Interface
 * Abstract display interface for multiple display types
 * 
 * Features:
 * - Abstract interface for TFT, OLED, and headless displays
 * - Common drawing primitives
 * - Text and graphics rendering
 * - Touch and button input abstraction
 */

#ifndef DISPLAY_INTERFACE_H
#define DISPLAY_INTERFACE_H

#include <Arduino.h>
#include <stdint.h>

// Display types
typedef enum {
    DISPLAY_TYPE_NONE = 0,
    DISPLAY_TYPE_TFT = 1,
    DISPLAY_TYPE_OLED = 2,
    DISPLAY_TYPE_EINK = 3
} DisplayType;

// Input types
typedef enum {
    INPUT_TYPE_NONE = 0,
    INPUT_TYPE_BUTTON = 1,
    INPUT_TYPE_TOUCHSCREEN = 2,
    INPUT_TYPE_TOUCH_CAPACITIVE = 3
} InputType;

// Display capabilities
typedef struct {
    bool hasTouchscreen;
    bool hasButtons;
    uint8_t buttonCount;
    bool hasColor;
    uint16_t width;
    uint16_t height;
    uint8_t rotation;
} DisplayCapabilities;

class DisplayInterface {
public:
    virtual ~DisplayInterface() = default;
    
    // Initialization
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual bool isInitialized() const = 0;
    virtual DisplayType getType() const = 0;
    virtual const char* getTypeName() const = 0;
    virtual DisplayCapabilities getCapabilities() const = 0;
    
    // Display control
    virtual void clear(uint32_t color = 0x000000) = 0;
    virtual void update() = 0;
    virtual void setBrightness(uint8_t brightness) = 0;
    virtual void setRotation(uint8_t rotation) = 0;
    virtual void setInverted(bool inverted) = 0;
    virtual void sleep() = 0;
    virtual void wake() = 0;
    
    // Drawing primitives
    virtual void drawPixel(uint16_t x, uint16_t y, uint32_t color) = 0;
    virtual void drawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint32_t color) = 0;
    virtual void drawRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color, bool filled = false) = 0;
    virtual void fillRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color) = 0;
    virtual void drawCircle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color, bool filled = false) = 0;
    virtual void fillCircle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color) = 0;
    virtual void drawArc(uint16_t cx, uint16_t cy, uint16_t radius, uint16_t startAngle, uint16_t endAngle, uint32_t color) = 0;
    virtual void fillArc(uint16_t cx, uint16_t cy, uint16_t radius, uint16_t startAngle, uint16_t endAngle, uint32_t color) = 0;
    
    // Text rendering
    virtual void drawText(const char* text, uint16_t x, uint16_t y, uint32_t color, uint8_t size = 1) = 0;
    virtual void drawCenteredText(const char* text, uint16_t cx, uint16_t cy, uint32_t color, uint8_t size = 1) = 0;
    virtual uint16_t getTextWidth(const char* text, uint8_t size = 1) = 0;
    virtual uint16_t getTextHeight(uint8_t size = 1) = 0;
    
    // Input handling
    virtual bool isButtonPressed(uint8_t button) = 0;
    virtual uint16_t getTouchX() = 0;
    virtual uint16_t getTouchY() = 0;
    virtual bool isTouchPressed() = 0;
    
    // Utility functions
    virtual uint16_t getWidth() const = 0;
    virtual uint16_t getHeight() const = 0;
    virtual uint8_t getCurrentBrightness() const = 0;
    virtual uint8_t getCurrentRotation() const = 0;
    virtual bool isInverted() const = 0;
    
    // Error handling
    virtual const char* getLastError() = 0;
    virtual void clearError() = 0;
    
    // Advanced features (optional)
    virtual void drawBitmap(uint16_t x, uint16_t y, const uint8_t* bitmap, uint16_t width, uint16_t height) = 0;
    virtual void drawCharacter(char c, uint16_t x, uint16_t y, uint32_t color, uint8_t size = 1) = 0;
    virtual void setCursor(uint16_t x, uint16_t y) = 0;
    virtual void setTextColor(uint32_t color) = 0;
    virtual void setTextSize(uint8_t size) = 0;
    virtual void setTextWrap(bool wrap) = 0;
    
    // Performance optimization
    virtual void setDrawingSpeed(uint8_t speed) = 0; // 0=slow, 1=normal, 2=fast
    virtual void beginUpdate() = 0; // Start batch update
    virtual void endUpdate() = 0;   // End batch update and flush to display
};

// Display factory
class DisplayFactory {
public:
    static DisplayInterface* createDisplay(DisplayType type);
    static DisplayType detectDisplayType();
    static const char* getDisplayTypeName(DisplayType type);
    static bool isDisplayTypeSupported(DisplayType type);
};

// Display error codes
typedef enum {
    DISPLAY_ERROR_NONE = 0,
    DISPLAY_ERROR_INIT_FAILED = 1,
    DISPLAY_ERROR_NOT_SUPPORTED = 2,
    DISPLAY_ERROR_COMMUNICATION = 3,
    DISPLAY_ERROR_MEMORY = 4,
    DISPLAY_ERROR_HARDWARE = 5
} DisplayError;

// Display color utilities
class Color {
public:
    static uint32_t RGB(uint8_t r, uint8_t g, uint8_t b);
    static uint32_t RGB565(uint16_t color);
    static uint8_t getR(uint32_t color);
    static uint8_t getG(uint32_t color);
    static uint8_t getB(uint32_t color);
    static uint32_t blend(uint32_t fg, uint32_t bg, uint8_t alpha = 255);
    static uint32_t to565(uint8_t r, uint8_t g, uint8_t b);
    static uint32_t from565(uint16_t color);
};

// Common color definitions
namespace DisplayColors {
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

#endif // DISPLAY_INTERFACE_H