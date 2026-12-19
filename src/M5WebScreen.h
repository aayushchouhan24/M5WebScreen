/**
 * @file M5WebScreen.h
 * @brief Stream M5Unified display to web browser via WebSocket
 * 
 * Ultra-simple API - just 3 lines of code needed!
 */

#ifndef M5WEBSCREEN_H
#define M5WEBSCREEN_H

#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>

// Default configuration
#define M5WS_DEFAULT_FPS        5
#define M5WS_DEFAULT_QUALITY    50
#define M5WS_MIN_FPS            1
#define M5WS_MAX_FPS            30
#define M5WS_MIN_QUALITY        20
#define M5WS_MAX_QUALITY        90
#define M5WS_WEB_PORT           80
#define M5WS_WS_PATH            "/ws"

// Callback types
typedef void (*M5WS_ClientCallback)(uint8_t clientCount);

/**
 * @brief Capture region structure
 */
struct M5WS_Region {
    uint16_t x;
    uint16_t y;
    uint16_t w;
    uint16_t h;
    bool fullScreen;
};

/**
 * @brief M5WebScreen - Stream display to web browser
 * 
 * Simplest usage (AP mode - creates WiFi hotspot):
 * @code
 * #include <M5WebScreen.h>
 * M5WebScreen screen;
 * void setup() { screen.begin(); }
 * void loop() { screen.update(); }
 * @endcode
 * 
 * Connect to existing WiFi:
 * @code
 * #include <M5WebScreen.h>
 * M5WebScreen screen;
 * void setup() { screen.begin("YourWiFi", "password"); }
 * void loop() { screen.update(); }
 * @endcode
 */
class M5WebScreen {
public:
    M5WebScreen();
    ~M5WebScreen();

    // ==================== SIMPLE API ====================
    
    /**
     * @brief Start streaming (AP mode - creates WiFi hotspot)
     * 
     * Automatically initializes M5 if needed, creates WiFi AP,
     * and shows connection info on display.
     * 
     * @param apName WiFi hotspot name (default: "M5WebScreen")
     * @return true if successful
     */
    bool begin(const char* apName = "M5WebScreen");
    
    /**
     * @brief Start streaming (STA mode - connects to existing WiFi)
     * 
     * @param ssid WiFi network name
     * @param password WiFi password
     * @return true if successful
     */
    bool begin(const char* ssid, const char* password);
    
    /**
     * @brief Start streaming on existing WiFi connection
     * 
     * Use this when your app already manages WiFi!
     * Just starts the web server, doesn't touch WiFi settings.
     * 
     * @code
     * WiFi.begin("MyWiFi", "pass");  // Your existing WiFi code
     * // ... your other setup ...
     * screen.start();  // Just add streaming
     * @endcode
     * 
     * @return true if successful
     */
    bool start();
    
    /**
     * @brief Update - call this in loop()
     * Captures and streams frame only when clients are connected.
     */
    void update();

    // ==================== CHAINABLE SETTERS ====================
    
    /** @brief Set target FPS (1-30) - chainable */
    M5WebScreen& fps(uint8_t value);
    
    /** @brief Set JPEG quality (20-90) - chainable */
    M5WebScreen& quality(uint8_t value);
    
    /** @brief Set capture region - chainable */
    M5WebScreen& region(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
    
    /** @brief Reset to full screen capture - chainable */
    M5WebScreen& fullScreen();
    
    /** @brief Show connection info on display - chainable */
    M5WebScreen& showInfo(bool show = true);
    
    /** @brief Set callback for client connect/disconnect - chainable */
    M5WebScreen& onClient(M5WS_ClientCallback callback);

    // ==================== GETTERS ====================
    
    /** @brief Get number of connected clients */
    uint8_t clients() const;
    
    /** @brief Check if streaming (clients connected) */
    bool streaming() const;
    
    /** @brief Get device IP address */
    IPAddress ip() const;
    
    /** @brief Get actual measured FPS */
    float actualFPS() const;
    
    /** @brief Get URL to access the stream */
    String url() const;

    // ==================== LEGACY API (still works) ====================
    
    bool beginAP(const char* apName, const char* password = "");
    bool beginSTA();
    void setFPS(uint8_t fps);
    uint8_t getFPS() const;
    void setJPEGQuality(uint8_t quality);
    uint8_t getJPEGQuality() const;
    void setRegion(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
    void resetRegion();
    uint8_t getClientCount() const;
    bool hasClients() const;
    IPAddress getIP() const;
    float getActualFPS() const;
    size_t getLastFrameSize() const;
    void stop();

private:
    // Web server and WebSocket
    AsyncWebServer* _server;
    AsyncWebSocket* _ws;
    
    // Frame buffers
    uint8_t* _rgb565Buffer;   // For display capture (RGB565)
    uint8_t* _rgbBuffer;      // For RGB888 conversion
    uint8_t* _jpegBuffer;     // For JPEG output
    size_t _rgb565BufferSize;
    size_t _rgbBufferSize;
    size_t _jpegBufferSize;
    size_t _lastJpegSize;
    
    // Configuration
    uint8_t _targetFPS;
    uint8_t _jpegQuality;
    M5WS_Region _region;
    
    // Timing
    unsigned long _lastFrameTime;
    unsigned long _frameInterval;
    float _actualFPS;
    unsigned long _fpsUpdateTime;
    uint16_t _frameCount;
    
    // State
    bool _initialized;
    bool _isAP;
    bool _showInfo;
    bool _m5Initialized;
    
    // Callbacks
    M5WS_ClientCallback _clientCallback;
    
    // Display dimensions
    uint16_t _displayWidth;
    uint16_t _displayHeight;
    
    // Internal methods
    bool _init();
    bool _allocateBuffers();
    void _freeBuffers();
    bool _captureFrame();
    bool _encodeJPEG();
    void _sendFrame();
    void _setupWebServer();
    void _onWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
                   AwsEventType type, void* arg, uint8_t* data, size_t len);
    void _updateFPS();
    void _displayConnectionInfo();
    void _ensureM5Initialized();
};

#endif // M5WEBSCREEN_H
