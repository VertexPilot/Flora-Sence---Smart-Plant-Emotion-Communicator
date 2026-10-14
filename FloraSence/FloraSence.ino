// ===============================================================
// Smart Plant Emotion Communicator - Landscape Edition
// Hardware: ESP32-S3-N16R8 & ST7735 1.8" TFT (128x160 Native)
// ===============================================================

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h> 
#include <DHT.h>

// --- Image Headers (Arrays match exactly 160x128 pixels) ---
#include "FloraSence.h" 
#include "Happy.h"
#include "Sad.h"
#include "Bright.h"
#include "Light.h"
#include "Hot.h"
#include "Cold.h"

// ---------------- TFT Pin Layout Configured for Display Labels ----------------
#define SCREEN_WIDTH   160   
#define SCREEN_HEIGHT  128   
#define TFT_CS         15    
#define TFT_DC         16    
#define TFT_RST        17    
#define TFT_SCLK       18    
#define TFT_MOSI       19    
#define TFT_BLK        21    

Adafruit_ST7735 display = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);

// ---------------- Sensors & Components Pins ----------------
#define DHT_PIN        4     
#define DHT_TYPE       DHT22 // ඔබගේ සුදු පැහැති DHT22 සෙන්සරය සඳහා නැවත සකසන ලදි
#define TOUCH_PIN      5     
#define LDR_PIN        6     
#define SOIL_PIN       7     

#define GREEN_LED_PIN  9     
#define RED_LED_PIN    10    
#define BLUE_LED_PIN   11    
#define BUZZER_PIN     12    // Active Buzzer පින් එක

DHT dht(DHT_PIN, DHT_TYPE);

// ---------------- Precise Thresholds (From Parameters.docx) ----------------
const int   LIGHT_MIN_GOOD      = 300;
const int   LIGHT_MAX_GOOD      = 3500;
const int   SOIL_MIN_GOOD       = 1000;
const int   SOIL_MAX_GOOD       = 2000;
const float TEMP_MIN_GOOD       = 20.0;
const float TEMP_MAX_GOOD       = 40.0;

// ---------------- System Variables & Logic States ----------------
enum PlantState {
  STATE_NORMAL,
  STATE_NEED_WATER,
  STATE_TEMP_HIGH,
  STATE_TEMP_LOW,
  STATE_LIGHT_HIGH,
  STATE_LIGHT_LOW
};

PlantState currentState = STATE_NORMAL;
PlantState lastState     = STATE_NORMAL;
bool forceRedraw         = false; 

int   lightValue  = 0;
int   soilValue   = 0;
float temperature = 0;
float humidity    = 0;
bool  dhtOk       = false;

unsigned long lastReadTime   = 0;
const unsigned long READ_INTERVAL = 2000; 

