// ===============================================================
// Smart Plant Emotion Communicator - Web Landscape Edition
// Hardware: ESP32-S3-N16R8, ST7735 1.8" TFT, DHT22, Web Server
// ===============================================================

#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h> 
#include <DHT.h>

// --- Wi-Fi Settings (ඔබේ Wi-Fi විස්තර මෙතැනට දෙන්න) ---
const char* STATION_SSID     = "OGAA";
const char* STATION_PASSWORD = "152128015";

WebServer server(80);

// --- Image Headers ---
#include "FloraSence.h" 
#include "Happy.h"
#include "Sad.h"
#include "Bright.h"
#include "Light.h"
#include "Hot.h"
#include "Cold.h"

// --- Pins Definition ---
#define TFT_CS         15    
#define TFT_DC         16    
#define TFT_RST        17    
#define TFT_SCLK       18    
#define TFT_MOSI       19    
#define TFT_BLK        21    

#define DHT_PIN        4     
#define DHT_TYPE       DHT22 
#define TOUCH_PIN      5     
#define LDR_PIN        6     
#define SOIL_PIN       7     

#define GREEN_LED_PIN  9     
#define RED_LED_PIN    10    
#define BLUE_LED_PIN   11    
#define BUZZER_PIN     12    

Adafruit_ST7735 display = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);
DHT dht(DHT_PIN, DHT_TYPE);

// --- Thresholds ---
const int   LIGHT_MIN_GOOD      = 100;
const int   LIGHT_MAX_GOOD      = 3500;
const int   SOIL_MIN_GOOD       = 1000;
const int   SOIL_MAX_GOOD       = 2000;
const float TEMP_MIN_GOOD       = 20.0;
const float TEMP_MAX_GOOD       = 35.0;

enum PlantState { STATE_NORMAL, STATE_NEED_WATER, STATE_TEMP_HIGH, STATE_TEMP_LOW, STATE_LIGHT_HIGH, STATE_LIGHT_LOW };
PlantState currentState = STATE_NORMAL;
PlantState lastState     = STATE_NORMAL;
bool forceRedraw         = false; 

int   lightValue  = 0;
int   soilValue   = 0;
float temperature = 0;
float humidity    = 0;
bool  dhtOk       = false;

String registeredPlantName = "FloraSence Default Plant"; // Add Plant එකෙන් මාරු කරන නම

unsigned long lastReadTime = 0;
const unsigned long READ_INTERVAL = 2000; 

