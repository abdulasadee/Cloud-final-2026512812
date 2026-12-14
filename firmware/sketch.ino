#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <time.h>
#include <ctype.h>
#include <mbedtls/md.h>
#include <mbedtls/base64.h>

// =====================================================
// 1. WIFI CONFIGURATION
// =====================================================

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// =====================================================
// 2. AZURE IOT HUB CONFIGURATION - S17
// =====================================================

const char* IOT_HUB_HOST =
    "asad-iot-student-hub.azure-devices.net";

const char* DEVICE_ID =
    "s17-2026512812";

const char* SCENARIO =
    "S17";

// IMPORTANT:
// Register the new S17 device in Azure IoT Hub.
// Paste its NEW device key here.
// Never upload the key to GitHub.

const char* DEVICE_KEY =
    "";

// =====================================================
// 3. SENSOR CONFIGURATION
// =====================================================

#define DHTPIN 21
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

// S17 requires 60-second interval

const unsigned long SEND_INTERVAL_MS = 60000;

// SAS token valid for one hour

const unsigned long SAS_TTL_SECONDS = 3600;

// =====================================================
// 4. ROOT CA CERTIFICATE
// =====================================================

static const char ROOT_CA[] = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
)EOF";

// =====================================================
// 5. MQTT CONFIGURATION
// =====================================================

WiFiClientSecure net;
PubSubClient mqtt(net);

char mqttUsername[200];
char telemetryTopic[200];
char sasToken[400];

unsigned long sasExpiry = 0;
unsigned long lastSendMs = 0;
unsigned long messageCount = 0;

// =====================================================
// 6. URL ENCODING
// =====================================================

void urlEncode(const char* input,
               char* output,
               size_t outputSize) {

  static const char hex[] = "0123456789ABCDEF";

  size_t j = 0;

  for (size_t i = 0;
       input[i] != '\0' && j + 4 < outputSize;
       i++) {

    unsigned char c = (unsigned char)input[i];

    if (isalnum(c) ||
        c == '-' ||
        c == '_' ||
        c == '.' ||
        c == '~') {

      output[j++] = c;

    } else {

      output[j++] = '%';
      output[j++] = hex[c >> 4];
      output[j++] = hex[c & 0x0F];

    }
  }

  output[j] = '\0';
}

// =====================================================
// 7. AZURE SAS TOKEN GENERATION
// =====================================================

bool generateSasToken(
    const char* host,
    const char* deviceId,
    const char* base64Key,
    unsigned long expiry,
    char* output,
    size_t outputSize) {

  char resourceUri[160];

  snprintf(
      resourceUri,
      sizeof(resourceUri),
      "%s/devices/%s",
      host,
      deviceId
  );

  char encodedUri[256];

  urlEncode(
      resourceUri,
      encodedUri,
      sizeof(encodedUri)
  );

  char stringToSign[300];

  snprintf(
      stringToSign,
      sizeof(stringToSign),
      "%s\n%lu",
      encodedUri,
      expiry
  );

  unsigned char key[64];
  size_t keyLength = 0;

  if (mbedtls_base64_decode(
      key,
      sizeof(key),
      &keyLength,
      (const unsigned char*)base64Key,
      strlen(base64Key)) != 0) {

    return false;
  }

  unsigned char hmac[32];

  const mbedtls_md_info_t* md =
      mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);

  if (md == nullptr) return false;

  if (mbedtls_md_hmac(
      md,
      key,
      keyLength,
      (const unsigned char*)stringToSign,
      strlen(stringToSign),
      hmac) != 0) {

    return false;
  }

  unsigned char signature[64];
  size_t signatureLength = 0;

  if (mbedtls_base64_encode(
      signature,
      sizeof(signature),
      &signatureLength,
      hmac,
      sizeof(hmac)) != 0) {

    return false;
  }

  signature[signatureLength] = '\0';

  char encodedSignature[150];

  urlEncode(
      (const char*)signature,
      encodedSignature,
      sizeof(encodedSignature)
  );

  int n = snprintf(
      output,
      outputSize,
      "SharedAccessSignature sr=%s&sig=%s&se=%lu",
      encodedUri,
      encodedSignature,
      expiry
  );

  return n > 0 && (size_t)n < outputSize;
}

// =====================================================
// 8. WIFI CONNECTION
// =====================================================

void connectWiFi() {

  Serial.println("Connecting to WiFi...");

  WiFi.mode(WIFI_STA);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.println("WiFi connected!");

  Serial.print("IP Address: ");

  Serial.println(WiFi.localIP());
}

// =====================================================
// 9. TIME SYNCHRONIZATION
// =====================================================

