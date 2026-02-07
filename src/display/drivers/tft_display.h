#include "../display_interface.h"
#include <TFT_eSPI.h>
#include <SPI.h>

/**
 * @brief TFT display implementation
 */
class TFTDisplay : public DisplayInterface {
public:
    TFTDisplay(int16_t width = 240, int16_t height = 320);
    ~TFTDisplay() override;

    /**
     * @brief Initialize TFT display
     */
    bool initialize() override;

    /**
     * @brief Get display capabilities
     */
    DisplayCapabilities getCapabilities() const override;

    /**
     * @brief Clear display
     */
    void clear(uint16_t color = 0x0000) override;

    /**
     * @brief Turn display on/off
     */
    void setPower(bool on) override;

    /**
     * @brief Set brightness (0-100%)
     */
    void setBrightness(uint8_t brightness) override;

    /**
     * @brief Draw pixel at coordinates
     */
    void drawPixel(int16_t x, int16_t y, uint16_t color) override;

    /**
     * @brief Draw line
     */
    void drawLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color) override;

    /**
     * @brief Draw rectangle
     */
    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override;

    /**
     * @brief Fill rectangle
     */
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override;

    /**
     * @brief Draw circle
     */
    void drawCircle(int16_t x, int16_t y, int16_t r, uint16_t color) override;

    /**
     * @brief Fill circle
     */
    void fillCircle(int16_t x, int16_t y, int16_t r, uint16_t color) override;

    /**
     * @brief Draw text
     */
    void drawText(int16_t x, int16_t y, const char* text, uint16_t color, uint8_t size = 1) override;

    /**
     * @brief Get text bounds
     */
    void getTextBounds(const char* text, int16_t x, int16_t y, int16_t* x1, int16_t* y1, int16_t* w, int16_t* h) override;

    /**
     * @brief Draw bitmap
     */
    void drawBitmap(int16_t x, int16_t y, const uint8_t* bitmap, int16_t w, int16_t h, uint16_t color) override;

    /**
     * @brief Set text cursor
     */
    void setCursor(int16_t x, int16_t y) override;

    /**
     * @brief Set text size
     */
    void setTextSize(uint8_t size) override;

    /**
     * @brief Set text color
     */
    void setTextColor(uint16_t color) override;

    /**
     * @brief Set text color with background
     */
    void setTextColor(uint16_t color, uint16_t bg) override;

    /**
     * @brief Print text at cursor
     */
    size_t print(const char* text) override;

    /**
     * @brief Print line at cursor
     */
    size_t println(const char* text) override;

    /**
     * @brief Display buffer to screen
     */
    void display() override;

    /**
     * @brief Get display width
     */
    int16_t getWidth() const override { return _width; }

    /**
     * @brief Get display height
     */
    int16_t getHeight() const override { return _height; }

    /**
     * @brief Get display type
     */
    DisplayType getType() const override { return DisplayType::TFT; }

    /**
     * @brief Rotate display
     */
    void setRotation(uint8_t rotation);

    /**
     * @brief Get TFT instance
     */
    TFT_eSPI* getTFT() { return _tft; }

private:
    TFT_eSPI* _tft;
    int16_t _width;
    int16_t _height;
    uint8_t _rotation;
    bool _initialized;
    uint8_t _brightness;
    uint16_t _textColor;
    uint16_t _textBgColor;
    uint8_t _textSize;
    int16_t _cursorX;
    int16_t _cursorY;

    /**
     * @brief Initialize TFT pins
     */
    void initializePins();

    /**
     * @brief Set up TFT SPI
     */
    void setupSPI();

    /**
     * @brief Convert RGB565 to color
     */
    uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b);

    /**
     * @brief Get color for common names
     */
    uint16_t getColor(const char* colorName);
};