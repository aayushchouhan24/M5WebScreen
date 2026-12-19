/**
 * @file M5WebScreen.cpp
 * @brief Implementation of M5WebScreen library - Simplified API
 */

#include "M5WebScreen.h"
#include "web_content.h"
#include "esp_heap_caps.h"

// JPEG encoder types and functions
typedef enum {
    PIXFORMAT_RGB565,
    PIXFORMAT_RGB888,
    PIXFORMAT_GRAYSCALE
} pixformat_t;

typedef size_t (*jpg_out_cb)(void *arg, size_t index, const void *data, size_t len);

// JPEG encoder from ESP-IDF (linked from ROM or IDF)
extern "C" {
    bool fmt2jpg(uint8_t *src, size_t src_len, uint16_t width, uint16_t height, 
                 pixformat_t format, uint8_t quality, uint8_t **out, size_t *out_len);
    bool fmt2jpg_cb(uint8_t *src, size_t src_len, uint16_t width, uint16_t height,
                    pixformat_t format, uint8_t quality, jpg_out_cb cb, void *arg);
}

// RGB565 to RGB888 conversion
static void rgb565ToRgb888(const uint16_t* src, uint8_t* dst, size_t pixelCount) {
    for (size_t i = 0; i < pixelCount; i++) {
        uint16_t pixel = src[i];
        pixel = (pixel >> 8) | (pixel << 8);  // Swap bytes
        dst[i * 3 + 0] = ((pixel >> 11) & 0x1F) << 3;
        dst[i * 3 + 1] = ((pixel >> 5) & 0x3F) << 2;
        dst[i * 3 + 2] = (pixel & 0x1F) << 3;
    }
}

// JPEG buffer helper
typedef struct { uint8_t* buffer; size_t size; size_t capacity; } JpegBuffer;

static size_t jpgWriteCb(void* arg, size_t index, const void* data, size_t len) {
    JpegBuffer* buf = (JpegBuffer*)arg;
    if (index + len > buf->capacity) return 0;
    memcpy(buf->buffer + index, data, len);
    if (index + len > buf->size) buf->size = index + len;
    return len;
}

// ============================================================================
// Constructor / Destructor
// ============================================================================

M5WebScreen::M5WebScreen() :
    _server(nullptr), _ws(nullptr), 
    _rgb565Buffer(nullptr), _rgbBuffer(nullptr), _jpegBuffer(nullptr),
    _rgb565BufferSize(0), _rgbBufferSize(0), _jpegBufferSize(0), _lastJpegSize(0),
    _targetFPS(M5WS_DEFAULT_FPS), _jpegQuality(M5WS_DEFAULT_QUALITY),
    _lastFrameTime(0), _frameInterval(1000 / M5WS_DEFAULT_FPS),
    _actualFPS(0), _fpsUpdateTime(0), _frameCount(0),
    _initialized(false), _isAP(false), _showInfo(true), _m5Initialized(false),
    _clientCallback(nullptr), _displayWidth(0), _displayHeight(0)
{
    _region = {0, 0, 0, 0, true};
}

M5WebScreen::~M5WebScreen() { stop(); }

// ============================================================================
// Simple API - begin()
// ============================================================================

bool M5WebScreen::begin(const char* apName) {
    _ensureM5Initialized();
    if (_initialized) return true;
    
    log_i("Starting WiFi AP: %s", apName);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(apName);
    delay(100);
    
    _isAP = true;
    return _init();
}

bool M5WebScreen::begin(const char* ssid, const char* password) {
    _ensureM5Initialized();
    if (_initialized) return true;
    
    log_i("Connecting to WiFi: %s", ssid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    
    if (_showInfo) {
        M5.Display.fillScreen(TFT_BLACK);
        M5.Display.setTextColor(TFT_WHITE);
        M5.Display.setTextSize(1);
        M5.Display.setCursor(10, 10);
        M5.Display.println("M5WebScreen");
        M5.Display.print("Connecting to: ");
        M5.Display.println(ssid);
    }
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 40) {
        delay(250);
        if (_showInfo) M5.Display.print(".");
        attempts++;
    }
    
    if (WiFi.status() != WL_CONNECTED) {
        log_e("WiFi connection failed");
        if (_showInfo) {
            M5.Display.println("\nConnection failed!");
        }
        return false;
    }
    
    _isAP = false;
    return _init();
}