bool syncTime() {

  configTime(
      0,
      0,
      "pool.ntp.org",
      "time.google.com"
  );

  Serial.println("Synchronizing NTP time...");

  time_t now = time(nullptr);

  unsigned long start = millis();

  while (now < 1700000000) {

    if (millis() - start > 30000) {

      Serial.println("NTP synchronization timeout");

      return false;
    }

    delay(500);

    now = time(nullptr);
  }

  Serial.print("Time synchronized: ");

  Serial.println((unsigned long)now);

  return true;
}

// =====================================================
// 10. AZURE IOT HUB CONNECTION
// =====================================================

bool connectIoTHub() {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  if (time(nullptr) < 1700000000) {
    return false;
  }

  sasExpiry =
      (unsigned long)time(nullptr) + SAS_TTL_SECONDS;

  if (!generateSasToken(
      IOT_HUB_HOST,
      DEVICE_ID,
      DEVICE_KEY,
      sasExpiry,
      sasToken,
      sizeof(sasToken))) {

    Serial.println("SAS generation failed");

    return false;
  }

  Serial.println("Connecting to Azure IoT Hub...");

  bool connected = mqtt.connect(
      DEVICE_ID,
      mqttUsername,
      sasToken
  );

  if (connected) {

    Serial.println("Azure IoT Hub connected!");

    return true;
  }

  Serial.print("MQTT connection failed: ");

  Serial.println(mqtt.state());

  return false;
}

// =====================================================
// 11. SENSOR TELEMETRY
// =====================================================

void sendTelemetry() {

  float temperature = dht.readTemperature();

  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {

    Serial.println("DHT22 sensor reading failed");

    return;
  }

  messageCount++;

  char payload[250];

  snprintf(
      payload,
      sizeof(payload),

      "{"
      "\"deviceId\":\"%s\","
      "\"scenario\":\"%s\","
      "\"temperature\":%.1f,"
      "\"humidity\":%.1f,"
      "\"msgCount\":%lu,"
      "\"timestamp\":%lu"
      "}",

      DEVICE_ID,
      SCENARIO,
      temperature,
      humidity,
      messageCount,
      (unsigned long)time(nullptr)
  );

  bool success = mqtt.publish(
      telemetryTopic,
      payload
  );

  Serial.println("--------------------------------");

  Serial.print("Scenario: ");
  Serial.println(SCENARIO);

  Serial.print("Device: ");
  Serial.println(DEVICE_ID);

  Serial.print("Temperature: ");
  Serial.println(temperature);

  Serial.print("Humidity: ");
  Serial.println(humidity);

  Serial.print("Message: ");

  Serial.println(payload);

  Serial.println(success
      ? "TELEMETRY SENT SUCCESSFULLY"
      : "TELEMETRY SEND FAILED");

  Serial.println("--------------------------------");
}

// =====================================================
// 12. ARDUINO SETUP
// =====================================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println("SENSECLOUD - FINAL PROJECT");
  Serial.println("Student: Asad Abdul");
  Serial.println("Scenario: S17");
  Serial.println("Cheese Aging Cave");
  Serial.println("================================");

  dht.begin();

  connectWiFi();

  if (!syncTime()) {

    Serial.println("Cannot continue without valid time");

    while (true) delay(1000);
  }

  // Azure MQTT username

  snprintf(
      mqttUsername,
      sizeof(mqttUsername),
      "%s/%s/?api-version=2021-04-12",
      IOT_HUB_HOST,
      DEVICE_ID
  );

  // JSON content type and UTF-8 encoding

  snprintf(
      telemetryTopic,
      sizeof(telemetryTopic),
      "devices/%s/messages/events/$.ct=application%%2Fjson&$.ce=utf-8",
      DEVICE_ID
  );

  // TLS certificate

  net.setCACert(ROOT_CA);

  // MQTT broker

  mqtt.setServer(
      IOT_HUB_HOST,
      8883
  );

  mqtt.setBufferSize(1024);

  mqtt.setKeepAlive(60);

  mqtt.setSocketTimeout(15);

  Serial.println("S17 configuration completed");
}

// =====================================================
// 13. MAIN LOOP
// =====================================================

void loop() {

  // Reconnect WiFi only when disconnected

  if (WiFi.status() != WL_CONNECTED) {

    connectWiFi();
  }

  // Renew SAS token before expiry

  if (mqtt.connected() &&
      (unsigned long)time(nullptr) > sasExpiry - 300) {

    Serial.println("Renewing SAS token...");

    mqtt.disconnect();
  }

  // Connect only when MQTT is disconnected

  if (!mqtt.connected()) {

    if (!connectIoTHub()) {

      delay(5000);

      return;
    }

    // Send first message immediately after connection

    lastSendMs = 0;
  }

  // Maintain MQTT connection

  mqtt.loop();

  // Send telemetry every 60 seconds

  if (lastSendMs == 0 ||
      millis() - lastSendMs >= SEND_INTERVAL_MS) {

    lastSendMs = millis();

    sendTelemetry();
  }

  delay(10);
}
