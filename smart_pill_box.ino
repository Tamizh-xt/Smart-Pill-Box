#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "RTClib.h"
#include "HX711.h"
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "secrets.h"   // API_KEY, DATABASE_URL, WIFI_SSID, WIFI_PASSWORD

// ── Pin Definitions ───────────────────────────────────────────
#define BUZZER_PIN 13
#define DT_PIN 4
#define SCK_PIN 5

// ── HX711 Calibration ─────────────────────────────────────────
#define MY_OFFSET -480833
#define MY_SCALE -501.900024

// ── Firebase Objects ──────────────────────────────────────────
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ── LCD — 16 columns, 2 rows, I²C address 0x27 ────────────────
// If display shows blank squares, change 0x27 to 0x3F
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ── Other Objects ─────────────────────────────────────────────
RTC_DS3231 rtc;
HX711 scale;

// ── Variables ─────────────────────────────────────────────────
bool pillTaken = false;
float currentWeight = 0;
float baselineWeight = 0;
int h = 0;
int m = 0;
String p = "Morning";
bool baselineSet = false;
String systemStatus = "Waiting...";

void setup() {
  Serial.begin(9600);

  // LCD init
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Smart Pill Box");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  delay(2000);
  lcd.clear();

  // WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connected!");
  delay(1000);

  // Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  Firebase.signUp(&config, &auth, "", "");
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  lcd.setCursor(0, 1);
  lcd.print("Firebase...");
  while (!Firebase.ready()) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nFirebase ready!");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Firebase Ready!");
  delay(1000);
  lcd.clear();

  // RTC
  if (!rtc.begin()) {
    Serial.println("Couldn't find RTC");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("RTC NOT FOUND!");
    while (1);
  }

  // HX711
  scale.begin(DT_PIN, SCK_PIN);
  scale.set_offset(MY_OFFSET);
  scale.set_scale(MY_SCALE);

  // Buzzer (low-level trigger module: HIGH = off)
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, HIGH);
}

void loop() {
  DateTime now = rtc.now();

  // Read schedule from Firebase
  if (Firebase.RTDB.getString(&fbdo, "/test/period")) {
    p = fbdo.stringData();
  }
  if (Firebase.RTDB.getInt(&fbdo, "/test/" + p + "/h")) {
    h = fbdo.intData();
  }
  if (Firebase.RTDB.getInt(&fbdo, "/test/" + p + "/m")) {
    m = fbdo.intData();
  }

  // Read weight
  if (scale.is_ready()) {
    currentWeight = scale.get_units(1);
  }

  // 1. Baseline capture
  if (now.hour() == h && now.minute() == m + 1 && now.second() <= 3 && !baselineSet) {
    baselineWeight = currentWeight;
    baselineSet = true;
    Serial.print("Baseline Weight Set: ");
    Serial.println(baselineWeight);
  }

  // 2. Monitoring logic
  if (now.hour() >= h && now.hour() < h + 1) {
    if (currentWeight <= 1.0) {
      systemStatus = "BOX MISSING";
    }
    else if (baselineSet && currentWeight < (baselineWeight - 0.3)) {
      pillTaken = true;
      systemStatus = "PILLS TAKEN";
    }
    else if (currentWeight > (baselineWeight - 0.3) && currentWeight > 1.0) {
      pillTaken = false;
      systemStatus = "Waiting";
    }
    else if (pillTaken && currentWeight > 1.0 && currentWeight < (baselineWeight - 0.3)) {
      systemStatus = "PILLS TAKEN";
    }
  }

  // 3. Alarm logic
  if (!pillTaken) {
    if (now.hour() == h && now.minute() == m + 2 && now.second() <= 3) triggerAlarm();
    if (now.hour() == 20 && now.minute() == 3 && now.second() < 2) triggerAlarm();
    if (now.hour() == 20 && now.minute() == 4 && now.second() < 2) triggerAlarm();
  }

  // 4. Reset + Firebase log
  if (now.hour() == h && now.minute() == m + 3 && now.second() <= 3) {
    pillTaken = false;
    baselineSet = false;
    baselineWeight = 0;
    String st = systemStatus;
    if (systemStatus == "Waiting") {
      st = "PILL NOT TAKEN";
    }
    String tmp = getDateTime(now) + " | " + p + " | " + st;
    Firebase.RTDB.pushString(&fbdo, "/test/log", tmp.c_str());
  }

  // 5. Push current status to Firebase
  Firebase.RTDB.setString(&fbdo, "/test/currentStatus", systemStatus);
  Firebase.RTDB.setString(&fbdo, "/test/currentWeight", String(currentWeight));
  Firebase.RTDB.setString(&fbdo, "/test/baseLine", String(baselineWeight));
  Serial.println(currentWeight);

  // 6. Update LCD
  updateLCD(now);
  delay(1000);
}

void updateLCD(DateTime t) {
  // Line 1: Time (HH:MM:SS) + Period (Morning/Evening etc.)
  // 16 chars max: "08:30:45 Morning" = 16 chars exactly
  lcd.setCursor(0, 0);
  char timeBuf[17];

  // Trim period to fit: Morning=7, Evening=7, Noon=4
  String period = p;
  if (period.length() > 7) period = period.substring(0, 7); // safety trim
  sprintf(timeBuf, "%02d:%02d:%02d %s",
          t.hour(), t.minute(), t.second(), period.c_str());

  // Pad to 16 chars to clear any leftover characters
  String line1 = String(timeBuf);
  while (line1.length() < 16) line1 += " ";
  lcd.print(line1.substring(0, 16));

  // Line 2: Status — max 16 chars
  // "St:Waiting" or "St:PILLS TAKEN" → trimmed to 16
  lcd.setCursor(0, 1);
  String statusLine = "St:" + systemStatus;
  while (statusLine.length() < 16) statusLine += " ";
  lcd.print(statusLine.substring(0, 16));
}

void triggerAlarm() {
  digitalWrite(BUZZER_PIN, LOW);
  delay(3000);
  digitalWrite(BUZZER_PIN, HIGH);
}

String getDateTime(DateTime now) {
  char buffer[25];
  sprintf(buffer, "%02d:%02d:%02d | %02d-%02d-%04d ",
          now.hour(), now.minute(), now.second(),
          now.day(), now.month(), now.year());
  return String(buffer);
}
