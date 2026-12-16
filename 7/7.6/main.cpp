#include <Arduino.h>
#include <DHT.h>

#define DHT_PIN 4
#define DHT_TYPE DHT11

DHT dht(DHT_PIN, DHT_TYPE);

const byte LED = 13;
const byte RED_LED = 8;
const byte BUTTON = 2;

unsigned long sensorInterval = 2000;
unsigned long lastSensorRead = 0;
unsigned long lastBlink = 0;
unsigned long lastAlarmBlink = 0;

byte failedReads = 0;
bool alarmState = false;
bool ledState = false;

void updateButton() {
  static bool last = HIGH;
  static unsigned long changedAt = 0;

  bool current = digitalRead(BUTTON);

  if (current != last && millis() - changedAt >= 30) {
    changedAt = millis();
    last = current;

    if (current == LOW) {
      Serial.println("Button event");
    }
  }
}

void updateHeartbeat() {
  if (millis() - lastBlink >= 100) {
    lastBlink = millis();
    ledState = !ledState;
    digitalWrite(LED, ledState);
  }
}

void updateAlarm() {
  if (!alarmState) {
    digitalWrite(RED_LED, LOW);
    return;
  }

  if (millis() - lastAlarmBlink >= 100) {
    lastAlarmBlink = millis();
    digitalWrite(RED_LED, !digitalRead(RED_LED));
  }
}

void readSensor() {
  unsigned long started = micros();

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  unsigned long duration = micros() - started;

  Serial.print("DHT read duration, us: ");
  Serial.println(duration);

  if (isnan(temperature) || isnan(humidity)) {
    failedReads++;

    Serial.println("DHT read failed");

    if (failedReads >= 3) {
      alarmState = true;
      sensorInterval = 5000;
    }
    return;
  }

  failedReads = 0;
  alarmState = false;
  sensorInterval = 2000;

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.print(" C, humidity: ");
  Serial.print(humidity);
  Serial.println(" %");
}

void setup() {
  Serial.begin(115200);

  pinMode(LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUTTON, INPUT_PULLUP);

  dht.begin();
}

void loop() {
  updateButton();
  updateHeartbeat();
  updateAlarm();

  unsigned long now = millis();

  if (now - lastSensorRead >= sensorInterval) {
    lastSensorRead = now;
    readSensor();
  }
}