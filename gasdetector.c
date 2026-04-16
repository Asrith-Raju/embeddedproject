#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <SoftwareSerial.h>

// LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// DHT
#define DHTPIN 3
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ESP
SoftwareSerial esp(10, 11);

// 🔑 PUT YOUR API KEY HERE
String apiKey = "L6IG8YKOVHYHLIUS";

// Pins
#define MQ2 A0
#define FLAME 2
#define BUZZER 8
#define LED 9

// 🔥 Gas threshold (UPDATED)
#define GAS_THRESHOLD 500

unsigned long lastSend = 0;

void setup() {
  Serial.begin(9600);
  esp.begin(115200);

  lcd.begin(16, 2);
  lcd.backlight();

  dht.begin();

  pinMode(FLAME, INPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(LED, OUTPUT);

  lcd.setCursor(0, 0);
  lcd.print("System Ready");
  delay(2000);
  lcd.clear();

  // WiFi connect
  sendCommand("AT", 2000);
  sendCommand("AT+CWMODE=1", 2000);
  sendCommand("AT+CWJAP=\"iPhone\",\"12345678\"", 15000);
}

void loop() {

  int gas = 0;
  for (int i = 0; i < 5; i++) {
    gas += analogRead(MQ2);
    delay(10);
  }
  gas = gas / 5;

  int flame = digitalRead(FLAME);
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  lcd.clear();

  if (gas > GAS_THRESHOLD) {
    lcd.setCursor(0, 0);
    lcd.print("GAS DETECTED!");
    digitalWrite(BUZZER, HIGH);
    digitalWrite(LED, HIGH);
  }
  else if (flame == 0) {
    lcd.setCursor(0, 0);
    lcd.print("FIRE ALERT!");
    digitalWrite(BUZZER, HIGH);
    digitalWrite(LED, HIGH);
  }
  else {
    digitalWrite(BUZZER, LOW);
    digitalWrite(LED, LOW);

    lcd.setCursor(0, 0);
    lcd.print("Gas:");
    lcd.print(gas);

    lcd.setCursor(0, 1);
    lcd.print("T:");
    lcd.print(temp);
    lcd.print(" H:");
    lcd.print(hum);
  }

  if (millis() - lastSend > 15000) {
    sendData(gas, temp, hum);
    lastSend = millis();
  }

  delay(1000);
}

void sendData(int gas, float temp, float hum) {
  String data = "GET /update?api_key=" + apiKey +
                "&field1=" + String(gas) +
                "&field2=" + String(temp) +
                "&field3=" + String(hum);

  sendCommand("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80", 3000);

  String cmd = "AT+CIPSEND=" + String(data.length() + 4);
  sendCommand(cmd, 2000);

  esp.println(data);
}

void sendCommand(String cmd, int t) {
  esp.println(cmd);
  long int time = millis();

  while ((time + t) > millis()) {
    while (esp.available()) {
      Serial.write(esp.read());
    }
  }
}