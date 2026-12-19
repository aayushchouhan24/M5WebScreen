/**
 * @file wifi_connect.ino
 * @brief Connect to existing WiFi network
 * 
 * Stream accessible from any device on your network.
 */

#include <M5WebScreen.h>

M5WebScreen screen;

void setup() {
    // Connect to your WiFi - that's it!
    screen.begin("YourWiFiName", "YourPassword");
    
    // Optional: customize settings with chainable methods
    // screen.fps(15).quality(70);
}

void loop() {
    // Draw something
    static uint8_t hue = 0;
    M5.Display.fillScreen(M5.Display.color565(hue++, 255 - hue, hue * 2));
    
    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Display.setCursor(5, 5);
    M5.Display.println(screen.url());
    M5.Display.printf("Clients: %d", screen.clients());
    
    screen.update();
}
