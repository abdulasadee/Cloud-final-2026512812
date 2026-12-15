# S17 – Cheese Aging Cave Monitoring System

**IoT-Based Environmental Monitoring Using ESP32-S3 and Microsoft Azure**

## 1. Student and Project Information

| Information | Details |
|---|---|
| Student Name | Asad Abdul |
| Student ID | 2026512812 |
| Scenario Number | S17 |
| Customer | Cheese Aging Cave |
| University | Kyungsung University |
| Project Title | Cheese Aging Cave Monitoring System |

## 2. Project Overview

The S17 Cheese Aging Cave Monitoring System is an IoT-based solution designed to monitor temperature and relative humidity in a cheese aging environment.

The system uses an ESP32-S3 microcontroller and a DHT22 sensor to collect environmental data. Sensor readings are transmitted through Wi-Fi to Microsoft Azure IoT Hub. Azure cloud services process the telemetry, calculate Vapor Pressure Deficit (VPD), classify environmental conditions, store the results, and generate email alerts when humidity falls below the specified threshold.

### Project Objectives

- Monitor temperature and relative humidity.
- Transmit sensor data securely to Azure IoT Hub.
- Calculate VPD using Azure Functions.
- Classify environmental conditions.
- Store processed telemetry in Azure Cosmos DB.
- Archive raw telemetry in Azure Blob Storage.
- Generate automated email alerts.
- Visualize environmental data through a dashboard.

## 3. System Architecture

The following architecture illustrates the main components and data flow of the S17 project.

```mermaid
flowchart TD
    A["DHT22 Sensor"] --> B["ESP32-S3"]
    B --> C["Wokwi Wi-Fi"]
    C --> D["Azure IoT Hub"]

    D --> E["IoT Hub Message Routing"]
    E --> F["Azure Function App"]
    E --> G["Azure Blob Storage"]

    F --> H["VPD Calculation"]
    H --> I["Azure Cosmos DB"]
    I --> J["Monitoring Dashboard"]

    D --> K["Event Grid System Topic"]
    K --> L["S17 Event Grid Subscription"]
    L --> M["Humidity Filter: RH < 80%"]
    M --> N["S17 Logic App"]
    N --> O["Email Notification"]

    F --> P["Azure Monitor / Log Analytics"]
```

### Architecture and Data Flow

1. The DHT22 sensor measures temperature and humidity.
2. ESP32-S3 collects the sensor readings.
3. Wokwi provides the simulated hardware and Wi-Fi environment.
4. Telemetry is transmitted to Azure IoT Hub using MQTT over TLS.
5. IoT Hub routes telemetry to the configured cloud destinations.
6. Azure Functions processes incoming telemetry and calculates VPD.
7. Processed telemetry is stored in Azure Cosmos DB.
8. Raw telemetry is archived in Azure Blob Storage.
9. Azure Event Grid receives device telemetry events.
10. The Event Grid subscription filters events where humidity is below 80%.
11. Azure Logic Apps sends email notifications.
12. The dashboard displays environmental monitoring information.

*Note: The architecture must reflect the actual deployed Azure resources and their configured connections.*

## 4. Azure Resource Inventory

| Resource Name | Resource Type | Tier / Plan | Region | Tags |
|---|---|---|---|---|
| asad-iot-student-hub | Azure IoT Hub | [Verify] | [Verify] | [Verify] |
| asadDht22Func | Azure Function App | [Verify] | [Verify] | [Verify] |
| asad-iot-student-hub-cosmos-db | Azure Cosmos DB | [Verify] | [Verify] | [Verify] |
| asad1994 | Azure Storage Account | [Verify] | [Verify] | [Verify] |
| iothub-events | Event Grid System Topic | [Verify] | [Verify] | [Verify] |
| s17-humidity-alert | Event Grid Subscription | N/A | [Verify] | [Verify] |
| s17-cheese-cave-alert | Azure Logic App | [Verify] | [Verify] | [Verify] |
| [Actual workspace name] | Log Analytics Workspace | [Verify] | [Verify] | [Verify] |
| [Actual dashboard resource] | Dashboard / Hosting Resource | [Verify] | [Verify] | [Verify] |

