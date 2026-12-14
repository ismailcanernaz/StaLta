/**
 * @file SeismicNode.ino
 * @brief STA/LTA-based seismic monitoring example.
 *
 * @version 2.1.1
 * @date 2026
 * @author İsmail Caner Naz
 * @email ismailcanernaz@aol.com
 *
 * @details
 * Demonstrates seismic event detection using an ESP8266-01
 * and an ADXL345 accelerometer, with a web-based monitoring interface.
 *
 * @par Hardware
 * - ESP8266-01
 * - ADXL345 accelerometer
 */

#include <Adafruit_ADXL345_U.h>
#include <Adafruit_Sensor.h>
#include <Arduino.h>
//#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoOTA.h>
#include <Wire.h>
#include <StaLta.h>
//#include <time.h>

#include "Calibration.h"
#include "WebDashboard.h"

// --------------------------------------------------------------------------
// FIRMWARE VERSION (printed at boot for field identification)
// --------------------------------------------------------------------------
constexpr const char* FIRMWARE_VERSION = "2.1.1";

// --------------------------------------------------------------------------
// HARDWARE & SERVER CONFIGURATION
// --------------------------------------------------------------------------
constexpr int I2C_SDA_PIN = 0;
constexpr int I2C_SCL_PIN = 2;
constexpr int I2C_CLOCK_SPEED = 100000;

constexpr int LED_BLUE_PIN =
    1; // Wi-Fi connection status
constexpr int BUZZER_PIN = 3; // Event indicator 3s

const char* WIFI_SSID = ""; // SSID
const char* WIFI_PASSWORD = "";    // PASSWORD

// Global Dynamic Sensor ID
static int globalSensorID = 0;
Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);
bool adxlOk = false;

static volatile unsigned long g_buzzerOffAt = 0; // NOSONAR
static constexpr int BLUE_BRIGHT = 100;

inline void triggerQuakeBuzzer() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("[BUZZER] ON (quake) for 3 s");
  g_buzzerOffAt = millis() + 3000;
}

inline void updateConnectionLed(bool wifiConnected) {
  // BUZZER auto-off
  if (g_buzzerOffAt != 0 && (long)(millis() - g_buzzerOffAt) >= 0) {
    pinMode(BUZZER_PIN, INPUT);
    g_buzzerOffAt = 0;
    Serial.println("[BUZZER] OFF");
  }
  // Blue LED: double blink while connecting, solid when connected.
  if (!wifiConnected) {
    unsigned long phase = millis() % 1000;
    bool on = (phase < 100) || (phase >= 200 && phase < 300);
    analogWrite(LED_BLUE_PIN, on ? (255 - BLUE_BRIGHT) : 255);
  } else {
    analogWrite(LED_BLUE_PIN, 255 - BLUE_BRIGHT);
  }
}

// Boot self-test: blink LED to verify wiring - BUZZER active-LOW:
inline void hardwareBootTest() {
  Serial.println("[TEST] Boot test: blue LED + BUZZER");
  for (int i = 0; i < 2; i++) {
    digitalWrite(LED_BLUE_PIN, LOW); // full bright for test
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    delay(250);
    digitalWrite(LED_BLUE_PIN, HIGH);
    pinMode(BUZZER_PIN, INPUT);
    delay(250);
  }
  // leave both off, updateConnectionLed will drive blue from now on
  analogWrite(LED_BLUE_PIN, 255);
}

// --------------------------------------------------------------------------
// DSP DEFINITIONS
// --------------------------------------------------------------------------
constexpr float TRIGGER_RATIO = 2.4f;
constexpr float NOISE_FLOOR = 0.04f;
constexpr float HPF_ALPHA = 0.9f;

float INITIAL_X = 0.0f;
float INITIAL_Y = 0.0f;
float INITIAL_Z = 0.0f;

SeismicDetector detectorX(HPF_ALPHA, TRIGGER_RATIO, NOISE_FLOOR);
SeismicDetector detectorY(HPF_ALPHA, TRIGGER_RATIO, NOISE_FLOOR);
SeismicDetector detectorZ(HPF_ALPHA, TRIGGER_RATIO, NOISE_FLOOR);

constexpr unsigned long SENSOR_INTERVAL_MS = 10;
unsigned long lastSensorSampleMs = 0;

// --------------------------------------------------------------------------
// HTML PAGE DATA
// --------------------------------------------------------------------------
unsigned long countX = 0;
unsigned long countY = 0;
unsigned long countZ = 0;

float alarmX = 0.0f;
float alarmY = 0.0f;
float alarmZ = 0.0f;

ESP8266WebServer server(80);
bool otaReady = false;

// --------------------------------------------------------------------------
// WEB SERVER - ROOT PAGE
// --------------------------------------------------------------------------
void handleRoot() {
  String html = buildRootPage(
      String(countX),
      String(countY),
      String(countZ),

      String(alarmX, 3),
      String(alarmY, 3),
      String(alarmZ, 3),

      String(INITIAL_X, 3),
      String(INITIAL_Y, 3),
      String(INITIAL_Z, 3)
  );

  server.send(200, "text/html", html);
}

