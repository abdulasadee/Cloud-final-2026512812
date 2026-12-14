# S17 – Cheese Aging Cave Monitoring System

**IoT-Based Environmental Monitoring and Alert System Using ESP32-S3, Azure IoT Hub, and Cloud Services**

## 1. Project Overview

The Cheese Aging Cave Monitoring System is an IoT-based environmental monitoring solution designed to monitor temperature and relative humidity inside a cheese aging environment.

The system uses an ESP32-S3 microcontroller and a DHT22 sensor to collect environmental data and transmit it to Microsoft Azure IoT Hub. Cloud-based processing calculates Vapor Pressure Deficit (VPD), determines the environmental condition, stores telemetry data, and generates email alerts when humidity falls below the defined threshold.

The project also supports environmental data visualization through a monitoring dashboard.

### Main Objectives

- Monitor temperature and relative humidity in real time.
- Transmit sensor data securely to Azure IoT Hub.
- Calculate Vapor Pressure Deficit (VPD).
- Classify environmental conditions for cheese aging.
- Store telemetry data in Azure Cosmos DB.
- Archive raw telemetry data in Azure Storage.
- Generate email alerts when humidity falls below 80%.
- Support monitoring and analysis through a dashboard.

## 2. System Architecture

```mermaid
flowchart TD
    A[DHT22 Sensor] --> B[ESP32-S3]
    B --> C[Wi-Fi Connection]
    C --> D[Azure IoT Hub]
    D --> E[Azure Functions]
    E --> F[VPD Calculation]
    F --> G[Azure Cosmos DB]
    D --> H[Azure Event Grid]
    H --> I[Humidity Filter: Below 80%]
    I --> J[Azure Logic App]
    J --> K[Email Notification]
    D --> L[Raw Telemetry Archive]
    G --> M[Monitoring Dashboard]
```

### Data Flow

1. The DHT22 sensor measures temperature and humidity.
2. ESP32-S3 collects sensor readings.
3. The ESP32-S3 connects to Wi-Fi and sends telemetry to Azure IoT Hub using MQTT over TLS.
4. Azure Functions processes incoming telemetry and calculates VPD.
5. Processed data is stored in Azure Cosmos DB.
6. Raw telemetry data is archived in Azure Storage.
7. Azure Event Grid filters telemetry events based on humidity.
8. Azure Logic Apps sends email notifications when humidity is below 80%.
9. The monitoring dashboard supports environmental data visualization.

## 3. Hardware Components

| Component | Description |
|---|---|
| ESP32-S3 | Main IoT microcontroller |
| DHT22 | Temperature and humidity sensor |
| Wi-Fi | Wireless communication |
| Wokwi | Virtual hardware simulation environment |

### Hardware Configuration

| Parameter | Configuration |
|---|---|
| Microcontroller | ESP32-S3 |
| Sensor | DHT22 |
| Sensor Data Pin | GPIO 21 |
| Wi-Fi SSID | Wokwi-GUEST |
| Telemetry Interval | 60 seconds |
| Communication Protocol | MQTT over TLS |

## 4. Azure Cloud Services

The project uses the following Microsoft Azure services:

| Azure Service | Purpose |
|---|---|
| Azure IoT Hub | Secure IoT device connectivity |
| Azure Functions | Telemetry processing and VPD calculation |
| Azure Cosmos DB | Processed telemetry storage |
| Azure Storage | Raw telemetry archival |
| Azure Event Grid | Event-based humidity filtering |
| Azure Logic Apps | Automated email notifications |
| Azure Monitor / Log Analytics | Monitoring and telemetry analysis |

### Azure Resource Configuration

| Resource | Name |
|---|---|
| IoT Hub | `asad-iot-student-hub` |
| Device ID | `s17-2026512812` |
| Function App | `asadDht22Func` |
| Function | `processTelemetry` |
| Cosmos DB | `asad-iot-student-hub-cosmos-db` |
| Database | `iotdb` |
| Container | `telemetry` |
| Logic App | `s17-cheese-cave-alert` |
| Event Grid Subscription | `s17-humidity-alert` |

