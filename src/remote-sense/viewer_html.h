#pragma once

const char SCRIPT_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Remote Sensor</title>
    <style>
        body {
            display: flex;
            justify-content: center;
            align-items: center;
            height: 100vh;
            margin: 0;
            background-color: #f0f0f0;
            font-family: Arial, sans-serif;
        }
        .panel {
            margin: 20px;
            padding: 20px;
            border-radius: 10px;
            background-color: #ffffff;
            box-shadow: 0 4px 8px rgba(0, 0, 0, 0.1);
            text-align: center;
        }
    </style>
</head>
<body>
    <div class="panel" id="temperaturePanel">
        <h1>Temperature: <span id="temperatureValue">--</span> °C</h1>
    </div>
    <div class="panel" id="moisturePanel">
        <h1>Moisture: <span id="moistureValue">--</span> %</h1>
    </div>
    <div class="panel" id="ecPanel">
        <h1>EC: <span id="ecValue">--</span> mS/cm</h1>
    </div>
    <!-- 多分あとで使うかもしれないので -->
    <button class="button" id="Button">Button</button>
    <script>
    const temperatureValue = document.getElementById('temperatureValue');
    const moistureValue = document.getElementById('moistureValue');
    const ecValue = document.getElementById('ecValue');

    const ws = new WebSocket('ws://' + window.location.hostname + ':81/');
    ws.onmessage = function(event) {
        const data = JSON.parse(event.data);
        temperatureValue.textContent = data.temperature;
        moistureValue.textContent = data.moisture;
        ecValue.textContent = data.ec;
        console.log('Received data:', data);
    };

    ws.onopen = function() {
        console.log('WebSocket connection established');
    };

    ws.onclose = function() {
        console.log('WebSocket connection closed');
    };

    ws.onerror = function(error) {
        console.error('WebSocket error:', error);
    };

    const button = document.getElementById('Button');
    button.addEventListener('click', () => {
        if (ws.readyState === WebSocket.OPEN) {
            ws.send(JSON.stringify({ action: 'buttonPressed' }));
            console.log('Button pressed, message sent to server');
        } else {
            console.error('WebSocket is not open. Ready state:', ws.readyState);
        }
    });
    </script>
</body>
</html>
)rawliteral";