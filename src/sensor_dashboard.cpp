#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_LPS2X.h>
#include <Adafruit_BMP280.h>
#include <WiFiS3.h>

// WiFi credentials (defined in platformio.ini)
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// API endpoint
const char* apiServer = "api.buildmyfuture.wtc-web.com";
const int apiPort = 443;  // HTTPS port
const char* apiPath = "/api/sensor-data";

WiFiSSLClient client;

// Configuration defaults (can be overridden by build flags)
#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH 128
#endif

#ifndef SCREEN_HEIGHT
#define SCREEN_HEIGHT 64
#endif

#ifndef POT_PIN
#define POT_PIN A0
#endif

#ifndef LIGHT_SENSOR_PIN
#define LIGHT_SENSOR_PIN A3
#endif

#ifndef SOUND_SENSOR_PIN
#define SOUND_SENSOR_PIN A2
#endif

#ifndef NUM_VIEWS
#define NUM_VIEWS 5
#endif

// OLED display settings
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// Sensor settings
#define SEALEVELPRESSURE_HPA (1013.25)

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_AHTX0 aht;  // Temperature & Humidity sensor (DHT20/AHT20)
Adafruit_LPS22 lps22;  // Pressure sensor (LPS22HB)
Adafruit_LPS25 lps25;  // Pressure sensor alternative (LPS25HB)
Adafruit_BMP280 bmp;   // Pressure sensor alternative (BMP280)

// Variables for sensor readings
float temperature = 0.0;
float humidity = 0.0;
float pressure = 0.0;
int lightLevel = 0;
int soundLevel = 0;

// View selection
int currentView = 0;
int lastView = -1;

// Sensor update timing
unsigned long lastSensorUpdate = 0;
const unsigned long sensorUpdateInterval = 500; // Update sensors every 500ms

// Display update timing
unsigned long lastDisplayUpdate = 0;
const unsigned long displayUpdateInterval = 500; // Update display every 500ms

// API posting timing
unsigned long lastAPIPost = 0;
const unsigned long apiPostInterval = 10000; // Post to API every 10 seconds

// WiFi status monitoring
unsigned long lastWiFiCheck = 0;
const unsigned long wifiCheckInterval = 30000; // Check WiFi every 30 seconds

// Sensor availability flags
bool ahtAvailable = false;  // Temperature & Humidity
bool lpsAvailable = false;  // Pressure
int pressureSensorType = 0; // 0=none, 1=LPS22, 2=LPS25, 3=BMP280

// View names
const char* viewNames[] = {
  "Overview",
  "Light",
  "Sound",
  "Temp/Humid",
  "Pressure"
};

int soundToDecibels(int analogValue) {
  // Map analog reading (0-1023) to approximate dB scale (40-90 dB)
  // 40 dB = quiet room, 90 dB = loud environment
  const int MIN_DB = 40;
  const int MAX_DB = 90;
  
  // Avoid log(0) by adding 1, normalize to 0-1 range
  float normalized = (analogValue + 1) / 1024.0;
  
  // Logarithmic scaling: dB = MIN + range * log10(normalized*9 + 1)
  int db = MIN_DB + (MAX_DB - MIN_DB) * log10(normalized * 9.0 + 1.0) / log10(10.0);
  
  return constrain(db, MIN_DB, MAX_DB);
}

void connectWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi connection failed!");
  }
}

void ensureWiFiConnected() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWiFi disconnected! Reconnecting...");
    WiFi.disconnect();
    delay(100);
    connectWiFi();
  }
}