All resource tiers, plans, regions, and tags should be verified from the Azure Portal before final submission.

## 5. Derived Metric and Status Calculation

### 5.1 Vapor Pressure Deficit (VPD)

VPD is used to evaluate the moisture condition of the cheese aging environment.

First, Saturation Vapor Pressure (SVP) is calculated:

\[
SVP=0.6108\times e^{\frac{17.27T}{T+237.3}}
\]

Then, VPD is calculated using:

\[
VPD=SVP\times\left(1-\frac{RH}{100}\right)
\]

Where:

- T = Temperature in Celsius.
- RH = Relative Humidity in percentage.
- SVP = Saturation Vapor Pressure in kPa.
- VPD = Vapor Pressure Deficit in kPa.

The final VPD value is rounded to two decimal places.

### 5.2 Environmental Status Classification

| VPD Range | Status |
|---|---|
| VPD < 0.05 | SATURATED |
| 0.05 ≤ VPD < 0.25 | AGING OK |
| VPD ≥ 0.25 | TOO DRY |

### 5.3 Test Vector Results

The following test vectors validate the VPD calculation and email alert conditions.

| Test | Temperature | Humidity | Expected VPD | Expected Status | Email Alert |
|---|---:|---:|---:|---|---|
| Test 1 | 12°C | 90% | 0.14 kPa | AGING OK | No |
| Test 2 | 13°C | 70% | 0.45 kPa | TOO DRY | Yes |

**Test 1 – Normal Aging Condition**

At 12°C and 90% relative humidity, the calculated VPD is approximately 0.14 kPa. The environmental status is AGING OK. Since humidity is above 80%, no email alert is triggered.

**Test 2 – Low Humidity Condition**

At 13°C and 70% relative humidity, the calculated VPD is approximately 0.45 kPa. The environmental status is TOO DRY. Since humidity is below 80%, an email alert is triggered.

## Extension: C3 – Historical Data API

### 1. Overview
The C3 extension adds historical data retrieval functionality to the SenseCloud S17 Cheese Aging Cave Monitoring System. It allows users to retrieve previously stored sensor readings from Azure Cosmos DB through a dedicated HTTP-triggered Azure Function.

### 2. Implementation
A separate Azure Function named `getHistory` was created in the existing Azure Function App.

The function uses:
- **Trigger:** HTTP Trigger (GET)
- **Authorization:** Anonymous
- **Database:** Azure Cosmos DB
- **Database Name:** `iotdb`
- **Container:** `telemetry`
- **Connection Setting:** `CosmosDbConnection`
- **Device Filter:** `s17-2026512812`
- **Scenario Filter:** `S17`

The Cosmos DB input binding retrieves up to 500 matching historical telemetry records, ordered by their received timestamp.

The function also supports date-range filtering using `from` and `to` query parameters.

### 3. Dashboard Integration
The historical API was integrated into the SenseCloud Live Dashboard without modifying the existing `getReadings` function or SignalR live data connection.

The dashboard displays:
- Historical Temperature Trend (°C)
- Historical Humidity Trend (%)
- Historical VPD Trend (kPa)
- Live sensor readings
- Current environmental status and VPD trend

Chart.js is used to visualize historical sensor data in line charts.

### 4. Data Flow

1. ESP32-S3 collects temperature and humidity data using the DHT22 sensor.
2. Telemetry is sent to Azure IoT Hub.
3. Azure Functions process the incoming telemetry.
4. Processed readings are stored in Azure Cosmos DB.
5. The `getHistory` HTTP Function retrieves historical readings.
6. The dashboard fetches historical data through the API.
7. Chart.js visualizes historical temperature, humidity, and VPD trends.

### 5. Benefits
- Enables historical sensor data analysis.
- Provides visualization of environmental trends over time.
- Supports date-range-based data retrieval.
- Separates historical data retrieval from real-time monitoring.
- Improves monitoring and decision-making for cheese aging conditions.

## 7. Problems Encountered and Solutions

### Problem 1: Logic App JSON Validation Error

**Problem:** The Logic App workflow failed to save because of JSON syntax errors, including a missing comma and incorrectly formatted multiline HTML content.

