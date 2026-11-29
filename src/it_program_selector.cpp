#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFiS3.h>

// WiFi credentials (defined in platformio.ini)
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// API endpoint
const char* apiServer = "api.buildmyfuture.wtc-web.com";
const int apiPort = 443;  // HTTPS port
const char* apiPath = "/api/programs";

WiFiSSLClient client;

// Configuration defaults (can be overridden by build flags in platformio.ini)
#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH 128
#endif

#ifndef SCREEN_HEIGHT
#define SCREEN_HEIGHT 64
#endif

#ifndef POT_PIN
#define POT_PIN A0
#endif

#ifndef BUTTON_PIN
#define BUTTON_PIN 4
#endif

#ifndef LED_PIN
#define LED_PIN 6
#endif

#ifndef BUZZER_PIN
#define BUZZER_PIN 5
#endif

#ifndef ENABLE_BUZZER
#define ENABLE_BUZZER 1
#endif

#ifndef ENABLE_LED
#define ENABLE_LED 1
#endif

#ifndef NUM_PROGRAMS
#define NUM_PROGRAMS 5
#endif

// OLED display settings
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Array of IT programs - Western Technical College offerings (full names)
const char* programs[] = {
  "IoT Integration Specialist",
  "Computer Support Specialist",
  "Cybersecurity & Network Administration",
  "Data & Analytics Specialist",
  "Software Development with Applied AI"
};

// Variables to track current program
int currentProgram = 0;
int lastProgram = -1;

// Button debouncing variables
int lastButtonState = HIGH;
int buttonState = HIGH;
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;
unsigned long submitDisplayTime = 0;
bool showingSubmit = false;
int submitStatus = 0; // 0 = not submitted, 1 = success, 2 = failed, 3 = sending

// WiFi status monitoring
unsigned long lastWiFiCheck = 0;
const unsigned long wifiCheckInterval = 30000; // Check WiFi every 30 seconds

#if ENABLE_BUZZER
void playSuccessTone() {
  // Play a friendly confirmation tone
  tone(BUZZER_PIN, 1000, 100);  // C note
  delay(120);
  tone(BUZZER_PIN, 1200, 100);  // D note
  delay(120);
  tone(BUZZER_PIN, 1500, 200);  // E note (longer)
  delay(220);
  noTone(BUZZER_PIN);
}
#endif