// ===============================================================
// WEB PAGE HTML & CSS (Web Interface එක සාදන කොටස)
// ===============================================================
void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>FloraSence Dashboard</title>";
  html += "<style>";
  html += "body { font-family: 'Segoe UI', Arial, sans-serif; background: #f0f4f8; color: #333; text-align: center; margin: 0; padding: 20px; }";
  html += ".container { max-width: 600px; margin: 0 auto; background: white; padding: 20px; border-radius: 15px; box-shadow: 0 4px 15px rgba(0,0,0,0.1); }";
  html += "h1 { color: #2e7d32; margin-bottom: 5px; }";
  html += ".plant-name { font-size: 1.2rem; color: #555; font-weight: bold; margin-bottom: 20px; background: #e8f5e9; padding: 10px; border-radius: 8px; }";
  html += ".status-box { padding: 15px; border-radius: 10px; font-size: 1.3rem; font-weight: bold; margin-bottom: 20px; color: white; }";
  
  // Status Box එකේ පාට මාරු කිරීම
  if (currentState == STATE_NORMAL) html += ".status-box { background: #4caf50; }";
  else if (currentState == STATE_NEED_WATER) html += ".status-box { background: #2196f3; }";
  else html += ".status-box { background: #f44336; }";

  html += ".grid { display: grid; grid-template-columns: 1fr 1fr; gap: 15px; margin-bottom: 25px; }";
  html += ".card { background: #f9f9f9; padding: 15px; border-radius: 10px; border-left: 5px solid #2e7d32; box-shadow: 0 2px 5px rgba(0,0,0,0.05); }";
  html += ".card h3 { margin: 0 0 5px 0; font-size: 0.9rem; color: #777; text-transform: uppercase; }";
  html += ".card p { margin: 0; font-size: 1.6rem; font-weight: bold; color: #222; }";
  html += ".form-section { background: #f1f8e9; padding: 15px; border-radius: 10px; border: 1px solid #c5e1a5; margin-top: 20px; }";
  html += "input[type=text] { width: 70%; padding: 10px; border: 1px solid #ccc; border-radius: 5px; font-size: 1rem; }";
  html += "input[type=submit] { padding: 10px 15px; background: #2e7d32; color: white; border: none; border-radius: 5px; cursor: pointer; font-size: 1rem; margin-left: 5px; }";
  html += "input[type=submit]:hover { background: #1b5e20; }";
  html += "</style><script>setInterval(function(){ location.reload(); }, 3000);</script></head><body>"; // තත්පර 3න් 3ට auto refresh වේ
  
  html += "<div class='container'>";
  html += "<h1>FloraSence Smart System</h1>";
  html += "<div class='plant-name'>🌱 Active Plant: " + registeredPlantName + "</div>";
  
  // 3. Plant Status
  html += "<div class='status-box'>Plant Status: " + getConditionString() + "</div>";
  
  // 2. Live Measurements
  html += "<div class='grid'>";
  html += "<div class='card'><h3>Soil Moisture</h3><p>" + String(soilValue) + "</p></div>";
  html += "<div class='card'><h3>Light Intensity</h3><p>" + String(lightValue) + "</p></div>";
  html += "<div class='card'><h3>Temperature</h3><p>" + (dhtOk ? String(temperature, 1) + " &deg;C" : "ERROR") + "</p></div>";
  html += "<div class='card'><h3>Humidity</h3><p>" + (dhtOk ? String(humidity, 1) + " %" : "ERROR") + "</p></div>";
  html += "</div>";
  
  // 1. Add / Update Plant Section
  html += "<div class='form-section'>";
  html += "<h3>Setup / Connect New Plant</h3>";
  html += "<form action='/addplant' method='GET'>";
  html += "<input type='text' name='name' placeholder='Enter Plant Name...' required>";
  html += "<input type='submit' value='Connect'>";
  html += "</form>";
  html += "</div>";
  
  html += "</div></body></html>";
  
  server.send(200, "text/html", html);
}

// පැළෑටියේ නම වෙනස් කරන ශ්‍රිතය (Add Plant Logic)
void handleAddPlant() {
  if (server.hasArg("name")) {
    registeredPlantName = server.arg("name");
  }
  // නැවත මුල් පිටුවට හරවා යැවීම (Redirect)
  server.sendHeader("Location", "/");
  server.send(303);
}

