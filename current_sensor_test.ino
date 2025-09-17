#include <WiFi.h>
#include "ACS712.h"

// WiFi credentials
const char* ssid = "Tplink";
const char* password = "0187754ss@@";

// Server details
const char* serverIP = "10.74.214.236";  // Your computer's IP address
const int serverPort = 3001;

// IMPORTANT: Choose your sensor model by uncommenting the correct line:
#define SENSOR_SENSITIVITY 185  // For 5A model
//#define SENSOR_SENSITIVITY 100  // For 20A model
//#define SENSOR_SENSITIVITY 66   // For 30A model

// Initialize ACS712 
// Parameters: analog pin, Vref, ADC resolution, sensor sensitivity
ACS712 ACS(34, 3.3, 4095, SENSOR_SENSITIVITY);
int calibration_factor = 120;

// Status LED
#define STATUS_LED 2  // Built-in LED

WiFiClient client;

void setup() {
  // Initialize Serial communication and LED
  Serial.begin(115200);
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, LOW);
  
  Serial.println("ACS712 Current Sensor Test - Web Dashboard Version");
  Serial.println("-----------------------------------------------");
  
  // Print sensor configuration
  Serial.print("Sensor Sensitivity: ");
  Serial.print(SENSOR_SENSITIVITY);
  Serial.println(" mV/A");
  Serial.print("ADC Resolution: 4095, Vref: 3.3V");
  
  // Connect to WiFi
  Serial.print("\nConnecting to WiFi");
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    
    // Connect to dashboard server
    Serial.println("\nConnecting to dashboard server...");
    if (client.connect(serverIP, serverPort)) {
      Serial.println("Connected to dashboard server!");
      digitalWrite(STATUS_LED, HIGH);
    } else {
      Serial.println("Server connection failed. Will retry in loop.");
    }
  } else {
    Serial.println("\nWiFi connection failed!");
  }
}

void loop() {
  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi connection lost! Reconnecting...");
    digitalWrite(STATUS_LED, LOW);
    WiFi.begin(ssid, password);
    delay(5000);
    return;
  }

  // Read sensor data
  int rawADC = analogRead(34);
  float average = 0;
  float rawCurrent = 0;
  
  // Take multiple readings for stability
  for (int i = 0; i < 100; i++) {
    rawCurrent = ACS.mA_AC();
    average += rawCurrent;
  }
  
  float mA = (abs(average / 100.0) - calibration_factor);
  if (mA <= 5) mA = 0;

  // Print detailed debug information
  Serial.println("\n=== Current Sensor Readings ===");
  Serial.print("Raw ADC Value: ");
  Serial.println(rawADC);
  Serial.print("ADC Voltage: ");
  Serial.print((rawADC * 3.3) / 4095.0);
  Serial.println(" V");
  Serial.print("Current: ");
  Serial.print(mA);
  Serial.println(" mA");
  
  // Send data to dashboard server
  if (client.connected()) {
    client.println(mA);
    digitalWrite(STATUS_LED, HIGH);
  } else {
    digitalWrite(STATUS_LED, LOW);
    Serial.println("\nReconnecting to server...");
    if (client.connect(serverIP, serverPort)) {
      Serial.println("Reconnected successfully!");
      digitalWrite(STATUS_LED, HIGH);
    } else {
      Serial.println("Reconnection failed. Will retry...");
    }
  }

  // Update rate
  delay(100);  // Send 10 readings per second
}