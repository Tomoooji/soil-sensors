#pragma once

const char SCRIPT_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ja">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Soil sensors</title>
    <style>
        body {
            display: flex;
            flex-wrap: wrap;
            justify-content: center;
            align-items: center;
            min-height: 100vh;
            margin: 0;
            padding: 16px;
            box-sizing: border-box;
            background-color: #f0f0f0;
            font-family: Arial, sans-serif;
        }
        .panel {
            min-width: 220px;
            margin: 10px;
            padding: 20px;
            border-radius: 10px;
            background-color: #ffffff;
            box-shadow: 0 4px 8px rgba(0, 0, 0, 0.1);
            text-align: center;
        }
        h1 { font-size: 1.35rem; }
        .raw { color: #555; }
        #connectionStatus { width: 100%; text-align: center; }
    </style>
</head>
<body>
    <div class="panel">
        <h1>温度: <span id="temperatureValue">--</span> °C</h1>
    </div>
    <div class="panel">
        <h1>土壌水分 (SEN0114): <span id="resistiveValue">--</span> %</h1>
        <p class="raw">ADC: <span id="resistiveRaw">--</span></p>
    </div>
    <div class="panel">
        <h1>土壌水分 (SEN0193): <span id="capacitiveValue">--</span> %</h1>
        <p class="raw">ADC: <span id="capacitiveRaw">--</span></p>
    </div>
    <div class="panel">
        <h1>EC (参考値): <span id="ecValue">--</span> mS/cm</h1>
    </div>
    <p id="connectionStatus">接続中...</p>
    <!-- 将来の操作用にボタンを残す -->
    <button id="button">Button</button>
    <script>
    const temperatureValue = document.getElementById('temperatureValue');
    const resistiveValue = document.getElementById('resistiveValue');
    const resistiveRaw = document.getElementById('resistiveRaw');
    const capacitiveValue = document.getElementById('capacitiveValue');
    const capacitiveRaw = document.getElementById('capacitiveRaw');
    const ecValue = document.getElementById('ecValue');
    const connectionStatus = document.getElementById('connectionStatus');
    const button = document.getElementById('button');
    let ws;

    function displayNumber(value) {
        return value === null || !Number.isFinite(Number(value)) || Number(value) < 0
            ? '--'
            : value;
    }

    function connect() {
        const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
        ws = new WebSocket(`${protocol}//${window.location.host}/ws`);
        ws.onopen = () => {
            connectionStatus.textContent = '接続しました';
        };
        ws.onmessage = (event) => {
            try {
                const data = JSON.parse(event.data);
                temperatureValue.textContent = displayNumber(data.temperature);
                ecValue.textContent = displayNumber(data.ec);
                resistiveValue.textContent = displayNumber(data.resistiveMoisture.percent);
                resistiveRaw.textContent = displayNumber(data.resistiveMoisture.raw);
                capacitiveValue.textContent = displayNumber(data.capacitiveMoisture.percent);
                capacitiveRaw.textContent = displayNumber(data.capacitiveMoisture.raw);
            } catch (error) {
                console.error('Invalid sensor message:', error);
            }
        };
        ws.onclose = () => {
            connectionStatus.textContent = '切断されました。再接続します...';
            window.setTimeout(connect, 2000);
        };
        ws.onerror = (error) => {
            console.error('WebSocket error:', error);
            ws.close();
        };
    }

    connect();
    button.addEventListener('click', () => {
        if (ws && ws.readyState === WebSocket.OPEN) {
            ws.send(JSON.stringify({ action: 'buttonPressed' }));
        }
    });
    </script>
</body>
</html>
)rawliteral";
