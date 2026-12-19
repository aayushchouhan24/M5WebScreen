/**
 * @file existing_wifi.ino
 * @brief Add M5WebScreen to app that already uses WiFi
 * 
 * Use screen.start() when your app already manages WiFi!
 */

#include <M5Unified.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <M5WebScreen.h>

M5WebScreen screen;

// Your existing WiFi setup
const char* WIFI_SSID = "YourWiFi";
const char* WIFI_PASS = "YourPassword";

void setup() {
    M5.begin();
    Serial.begin(115200);
    
    // === YOUR EXISTING WIFI CODE ===
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    M5.Display.println("Connecting to WiFi...");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        M5.Display.print(".");
    }
    M5.Display.println("\nConnected!");
    M5.Display.println(WiFi.localIP());
    
    // Your other setup (MQTT, HTTP, etc.)
    // mqttClient.connect(...);
    // setupOTA();
    // etc...
    
    // === ADD STREAMING - JUST ONE LINE! ===
    screen.showInfo(false)  // Don't overwrite your display
          .start();         // Start on existing WiFi
    
    Serial.print("Stream at: ");
    Serial.println(screen.url());
}

void loop() {
    M5.update();
    
    // === YOUR EXISTING APP CODE ===
    // mqttClient.loop();
    // fetchData();
    // etc...
    
    // Draw your app UI
    M5.Display.fillScreen(TFT_DARKGREEN);
    M5.Display.setTextColor(TFT_WHITE);
    M5.Display.setCursor(10, 10);
    M5.Display.println("My IoT App");
    M5.Display.printf("Uptime: %lus\n", millis() / 1000);
    M5.Display.printf("Heap: %d\n", ESP.getFreeHeap());
    
    // Example: fetch data every 10 seconds
    static unsigned long lastFetch = 0;
    if (millis() - lastFetch > 10000) {
        // HTTPClient http;
        // http.begin("http://api.example.com/data");
        // ...
        lastFetch = millis();
    }
    
    // === ADD THIS TO STREAM ===
    screen.update();
}