int postToAPI() {
  // Ensure WiFi is connected before posting
  ensureWiFiConnected();
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected. Cannot POST to API.");
    return 2; // Failed - no WiFi
  }
  
  Serial.println("\n=== Posting to API ===");
  
  // Make sure any previous connection is closed
  client.stop();
  delay(50);  // Reduced delay
  
  if (client.connect(apiServer, apiPort)) {
    Serial.println("Connected to server");
    
    // Build JSON payload with all sensor data
    String jsonPayload = "{\"board\":\"SensorData\",\"payload\":{";
    jsonPayload += "\"light\":";
    jsonPayload += String(lightLevel);
    jsonPayload += ",\"sound\":";
    jsonPayload += String(soundLevel);
    
    if (ahtAvailable) {
      jsonPayload += ",\"temperature\":";
      jsonPayload += String(temperature, 1);
      jsonPayload += ",\"humidity\":";
      jsonPayload += String(humidity, 1);
    }
    
    if (lpsAvailable) {
      jsonPayload += ",\"pressure\":";
      jsonPayload += String(pressure, 1);
    }
    
    jsonPayload += "}}";
    
    // Send HTTP POST request
    client.println("POST " + String(apiPath) + " HTTP/1.1");
    client.println("Host: " + String(apiServer));
    client.println("Content-Type: application/json");
    client.print("Content-Length: ");
    client.println(jsonPayload.length());
    client.println("Connection: close");
    client.println();
    client.println(jsonPayload);
    client.flush();  // Ensure data is sent
    
    Serial.println("Request sent:");
    Serial.println(jsonPayload);
    
    // Wait for response with timeout
    unsigned long timeout = millis();
    while (client.available() == 0) {
      if (millis() - timeout > 2000) {
        Serial.println("Response timeout");
        client.stop();
        return 2; // Failed - timeout
      }
    }
    
    // Read HTTP status line
    if (client.available()) {
      String statusLine = client.readStringUntil('\n');
      Serial.print("Status: ");
      Serial.println(statusLine);
      
      // Parse HTTP response code (format: "HTTP/1.1 200 OK")
      int statusCode = 0;
      if (statusLine.indexOf("HTTP/") >= 0) {
        int codeStart = statusLine.indexOf(' ') + 1;
        int codeEnd = statusLine.indexOf(' ', codeStart);
        String codeStr = statusLine.substring(codeStart, codeEnd);
        statusCode = codeStr.toInt();
        Serial.print("HTTP Code: ");
        Serial.println(statusCode);
      }
      
      client.stop();
      
      // Check if success (2xx status codes)
      if (statusCode >= 200 && statusCode < 300) {
        Serial.println("Request successful!");
        return 1; // Success
      } else {
        Serial.print("Request failed with code: ");
        Serial.println(statusCode);
        return 2; // Failed - bad status code
      }
    }
    
    client.stop();
    return 2; // Failed - no response
  } else {
    Serial.println("Connection to server failed!");
    return 2; // Failed - couldn't connect
  }
}

void updateSensors() {
  // Read light sensor (0-1023, higher = more light)
  lightLevel = analogRead(LIGHT_SENSOR_PIN);
  
  // Read sound sensor (0-1023, higher = louder)
  soundLevel = analogRead(SOUND_SENSOR_PIN);
  
  // Read temperature & humidity from AHT20 if available
  if (ahtAvailable) {
    sensors_event_t humidity_event, temp_event;
    aht.getEvent(&humidity_event, &temp_event);
    float tempC = temp_event.temperature;  // °C
    temperature = (tempC * 9.0 / 5.0) + 32.0;  // Convert to °F
    humidity = humidity_event.relative_humidity;  // %
  }
  
  // Read pressure from LPS22/LPS25/BMP280 if available
  if (lpsAvailable) {
    if (pressureSensorType == 1) {
      // LPS22
      sensors_event_t pressure_event, temp_event;
      lps22.getEvent(&pressure_event, &temp_event);
      pressure = pressure_event.pressure;
    } else if (pressureSensorType == 2) {
      // LPS25
      sensors_event_t pressure_event, temp_event;
      lps25.getEvent(&pressure_event, &temp_event);
      pressure = pressure_event.pressure;
    } else if (pressureSensorType == 3) {
      // BMP280
      pressure = bmp.readPressure() / 100.0F;  // Convert Pa to hPa
    }
  }
}

