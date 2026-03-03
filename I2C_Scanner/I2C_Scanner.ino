/*
 * ESP8266 I2C 스캐너
 * 여러 SDA/SCL 핀 조합을 시도하여 OLED 등 I2C 장치 위치 찾기
 * 시리얼 모니터: 115200 baud
 */

#include <Wire.h>

// NodeMCU v2 핀 조합 (SDA, SCL)
struct PinPair {
  int sda;
  int scl;
  const char* name;
};

const PinPair pinPairs[] = {
  {D1, D2, "D1(SDA) D2(SCL) - GPIO5,4"},
  {D2, D1, "D2(SDA) D1(SCL) - GPIO4,5"},
  {D5, D6, "D5(SDA) D6(SCL) - GPIO14,12"},
  {D6, D5, "D6(SDA) D5(SCL) - GPIO12,14"},
  {D3, D4, "D3(SDA) D4(SCL) - GPIO0,2"},
  {D4, D3, "D4(SDA) D3(SCL) - GPIO2,0"},
  {D7, D8, "D7(SDA) D8(SCL) - GPIO13,15"},
  {D8, D7, "D8(SDA) D7(SCL) - GPIO15,13"},
};

#define NUM_PAIRS (sizeof(pinPairs) / sizeof(pinPairs[0]))

void scanI2C(int sda, int scl) {
  Wire.begin(sda, scl);
  byte found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    byte error = Wire.endTransmission();
    if (error == 0) {
      if (found == 0) Serial.print("  발견: ");
      Serial.print("0x");
      if (addr < 16) Serial.print("0");
      Serial.print(addr, HEX);
      Serial.print(" ");
      found++;
    }
  }
  if (found > 0) Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=== ESP8266 I2C 스캐너 ===\n");
}

void loop() {
  for (size_t i = 0; i < NUM_PAIRS; i++) {
    Serial.print("시도 ");
    Serial.print(i + 1);
    Serial.print("/");
    Serial.print(NUM_PAIRS);
    Serial.print(": ");
    Serial.println(pinPairs[i].name);
    
    scanI2C(pinPairs[i].sda, pinPairs[i].scl);
  }
  
  Serial.println("\n--- 5초 후 재스캔 ---\n");
  delay(5000);
}
