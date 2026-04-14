#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <max6675.h>

// --- OLED Settings (I2C: PB6=SCL, PB7=SDA) ---
// SH1106 driver for displays like M130-12864-4G
U8G2_SH1106_128X64_NONAME_F_HW_I2C display(U8G2_R0, /* reset=*/ U8X8_PIN_NONE, /* clock=*/ PB6, /* data=*/ PB7);

// --- MAX6675 SPI Pins ---
#define THERMO_CLK  PA5
#define THERMO_DO   PA6
#define THERMO1_CS  PA4  // Bean Temp (BT)
#define THERMO2_CS  PA3  // Environment Temp (ET)

MAX6675 thermoBT(THERMO_CLK, THERMO1_CS, THERMO_DO);
MAX6675 thermoET(THERMO_CLK, THERMO2_CS, THERMO_DO);

// --- Hardware Pins ---
#define FAN_RELAY PA1
#define BUTTON_PIN PB0   // Connect button between PB0 and GND

// --- Roaster State Variables ---
bool isRoasting = false;
double currentBT = 0.0;
double currentET = 0.0;
unsigned long roastStartTime = 0;  // Timer starts when roasting begins

// --- Timing & Debounce Variables ---
unsigned long lastReadTime = 0;
const unsigned long readInterval = 500; // Read sensors every 500ms

int buttonState = HIGH;
int lastButtonRead = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Forward declaration
void updateDisplay();

void setup() {
  // Serial for Artisan - use USART1 (PA9=TX, PA10=RX)
  Serial.begin(115200);

  // 1. Initialize Hardware Pins
  pinMode(FAN_RELAY, OUTPUT);
  digitalWrite(FAN_RELAY, LOW); // Fan off on boot

  pinMode(BUTTON_PIN, INPUT_PULLUP); // Button needs no external resistor

  // 2. Initialize I2C OLED
  Wire.setSDA(PB7);
  Wire.setSCL(PB6);
  Wire.begin();

  display.begin();
  display.setFont(u8g2_font_6x10_tf);
  display.clearBuffer();
  display.drawStr(0, 12, "Hot Air OS Init...");
  display.sendBuffer();
  delay(1000); // Brief pause to allow MAX6675 chips to stabilize

  // Initial sensor read
  currentBT = thermoBT.readCelsius();
  currentET = thermoET.readCelsius();
  updateDisplay();
}

void loop() {
  unsigned long currentMillis = millis();

  // --- 1. Button Debounce & State Toggle ---
  int reading = digitalRead(BUTTON_PIN);
  if (reading != lastButtonRead) {
    lastDebounceTime = currentMillis;
  }

  if ((currentMillis - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
      // Only toggle state when the button is actively pressed (goes LOW)
      if (buttonState == LOW) {
        isRoasting = !isRoasting;

        // Immediately actuate the fan based on the new state
        if (isRoasting) {
          digitalWrite(FAN_RELAY, HIGH);
          roastStartTime = currentMillis; // Start timer
        } else {
          digitalWrite(FAN_RELAY, LOW);
        }

        updateDisplay(); // Force UI update immediately on button press
      }
    }
  }
  lastButtonRead = reading;

  // --- 2. Sensor Reading Loop (Every 500ms) ---
  if (currentMillis - lastReadTime >= readInterval) {
    lastReadTime = currentMillis;

    currentBT = thermoBT.readCelsius();
    currentET = thermoET.readCelsius();

    updateDisplay();

    // Serial Output for Artisan (Time, ET, BT)
    Serial.print(currentMillis / 1000.0); Serial.print(",");
    Serial.print(currentET); Serial.print(",");
    Serial.println(currentBT);
  }
}

void updateDisplay() {
  display.clearBuffer();

  // Status Bar with Timer
  display.setFont(u8g2_font_6x10_tf);

  if (isRoasting) {
    display.drawBox(0, 0, 128, 12);
    display.setDrawColor(0);
    display.drawStr(2, 10, "ROASTING ");
    unsigned long elapsed = (millis() - roastStartTime) / 1000;
    int minutes = elapsed / 60;
    int seconds = elapsed % 60;
    char timeStr[10];
    sprintf(timeStr, "%02d:%02d", minutes, seconds);
    display.drawStr(62, 10, timeStr);
    display.setDrawColor(1);
  } else {
    display.drawStr(0, 10, "IDLE     00:00");
  }

  // Bean Temperature
  display.setFont(u8g2_font_10x20_tf);
  display.drawStr(0, 32, "BT:");
  if (isnan(currentBT)) {
    display.drawStr(30, 32, "ERR");
  } else {
    char buf[10];
    dtostrf(currentBT, 4, 1, buf);
    display.drawStr(30, 32, buf);
  }

  // Environment Temperature
  display.drawStr(0, 54, "ET:");
  if (isnan(currentET)) {
    display.drawStr(30, 54, "ERR");
  } else {
    char buf[10];
    dtostrf(currentET, 4, 1, buf);
    display.drawStr(30, 54, buf);
  }

  display.sendBuffer();
}