bool M5WebScreen::start() {
    _ensureM5Initialized();
    if (_initialized) return true;
    
    // Check if WiFi is already connected
    if (WiFi.status() != WL_CONNECTED && WiFi.getMode() != WIFI_AP) {
        log_e("WiFi not connected. Connect first or use begin()");
        return false;
    }
    
    _isAP = (WiFi.getMode() == WIFI_AP);
    log_i("Starting on existing WiFi (%s mode)", _isAP ? "AP" : "STA");
    
    return _init();
}

void M5WebScreen::_ensureM5Initialized() {
    if (!_m5Initialized) {
        if (M5.Display.width() == 0) {
            auto cfg = M5.config();
            M5.begin(cfg);
        }
        _m5Initialized = true;
    }
}

bool M5WebScreen::_init() {
    _displayWidth = M5.Display.width();
    _displayHeight = M5.Display.height();
    
    if (_displayWidth == 0 || _displayHeight == 0) {
        log_e("Display not ready");
        return false;
    }
    
    _region.w = _displayWidth;
    _region.h = _displayHeight;
    
    if (!_allocateBuffers()) {
        log_e("Buffer allocation failed");
        return false;
    }
    
    _setupWebServer();
    
    _initialized = true;
    _lastFrameTime = millis();
    _fpsUpdateTime = millis();
    
    if (_showInfo) {
        _displayConnectionInfo();
        delay(2000);
    }
    
    log_i("Ready at %s", url().c_str());
    return true;
}

void M5WebScreen::_displayConnectionInfo() {
    M5.Display.fillScreen(TFT_BLACK);
    M5.Display.setTextSize(1);
    
    int y = 10;
    M5.Display.setTextColor(TFT_GREEN);
    M5.Display.setCursor(10, y);
    M5.Display.println("M5WebScreen Ready!");
    y += 25;
    
    M5.Display.setTextColor(TFT_WHITE);
    
    if (_isAP) {
        M5.Display.setCursor(10, y);
        M5.Display.println("Connect to WiFi:");
        y += 15;
        M5.Display.setTextColor(TFT_YELLOW);
        M5.Display.setCursor(20, y);
        M5.Display.println(WiFi.softAPSSID());
        y += 25;
        M5.Display.setTextColor(TFT_WHITE);
    }
    
    M5.Display.setCursor(10, y);
    M5.Display.println("Open in browser:");
    y += 15;
    M5.Display.setTextColor(TFT_CYAN);
    M5.Display.setCursor(20, y);
    M5.Display.println(url());
}

// ============================================================================
// Chainable Setters
// ============================================================================

M5WebScreen& M5WebScreen::fps(uint8_t value) {
    _targetFPS = constrain(value, M5WS_MIN_FPS, M5WS_MAX_FPS);
    _frameInterval = 1000 / _targetFPS;
    return *this;
}

M5WebScreen& M5WebScreen::quality(uint8_t value) {
    _jpegQuality = constrain(value, M5WS_MIN_QUALITY, M5WS_MAX_QUALITY);
    return *this;
}

M5WebScreen& M5WebScreen::region(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    if (x >= _displayWidth) x = 0;
    if (y >= _displayHeight) y = 0;
    if (x + w > _displayWidth) w = _displayWidth - x;
    if (y + h > _displayHeight) h = _displayHeight - y;
    
    _region = {x, y, w, h, false};
    return *this;
}

M5WebScreen& M5WebScreen::fullScreen() {
    _region = {0, 0, _displayWidth, _displayHeight, true};
    return *this;
}

M5WebScreen& M5WebScreen::showInfo(bool show) {
    _showInfo = show;
    return *this;
}

M5WebScreen& M5WebScreen::onClient(M5WS_ClientCallback callback) {
    _clientCallback = callback;
    return *this;
}

// ============================================================================
// Getters
// ============================================================================

uint8_t M5WebScreen::clients() const { return _ws ? _ws->count() : 0; }
bool M5WebScreen::streaming() const { return _ws && _ws->count() > 0; }
IPAddress M5WebScreen::ip() const { return _isAP ? WiFi.softAPIP() : WiFi.localIP(); }
float M5WebScreen::actualFPS() const { return _actualFPS; }
String M5WebScreen::url() const { return "http://" + ip().toString(); }

// ============================================================================
// Legacy API
// ============================================================================