**Solution:** The JSON structure was corrected, the email body was formatted as a valid string, and the workflow definition was updated.

### Problem 2: Telemetry Data Type Mismatch

**Problem:** The initial telemetry schema used integer data types for temperature and humidity, although DHT22 measurements may contain decimal values.

**Solution:** The schema was updated to use the Number data type to support decimal sensor readings.

### Problem 3: Missing VPD Fields in Event Grid Payload

**Problem:** The original IoT telemetry event contained temperature and humidity but did not contain the derived VPD and VPD status fields.

**Solution:** VPD calculation was handled by Azure Functions, and the email workflow was configured to use fields available in the Event Grid payload.

### Problem 4: Old and New Logic App Notifications

**Problem:** Notifications from the previous project caused confusion during testing of the new S17 email alert workflow.

**Solution:** The Event Grid subscriptions and their endpoint configurations were checked to identify which Logic App was receiving telemetry. The previous project was kept separate from the S17 workflow.

## 8. Demo Video

**Demo Video Link:** [https://drive.google.com/file/d/1sE8GxbcgoZjfCBfxZJEaG2lF2hS7UEQq/view?usp=drive_link]

### Required Demonstration

1. Wokwi ESP32-S3 and DHT22 simulation.
2. Serial monitor showing telemetry transmission.
3. Azure IoT Hub receiving telemetry.
4. Azure Function processing the data.
5. Cosmos DB showing the calculated VPD and status.
6. Monitoring dashboard displaying temperature, humidity, and VPD.
7. Humidity below 80% triggering an alert.
8. Email notification successfully arriving.

The video will serve as a backup demonstration if the live system fails during the examination.

## 9. Screenshots and Evidence

All project screenshots are organized in the following directory:

```text
docs/
└── evidence/
    ├── 01-wokwi-hardware.png
    ├── 02-serial-monitor.png
    ├── 03-iot-hub-metrics.png
    ├── 04-blob-storage.png
    ├── 05-cosmos-db.png
    ├── 06-azure-function.png
    ├── 07-event-grid.png
    ├── 08-logic-app-email.png
    ├── 09-extension.png
    └── 10-cost-management.png
```

All screenshots must represent genuine evidence from the deployed project.

Sensitive information, including device keys, SAS tokens, connection strings, and passwords, must be blurred before uploading screenshots.

## 10. Security and GitHub Repository

The repository must exclude local configuration files, dependencies, and sensitive credentials.

The root directory must contain a `.gitignore` file with the following rules:

```gitignore
# Azure Functions local settings
local.settings.json

# Node.js dependencies
node_modules/

# Environment variables
.env
.env.*
!.env.example

# Private keys and certificates
*.pem
*.key
*.p12
*.pfx

# Secret and credential files
*secret*
*credentials*
*connectionstring*
*connection-string*
*accesskey*
*access-key*

# Azure publishing profiles
*.PublishSettings

# Log files
*.log
npm-debug.log*
```

Never upload device keys, passwords, SAS tokens, or connection strings to GitHub.

## 11. Technologies Used

- ESP32-S3
- DHT22 Temperature and Humidity Sensor
- Wokwi Simulator
- C++ / Arduino Framework
- MQTT over TLS
- JSON
- Microsoft Azure IoT Hub
- Azure Functions
- Azure Cosmos DB
- Azure Blob Storage
- Azure Event Grid
- Azure Logic Apps
- Visual Studio Code
- Azure IoT Hub Extension
- Azure Monitor / Log Analytics

## 12. Conclusion

The S17 Cheese Aging Cave Monitoring System demonstrates an integrated IoT and cloud-based environmental monitoring solution.

By combining ESP32-S3 sensor acquisition, Azure IoT Hub connectivity, VPD calculation, cloud database storage, event-driven automation, and email notifications, the project provides a practical foundation for monitoring cheese aging environmental conditions.

The project demonstrates the application of embedded systems, cloud computing, data processing, and automated alerting in a real-world IoT monitoring scenario.

---

**Project:** S17 – Cheese Aging Cave Monitoring System  
**Student:** Asad Abdul  
**Student ID:** 2026512812  
**University:** Kyungsung University  
**Device ID:** `s17-2026512812`
