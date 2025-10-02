#include <DHT.h>

#define DHTPIN 2
#define DHTTYPE DHT11
#define LDR_PIN A1
#define POT_PIN A0
#define LED_PIN 4
#define RED_PIN 9
#define GREEN_PIN 10
#define BLUE_PIN 11

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  dht.begin();
  pinMode(LED_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
}

void loop() {
  // Đọc cảm biến
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  int lightValue = analogRead(LDR_PIN);
  int potValue = analogRead(POT_PIN);

  // Gửi JSON sang ESP
  Serial.print("{\"temp\":");
  Serial.print(t);
  Serial.print(",\"humi\":");
  Serial.print(h);
  Serial.print(",\"light\":");
  Serial.print(lightValue);
  Serial.print(",\"pot\":");
  Serial.print(potValue);
  Serial.println("}");

  delay(500); // gửi dữ liệu mỗi 0.5s

  // Nhận lệnh từ ESP
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "LED_ON") digitalWrite(LED_PIN, HIGH);
    else if (cmd == "LED_OFF") digitalWrite(LED_PIN, LOW);
    else if (cmd.startsWith("RGB:")) {
      int r, g, b;
      sscanf(cmd.c_str(), "RGB:%d,%d,%d", &r, &g, &b);
      analogWrite(RED_PIN, r);
      analogWrite(GREEN_PIN, g);
      analogWrite(BLUE_PIN, b);
    }
  }
}
