/**
 * @file basic_stream.ino
 * @brief Simplest M5WebScreen example - just 3 lines needed!
 * 
 * 1. Upload to any M5Stack device
 * 2. Connect phone/laptop to WiFi "M5WebScreen"  
 * 3. Open http://192.168.4.1 in browser
 */

#include <M5WebScreen.h>

M5WebScreen screen;

void setup() {
    screen.begin();  // That's it!
}

void loop() {
    // Draw something
    static int x = 60, y = 60, dx = 3, dy = 2;
    
    M5.Display.fillScreen(TFT_NAVY);
    
    // Bouncing ball
    x += dx; y += dy;
    if (x < 15 || x > M5.Display.width() - 15) dx = -dx;
    if (y < 15 || y > M5.Display.height() - 15) dy = -dy;
    M5.Display.fillCircle(x, y, 15, TFT_YELLOW);
    
    // Status
    M5.Display.setTextColor(TFT_WHITE);
    M5.Display.setCursor(5, 5);
    M5.Display.printf("Clients: %d  FPS: %.1f", screen.clients(), screen.actualFPS());
    
    // Stream to browser
    screen.update();
}
