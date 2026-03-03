#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED 설정
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// 요청하신 핀 설정
#define OLED_SDA 14 // D5 (GPIO 14)
#define OLED_SCL 12 // D6 (GPIO 12)

// SSD1306 객체 생성 (I2C 주소는 보통 0x3C)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
  Serial.begin(115200);

  // I2C 핀 설정 (SDA=14, SCL=12)
  Wire.begin(OLED_SDA, OLED_SCL);

  // OLED 초기화
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }

  // 화면 지우기
  display.clearDisplay();

  // 텍스트 설정
  display.setTextSize(2);      // 글자 크기
  display.setTextColor(SSD1306_WHITE); // 흰색 글자
  display.setCursor(25, 25);   // 시작 위치 (중앙 근처)
  
  // 메시지 출력
  display.println(F("HELLO!"));

  // 변경사항 화면에 반영
  display.display();
}

void loop() {
  // 화면 유지
}