void displayOverview() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  // Title
  display.setCursor(25, 0);
  display.println("SENSOR DATA");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
  
  // Light
  display.setCursor(0, 14);
  display.print("Light: ");
  display.print(map(lightLevel, 0, 1023, 0, 100));
  display.println("%");
  
  // Sound
  display.setCursor(0, 24);
  display.print("Sound: ");
  display.print(soundToDecibels(soundLevel));
  display.println(" dB");
  
  if (ahtAvailable) {
    // Temperature
    display.setCursor(0, 34);
    display.print("Temp:  ");
    display.print(temperature, 1);
    display.println(" F");
    
    // Humidity
    display.setCursor(0, 44);
    display.print("Humid: ");
    display.print(humidity, 0);
    display.println("%");
  } else {
    display.setCursor(0, 34);
    display.println("AHT20: Not Found");
  }
  
  if (lpsAvailable) {
    // Pressure
    display.setCursor(0, 54);
    display.print("Press: ");
    display.print(pressure, 0);
    display.println("hPa");
  } else {
    display.setCursor(0, 54);
    display.println("Pressure: No Sensor");
  }
  
  display.display();
}

void displayLight() {
  display.clearDisplay();
  display.setTextSize(1);
  
  // Title
  display.setCursor(30, 0);
  display.println("LIGHT LEVEL");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
  
  // Large percentage
  int lightPercent = map(lightLevel, 0, 1023, 0, 100);
  display.setTextSize(3);
  
  // Center the percentage
  char buffer[8];
  sprintf(buffer, "%d%%", lightPercent);
  int textWidth = strlen(buffer) * 18; // Approximate
  int xPos = (128 - textWidth) / 2;
  
  display.setCursor(xPos, 25);
  display.println(buffer);
  
  // Raw value
  display.setTextSize(1);
  display.setCursor(25, 53);
  display.print("Raw: ");
  display.println(lightLevel);
  
  display.display();
}

void displaySound() {
  display.clearDisplay();
  display.setTextSize(1);
  
  // Title
  display.setCursor(30, 0);
  display.println("SOUND LEVEL");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
  
  // Large decibel value
  int soundDB = soundToDecibels(soundLevel);
  display.setTextSize(3);
  
  // Center the dB value
  char buffer[8];
  sprintf(buffer, "%ddB", soundDB);
  int textWidth = strlen(buffer) * 18; // Approximate
  int xPos = (128 - textWidth) / 2;
  
  display.setCursor(xPos, 25);
  display.println(buffer);
  
  // Raw value
  display.setTextSize(1);
  display.setCursor(25, 53);
  display.print("Raw: ");
  display.println(soundLevel);
  
  display.display();
}

void displayTempHumid() {
  display.clearDisplay();
  display.setTextSize(1);
  
  // Title
  display.setCursor(20, 0);
  display.println("TEMP & HUMIDITY");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
  
  if (ahtAvailable) {
    // Temperature
    display.setTextSize(2);
    display.setCursor(10, 20);
    display.print(temperature, 1);
    display.println(" F");
    
    // Humidity
    display.setCursor(10, 40);
    display.print(humidity, 0);
    display.println(" %");
  } else {
    display.setTextSize(1);
    display.setCursor(10, 30);
    display.println("AHT20 sensor");
    display.setCursor(10, 40);
    display.println("not detected");
  }
  
  display.display();
}

void displayPressure() {
  display.clearDisplay();
  display.setTextSize(1);
  
  // Title
  display.setCursor(15, 0);
  display.println("AIR PRESSURE");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
  
  if (lpsAvailable) {
    // Pressure in large font
    display.setTextSize(2);
    display.setCursor(5, 25);
    display.print(pressure, 1);
    display.setTextSize(1);
    display.setCursor(95, 30);
    display.println("hPa");
    
    // Altitude estimate
    float altitude = 44330.0 * (1.0 - pow(pressure / SEALEVELPRESSURE_HPA, 0.1903));
    display.setTextSize(1);
    display.setCursor(10, 50);
    display.print("Alt: ");
    display.print(altitude, 0);
    display.println(" m");
  } else {
    display.setTextSize(1);
    display.setCursor(10, 30);
    display.println("Pressure sensor");
    display.setCursor(10, 40);
    display.println("not detected");
  }
  
  display.display();
}

