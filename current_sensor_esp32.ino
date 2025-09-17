#include <WiFi.h>

// WiFi credentials
const char* ssid = "Tplink";
const char* password = "0187754ss@@";

// Server details
const char* serverIP = "10.74.214.236"; // Your computer's IP address
const int serverPort = 3001;

// ACS712 configuration
#include "ACS712.h"
// For 5A model use 185, for 20A use 100, for 30A use 66
ACS712 ACS(34, 3.3, 4095, 185);  // Adjusted sensitivity for better accuracy
int calibration_factor = 120;

// Connection status LED (optional)
#define STATUS_LED 2  // Built-in LED on most ESP32 boards

WiFiClient client;

void setup() {
  Serial.begin(115200);
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, LOW);
  
  Serial.println("\nConnecting to WiFi...");
  WiFi.begin(ssid, password);
  
  // Wait for WiFi connection
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected to WiFi");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    
    // Try to connect to server
    Serial.println("Connecting to dashboard server...");
    if (client.connect(serverIP, serverPort)) {
      Serial.println("Connected to server successfully!");
      digitalWrite(STATUS_LED, HIGH);  // Turn on LED when connected
    } else {
      Serial.println("Failed to connect to server. Will retry in loop.");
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

  // Read current
  float current = readCurrent();
  
  // Try to send data to server
  if (client.connected()) {
    client.println(current);
    digitalWrite(STATUS_LED, HIGH);
  } else {
    digitalWrite(STATUS_LED, LOW);
    Serial.println("Connection to server lost. Reconnecting...");
    
    if (client.connect(serverIP, serverPort)) {
      Serial.println("Reconnected to server!");
      digitalWrite(STATUS_LED, HIGH);
    } else {
      Serial.println("Reconnection failed. Will retry...");
      delay(5000);
    }
  }
  
  delay(100); // Update every 100ms
}

float readCurrent() {
  float average = 0;
  for (int i = 0; i < 100; i++) {
    average += ACS.mA_AC();
  }
  float mA = (abs(average / 100.0) - calibration_factor);
  if (mA <= 5) mA = 0;

  // Print values for debugging
  Serial.print("Current: ");
  Serial.print(mA);
  Serial.println(" mA");

  return mA;
}