## 5. Sensor Telemetry Format

The ESP32-S3 transmits telemetry in JSON format.

Example:

```json
{
  "deviceId": "s17-2026512812",
  "scenario": "S17",
  "temperature": 13,
  "humidity": 70,
  "msgCount": 1,
  "timestamp": 1797206400
}
```

### Telemetry Parameters

| Parameter | Description |
|---|---|
| deviceId | Unique IoT device identifier |
| scenario | Project scenario identifier |
| temperature | Temperature in Celsius |
| humidity | Relative humidity in percentage |
| msgCount | Telemetry message counter |
| timestamp | Unix timestamp |

Telemetry is transmitted every 60 seconds.

## 6. Vapor Pressure Deficit (VPD) Calculation

VPD is used to evaluate the moisture condition of the cheese aging environment.

The system calculates saturation vapor pressure using:

\[
SVP=0.6108 \times e^{\frac{17.27T}{T+237.3}}
\]

VPD is calculated as:

\[
VPD=SVP \times \left(1-\frac{RH}{100}\right)
\]

Where:

- \(T\) = Temperature in Celsius
- \(RH\) = Relative Humidity in percentage
- \(SVP\) = Saturation Vapor Pressure in kPa
- \(VPD\) = Vapor Pressure Deficit in kPa

The calculated VPD is rounded to two decimal places.

### Environmental Classification

| VPD Range | Status |
|---|---|
| VPD less than 0.05 | SATURATED |
| 0.05 to less than 0.25 | AGING OK |
| 0.25 or higher | TOO DRY |

## 7. Email Alert System

The project uses Azure Event Grid and Azure Logic Apps to implement automated email notifications.

### Alert Condition

An email notification is triggered when:

```text
Humidity < 80%
```

### Event Grid Configuration

- Event Source: Azure IoT Hub
- Event Type: `Microsoft.Devices.DeviceTelemetry`
- Endpoint Type: Web Hook
- Advanced Filter: `data.body.humidity`
- Filter Operator: `NumberLessThan`
- Filter Value: `80`

### Email Notification

**Subject Format:**

```text
[S17] CheeseCave ALERT: Temperature C, Humidity %
```

The email contains:

- Device ID
- Scenario ID
- Temperature
- Relative humidity
- Event timestamp
- Alert condition

The notification reminds the operator to inspect the cheese aging environment.

## 8. Database Storage

Processed telemetry is stored in Azure Cosmos DB.

### Database Configuration

- Database: `iotdb`
- Container: `telemetry`

### Stored Data Fields

| Field | Data Type |
|---|---|
| deviceId | String |
| scenario | String |
| temperature | Number |
| humidity | Number |
| vpd | Number |
| vpdStatus | String |
| timestamp | Number |

Raw sensor telemetry is also archived in Azure Storage.

## 9. Dashboard and Monitoring

The monitoring interface is designed to support environmental monitoring and data analysis.

### Dashboard Features

- Real-time temperature monitoring
- Relative humidity monitoring
- VPD calculation and visualization
- Environmental status classification
- Historical telemetry analysis
- VPD trend indication

### VPD Trend Indicator

The dashboard compares the current VPD with the previous VPD reading.

| Condition | Indicator |
|---|---|
| VPD increases by more than 0.02 | ↑ |
| VPD decreases by more than 0.02 | ↓ |
| Change remains within ±0.02 | → |

## 10. Testing and Validation

The following test cases are used to validate the VPD calculation and email alert conditions.

| Temperature | Humidity | Expected VPD | Expected Status | Email Alert |
|---|---:|---:|---|---|
| 12°C | 90% | 0.14 | AGING OK | No |
| 13°C | 70% | 0.45 | TOO DRY | Yes |

### Test Case 1: Normal Aging Condition

