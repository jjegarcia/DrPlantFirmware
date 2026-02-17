#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <SPI.h>

// Provide the token generation process info.
#include "addons/TokenHelper.h"
// Provide the RTDB payload printing info.
#include "addons/RTDBHelper.h"

// --- CONFIGURATION ---
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// From Firebase Console > Project Settings > Service Accounts > Database Secrets
// #define API_KEY "YOUR_FIREBASE_API_KEY" ///* 2. Define the API Key */
#define API_KEY "AIzaSyAevqWIEvp3LruApovAREKFK04oOjhG7CM" //"AIzaSyBJkeTgiUT2fZHOCa6IKQXHpxGxyQpXYJU"

/* 3. Define the RTDB URL */
#define DATABASE_URL "https://esp32-47542-default-rtdb.europe-west1.firebasedatabase.app/"

// #define DATABASE_URL "https://your-project-id.firebaseio.com/"

// Pins
#define LED_PIN 2
#define CS_PIN 5

// Timing
#define AWAKE_TIME_MS 4000 
#define TIME_TO_SLEEP_US 43200000000ULL // 12 hours

// Firebase Objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

void setup() {
  unsigned long startTime = millis(); // Track when we woke up
  Serial.begin(115200);

  // 1. Turn on LED immediately
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);
  Serial.println("Woke up! LED ON.");

  // 2. Read SPI Peripheral
  pinMode(CS_PIN, OUTPUT);
  digitalWrite(CS_PIN, HIGH);
  SPI.begin();
  int sensorData = readSpiSensor();
  SPI.end();

  // 3. Connect to WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
    // Safety: don't get stuck here forever if WiFi is down
    if (millis() - startTime > 10000) break; 
  }
  Serial.println("\nConnected!");

  // 4. Configure Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  // 5. Send Data to Firebase
  if (Firebase.ready()) {
    Serial.print("Sending data to Firebase... ");
    // Path: /sensor_readings/value
    if (Firebase.RTDB.setInt(&fbdo, "/sensor_readings/value", sensorData)) {
      Serial.println("Success!");
    } else {
      Serial.println("Failed: " + fbdo.errorReason());
    }
  }

  // 6. Ensure the LED has been on for at least 4 seconds total
  unsigned long elapsedTime = millis() - startTime;
  if (elapsedTime < AWAKE_TIME_MS) {
    delay(AWAKE_TIME_MS - elapsedTime);
  }

  // 7. Shutdown and Sleep
  digitalWrite(LED_PIN, LOW);
  Serial.println("Entering 12-hour sleep...");
  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP_US);
  esp_deep_sleep_start();
}

int readSpiSensor() {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(CS_PIN, LOW);
  
  // Example: Read 1 byte. Adjust for your specific sensor.
  int data = SPI.transfer(0x00); 
  
  digitalWrite(CS_PIN, HIGH);
  SPI.endTransaction();
  return data;
}

void loop() {}