void connectWiFi() {
  Serial.print("Connecting to WiFi: ");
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

int postToAPI(const char* programName) {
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
    
    // Build JSON payload
    String jsonPayload = "{\"board\":\"ITProgram\",\"payload\":{\"selected_program\":\"";
    jsonPayload += programName;
    jsonPayload += "\"}}";
    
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

void setup() {
  // Initialize serial communication for debugging
  Serial.begin(9600);
  
  // Connect to WiFi
  connectWiFi();
  
  // Initialize button
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
#if ENABLE_LED
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
#endif

#if ENABLE_BUZZER
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
#endif
  
  // Initialize OLED display
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever
  }
  
  // Flip screen 180 degrees
  display.setRotation(2);
  
  // Display initial message
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(15, 5);
  display.println("Western");
  display.setCursor(30, 25);
  display.println("IT");
  display.setCursor(5, 45);
  display.println("Programs");
  display.display();
  
  delay(2000);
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
  
  // Read button state with debouncing
  int reading = digitalRead(BUTTON_PIN);
  
  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }
  
  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
      
      // Button pressed (LOW because of INPUT_PULLUP)
      if (buttonState == LOW) {
#if ENABLE_LED
        // Turn on LED
        digitalWrite(LED_PIN, HIGH);
#endif
        
#if ENABLE_BUZZER
        // Play success tone
        playSuccessTone();
#endif
        
        // Show sending message
        display.clearDisplay();
        display.setTextSize(2);
        display.setCursor(10, 15);
        display.println("SENDING");
        display.setTextSize(1);
        display.setCursor(30, 40);
        display.println("Please wait...");
        display.display();
        
        submitStatus = 3; // Sending
        showingSubmit = true;
        submitDisplayTime = millis();
        
        // Output JSON payload
        Serial.print("{\"board\":\"ITProgram\",\"payload\":{\"selected_program\":\"");
        Serial.print(programs[currentProgram]);
        Serial.println("\"}}");
        
        // POST to API and get result
        int result = postToAPI(programs[currentProgram]);
        submitStatus = result;
        
        // Show result on display
        display.clearDisplay();
        display.setTextSize(2);
        
        if (result == 1) {
          // Success
          display.setCursor(15, 10);
          display.println("SUCCESS!");
          display.setTextSize(1);
          display.setCursor(5, 35);
          display.println("Data submitted");
          display.setCursor(10, 50);
          display.println(programs[currentProgram]);
        } else {
          // Failed
          display.setCursor(20, 15);
          display.println("FAILED!");
          display.setTextSize(1);
          display.setCursor(5, 40);
          display.println("Check WiFi/Server");
        }
        
        display.display();
        submitDisplayTime = millis(); // Reset timer for result display
      }
    }
  }
  
  lastButtonState = reading;
  
  // Handle LED and display based on submission status
  if (showingSubmit && (millis() - submitDisplayTime > 2500)) {
#if ENABLE_LED
    digitalWrite(LED_PIN, LOW);
#endif
    showingSubmit = false;
    submitStatus = 0; // Reset status
    lastProgram = -1; // Force display update
  }
  
  // Blink LED for failed submissions
  if (showingSubmit && submitStatus == 2) {
#if ENABLE_LED
    // Blink LED to indicate failure
    if ((millis() / 250) % 2 == 0) {
      digitalWrite(LED_PIN, HIGH);
    } else {
      digitalWrite(LED_PIN, LOW);
    }
#endif
  }
  
  // Skip normal display updates while showing submit message
  if (showingSubmit) {
    delay(100);
    return;
  }
  
  // Read potentiometer value (0-1023)
  int potValue = analogRead(POT_PIN);
  
  // Invert potentiometer so left = 1 of NUM_PROGRAMS
  potValue = 1023 - potValue;
  
  // Map potentiometer value to program index (0 to NUM_PROGRAMS-1)
  currentProgram = map(potValue, 0, 1023, 0, NUM_PROGRAMS);
  
  // Ensure we don't exceed array bounds
  if (currentProgram >= NUM_PROGRAMS) {
    currentProgram = NUM_PROGRAMS - 1;
  }
  
  // Only update display if program has changed
  if (currentProgram != lastProgram) {
    lastProgram = currentProgram;
    
    // Clear the display
    display.clearDisplay();
    
    // Draw title
    display.setTextSize(1);
    display.setCursor(5, 0);
    display.println("MOST INTERESTED IN?");
    
    // Draw horizontal line
    display.drawLine(0, 12, 128, 12, SSD1306_WHITE);
    
    // Draw selected program in small font to fit full names
    display.setTextSize(1);
    
    // Custom line breaks for specific programs
    String line1 = "";
    String line2 = "";
    bool twoLines = false;
    
    if (strcmp(programs[currentProgram], "Cybersecurity & Network Administration") == 0) {
      line1 = "Cybersecurity &";
      line2 = "Network Administration";
      twoLines = true;
    } else if (strcmp(programs[currentProgram], "Software Development with Applied AI") == 0) {
      line1 = "Software Dev with";
      line2 = "Applied AI";
      twoLines = true;
    } else if (strlen(programs[currentProgram]) > 21) {
      // Auto-split for other long names
      String fullName = String(programs[currentProgram]);
      int spaceIdx = fullName.lastIndexOf(' ');
      
      if (spaceIdx > 0) {
        line1 = fullName.substring(0, spaceIdx);
        line2 = fullName.substring(spaceIdx + 1);
        twoLines = true;
      }
    }
    
    if (twoLines) {
      // Center first line
      int line1Width = line1.length() * 6;
      int x1 = (128 - line1Width) / 2;
      if (x1 < 0) x1 = 0;
      display.setCursor(x1, 22);
      display.println(line1);
      
      // Center second line
      int line2Width = line2.length() * 6;
      int x2 = (128 - line2Width) / 2;
      if (x2 < 0) x2 = 0;
      display.setCursor(x2, 32);
      display.println(line2);
    } else {
      // Single line for shorter names
      int textLength = strlen(programs[currentProgram]);
      int charWidth = 6;
      int textWidth = textLength * charWidth;
      int xPos = (128 - textWidth) / 2;
      if (xPos < 0) xPos = 0;
      
      display.setCursor(xPos, 27);
      display.println(programs[currentProgram]);
    }
    
    // Draw program indicator (which one of NUM_PROGRAMS)
    display.setTextSize(1);
    char indicator[20];
    sprintf(indicator, "%d of %d", currentProgram + 1, NUM_PROGRAMS);
    int indicatorLength = strlen(indicator);
    int indicatorWidth = indicatorLength * 6; // Approximate character width for size 1
    int indicatorX = (128 - indicatorWidth) / 2;
    
    display.setCursor(indicatorX, 50);
    display.println(indicator);
    
    // Update the display
    display.display();
    
    // Debug output
    Serial.print("Pot Value: ");
    Serial.print(potValue);
    Serial.print(" | Program: ");
    Serial.println(programs[currentProgram]);
  }
  
  // Small delay to prevent flicker and reduce CPU usage
  delay(100);
}