bool M5WebScreen::beginAP(const char* apName, const char* password) {
    _ensureM5Initialized();
    if (_initialized) return true;
    
    WiFi.mode(WIFI_AP);
    (password && strlen(password) >= 8) ? WiFi.softAP(apName, password) : WiFi.softAP(apName);
    delay(100);
    
    _isAP = true;
    return _init();
}

bool M5WebScreen::beginSTA() {
    _ensureM5Initialized();
    if (_initialized) return true;
    if (WiFi.status() != WL_CONNECTED) { log_e("WiFi not connected"); return false; }
    
    _isAP = false;
    return _init();
}

void M5WebScreen::setFPS(uint8_t value) { fps(value); }
uint8_t M5WebScreen::getFPS() const { return _targetFPS; }
void M5WebScreen::setJPEGQuality(uint8_t value) { quality(value); }
uint8_t M5WebScreen::getJPEGQuality() const { return _jpegQuality; }
void M5WebScreen::setRegion(uint16_t x, uint16_t y, uint16_t w, uint16_t h) { region(x, y, w, h); }
void M5WebScreen::resetRegion() { fullScreen(); }
uint8_t M5WebScreen::getClientCount() const { return clients(); }
bool M5WebScreen::hasClients() const { return streaming(); }
IPAddress M5WebScreen::getIP() const { return ip(); }
float M5WebScreen::getActualFPS() const { return actualFPS(); }
size_t M5WebScreen::getLastFrameSize() const { return _lastJpegSize; }

// ============================================================================
// Main Update Loop
// ============================================================================

void M5WebScreen::update() {
    if (!_initialized || !_ws) return;
    
    // Let async tasks run
    yield();
    
    _ws->cleanupClients();
    if (_ws->count() == 0) return;
    
    unsigned long now = millis();
    if (now - _lastFrameTime < _frameInterval) return;
    _lastFrameTime = now;
    
    // Validate buffers
    if (!_rgb565Buffer || !_rgbBuffer || !_jpegBuffer) {
        Serial.println("[M5WS] Buffers invalid!");
        return;
    }
    
    if (!_captureFrame()) return;
    if (!_encodeJPEG()) return;
    
    _sendFrame();
    
    _frameCount++;
    _updateFPS();
}

// ============================================================================
// Internal Methods
// ============================================================================

bool M5WebScreen::_allocateBuffers() {
    uint16_t w = _region.w > 0 ? _region.w : _displayWidth;
    uint16_t h = _region.h > 0 ? _region.h : _displayHeight;
    size_t pixelCount = w * h;
    
    // RGB565 buffer for display capture (2 bytes per pixel)
    _rgb565BufferSize = pixelCount * 2;
    _rgb565Buffer = (uint8_t*)heap_caps_malloc(_rgb565BufferSize, MALLOC_CAP_8BIT);
    if (!_rgb565Buffer) {
        log_e("RGB565 alloc failed (%d bytes)", _rgb565BufferSize);
        return false;
    }
    
    // RGB888 buffer for conversion (3 bytes per pixel)
    _rgbBufferSize = pixelCount * 3;
    _rgbBuffer = (uint8_t*)heap_caps_malloc(_rgbBufferSize, MALLOC_CAP_8BIT);
    if (!_rgbBuffer) {
        log_e("RGB888 alloc failed (%d bytes)", _rgbBufferSize);
        heap_caps_free(_rgb565Buffer); _rgb565Buffer = nullptr;
        return false;
    }
    
    // JPEG buffer (same size as RGB888 should be more than enough)
    _jpegBufferSize = _rgbBufferSize;
    _jpegBuffer = (uint8_t*)heap_caps_malloc(_jpegBufferSize, MALLOC_CAP_8BIT);
    if (!_jpegBuffer) {
        log_e("JPEG alloc failed (%d bytes)", _jpegBufferSize);
        heap_caps_free(_rgb565Buffer); _rgb565Buffer = nullptr;
        heap_caps_free(_rgbBuffer); _rgbBuffer = nullptr;
        return false;
    }
    
    Serial.printf("[M5WS] Buffers allocated: RGB565=%dKB RGB888=%dKB JPEG=%dKB\n", 
                  _rgb565BufferSize/1024, _rgbBufferSize/1024, _jpegBufferSize/1024);
    return true;
}