void handleReset() {
  countX = 0;
  countY = 0;
  countZ = 0;

  server.sendHeader("Location", "/");
  server.send(303);
}

// --------------------------------------------------------------------------
// TASK 1: SENSOR ACQUISITION
// --------------------------------------------------------------------------
void sensorTask() { // NOSONAR
  unsigned long now = millis();

  if (now - lastSensorSampleMs < SENSOR_INTERVAL_MS) {
    return;
  }

  lastSensorSampleMs = now;

  sensors_event_t event;
  accel.getEvent(&event);

  bool eventX = detectorX.push(event.acceleration.x, now);
  bool eventY = detectorY.push(event.acceleration.y, now);
  bool eventZ = detectorZ.push(event.acceleration.z, now);

  if (eventX || eventY || eventZ) {
    if (eventX) countX++;
    if (eventY) countY++;
    if (eventZ) countZ++;

    alarmX = detectorX.lastSTA();
    alarmY = detectorY.lastSTA();
    alarmZ = detectorZ.lastSTA();

    Serial.print("[SENSOR] EARTHQUAKE! lastSTA: ");
    Serial.println("X:" + String(detectorX.lastSTA(), 3) +
                  ",Y:" + String(detectorY.lastSTA(), 3) +
                  ",Z:" + String(detectorZ.lastSTA(), 3)
      );

    triggerQuakeBuzzer();
  }
}

// --------------------------------------------------------------------------
// MAIN ENTRY POINTS
// --------------------------------------------------------------------------
void setup() {
  //Serial.begin(115200);
  //delay(2000);

  // LED - BUZZER: blue LED (1) connection state, BUZZER (3) quake indicator
  pinMode(LED_BLUE_PIN, OUTPUT);
  pinMode(BUZZER_PIN, INPUT);
  digitalWrite(LED_BLUE_PIN, HIGH);
  //digitalWrite(BUZZER_PIN, LOW);
  hardwareBootTest(); // Boot self-test: blink LED to verify wiring - BUZZER active-LOW.

  Serial.printf("\n\n[BOOT] Seismic Node v%s\n", FIRMWARE_VERSION);

  // Configure Wi-Fi in station mode.
  //WiFi.setSleep(false);
  //WiFi.setHostname("seismicnode");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.println("[NET] Connecting in STA mode... (Seismic Node @ 192.168.12.10)");

  Wire.pins(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.begin();
  Wire.setClock(I2C_CLOCK_SPEED);
  delay(100);

  // Initialize the ADXL345 at supported I2C addresses.
  for (int attempt = 0; attempt < 3; attempt++) {
    if (accel.begin(0x53)) {
      globalSensorID = 0x53;
      adxlOk = true;
      break;
    }
    if (accel.begin(0x1D)) {
      globalSensorID = 0x1D;
      adxlOk = true;
      break;
    }
    Serial.printf("[SENSOR] ADXL init failed, retry %d/3...\n", attempt + 1);
    // beep BUZZER rapidly to signal I2C issue
    for (int i = 0; i < 3; i++) {
      pinMode(BUZZER_PIN, OUTPUT);
      digitalWrite(BUZZER_PIN, LOW);
      delay(80);
      pinMode(BUZZER_PIN, INPUT);
      delay(80);
    }
    delay(500);
  }
  if (!adxlOk) {
    Serial.println("[FATAL] Sensor Hardware Error — check J1 wiring, 3.3V, SDA "
                   "0/SCL 2, or try re-seating ADXL module.");

    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW); // BUZZER = sensor fault

  } else {
    accel.setDataRate(ADXL345_DATARATE_100_HZ);
    accel.setRange(ADXL345_RANGE_2_G);
    calibrateADXL345(accel, globalSensorID);

    sensors_event_t initialEvent;
    accel.getEvent(&initialEvent);

    INITIAL_X = initialEvent.acceleration.x;
    INITIAL_Y = initialEvent.acceleration.y;
    INITIAL_Z = initialEvent.acceleration.z;

    detectorX.setInitialRaw(INITIAL_X);
    detectorY.setInitialRaw(INITIAL_Y);
    detectorZ.setInitialRaw(INITIAL_Z);

    Serial.println("[SENSOR] Initial reference values:");
    Serial.printf("Init_Raw: X: %.3f | Y: %.3f | Z: %.3f\n",
                  INITIAL_X, INITIAL_Y, INITIAL_Z);
  }

  // Web server routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/reset", HTTP_GET, handleReset);

  server.begin();

  Serial.println("[HTTP] Web server started.");
  Serial.println("[SYS] System Running.");
}

void loop() {
  server.handleClient();

  bool wifiConnected = (WiFi.status() == WL_CONNECTED);
  updateConnectionLed(wifiConnected);

  if (wifiConnected && !otaReady) {
    ArduinoOTA.setHostname("SeismicNode");
    ArduinoOTA.begin();

    otaReady = true;
    Serial.println("[OTA] Ready.");
  }
  if (otaReady) {
    ArduinoOTA.handle();
  }
  if (adxlOk) {
    sensorTask();
  }
  yield();
}