- Temperature: 12°C
- Humidity: 90%
- Expected VPD: 0.14 kPa
- Expected Status: AGING OK
- Email Alert: Not triggered

### Test Case 2: Low Humidity Condition

- Temperature: 13°C
- Humidity: 70%
- Expected VPD: 0.45 kPa
- Expected Status: TOO DRY
- Email Alert: Triggered

## 11. Silent Device Monitoring

The project includes a silent-device monitoring requirement.

If the IoT device does not transmit telemetry for 15 minutes, the system should identify the device as inactive and notify the operator.

This requirement supports continuous monitoring and helps identify communication failures.

## 12. Project Setup

### Step 1: Hardware Simulation

1. Open the Wokwi ESP32-S3 project.
2. Connect the DHT22 sensor to GPIO 21.
3. Configure Wi-Fi using `Wokwi-GUEST`.
4. Upload the ESP32-S3 firmware.

### Step 2: Azure IoT Hub

1. Create or configure an Azure IoT Hub.
2. Register the device ID.
3. Obtain the device authentication key securely.
4. Configure MQTT connectivity.

### Step 3: Telemetry Processing

1. Configure Azure Functions.
2. Receive IoT telemetry.
3. Calculate VPD.
4. Determine environmental status.
5. Store processed telemetry in Cosmos DB.

### Step 4: Event Grid and Email Alerts

1. Create an Event Grid subscription.
2. Configure the humidity filter.
3. Connect the subscription to the S17 Logic App.
4. Configure the email notification action.
5. Test the alert condition.

### Step 5: Monitoring

1. Verify telemetry in Azure.
2. Check processed records in Cosmos DB.
3. Verify raw telemetry archival.
4. Test dashboard visualization.
5. Validate email notifications.

## 13. Evidence and Screenshots

Screenshots and supporting evidence are organized in the following directory:

```text
docs/
└── evidence/
    ├── 01-wokwi-hardware.png
    ├── 02-esp32-serial-monitor.png
    ├── 03-iot-hub-device.png
    ├── 04-iot-telemetry.png
    ├── 05-azure-function.png
    ├── 06-cosmos-db-records.png
    ├── 07-event-grid-filter.png
    ├── 08-logic-app-email.png
    ├── 09-extension.png
    └── 10-cost-management.png
```

*Replace the filenames or add screenshots as necessary to match the actual evidence collected.*

## 14. Technologies Used

- ESP32-S3
- DHT22
- Wokwi Simulator
- C++ / Arduino Framework
- MQTT
- TLS
- Microsoft Azure IoT Hub
- Azure Functions
- Azure Cosmos DB
- Azure Storage
- Azure Event Grid
- Azure Logic Apps
- Azure Monitor
- JSON

## 15. Security Considerations

- Device authentication keys must remain confidential.
- Never upload SAS tokens or connection strings to GitHub.
- Store sensitive configuration values securely.
- Use TLS for secure communication.
- Avoid publishing personal email addresses or credentials in public repositories.
- Use environment variables or secure application settings for sensitive values.

## 16. Future Improvements

- Implement automatic silent-device alerts.
- Add predictive environmental monitoring.
- Introduce anomaly detection using machine learning.
- Improve dashboard analytics.
- Add long-term environmental trend analysis.
- Implement automated recommendations for maintaining suitable aging conditions.

## 17. Conclusion

The S17 Cheese Aging Cave Monitoring System demonstrates an integrated IoT and cloud-based approach to environmental monitoring.

By combining ESP32-S3 sensor acquisition, Azure IoT Hub connectivity, cloud-based VPD calculation, database storage, event-driven automation, and email notifications, the system provides a foundation for monitoring cheese aging environmental conditions.

The project demonstrates the practical application of IoT, cloud computing, data processing, and automated alerting in a smart environmental monitoring solution.

---

**Project Scenario:** S17 – Cheese Aging Cave  
**Platform:** Microsoft Azure  
**Simulation:** Wokwi  
**Microcontroller:** ESP32-S3  
**Sensor:** DHT22  
