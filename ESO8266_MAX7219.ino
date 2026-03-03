/*
 * ESP8266 NodeMCU v2 + MAX7219 4x2 (8 modules)
 * Pin: DIN=D7, CLK=D4, CS=D8
 * OLED: D5(SDA), D6(SCL)
 *
 * 4가지 모드 루프:
 * 1. 전체 켜기
 * 2. 한칸씩 켜기
 * 3. 전체 반짝반짝
 * 4. 한칸씩 반짝반짝
 */

#include <MD_MAX72xx.h>
#include <Wire.h>
#include "SSD1306Wire.h"

#define HARDWARE_TYPE MD_MAX72XX::ICSTATION_HW  // FC16_HW 또는 GENERIC_HW 시도
#define MAX_DEVICES 8
#define CLK_PIN   D4
#define DATA_PIN  D7
#define CS_PIN    D8

#define OLED_SDA  D5
#define OLED_SCL  D6

MD_MAX72XX mx(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
SSD1306Wire oled(0x3c, OLED_SDA, OLED_SCL);

#define MODE_ALL_ON      0
#define MODE_ONE_BY_ONE  1
#define MODE_ALL_BLINK   2
#define MODE_ONE_BLINK   3
#define MODE_COUNT       4

uint8_t currentMode = 0;
uint32_t modeStartTime = 0;
uint16_t colCount, totalPixels;

void setup() {
  // 리셋 후 안정화 대기 (업로드 직후 전원/GPIO 안정화)
  delay(800);

  // MAX7219 초기화
  mx.begin();
  mx.control(MD_MAX72XX::SCANLIMIT, 7);              // 8행 모두 스캔
  mx.control(MD_MAX72XX::INTENSITY, 15);            // 최대 밝기 (0~15)
  mx.control(MD_MAX72XX::TEST, MD_MAX72XX::OFF);
  mx.control(MD_MAX72XX::SHUTDOWN, MD_MAX72XX::OFF);
  mx.clear();
  mx.update();

  // 하드웨어 밝기 확인: TEST 모드 1초 (밝으면 OK, 희미하면 전원/배선 점검)
  mx.control(MD_MAX72XX::TEST, MD_MAX72XX::ON);
  delay(1000);
  mx.control(MD_MAX72XX::TEST, MD_MAX72XX::OFF);
  mx.clear();

  colCount = mx.getColumnCount();
  totalPixels = colCount * 8;

  // OLED
  oled.init();
  oled.clear();
  oled.setFont(ArialMT_Plain_16);
  oled.setTextAlignment(TEXT_ALIGN_CENTER);
  oled.drawString(64, 24, "MAX7219 + ESP8266");
  oled.display();
}

void modeAllOn() {
  for (uint8_t r = 0; r < 8; r++) {
    mx.setRow(0, MAX_DEVICES - 1, r, 0xFF);
  }
  mx.update();
}

void modeOneByOne() {
  static uint16_t idx = 0;
  mx.clear();
  for (uint16_t i = 0; i <= idx; i++) {
    uint8_t r = i / colCount;
    uint16_t c = i % colCount;
    if (r < 8) mx.setPoint(r, c, true);
  }
  mx.update();
  idx++;
  if (idx >= totalPixels) idx = 0;
}

void modeAllBlink() {
  static bool on = true;
  if (on) {
    for (uint8_t r = 0; r < 8; r++) {
      mx.setRow(0, MAX_DEVICES - 1, r, 0xFF);
    }
  } else {
    mx.clear();
  }
  mx.update();
  on = !on;
}

void modeOneBlink() {
  static uint16_t idx = 0;
  static bool on = true;
  mx.clear();
  if (on) {
    uint8_t r = idx / colCount;
    uint16_t c = idx % colCount;
    if (r < 8) mx.setPoint(r, c, true);
  }
  mx.update();
  if (on) {
    on = false;
  } else {
    on = true;
    idx++;
    if (idx >= totalPixels) idx = 0;
  }
}

void loop() {
  uint32_t now = millis();
  uint32_t elapsed = now - modeStartTime;

  switch (currentMode) {
    case MODE_ALL_ON:
      modeAllOn();
      if (elapsed > 2000) break;
      delay(100);
      return;

    case MODE_ONE_BY_ONE:
      modeOneByOne();
      if (elapsed > 8000) break;
      delay(30);
      return;

    case MODE_ALL_BLINK:
      modeAllBlink();
      if (elapsed > 3000) break;
      delay(200);
      return;

    case MODE_ONE_BLINK:
      modeOneBlink();
      if (elapsed > 10000) break;
      delay(50);
      return;
  }

  currentMode = (currentMode + 1) % MODE_COUNT;
  modeStartTime = millis();
  mx.clear();
}
