#include <MD_MAX72xx.h>
#include <Wire.h>
#include "SSD1306Wire.h"

// 핀 및 장치 설정
#define MAX_DEVICES 4
#define CLK_PIN   D4
#define DATA_PIN  D7
#define CS_PIN    D8

MD_MAX72XX mx(MD_MAX72XX::FC16_HW, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
SSD1306Wire oled(0x3c, D5, D6);

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // OLED 초기화
  oled.init();
  oled.flipScreenVertically();
  oled.clear();
  oled.setFont(ArialMT_Plain_10);
  oled.drawString(0, 0, "4-Panel USB Test");
  oled.display();

  // 매트릭스 초기화 (최소 전력 모드)
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 0); // 가장 어둡게 하여 전력 소모 최소화
  mx.clear();
  mx.update();

  Serial.println("Ready to test 4 panels on USB power.");
}

void loop() {
  // 전체가 동시에 켜지지 않게 '점 하나'만 이동시켜 봅니다.
  for (int dev = 0; dev < MAX_DEVICES; dev++) {
    for (int r = 0; r < 8; r++) {
      for (int c = 0; c < 8; c++) {
        mx.clear();
        mx.setPoint(r, (dev * 8) + c, true);
        
        // OLED에 현재 위치 표시
        oled.clear();
        oled.drawString(0, 0, "Device: " + String(dev));
        oled.drawString(0, 15, "Pixel: (" + String(r) + "," + String(c) + ")");
        oled.display();

        delay(30); 
        yield(); // 시스템 안정화 (리셋 방지)
      }
    }
  }
}
