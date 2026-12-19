# M5WebScreen

<p align="center">
  <img src="https://static-cdn.m5stack.com/resource/public/assets/m5logo2022.svg" alt="M5Stack Logo" width="200" />
</p>

<p align="center">
  <strong>📺 Stream M5Stack display to any web browser in real-time</strong>
</p>

<p align="center">
  <a href="#"><img src="https://img.shields.io/badge/platform-ESP32-blue?style=flat-square" alt="platform" /></a>
  <a href="#"><img src="https://img.shields.io/badge/framework-Arduino-00979D?style=flat-square&logo=arduino&logoColor=white" alt="arduino" /></a>
  <a href="#"><img src="https://img.shields.io/badge/license-MIT-green?style=flat-square" alt="license" /></a>
</p>

---

**M5WebScreen** captures your M5Stack display, encodes it to JPEG, and streams it to any web browser via WebSocket. Perfect for demos, debugging, remote monitoring, or sharing your project with others.

## ✨ Features

| Feature | Description |
|---------|-------------|
| 🚀 **3-Line Setup** | Just `begin()` and `update()` - that's it |
| 📱 **Zero Config WiFi** | Creates hotspot automatically, or connects to yours |
| 🌐 **Built-in Web UI** | Responsive viewer with FPS counter, auto-reconnect |
| ⚡ **Low Latency** | WebSocket binary streaming, hardware JPEG encoding |
| 🔗 **Chainable API** | `screen.fps(15).quality(70).region(0,0,160,120)` |
| 💾 **Memory Safe** | Buffer reuse, no heap fragmentation |

## 📦 Installation

```bash
# Arduino IDE
Sketch → Include Library → Manage Libraries → Search "M5WebScreen" → Install

# PlatformIO
lib_deps = m5stack/M5WebScreen
```

### Dependencies (auto-installed)
- [M5Unified](https://github.com/m5stack/M5Unified)
- [ESPAsyncWebServer](https://github.com/me-no-dev/ESPAsyncWebServer)
- [AsyncTCP](https://github.com/me-no-dev/AsyncTCP)

## 🚀 Quick Start

```cpp
#include <M5WebScreen.h>

M5WebScreen screen;

void setup() { screen.begin(); }
void loop()  { screen.update(); }
```

📱 Connect to WiFi **`M5WebScreen`** → 🌐 Open **`http://192.168.4.1`**

---

## 🎯 Usage

### 1️⃣ Create WiFi Hotspot

```cpp
screen.begin();              // Hotspot: "M5WebScreen"
screen.begin("MyDevice");    // Hotspot: "MyDevice"
```

### 2️⃣ Connect to Existing WiFi

```cpp
screen.begin("WiFiName", "Password");
Serial.println(screen.url());  // http://192.168.x.x
```

### 3️⃣ Add to App Already Using WiFi

```cpp
// Your existing code
WiFi.begin("MyWiFi", "pass");
while (WiFi.status() != WL_CONNECTED) delay(500);
mqttClient.connect(...);

// Just add this - won't touch your WiFi!
screen.start();
```

---

## ⚙️ Configuration

All methods are **chainable**:

```cpp
screen.fps(15)                  // Target FPS (1-30)
      .quality(70)              // JPEG quality (20-90)
      .region(0, 0, 160, 120)   // Capture region
      .showInfo(false)          // Hide connection screen
      .onClient([](uint8_t n) {
          Serial.printf("Viewers: %d\n", n);
      });
```

| Method | Default | Description |
|--------|---------|-------------|
| `fps(n)` | 10 | Frames per second |
| `quality(n)` | 60 | JPEG quality (lower = faster) |
| `region(x,y,w,h)` | full | Capture area |
| `fullScreen()` | — | Reset to full display |
| `showInfo(bool)` | true | Show/hide connection info |
| `onClient(fn)` | — | Viewer connect callback |

---

## 📊 Status Methods

```cpp
screen.clients()      // 0, 1, 2... viewer count
screen.streaming()    // true if anyone watching
screen.url()          // "http://192.168.4.1"
screen.actualFPS()    // Measured FPS
```

---

## 📁 Project Structure

```
M5WebScreen/
├── src/
│   ├── M5WebScreen.h       # Main header
│   ├── M5WebScreen.cpp     # Implementation
│   └── web_content.h       # Embedded web UI
├── examples/
│   ├── basic_stream/       # Minimal example
│   ├── wifi_connect/       # Connect to WiFi
│   ├── existing_wifi/      # Add to existing app
│   └── advanced/           # All features
├── library.properties
└── README.md
```

---

## 📜 API Reference

| Method | Description |
|--------|-------------|
| `begin()` | Start with hotspot "M5WebScreen" |
| `begin("name")` | Start with custom hotspot name |
| `begin("ssid", "pass")` | Connect to WiFi and start |
| `start()` | Start on existing WiFi connection |
| `update()` | Stream frame (call in loop) |
| `stop()` | Stop streaming |

---

## 🎨 Supported Devices

All M5Stack devices with displays:

| Device | Resolution | Expected FPS |
|--------|------------|--------------|
| M5StickC Plus | 135×240 | 10-15 |
| M5Stack Basic | 320×240 | 8-12 |
| M5Stack Core2 | 320×240 | 10-15 |
| M5Stack CoreS3 | 320×240 | 12-18 |
| M5Paper | 540×960 | 2-5 |

---

## 🔧 Troubleshooting

| Problem | Solution |
|---------|----------|
| Display not ready | Let M5WebScreen call `M5.begin()` or call it yourself first |
| Buffer allocation failed | Use `region()` for smaller capture area |
| Low FPS | Reduce `quality()` and `fps()` |
| Can't connect | Ensure same WiFi network or connected to hotspot |

---

## 🤝 Contributing

Contributions welcome!

1. Fork the repository
2. Create feature branch (`git checkout -b feature/amazing`)
3. Commit changes (`git commit -m 'Add amazing feature'`)
4. Push to branch (`git push origin feature/amazing`)
5. Open a Pull Request

---

## 🌟 Author

<table>
  <tr>
    <td align="center">
      <a href="https://github.com/aayushchouhan24">
        <img src="https://gravatar.com/userimage/226260988/f5429ad9b09c533449dab984eb05cdbf.jpeg?size=256" width="100px;" alt="Aayush Chouhan" style="border-radius: 50%;" />
        <br />
        <sub><b>Aayush Chouhan</b></sub>
      </a>
      <br />
      <a href="https://www.instagram.com/aayushchouhan_24/" title="Instagram"><img src="https://img.shields.io/badge/-Instagram-E4405F?style=flat-square&logo=instagram&logoColor=white" /></a>
      <a href="https://www.linkedin.com/in/aayushchouhan24/" title="LinkedIn"><img src="https://img.shields.io/badge/-LinkedIn-0077B5?style=flat-square&logo=linkedin&logoColor=white" /></a>
      <a href="https://github.com/aayushchouhan24" title="GitHub"><img src="https://img.shields.io/badge/-GitHub-181717?style=flat-square&logo=github&logoColor=white" /></a>
    </td>
  </tr>
</table>

---

## 📄 License

MIT License

---

<p align="center">
  Built with ❤️ for
  <a href="https://m5stack.com/">M5Stack</a> •
  <a href="https://github.com/lovyan03/LovyanGFX">LovyanGFX</a> •
  <a href="https://github.com/me-no-dev/ESPAsyncWebServer">ESPAsyncWebServer</a>
</p>
