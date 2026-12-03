#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

#define DHTTYPE DHT11

// Wi-Fi configuration
const char* ssid = "your_ssid"; // your ssid here
const char* password = "your_password-here"; // your wifi password here

// Django API endpoints 10.173.244.67
const char* sensorUrl =
    "http://10.173.244.67:9000/api/sensors/readings/";

const char* deviceUrl =
    "http://10.173.244.67:9000/api/device/desired/";

const char* reportUrl =
    "http://10.173.244.67:9000/api/device/report/";

// Sensor pins
const int temperatureHumidityPin = 4;
const int lightSensorPin = 32;

#define DHTPIN temperatureHumidityPin
DHT dht(DHTPIN, DHTTYPE);

// Relay pins
const int lightBulbRelayPin = 5;
const int fanRelayPin = 18;

// Change this if your relay module is active LOW.
const int RELAY_ON = HIGH;
const int RELAY_OFF = LOW;

// Timing
unsigned long lastSensorUpdate = 0;
unsigned long lastDeviceUpdate = 0;

const unsigned long sensorInterval = 2000;
const unsigned long deviceInterval = 2000;

// Sensor data
struct SensorData {
    float temperature;
    float humidity;
    int light_level;
};

// Function declarations
void connectToWiFi();
SensorData readAllSensorValues();
void sendSensorDataToServer(const SensorData& data);
void getDeviceStateFromServer();
void reportDeviceState(bool lightState, bool fanState);

// Connect to Wi-Fi
void connectToWiFi() {
    if (WiFi.status() == WL_CONNECTED) {
        return;
    }

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    Serial.println("Connecting to Wi-Fi...");

    unsigned long startTime = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - startTime < 20000) {
        delay(500);
        Serial.print(".");
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("Wi-Fi connected!");
        Serial.print("ESP32 IP: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("Wi-Fi connection failed.");
    }
}

// Read sensors
SensorData readAllSensorValues() {
    SensorData data;

    data.temperature = dht.readTemperature();
    data.humidity = dht.readHumidity();
    data.light_level = analogRead(lightSensorPin);

    return data;
}

// Send sensor readings to Django
void sendSensorDataToServer(const SensorData& data) {
    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    if (isnan(data.temperature) || isnan(data.humidity)) {
        Serial.println("Invalid DHT11 readings. Skipping request.");
        return;
    }

    HTTPClient http;

    http.setConnectTimeout(5000);
    http.setTimeout(5000);

    if (!http.begin(sensorUrl)) {
        Serial.println("Failed to initialize sensor HTTP client.");
        return;
    }

    http.addHeader("Content-Type", "application/json");

    String jsonData = "{";
    jsonData += "\"temperature\":" + String(data.temperature, 2) + ",";
    jsonData += "\"humidity\":" + String(data.humidity, 2) + ",";
    jsonData += "\"light_level\":" + String(data.light_level);
    jsonData += "}";

    int responseCode = http.POST(jsonData);

    Serial.print("Sensor HTTP response: ");
    Serial.println(responseCode);

    http.end();
}

// Get desired device states from Django
void getDeviceStateFromServer() {
    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    HTTPClient http;

    http.setConnectTimeout(5000);
    http.setTimeout(5000);

    if (!http.begin(deviceUrl)) {
        Serial.println("Failed to initialize device HTTP client.");
        return;
    }

    int responseCode = http.GET();

    if (responseCode == HTTP_CODE_OK) {
        String response = http.getString();

        StaticJsonDocument<200> doc;
                // JsonDocument doc;

        DeserializationError error = deserializeJson(doc, response);

        if (error) {
            Serial.print("Device JSON error: ");
            Serial.println(error.c_str());
            http.end();
            return;
        }

        if (!doc["light_state"].is<bool>() ||
            !doc["fan_state"].is<bool>()) {
            Serial.println("Invalid device state response.");
            http.end();
            return;
        }

        bool lightState = doc["light_state"].as<bool>();
        bool fanState = doc["fan_state"].as<bool>();

        digitalWrite(
            lightBulbRelayPin,
            lightState ? RELAY_ON : RELAY_OFF
        );

        digitalWrite(
            fanRelayPin,
            fanState ? RELAY_ON : RELAY_OFF
        );

        Serial.print("Light desired state: ");
        Serial.println(lightState ? "ON" : "OFF");

        Serial.print("Fan desired state: ");
        Serial.println(fanState ? "ON" : "OFF");

        // Report the states applied by the ESP32.
        reportDeviceState(lightState, fanState);

    } else {
        Serial.print("Device GET failed: ");
        Serial.println(responseCode);
    }

    http.end();
}

// Report actual device states to Django
void reportDeviceState(bool lightState, bool fanState) {
    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    HTTPClient http;

    http.setConnectTimeout(5000);
    http.setTimeout(5000);

    if (!http.begin(reportUrl)) {
        Serial.println("Failed to initialize report HTTP client.");
        return;
    }

    http.addHeader("Content-Type", "application/json");

    String jsonData = "{";
    jsonData += "\"reported_light_state\":";
    jsonData += lightState ? "true" : "false";
    jsonData += ",";
    jsonData += "\"reported_fan_state\":";
    jsonData += fanState ? "true" : "false";
    jsonData += "}";

    int responseCode = http.POST(jsonData);

    Serial.print("Device report response: ");
    Serial.println(responseCode);

    http.end();
}

// Setup
void setup() {
    Serial.begin(115200);

    // Configure relay pins
    pinMode(lightBulbRelayPin, OUTPUT);
    pinMode(fanRelayPin, OUTPUT);

    digitalWrite(lightBulbRelayPin, RELAY_OFF);
    digitalWrite(fanRelayPin, RELAY_OFF);

    dht.begin();

    connectToWiFi();
}

// Main loop
void loop() {
    if (WiFi.status() != WL_CONNECTED) {
        connectToWiFi();
    }

    unsigned long currentMillis = millis();

    // Sensor readings every 2 seconds
    if (currentMillis - lastSensorUpdate >= sensorInterval) {
        lastSensorUpdate = currentMillis;

        SensorData data = readAllSensorValues();

        Serial.println("\n===== SENSOR READINGS =====");

        Serial.print("Temperature: ");
        Serial.println(data.temperature);

        Serial.print("Humidity: ");
        Serial.println(data.humidity);

        Serial.print("Light level: ");
        Serial.println(data.light_level);

        Serial.println("===========================\n");

        sendSensorDataToServer(data);
    }

    // Device control every 2 seconds
    if (currentMillis - lastDeviceUpdate >= deviceInterval) {
        lastDeviceUpdate = currentMillis;
        getDeviceStateFromServer();
    }
}
