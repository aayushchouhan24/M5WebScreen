/**
 * @file web_content.h
 * @brief PROGMEM stored web UI for M5WebScreen
 */

#ifndef M5WS_WEB_CONTENT_H
#define M5WS_WEB_CONTENT_H

#include <Arduino.h>

// HTML page stored in PROGMEM
const char M5WS_INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
    <title>M5WebScreen</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        body {
            background: #1a1a2e;
            color: #eee;
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
            min-height: 100vh;
            display: flex;
            flex-direction: column;
            align-items: center;
            padding: 20px;
        }
        .header {
            text-align: center;
            margin-bottom: 20px;
        }
        h1 {
            font-size: 1.5em;
            color: #16c79a;
            margin-bottom: 5px;
        }
        .status {
            display: flex;
            gap: 15px;
            flex-wrap: wrap;
            justify-content: center;
            font-size: 0.9em;
            color: #888;
        }
        .status-item {
            display: flex;
            align-items: center;
            gap: 5px;
        }
        .indicator {
            width: 10px;
            height: 10px;
            border-radius: 50%;
            background: #ff4757;
            transition: background 0.3s;
        }
        .indicator.connected {
            background: #16c79a;
            box-shadow: 0 0 10px #16c79a;
        }
        .canvas-container {
            background: #0f0f1a;
            border-radius: 10px;
            padding: 10px;
            box-shadow: 0 4px 20px rgba(0, 0, 0, 0.5);
            position: relative;
        }
        canvas {
            display: block;
            background: #000;
            border-radius: 5px;
            max-width: 100%;
            height: auto;
        }
        .stats {
            margin-top: 20px;
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(120px, 1fr));
            gap: 10px;
            width: 100%;
            max-width: 400px;
        }
        .stat-box {
            background: #0f0f1a;
            border-radius: 8px;
            padding: 15px;
            text-align: center;
        }
        .stat-value {
            font-size: 1.5em;
            font-weight: bold;
            color: #16c79a;
        }
        .stat-label {
            font-size: 0.75em;
            color: #888;
            margin-top: 5px;
        }
        .controls {
            margin-top: 20px;
            display: flex;
            gap: 10px;
            flex-wrap: wrap;
            justify-content: center;
        }
        button {
            background: #16c79a;
            color: #1a1a2e;
            border: none;
            padding: 10px 20px;
            border-radius: 5px;
            font-weight: bold;
            cursor: pointer;
            transition: all 0.2s;
        }
        button:hover {
            background: #13ab85;
            transform: translateY(-2px);
        }
        button:disabled {
            background: #444;
            cursor: not-allowed;
            transform: none;
        }
        .footer {
            margin-top: auto;
            padding-top: 20px;
            font-size: 0.75em;
            color: #555;
        }
        @media (max-width: 480px) {
            body { padding: 10px; }
            h1 { font-size: 1.2em; }
            .stat-box { padding: 10px; }
            .stat-value { font-size: 1.2em; }
        }
    </style>