// ===============================================================
// SETUP RUNTIME
// ===============================================================
void setup() {
  Serial.begin(115200);

  // Configure IO System Pins
  pinMode(TOUCH_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(SOIL_PIN, INPUT);

  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BLUE_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
 
  // Clear RGB
  analogWrite(GREEN_LED_PIN, 0);
  analogWrite(RED_LED_PIN, 0);
  analogWrite(BLUE_LED_PIN, 0);

  dht.begin();

  // Initialize Screen Output Controller
  pinMode(TFT_BLK, OUTPUT);
  digitalWrite(TFT_BLK, HIGH); 

  display.initR(INITR_BLACKTAB); 
  display.setRotation(1);        
  display.fillScreen(ST77XX_BLACK);

  Serial.println("=========================================");
  Serial.println(" FloraSence - Landscape Mode System Online");
  Serial.println("=========================================");

  // Startup logo duration (තාවකාලිකව තත්පර 3 කට සකසා ඇත)
  display.drawRGBBitmap(0, 0, FloraSence, 160, 128);
  delay(3000); 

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

  // Determine Condition Logic States Hierarchy 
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

  // Live sensor data directly to the Serial Monitor
  Serial.println("--- FloraSence Live Measurements ---");
  Serial.print("Soil Moisture Value : "); Serial.println(soilValue);
  Serial.print("Light Sensor Value  : "); Serial.println(lightValue);
  if (dhtOk) {
    Serial.print("Temperature         : "); Serial.print(temperature, 1); Serial.println(" °C");
    Serial.print("Humidity            : "); Serial.print(humidity, 1);    Serial.println(" %");
  } else {
    Serial.println("DHT22 Sensor Error  : Check wiring connections!");
  }
  Serial.print("Overall Condition   : "); Serial.println(getConditionString());
  Serial.println("------------------------------------\n");
}

// ===============================================================
// Controls screen image changes (Prevents display flicker)
// ===============================================================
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

// ===============================================================
// Handles Live Data Pages (3-second strict layout windows)
// ===============================================================
void handleTouchInput() {
  if (digitalRead(TOUCH_PIN) == HIGH) {

    // Touch කළ සැණින් බසර් එක කෙටි නාද 2ක් ලබාදේ
    digitalWrite(BUZZER_PIN, HIGH); delay(150);
    digitalWrite(BUZZER_PIN, LOW);  delay(150);
    digitalWrite(BUZZER_PIN, HIGH); delay(150);
    digitalWrite(BUZZER_PIN, LOW);

    display.setTextSize(2);
    display.setTextColor(ST77XX_WHITE);

    // --- Page 1: Moisture Level ---
    display.fillScreen(ST77XX_BLACK);

    display.setTextColor(ST77XX_GREEN);
    display.setTextSize(2);
    display.setCursor(20,5);
    display.println("MOISTURE");

    display.setTextColor(ST77XX_WHITE);
    display.setTextSize(3);
    display.setCursor(20,35);
    display.print(soilValue);

    display.drawRect(10,90,140,12,ST77XX_WHITE);

    int soilBar = map(soilValue,0,4095,0,138);
    display.fillRect(11,91,soilBar,10,ST77XX_BLUE);
    delay(3000);

    // --- Page 2a: Temperature Tracker ---
    display.fillScreen(ST77XX_BLACK);

    display.setTextColor(ST77XX_RED);
    display.setTextSize(2);
    display.setCursor(12,5);
    display.println("TEMPERATURE");

    display.setTextColor(ST77XX_WHITE);
    display.setTextSize(3);
    display.setCursor(20,35);
    display.print(temperature,1);
    display.print("C");

    display.drawRect(10,90,140,12,ST77XX_WHITE);

    int tempBar = map((int)temperature,0,50,0,138);
    display.fillRect(11,91,tempBar,10,ST77XX_RED);
    delay(3000);

    // --- Page 2b: Humidity Tracker ---
    display.fillScreen(ST77XX_BLACK);

    display.setTextColor(ST77XX_CYAN);
    display.setTextSize(2);
    display.setCursor(28,5);
    display.println("HUMIDITY");

    display.setTextColor(ST77XX_WHITE);
    display.setTextSize(3);
    display.setCursor(30,35);
    display.print(humidity,0);
    display.print("%");

    display.drawRect(10,90,140,12,ST77XX_WHITE);

    int humBar = map((int)humidity,0,100,0,138);
    display.fillRect(11,91,humBar,10,ST77XX_CYAN);
    delay(3000);

    // --- Page 3: Ambient Light Sensor ---
    display.fillScreen(ST77XX_BLACK);

    display.setTextColor(ST77XX_YELLOW);
    display.setTextSize(2);
    display.setCursor(38,5);
    display.println("LIGHT");

    display.setTextColor(ST77XX_WHITE);
    display.setTextSize(3);
    display.setCursor(20,35);
    display.print(lightValue);

    display.drawRect(10,90,140,12,ST77XX_WHITE);

    int lightBar = map(lightValue,0,4095,0,138);
    display.fillRect(11,91,lightBar,10,ST77XX_YELLOW);
    delay(3000);

    // --- Page 4: Summary Result Window ---
    display.fillScreen(ST77XX_BLACK);

    display.setTextColor(ST77XX_GREEN);
    display.setTextSize(2);
    display.setCursor(18,10);
    display.println("SITUATION");

    display.drawRoundRect(10,45,140,45,8,ST77XX_WHITE);

    display.setCursor(20,60);
    display.println(getConditionString());
    delay(3000);

    // --- Page 5: Closing Layout Window ---
    display.fillScreen(ST77XX_BLACK);

    display.setTextColor(ST77XX_MAGENTA);
    display.setTextSize(3);
    display.setCursor(18,30);
    display.println("THANK");

    display.setCursor(35,65);
    display.println("YOU");
    delay(3000);

    forceRedraw = true;
  }
}

// ===============================================================
// Adjusts RGB Modules asynchronously using standard PWM steps
// ===============================================================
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

// ===============================================================
// Translates system states into matching string buffers
// ===============================================================
String getConditionString() {
  switch (currentState) {
    case STATE_NORMAL:       return "PLANT GOOD";
    case STATE_NEED_WATER:   return "NEED WATER";
    case STATE_TEMP_HIGH:    return "THERE HOT";
    case STATE_TEMP_LOW:     return "THERE COLD";
    case STATE_LIGHT_HIGH:   return "HIGH LIGHT";
    case STATE_LIGHT_LOW:    return "LOW LIGHT";
    default:                 return "PLANT GOOD";
  }
}