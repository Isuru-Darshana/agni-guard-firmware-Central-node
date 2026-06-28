# AGNI GUARD — Central Node Firmware v2.0

ESP32-S3 central gateway firmware for the AGNI GUARD wildfire early detection system.  
Built with ESP-IDF v5.2.3.

**Knuckles Range Conservation Forest Deployment**  
General Sir John Kotelawala Defence University — Final Year Project 2025

---

## Overview

The central node is the intelligence hub of the AGNI GUARD sensor network. It receives environmental data from up to 6 distributed edge nodes via LoRa, runs fire risk algorithms, and uploads results to Google Sheets via WiFi.

Edge nodes handle sensing and transmission. The central node handles all decision logic.

---

## Hardware

| Component | Details |
|-----------|---------|
| MCU | ESP32-S3 DevKitC-1 |
| LoRa | SX1278 (Ra-02) @ 433 MHz |
| Anemometer | Reed switch type, GPIO interrupt |

### SX1278 Pin Mapping

| Signal | GPIO |
|--------|------|
| MOSI | 11 |
| MISO | 12 |
| SCK | 13 |
| NSS | 10 |
| RST | 14 |
| DIO0 | 9 |

### LoRa Parameters

| Parameter | Value |
|-----------|-------|
| Frequency | 433 MHz |
| Bandwidth | 125 kHz |
| Spreading Factor | 10 |
| TX Power | 17 dBm |
| CRC | Enabled |

---

## Architecture

```
LoRa RX (lora_rx_task)
        │
        │  xRxQueue (node_data_t)
        ▼
Processing Task (processing_task)
   ├── Sensor Fusion
   ├── Rate of Change
   ├── Risk Score
   ├── Fire Stage
        │
        ├── xTxQueue (ack_msg_t) ──► LoRa TX (lora_tx_task)
        │
        └── xUploadQueue (upload_msg_t) ──► WiFi Upload (wifi_upload_task)
                                                    │
                                                    ▼
                                           Google Sheets (HTTP POST)
```

---

## Algorithm

### Sensor Fusion

Two temperature/humidity sensors per edge node (BME680 + BME280) are fused to reduce noise.

- If |T_680 − T_280| > 5°C → use BME280 only (BME680 heater distorts reading)
- Otherwise → 70% BME280 + 30% BME680

### Gas Ratio

```
gas_ratio = current_gas_resistance / calibrated_baseline
```

- Ratio < 1.0 → more VOCs than clean air baseline → smoke/fire indicator
- Baseline set by edge node after 2-hour calibration at deployment site

### Rate of Change

Computed per node across consecutive LoRa packets:

| Signal | Unit |
|--------|------|
| Temperature rate | °C / min |
| Humidity rate | %RH / min |
| PM2.5 rate | µg/m³ / min |
| Gas rate | kΩ / min |

### Risk Score

Weighted combination (must sum to 1.0):

| Factor | Weight | Rationale |
|--------|--------|-----------|
| PM2.5 | 0.50 | Primary smoke particle indicator |
| Gas ratio | 0.25 | VOC / combustion early warning |
| Temperature | 0.15 | Heat signature |
| Humidity (inverse) | 0.10 | Dryness indicator |

**PM2.5 normalisation:** 0 → 500 µg/m³ maps to 0 → 100  
**Temperature:** Rise above 28°C (Sri Lanka baseline), up to 20°C rise = score 100  
**Humidity:** 90%RH → score 0, 30%RH → score 100 (inverse — dry = higher risk)  
**Gas:** (1 − gas_ratio) × 100, clamped 0–100  

Rapid change detected (any threshold exceeded) → score × 1.25 boost.

### Fire Stage

| Stage | Condition |
|-------|-----------|
| NORMAL | Risk < 25 |
| ALERT | Risk ≥ 25 |
| ELEVATED | Risk ≥ 50 |
| CRITICAL | Risk ≥ 75 |
| RAIN | Humidity > 90% RH override |

**PM2.5 hard override:**  
≥ 300 µg/m³ → CRITICAL regardless of risk score  
≥ 200 µg/m³ → minimum ELEVATED

System stage = worst stage across all active nodes.

---

## LoRa Protocol

### Data Packet (Edge → Central)

Binary packed struct. Fields:

