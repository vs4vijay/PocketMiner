/*
 * PocketMiner - Display UI Manager
 * Screen management and user interface components
 * 
 * Features:
 * - Screen switching and management
 * - Mining dashboard with real-time stats
 * - Configuration interface
 * - Device status and diagnostics
 * - Touch and button input handling
 */

#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <Arduino.h>
#include <stdint.h>

// Forward declarations
class DisplayInterface;
class ConfigManager;
class MiningManager;

// Display constants (will be defined in display interface)
#define DISPLAY_WIDTH 320
#define DISPLAY_HEIGHT 240
#define DISPLAY_MARGIN 10
#define HEADER_HEIGHT 40
#define FOOTER_HEIGHT 30
#define CONTENT_HEIGHT (DISPLAY_HEIGHT - HEADER_HEIGHT - FOOTER_HEIGHT)
#define CONTENT_Y (HEADER_HEIGHT + SCREEN_MARGIN)
#define BUTTON_HEIGHT 30
#define BUTTON_WIDTH 120
#define BUTTON_MARGIN 10
#define TOUCH_THRESHOLD 30

// Temperature thresholds
#define TEMP_WARNING_THRESHOLD 70.0f
#define TEMP_CRITICAL_THRESHOLD 85.0f

// Version constant
#define POCKETMINER_VERSION "1.0.0"

// Screen types
typedef enum {
    SCREEN_MINING = 0,      // Mining dashboard with stats
    SCREEN_CONFIG = 1,       // Configuration interface
    SCREEN_STATUS = 2,       // Device status and diagnostics
    SCREEN_ABOUT = 3,        // About and info screen
    SCREEN_COUNT
} ScreenType;

// UI states
typedef enum {
    UI_STATE_NORMAL = 0,
    UI_STATE_CONFIG = 1,
    UI_STATE_ALERT = 2,
    UI_STATE_MENU = 3
} UIState;

// Color schemes
typedef struct {
    uint32_t primary;     // Primary color (buttons, highlights)
    uint32_t secondary;   // Secondary color (backgrounds)
    uint32_t text;        // Text color
    uint32_t accent;       // Accent color (status indicators)
    uint32_t warning;      // Warning color
    uint32_t error;        // Error color
    uint32_t success;      // Success color
    bool darkMode;      // Dark/light theme flag
} ColorScheme;

// Button interaction
typedef struct {
    uint16_t x, y;        // Touch coordinates
    bool pressed;           // Button state
    uint32_t pressTime;     // When button was pressed
    uint32_t lastClickTime; // For double-click detection
    uint8_t clickCount;     // Number of clicks in sequence
} ButtonState;

// Screen transition
typedef struct {
    ScreenType fromScreen;
    ScreenType toScreen;
    uint32_t startTime;
    uint32_t duration;
    bool isActive;
} ScreenTransition;

// Forward declarations
class DisplayInterface;
class ConfigManager;
class MiningManager;

class UIManager {
private:
    DisplayInterface* _display;
    ConfigManager* _config;
    MiningManager* _mining;
    
    // Current state
    ScreenType _currentScreen;
    UIState _currentState;
    ColorScheme _colors;
    bool _initialized;
    
    // Animation and transitions
    ScreenTransition _transition;
    uint32_t _lastUpdateTime;
    bool _needsRedraw;
    
    // Input handling
    ButtonState _buttons[3];  // Up to 3 buttons
    bool _hasTouchscreen;
    uint16_t _touchX, _touchY;
    bool _touchPressed;
    
    // Mining data cache
    struct {
        float hashRate;
        float bestHashRate;
        uint64_t totalHashes;
        uint32_t validShares;
        uint32_t invalidShares;
        uint32_t blockShares;
        float temperature;
        uint32_t uptime;
        const char* currentAlgorithm;
        const char* currentPool;
    } _miningData;
    
    // Screen-specific data
    void* _screenData;
    
    // Color schemes
    static const ColorScheme DARK_THEME;
    static const ColorScheme LIGHT_THEME;

public:
    UIManager(DisplayInterface* display, ConfigManager* config, MiningManager* mining);
    ~UIManager();
    
    // Initialization
    bool initialize();
    void shutdown();
    bool isInitialized() const { return _initialized; }
    
    // Screen management
    void switchScreen(ScreenType screen);
    ScreenType getCurrentScreen() const { return _currentScreen; }
    void setNeedsRedraw(bool needsRedraw = true);
    void handleScreenTransition();
    
    // Color scheme management
    void setColorScheme(const ColorScheme& colors);
    const ColorScheme& getColorScheme() const { return _colors; }
    void toggleDarkMode();
    bool isDarkMode() const { return _colors.darkMode; }
    