</head>
<body>
    <div class="header">
        <h1>M5WebScreen</h1>
        <div class="status">
            <div class="status-item">
                <div class="indicator" id="indicator"></div>
                <span id="connectionStatus">Disconnected</span>
            </div>
            <div class="status-item">
                <span id="resolution">--</span>
            </div>
        </div>
    </div>

    <div class="canvas-container">
        <canvas id="screen"></canvas>
    </div>

    <div class="stats">
        <div class="stat-box">
            <div class="stat-value" id="fps">0</div>
            <div class="stat-label">FPS</div>
        </div>
        <div class="stat-box">
            <div class="stat-value" id="frameSize">0</div>
            <div class="stat-label">KB/frame</div>
        </div>
        <div class="stat-box">
            <div class="stat-value" id="latency">0</div>
            <div class="stat-label">ms latency</div>
        </div>
    </div>

    <div class="controls">
        <button id="fullscreenBtn">Fullscreen</button>
        <button id="reconnectBtn" disabled>Reconnect</button>
    </div>

    <div class="footer">
        M5WebScreen - Real-time Display Streaming
    </div>

    <script>
        const canvas = document.getElementById('screen');
        const ctx = canvas.getContext('2d');
        const indicator = document.getElementById('indicator');
        const connectionStatus = document.getElementById('connectionStatus');
        const resolutionEl = document.getElementById('resolution');
        const fpsEl = document.getElementById('fps');
        const frameSizeEl = document.getElementById('frameSize');
        const latencyEl = document.getElementById('latency');
        const fullscreenBtn = document.getElementById('fullscreenBtn');
        const reconnectBtn = document.getElementById('reconnectBtn');

        let ws = null;
        let frameCount = 0;
        let lastFpsUpdate = performance.now();
        let lastFrameTime = performance.now();
        let currentFps = 0;
        let reconnectAttempts = 0;
        const maxReconnectAttempts = 10;
        const reconnectDelay = 2000;

        function connect() {
            const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
            const wsUrl = `${protocol}//${window.location.host}/ws`;
            
            console.log('Connecting to:', wsUrl);
            ws = new WebSocket(wsUrl);
            ws.binaryType = 'arraybuffer';

            ws.onopen = () => {
                console.log('WebSocket connected');
                indicator.classList.add('connected');
                connectionStatus.textContent = 'Connected';
                reconnectBtn.disabled = true;
                reconnectAttempts = 0;
            };

            ws.onclose = () => {
                console.log('WebSocket disconnected');
                indicator.classList.remove('connected');
                connectionStatus.textContent = 'Disconnected';
                reconnectBtn.disabled = false;
                
                // Auto reconnect
                if (reconnectAttempts < maxReconnectAttempts) {
                    reconnectAttempts++;
                    connectionStatus.textContent = `Reconnecting (${reconnectAttempts}/${maxReconnectAttempts})...`;
                    setTimeout(connect, reconnectDelay);
                }
            };

            ws.onerror = (error) => {
                console.error('WebSocket error:', error);
            };

            ws.onmessage = (event) => {
                const now = performance.now();
                const latency = now - lastFrameTime;
                lastFrameTime = now;
                
                // Update latency display (smoothed)
                const displayLatency = Math.round(latency);
                latencyEl.textContent = displayLatency;

                // Decode and display frame
                const blob = new Blob([event.data], { type: 'image/jpeg' });
                const url = URL.createObjectURL(blob);
                const img = new Image();
                
                img.onload = () => {
                    // Update canvas size if needed
                    if (canvas.width !== img.width || canvas.height !== img.height) {
                        canvas.width = img.width;
                        canvas.height = img.height;
                        resolutionEl.textContent = `${img.width}x${img.height}`;
                    }
                    
                    ctx.drawImage(img, 0, 0);
                    URL.revokeObjectURL(url);
                    
                    // Update FPS counter
                    frameCount++;
                    const elapsed = now - lastFpsUpdate;
                    if (elapsed >= 1000) {
                        currentFps = Math.round((frameCount * 1000) / elapsed);
                        fpsEl.textContent = currentFps;
                        frameCount = 0;
                        lastFpsUpdate = now;
                    }
                    
                    // Update frame size
                    const sizeKB = (event.data.byteLength / 1024).toFixed(1);
                    frameSizeEl.textContent = sizeKB;
                };
                
                img.onerror = () => {
                    URL.revokeObjectURL(url);
                    console.error('Failed to decode frame');
                };
                
                img.src = url;
            };
        }

        // Fullscreen toggle
        fullscreenBtn.addEventListener('click', () => {
            const container = document.querySelector('.canvas-container');
            if (document.fullscreenElement) {
                document.exitFullscreen();
            } else {
                container.requestFullscreen().catch(err => {
                    console.error('Fullscreen error:', err);
                });
            }
        });

        // Manual reconnect
        reconnectBtn.addEventListener('click', () => {
            reconnectAttempts = 0;
            if (ws) {
                ws.close();
            }
            connect();
        });

        // Handle fullscreen change
        document.addEventListener('fullscreenchange', () => {
            if (document.fullscreenElement) {
                fullscreenBtn.textContent = 'Exit Fullscreen';
                canvas.style.maxWidth = '100vw';
                canvas.style.maxHeight = '100vh';
                canvas.style.objectFit = 'contain';
            } else {
                fullscreenBtn.textContent = 'Fullscreen';
                canvas.style.maxWidth = '100%';
                canvas.style.maxHeight = '';
                canvas.style.objectFit = '';
            }
        });

        // Initialize
        connect();
    </script>
</body>
</html>
)rawliteral";

#endif // M5WS_WEB_CONTENT_H