```
bme680_temp, bme680_humidity, bme680_pressure, bme680_gas,
bme280_temp, bme280_humidity, bme280_pressure,
pm2_5, pm10, battery_soc, battery_voltage,
gas_baseline, sequence
```

### ACK Packet (Central → Edge)

```c
struct AckPacket {
    uint8_t  node_id;
    uint8_t  status;
    uint8_t  priority;
    uint8_t  fire_stage;   // edge node adjusts sleep interval
    int8_t   rssi;
    uint16_t sequence_number;
    uint8_t  checksum;     // XOR of bytes 0-6
};
```

Sleep intervals by stage: NORMAL=2min, ALERT=2min, ELEVATED=2min, CRITICAL=2min, RAIN=5min

---

## Google Sheets Integration

Data is uploaded via HTTP POST to a Google Apps Script web app after each processed packet.

### Configuration

**1. Set WiFi credentials** in `main/tasks/wifi_upload_task.c`:
```c
#define WIFI_SSID      "your_network_name"
#define WIFI_PASSWORD  "your_password"
```

**2. Set Apps Script URL** in `main/upload/google_sheets.h`:
```c
#define SHEETS_URL "https://script.google.com/macros/s/YOUR_SCRIPT_ID/exec"
```

**3. Run `createSheets()`** in Apps Script editor once to create all sheet tabs.

### JSON Payload

```json
{
  "node_id": 1,
  "seq": 42,
  "stage": "ALERT",
  "fire_stage": 1,
  "risk_score": 35.5,
  "bme680_temp": 28.5,
  "bme680_humidity": 65.2,
  "bme680_pressure": 1013.25,
  "bme680_gas": 45.3,
  "gas_baseline": 120.5,
  "gas_ratio": 0.376,
  "bme280_temp": 27.8,
  "bme280_humidity": 63.1,
  "bme280_pressure": 1013.10,
  "pm2_5": 45,
  "pm10": 62,
  "battery_soc": 87,
  "battery_voltage": 7.85,
  "temp_fused": 28.2,
  "humidity_fused": 64.4,
  "temp_rate": 0.5,
  "humidity_rate": -0.2,
  "pm25_rate": 2.1,
  "gas_rate": -0.8
}
```

### Google Sheets Structure

| Sheet | Contents |
|-------|----------|
| NodeData | One row per packet — all sensor readings, rates, risk score |
| AggregateData | System-level averages/min/max across all nodes |
| Alerts | Triggered when stage ≥ CRITICAL, PM2.5 ≥ 300, gas_ratio < 0.5 |
| SystemLog | POST received, errors, processing events |

---

## Build

```bash
# Set target
idf.py set-target esp32s3

# Build
idf.py build

# Flash + monitor
idf.py -p COM_PORT flash monitor
```

Requires ESP-IDF v5.2.3.

---

## Project Structure

```
central_node/
├── main/
│   ├── central_node.c          # Entry point, task spawner
│   ├── tasks/
│   │   ├── lora_rx_task.c      # LoRa receive loop
│   │   ├── lora_tx_task.c      # ACK transmit
│   │   ├── processing_task.c   # Algorithm pipeline
│   │   └── wifi_upload_task.c  # WiFi + HTTP upload
│   ├── algorithm/
│   │   ├── sensor_fusion.c     # BME680/BME280 fusion
│   │   ├── rate_of_change.c    # dT/dt, dPM/dt, dGas/dt, dH/dt
│   │   ├── risk_score.c        # Weighted risk computation
│   │   └── fire_stage.c        # Stage determination + PM2.5 override
│   ├── protocol/
│   │   ├── packet_parser.c     # LoRa binary packet → node_data_t
│   │   └── ack_builder.c       # Build ACK packet
│   ├── node_manager/
│   │   └── node_manager.c      # Node table, timeout tracking
│   └── upload/
│       ├── google_sheets.c     # HTTP POST to Apps Script
│       └── json_builder.c      # Build JSON payload
└── components/
    ├── sx1278/                 # SX1278 LoRa driver
    ├── nvs_config/             # NVS read/write helpers
    └── anemometer/             # Wind speed (interrupt-based)
```

---

## Node Timeout

Node marked inactive after `NODE_TIMEOUT_MS` (5 minutes) with no packet received.  
Inactive nodes are excluded from system stage calculation.

---

## Related Repository

Edge node firmware: [agni-guard-firmware](https://github.com/Isuru-Darshana/agni-guard-firmware)