void M5WebScreen::_freeBuffers() {
    if (_rgb565Buffer) { heap_caps_free(_rgb565Buffer); _rgb565Buffer = nullptr; }
    if (_rgbBuffer) { heap_caps_free(_rgbBuffer); _rgbBuffer = nullptr; }
    if (_jpegBuffer) { heap_caps_free(_jpegBuffer); _jpegBuffer = nullptr; }
    _rgb565BufferSize = _rgbBufferSize = _jpegBufferSize = 0;
}

bool M5WebScreen::_captureFrame() {
    size_t pixelCount = _region.w * _region.h;
    
    if (!_rgb565Buffer || !_rgbBuffer) return false;
    if (pixelCount * 2 > _rgb565BufferSize) return false;
    
    // Capture display to RGB565 buffer
    M5.Display.readRect(_region.x, _region.y, _region.w, _region.h, (uint16_t*)_rgb565Buffer);
    
    // Convert RGB565 to RGB888
    rgb565ToRgb888((uint16_t*)_rgb565Buffer, _rgbBuffer, pixelCount);
    return true;
}

bool M5WebScreen::_encodeJPEG() {
    if (!_rgbBuffer || !_jpegBuffer) return false;
    
    _lastJpegSize = 0;
    JpegBuffer buf = {_jpegBuffer, 0, _jpegBufferSize};
    
    bool success = fmt2jpg_cb(_rgbBuffer, _region.w * _region.h * 3, 
                               _region.w, _region.h,
                               PIXFORMAT_RGB888, _jpegQuality, 
                               jpgWriteCb, &buf);
    
    if (success && buf.size > 0) {
        _lastJpegSize = buf.size;
        return true;
    }
    
    Serial.println("[M5WS] JPEG encode failed");
    return false;
}

void M5WebScreen::_sendFrame() {
    if (_lastJpegSize > 0 && _lastJpegSize < _jpegBufferSize && 
        _jpegBuffer && _ws && _ws->count() > 0) {
        // Make a copy for async send to avoid buffer corruption
        AsyncWebSocketMessageBuffer* buffer = _ws->makeBuffer(_lastJpegSize);
        if (buffer) {
            memcpy(buffer->get(), _jpegBuffer, _lastJpegSize);
            _ws->binaryAll(buffer);
        }
    }
}

void M5WebScreen::_setupWebServer() {
    _server = new AsyncWebServer(M5WS_WEB_PORT);
    _ws = new AsyncWebSocket(M5WS_WS_PATH);
    
    _ws->onEvent([this](AsyncWebSocket* s, AsyncWebSocketClient* c, AwsEventType t, void* a, uint8_t* d, size_t l) {
        if (t == WS_EVT_CONNECT) {
            Serial.printf("[M5WS] Client connected (total: %d)\n", _ws->count());
            if (_clientCallback) _clientCallback(_ws->count());
        } else if (t == WS_EVT_DISCONNECT) {
            Serial.printf("[M5WS] Client disconnected (total: %d)\n", _ws->count());
            if (_clientCallback) _clientCallback(_ws->count());
        }
    });
    
    _server->addHandler(_ws);
    _server->on("/", HTTP_GET, [](AsyncWebServerRequest* r) { r->send_P(200, "text/html", M5WS_INDEX_HTML); });
    _server->on("/status", HTTP_GET, [this](AsyncWebServerRequest* r) {
        r->send(200, "application/json", 
            "{\"clients\":" + String(_ws->count()) + ",\"fps\":" + String(_actualFPS, 1) + 
            ",\"quality\":" + String(_jpegQuality) + ",\"width\":" + String(_region.w) + 
            ",\"height\":" + String(_region.h) + "}");
    });
    _server->onNotFound([](AsyncWebServerRequest* r) { r->send(404); });
    _server->begin();
}

void M5WebScreen::_updateFPS() {
    unsigned long now = millis();
    if (now - _fpsUpdateTime >= 1000) {
        _actualFPS = (float)_frameCount * 1000.0f / (now - _fpsUpdateTime);
        _frameCount = 0;
        _fpsUpdateTime = now;
    }
}

void M5WebScreen::stop() {
    if (_ws) { _ws->closeAll(); delete _ws; _ws = nullptr; }
    if (_server) { _server->end(); delete _server; _server = nullptr; }
    _freeBuffers();
    _initialized = false;
}