// ===============================================================
// SETUP RUNTIME
// ===============================================================
void setup() {
  Serial.begin(115200);

  pinMode(TOUCH_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(SOIL_PIN, INPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BLUE_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  dht.begin();

  pinMode(TFT_BLK, OUTPUT);
  digitalWrite(TFT_BLK, HIGH); 
  display.initR(INITR_BLACKTAB); 
  display.setRotation(1);        
  display.fillScreen(ST77XX_BLACK);
  display.drawRGBBitmap(0, 0, FloraSence, 160, 128);

  // --- Wi-Fi Connection Start ---
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(STATION_SSID);
  WiFi.begin(STATION_SSID, STATION_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWi-Fi Connected successfully!");
  Serial.print("Web Interface URL (IP Address): http://");
  Serial.println(WiFi.localIP()); // මෙම IP එක බ්‍රවුසර් එකට දැමිය යුතුය

  // Setup Web Server Routes
  server.on("/", handleRoot);
  server.on("/addplant", handleAddPlant);
  server.begin();

  delay(2000); 
  forceRedraw = true;
}

// ===============================================================
// LOOP RUNTIME
// ===============================================================
void loop() {
  unsigned long currentTime = millis();

  readSensors(currentTime);
  updateDisplay();
  handleTouchInput();
  updateLEDs(currentTime);
  
  server.handleClient(); // වෙබ් සර්වර් එක අඛණ්ඩව ක්‍රියාත්මක කරවයි
}

// ===============================================================
// Reads environmental data metrics and filters conditions
// ===============================================================
void readSensors(unsigned long currentTime) {
  if (currentTime - lastReadTime < READ_INTERVAL && lastReadTime != 0) return;
  lastReadTime = currentTime;

  lightValue  = analogRead(LDR_PIN);
  soilValue   = analogRead(SOIL_PIN);
  
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  
  if (isnan(h) || isnan(t)) {
    dhtOk = false;
  } else {
    humidity    = h;
    temperature = t;
    dhtOk       = true;
  }

  if (soilValue < SOIL_MIN_GOOD || soilValue > SOIL_MAX_GOOD) {
    currentState = STATE_NEED_WATER;
  } else if (dhtOk && temperature > TEMP_MAX_GOOD) {
    currentState = STATE_TEMP_HIGH;
  } else if (dhtOk && temperature < TEMP_MIN_GOOD) {
    currentState = STATE_TEMP_LOW;
  } else if (lightValue > LIGHT_MAX_GOOD) {
    currentState = STATE_LIGHT_HIGH;
  } else if (lightValue < LIGHT_MIN_GOOD) {
    currentState = STATE_LIGHT_LOW;
  } else {
    currentState = STATE_NORMAL;
  }
}

void updateDisplay() {
  if (currentState != lastState || forceRedraw) {
    display.fillScreen(ST77XX_BLACK);
    switch (currentState) {
      case STATE_NORMAL:       display.drawRGBBitmap(0, 0, Happy, 160, 128);  break;
      case STATE_NEED_WATER:   display.drawRGBBitmap(0, 0, Sad, 160, 128);    break;
      case STATE_TEMP_HIGH:    display.drawRGBBitmap(0, 0, Hot, 160, 128);    break;
      case STATE_TEMP_LOW:     display.drawRGBBitmap(0, 0, Cold, 160, 128);   break;
      case STATE_LIGHT_HIGH:   display.drawRGBBitmap(0, 0, Light, 160, 128); break; 
      case STATE_LIGHT_LOW:    display.drawRGBBitmap(0, 0, Bright, 160, 128);  break; 
    }
    lastState = currentState;
    forceRedraw = false;
  }
}

void handleTouchInput() {
  if (digitalRead(TOUCH_PIN) == HIGH) {
    digitalWrite(BUZZER_PIN, HIGH); delay(150);
    digitalWrite(BUZZER_PIN, LOW);  delay(150);
    digitalWrite(BUZZER_PIN, HIGH); delay(150);
    digitalWrite(BUZZER_PIN, LOW);

    display.setTextSize(2);
    display.setTextColor(ST77XX_WHITE);

    display.fillScreen(ST77XX_BLACK);
    display.setCursor(10, 25); display.println("Plant Moisture");
    display.setCursor(10, 65); display.print("Value: "); display.println(soilValue);
    delay(2000);

    display.fillScreen(ST77XX_BLACK);
    display.setCursor(10, 25); display.println("Temperature");
    display.setCursor(10, 65); display.print("Value: ");
    if(dhtOk) { display.print(temperature, 1); display.println(" C"); } else { display.println("-- C"); }
    delay(2000);

    display.fillScreen(ST77XX_BLACK);
    display.setCursor(10, 45); display.println(getConditionString());
    delay(2000);

    forceRedraw = true;
  }
}

void updateLEDs(unsigned long currentMillis) {
  bool slowBlinkState = (currentMillis / 1000) % 2 == 0; 
  int r = 0, g = 0, b = 0; 
  switch (currentState) {
    case STATE_NORMAL:       g = 255; break;
    case STATE_NEED_WATER:   b = slowBlinkState ? 255 : 0; break;
    case STATE_TEMP_HIGH:
    case STATE_TEMP_LOW:     r = slowBlinkState ? 255 : 0; break;
    case STATE_LIGHT_HIGH:   r = 255; g = 128; break;
    case STATE_LIGHT_LOW:    r = 255; g = 255; break;
  }
  analogWrite(RED_LED_PIN, r);
  analogWrite(GREEN_LED_PIN, g);
  analogWrite(BLUE_LED_PIN, b);
}

String getConditionString() {
  switch (currentState) {
    case STATE_NORMAL:       return "PLANT GOOD (HAPPY)";
    case STATE_NEED_WATER:   return "NEED WATER (SAD)";
    case STATE_TEMP_HIGH:    return "TOO HOT (HOT)";
    case STATE_TEMP_LOW:     return "TOO COLD (COLD)";
    case STATE_LIGHT_HIGH:   return "HIGH LIGHT (BRIGHT)";
    case STATE_LIGHT_LOW:    return "LOW LIGHT (LIGHT)";
    default:                 return "PLANT GOOD";
  }
}