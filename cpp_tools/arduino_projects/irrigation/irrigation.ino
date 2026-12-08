#include "arduino_secrets.h"


#include <WiFiS3.h>
#include <WiFiUdp.h>
#include <NTPClient.h>  // install via Library Manager: "NTPClient"
#include "RTC.h"
#include <Adafruit_seesaw.h>

Adafruit_seesaw ss(&Wire);

#define WL_CASE(x) \
  case x: return #x;
const char* wifiStatusName(uint8_t s) {
  switch (s) {
    WL_CASE(WL_IDLE_STATUS)
    WL_CASE(WL_NO_SSID_AVAIL)
    WL_CASE(WL_SCAN_COMPLETED)
    WL_CASE(WL_CONNECTED)
    WL_CASE(WL_CONNECT_FAILED)
    WL_CASE(WL_CONNECTION_LOST)
    WL_CASE(WL_DISCONNECTED)
    default: return "UNKNOWN";
  }
}

/*
threshold params:
  moisture level
*/
// ---- config ----
const char* SSID = SECRET_SSID;
const char* PASS = SECRET_PASS;
const long UTC_OFFSET = -5 * 3600;  // Orlando, EST (DST not handled)

const int PUMP_PIN = 7;  // relay / MOSFET gate

const int WET_THRESHOLD = 1015;
const int DRY_THRESHOLD = 1015;  // a capacitance reading from the seesaw sensor; higher = wetter (calibrate!)
const int WATER_HOUR = 16, WATER_MIN = 8; // noon sharp
const unsigned long PUMP_MS = 1000;                   // "x amount" = flow rate * time
const unsigned long COOLDOWN_MS = 2UL * 3600 * 1000;  // 2 hours in milliseconds (let water soak in before re-checking)
const unsigned long CHECK_MS = 10000;

WiFiUDP udp;
NTPClient ntp(udp, "pool.ntp.org", UTC_OFFSET);

unsigned long lastWater = 0, lastCheck = 0;
bool hasWatered = false;
int lastWaterDay = -1;
bool sensorError = false;

bool hasMoistureSensor = false;

int readMoisture() {
  long moistureSum = 0;
  int good=0;
  for (int i = 0; i < 10; i++) {
    uint16_t v = ss.touchRead(0);
    // Serial.println(v);
    if (v >= 200 && v<=2000)
    {
      moistureSum += v;
      good+=1;
    }
    delay(50);
  }

  if (!good) {
    sensorError = true;
    Serial.println("Sensor stuck - reinitializing");
    sensorInit();                 // recover instead of staying stuck
    return -1;
  }
  sensorError = false;

  return moistureSum / good;  // average to smooth noise
}

void water() {
  
  if (hasMoistureSensor)
  {
    int m;
    while((m = readMoisture()) < WET_THRESHOLD)
    {
      Serial.println(String("current m: ")+m);
      Serial.println("PUMP ON");
      digitalWrite(PUMP_PIN, HIGH);
      delay(15000);
      Serial.println("PUMP OFF");
      digitalWrite(PUMP_PIN, LOW);
      delay(2000);
    }
  }
  else
  {
    for (int i=0;i<2;i++)
    {
      Serial.println("PUMP ON");
      digitalWrite(PUMP_PIN, HIGH);
      delay(30000);
      Serial.println("PUMP OFF");
      digitalWrite(PUMP_PIN, LOW);
      delay(2000);
    }
  }
  lastWater = millis();
  hasWatered = true;
}

void sensorInit() {
  Wire.end();
  if (!ss.begin(0x36)) Serial.println("Sensor init failed");  // also software-resets the chip
  Wire.setClock(50000);
}

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 5000) {}  // wait up to 5 s for the monitor
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);  // pump off at boot

#pragma region sensor

if (hasMoistureSensor)
{
  sensorInit();
  Serial.println("Sensor found");
}

#pragma endregion

  RTC.begin();

#pragma region wifi
  WiFi.begin(SSID, PASS);
  uint8_t wifiStatus;
  unsigned long wifiStart = millis();
  while ((wifiStatus = WiFi.status()) != WL_CONNECTED) {
    if (millis() - wifiStart > 20000) {
      Serial.println(String("WiFi failed, status: ") + wifiStatusName(wifiStatus));
      break;
    }
    delay(500);
  }

  if (wifiStatus == WL_CONNECTED) {
    Serial.println("WiFi connected");
  } else {
    Serial.println(String("WiFi failed, status: ") + wifiStatusName(wifiStatus));
  }

#pragma endregion

#pragma region synctime
  // ---- new NTP sync ----
  ntp.begin();
  Serial.print("Syncing time");
  unsigned long start = millis();
  while (!ntp.forceUpdate() && millis() - start < 15000) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();

  if (ntp.isTimeSet()) {
    RTCTime t(ntp.getEpochTime());
    RTC.setTime(t);
    Serial.println("RTC synced: " + ntp.getFormattedTime());
  } else {
    Serial.println("NTP failed - RTC not set");
  }
#pragma endregion


}

void loop() {

  // Serial.println(String("initial moisture: ")+ss.touchRead(0));
  // Serial.println(String("avg moisture: ")+readMoisture());
  // readMoisture();
  // delay(2000);
  // // water();

  // return;

  if (hasMoistureSensor)
  {
      if (sensorError)
      {
        digitalWrite(LED_BUILTIN, LOW);
      }
      else
      {
        digitalWrite(LED_BUILTIN, (millis() / 500) % 2);
      }
  }

  if (millis() - lastCheck < CHECK_MS) return;
  lastCheck = millis();
  int moisture = 100000;
  if (hasMoistureSensor)
  {
    moisture = readMoisture();
    if (moisture < 0) return;
    Serial.println(String("moisture: ") + moisture);
  }

  RTCTime now;
  RTC.getTime(now);
  
  // Serial.println(String("moisture level: ") + moisture);
  // Serial.println(String("hour: ") + now.getHour());
  // Serial.println(String("minutes: ") + now.getMinutes());
  // Serial.println(String("day: ") + now.getDayOfMonth());
  // needed to give the moisture sensor to recalibrate itself otherwise we'll get 65535 error code reading
  delay(2000);

  bool cooledDown = !hasWatered || millis() - lastWater >= COOLDOWN_MS; // is true during first time the code is uploaded to the board or if it's been more than 2 hours
  Serial.println(String("cooledDown: ")+cooledDown);

  // gonna be false if we already watered today
  bool scheduled = now.getHour() == WATER_HOUR
                   && now.getMinutes() >= WATER_MIN
                   && now.getDayOfMonth() != lastWaterDay;

  bool tooDry = hasMoistureSensor && moisture < DRY_THRESHOLD;
  // we can still water the plants more than once in a day if it is dry enough
  if (cooledDown && (scheduled || tooDry)) {
    Serial.println("watering...");
    water();
    lastWaterDay = now.getDayOfMonth();  // counts as today's watering
  }
}