void displayCurrentView() {
  switch (currentView) {
    case 0:
      displayOverview();
      break;
    case 1:
      displayLight();
      break;
    case 2:
      displaySound();
      break;
    case 3:
      displayTempHumid();
      break;
    case 4:
      displayPressure();
      break;
    default:
      displayOverview();
      break;
  }
}

void setup() {
  // Initialize serial communication
  Serial.begin(9600);
  Serial.println("Sensor Dashboard Starting...");
  
  // Connect to WiFi
  connectWiFi();
  
  // Initialize I2C
  Wire.begin();
  
  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;); // Don't proceed, loop forever
  }
  
  // Flip screen 180 degrees
  display.setRotation(2);
  
  // Scan I2C bus for devices
  Serial.println("\n=== I2C Device Scanner ===");
  Serial.println("Scanning I2C bus...");
  byte deviceCount = 0;
  for (byte address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    byte error = Wire.endTransmission();
    
    if (error == 0) {
      Serial.print("I2C device found at address 0x");
      if (address < 16) Serial.print("0");
      Serial.print(address, HEX);
      Serial.println();
      deviceCount++;
    }
  }
  
  if (deviceCount == 0) {
    Serial.println("No I2C devices found!");
  } else {
    Serial.print("Found ");
    Serial.print(deviceCount);
    Serial.println(" I2C device(s)");
  }
  Serial.println("========================\n");
  
  // Initialize AHT20 sensor (Temperature & Humidity)
  Serial.println("Initializing AHT20 (Temp/Humid)...");
  if (aht.begin()) {
    ahtAvailable = true;
    Serial.println("✓ AHT20 initialized successfully");
  } else {
    Serial.println("✗ Could not find AHT20 sensor!");
    Serial.println("Check Grove connector for temp/humid sensor");
    ahtAvailable = false;
  }
  
  // Initialize LPS22 sensor (Pressure)
  Serial.println("\nInitializing Pressure Sensor...");
  Serial.println("Trying BMP280 at 0x76...");
  if (bmp.begin(0x76)) {
    lpsAvailable = true;
    pressureSensorType = 3;
    Serial.println("✓ BMP280 initialized successfully at 0x76");
    bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                    Adafruit_BMP280::SAMPLING_X2,
                    Adafruit_BMP280::SAMPLING_X16,
                    Adafruit_BMP280::FILTER_X16,
                    Adafruit_BMP280::STANDBY_MS_500);
  } else {
    Serial.println("✗ BMP280 not found at 0x76");
    Serial.println("Trying BMP280 at 0x77...");
    if (bmp.begin(0x77)) {
      lpsAvailable = true;
      pressureSensorType = 3;
      Serial.println("✓ BMP280 initialized successfully at 0x77");
      bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                      Adafruit_BMP280::SAMPLING_X2,
                      Adafruit_BMP280::SAMPLING_X16,
                      Adafruit_BMP280::FILTER_X16,
                      Adafruit_BMP280::STANDBY_MS_500);
    } else {
      Serial.println("✗ BMP280 not found");
      Serial.println("Trying LPS22HB...");
      if (lps22.begin_I2C()) {
        lpsAvailable = true;
        pressureSensorType = 1;
        Serial.println("✓ LPS22 initialized successfully");
        lps22.setDataRate(LPS22_RATE_10_HZ);
      } else {
        Serial.println("✗ LPS22 not found");
        Serial.println("Trying LPS22 at alternate address 0x5C...");
        if (lps22.begin_I2C(0x5C)) {
          lpsAvailable = true;
          pressureSensorType = 1;
          Serial.println("✓ LPS22 initialized at 0x5C");
          lps22.setDataRate(LPS22_RATE_10_HZ);
        } else {
          Serial.println("✗ LPS22 failed at 0x5C");
          Serial.println("Trying LPS25HB...");
          if (lps25.begin_I2C()) {
            lpsAvailable = true;
            pressureSensorType = 2;
            Serial.println("✓ LPS25 initialized successfully");
            lps25.setDataRate(LPS25_RATE_25_HZ);
          } else {
            Serial.println("✗ LPS25 failed");
            Serial.println("Trying LPS25 at 0x5C...");
            if (lps25.begin_I2C(0x5C)) {
              lpsAvailable = true;
              pressureSensorType = 2;
              Serial.println("✓ LPS25 initialized at 0x5C");
              lps25.setDataRate(LPS25_RATE_25_HZ);
            } else {
              Serial.println("✗ Could not find any pressure sensor!");
              Serial.println("Check the I2C scanner output above");
              Serial.println("Supported: BMP280, LPS22HB, LPS25HB");
              lpsAvailable = false;
              pressureSensorType = 0;
            }
          }
        }
      }
    }
  }
  
  Serial.println("\n=== Sensor Status ===");
  Serial.print("AHT20 (Temp/Humid): ");
  Serial.println(ahtAvailable ? "OK" : "NOT FOUND");
  Serial.print("Pressure Sensor: ");
  if (lpsAvailable) {
    Serial.print("OK (");
    if (pressureSensorType == 1) Serial.print("LPS22HB");
    else if (pressureSensorType == 2) Serial.print("LPS25HB");
    else if (pressureSensorType == 3) Serial.print("BMP280");
    Serial.println(")");
  } else {
    Serial.println("NOT FOUND");
  }
  Serial.println("====================\n");
  
  // Display startup message
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 10);
  display.println("Sensor");
  display.setCursor(5, 30);
  display.println("Dashboard");
  display.setTextSize(1);
  display.setCursor(5, 50);
  if (ahtAvailable && lpsAvailable) {
    display.println("All sensors: OK");
  } else if (ahtAvailable || lpsAvailable) {
    display.println("Some sensors OK");
  } else {
    display.println("Sensors: Not Found");
  }
  display.display();
  
  delay(2000);
  
  // Initial sensor read
  updateSensors();
}

