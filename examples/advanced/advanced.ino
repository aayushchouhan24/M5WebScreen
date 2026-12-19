/**
 * @file advanced.ino  
 * @brief Advanced features: chainable config, callbacks, regions
 */

#include <M5WebScreen.h>

M5WebScreen screen;

// Callback when clients connect/disconnect
void onClientChange(uint8_t count) {
    Serial.printf("Clients changed: %d\n", count);
}

void setup() {
    Serial.begin(115200);
    
    // Chainable configuration - all in one line!
    screen.fps(15)
          .quality(70)
          .onClient(onClientChange)
          .showInfo(true);
    
    // Start with custom AP name
    screen.begin("MyM5Device");
    
    // Optional: stream only part of display
    // screen.region(0, 0, 160, 120);
}

void loop() {
    M5.update();
    
    // Draw animated content
    static float angle = 0;
    M5.Display.fillScreen(TFT_BLACK);
    
    int cx = M5.Display.width() / 2;
    int cy = M5.Display.height() / 2;
    int r = min(cx, cy) - 20;
    
    // Spinning line
    int x = cx + cos(angle) * r;
    int y = cy + sin(angle) * r;
    M5.Display.drawLine(cx, cy, x, y, TFT_GREEN);
    angle += 0.1;
    
    // Status bar
    M5.Display.setTextColor(TFT_WHITE);
    M5.Display.setCursor(5, 5);
    M5.Display.printf("%s", screen.url().c_str());
    M5.Display.setCursor(5, M5.Display.height() - 15);
    M5.Display.printf("FPS:%.1f Q:%d", screen.actualFPS(), screen.getJPEGQuality());
    
    // Button controls
    if (M5.BtnA.wasPressed()) screen.fps(screen.getFPS() + 5);
    if (M5.BtnB.wasPressed()) screen.quality(screen.getJPEGQuality() + 10);
    
    screen.update();
}