    // Input handling
    void updateInput();
    bool isButtonPressed(uint8_t button) const;
    uint16_t getTouchX() const { return _touchX; }
    uint16_t getTouchY() const { return _touchY; }
    
    // Update loop
    void update();
    void forceRedraw();
    
    // Screen drawing functions
    void drawMiningScreen();
    void drawConfigScreen();
    void drawStatusScreen();
    void drawAboutScreen();
    
    // UI components
    void drawHeader(const char* title);
    void drawFooter();
    void drawProgressBar(uint16_t x, uint16_t y, uint16_t width, uint16_t height, 
                      uint8_t percentage, uint32_t color);
    void drawButton(const char* text, uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                   bool selected = false);
    void drawStatusIcon(bool success, uint16_t x, uint16_t y, uint16_t size);
    void drawTemperatureGauge(float temperature, uint16_t x, uint16_t y, uint16_t radius);
    
    // Data formatting
    void formatHashRate(float hashRate, char* buffer, size_t bufferSize);
    void formatLargeNumber(uint64_t number, char* buffer, size_t bufferSize);
    void formatTime(uint32_t seconds, char* buffer, size_t bufferSize);
    void formatUptime(uint32_t uptime, char* buffer, size_t bufferSize);
    
    // Configuration UI
    void drawConfigMenu();
    void drawWiFiSettings();
    void drawPoolSettings();
    void drawMiningSettings();
    void drawDeviceSettings();
    
    // Mining screen components
    void drawMiningStats();
    void drawMiningInfo();
    void drawMiningControls();
    void drawHashRateGraph();
    
    // Status screen components
    void drawDeviceStatus();
    void drawSystemInfo();
    void drawNetworkStatus();
    void drawThermalStatus();
    
    // Alert system
    void showAlert(const char* title, const char* message, uint32_t duration = 3000);
    void hideAlert();
    void drawAlertOverlay();
    
    // Animation
    void startScreenTransition(ScreenType from, ScreenType to, uint32_t duration = 300);
    void updateTransition();
    void drawTransitionEffect();
    
    // Touch interface
    void drawTouchInterface();
    bool checkTouchArea(uint16_t x, uint16_t y, uint16_t ax, uint16_t ay, 
                    uint16_t bx, uint16_t by);

private:
    void initializeColorScheme();
    void detectInputCapabilities();
    void updateMiningData();
    void updateButtonStates();
    
    // Drawing utilities
    void drawCenteredText(const char* text, uint16_t cx, uint16_t cy, uint8_t size = 1);
    void drawText(const char* text, uint16_t x, uint16_t y, uint8_t size = 1);
    void drawPixel(uint16_t x, uint16_t y, uint32_t color);
    void drawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint32_t color);
    void drawRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color, bool filled = false);
    void fillRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color);
    void drawCircle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color, bool filled = false);
    void fillCircle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color);
    
    // Touch utilities
    bool isTouchInButton(uint16_t tx, uint16_t ty, uint16_t bx, uint16_t by, 
                       uint16_t bw, uint16_t bh);
    uint16_t getTouchButton();
    
    // Configuration screen helpers
    void drawConfigNavigation();
    void drawConfigContent();
    void incrementConfigOption();
    void decrementConfigOption();
    void selectConfigOption();
    void backToMainScreen();
    
    // Mining screen helpers
    void drawHashRateHistory();
    void drawShareStatistics();
    void drawPoolConnection();
    
    // Status screen helpers
    void drawCPULoadBar();
    void drawMemoryUsage();
    void drawDeviceInfo();
};

// Global UI manager instance
extern UIManager* g_uiManager;

// Convenience macros
#define SWITCH_TO_SCREEN(screen) g_uiManager.switchScreen(screen)
#define SET_DARK_MODE(enabled) g_uiManager.toggleDarkMode()
#define SHOW_ALERT(title, msg) g_uiManager.showAlert(title, msg)
#define UPDATE_UI() g_uiManager.update()
#define FORCE_REDRAW() g_uiManager.forceRedraw()

// Screen dimensions and layout
#define SCREEN_MARGIN 10
#define HEADER_HEIGHT 40
#define FOOTER_HEIGHT 30
#define CONTENT_HEIGHT (DISPLAY_HEIGHT - HEADER_HEIGHT - FOOTER_HEIGHT)
#define CONTENT_Y (HEADER_HEIGHT + SCREEN_MARGIN)

// Button dimensions
#define BUTTON_HEIGHT 30
#define BUTTON_WIDTH 120
#define BUTTON_MARGIN 10

// Touch areas
#define TOUCH_THRESHOLD 30

#endif // UI_MANAGER_H