void loop() {
  // Periodically check WiFi connection status
  if (millis() - lastWiFiCheck > wifiCheckInterval) {
    lastWiFiCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("\n[WiFi Status Check] Connection lost!");
      ensureWiFiConnected();
    } else {
      Serial.print(".");  // Show WiFi is alive
    }
  }
  
  // Update sensors periodically
  if (millis() - lastSensorUpdate >= sensorUpdateInterval) {
    updateSensors();
    lastSensorUpdate = millis();
  }
  
  // Post to API periodically
  if (millis() - lastAPIPost >= apiPostInterval) {
    lastAPIPost = millis();
    
    // Update sensors before posting
    updateSensors();
    
    // Output JSON payload to Serial
    Serial.print("{\"board\":\"SensorData\",\"payload\":{");
    Serial.print("\"light\":");
    Serial.print(lightLevel);
    Serial.print(",\"sound\":");
    Serial.print(soundLevel);
    if (ahtAvailable) {
      Serial.print(",\"temperature\":");
      Serial.print(temperature);
      Serial.print(",\"humidity\":");
      Serial.print(humidity);
    }
    if (lpsAvailable) {
      Serial.print(",\"pressure\":");
      Serial.print(pressure);
    }
    Serial.println("}}");
    
    // POST to API
    int result = postToAPI();
    
    if (result == 1) {
      Serial.println("[API] Data posted successfully");
    } else {
      Serial.println("[API] Failed to post data");
    }
  }
  
  // Read potentiometer to select view
  int potValue = analogRead(POT_PIN);
  
  // Invert potentiometer so left = view 1
  potValue = 1023 - potValue;
  
  // Map potentiometer to view index
  currentView = map(potValue, 0, 1023, 0, NUM_VIEWS);
  
  // Ensure we don't exceed bounds
  if (currentView >= NUM_VIEWS) {
    currentView = NUM_VIEWS - 1;
  }
  
  // Update display if view changed OR periodically to refresh sensor data
  bool viewChanged = (currentView != lastView);
  bool timeToUpdate = (millis() - lastDisplayUpdate >= displayUpdateInterval);
  
  if (viewChanged || timeToUpdate) {
    displayCurrentView();
    lastDisplayUpdate = millis();
    lastView = currentView;
  }
  
  // Small delay
  delay(50);
}
