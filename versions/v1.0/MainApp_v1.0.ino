#include <MD_MAX72xx.h>
#include <MD_Parola.h>
#include <SPI.h>
#include <Wire.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "SSD1306Wire.h"

// 하드웨어 설정
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define DATA_PIN  D7
#define CLK_PIN   D4
#define CS_PIN    D8

// Wi-Fi 및 API 설정
const char* ssid = "MIHO-2.4G";
const char* password = "20140312";
const char* weather_api_key = "1aef8f525b5be0bc4ab1ba0c3d558701";

// 객체 생성
MD_Parola P = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
SSD1306Wire oled(0x3c, D5, D6);

// 전역 상태 변수
float temp = 0.0, humidity = 0.0, windSpeed = 0.0;
String weatherMain = "Wait..";
char dispBuffer[50] = "BOOTING...";

// 모든 슬라이드를 우 -> 좌 (PA_SCROLL_LEFT)로 통일
struct Slide {
  String type;
};

Slide slides[] = {
  {"HELLO"}, {"WEATHER"}, {"TEMP"}, {"HUMID"}, {"WIND"}, {"TIME"}, {"IP"}, {"MEM"}
};
int slideIdx = 0;

void setup() {
  Serial.begin(115200);
  
  // 1. OLED 초기화 (180도 회전을 위해 다시 활성화)
  oled.init();
  oled.flipScreenVertically(); 
  WiFi.begin(ssid, password);
  
  // 2. LED 매트릭스 초기화
  P.begin();
  // 이전에 적용했던 FLIP_UD, FLIP_LR을 제거하여 180도 회전 효과를 줍니다.
  // 만약 글자가 다시 뒤집힌다면 이 부분을 다시 조정해야 합니다.
  P.setZone(0, 0, MAX_DEVICES - 1);
  // P.setZoneEffect(0, true, PA_FLIP_UD); // 제거하여 180도 회전
  // P.setZoneEffect(0, true, PA_FLIP_LR); // 제거하여 180도 회전
  
  P.setIntensity(1);
  P.displayClear();
  
  // 초기 텍스트: 우 -> 좌 스크롤
  P.displayText(dispBuffer, PA_CENTER, 60, 2000, PA_SCROLL_LEFT, PA_SCROLL_LEFT);

  configTime(9 * 3600, 0, "pool.ntp.org", "time.nist.gov");
}

void loop() {
  // 매트릭스 애니메이션 (항상 우 -> 좌)
  if (P.displayAnimate()) {
    slideIdx = (slideIdx + 1) % (sizeof(slides) / sizeof(Slide));
    String targetText = "";
    
    if (slides[slideIdx].type == "HELLO") targetText = "HELLO VIBE!";
    else if (slides[slideIdx].type == "WEATHER") targetText = weatherMain;
    else if (slides[slideIdx].type == "TEMP") targetText = "TEMP: " + String(temp, 1) + "C";
    else if (slides[slideIdx].type == "HUMID") targetText = "HUM: " + String((int)humidity) + "%";
    else if (slides[slideIdx].type == "WIND") targetText = "WIND: " + String(windSpeed, 1) + "m/s";
    else if (slides[slideIdx].type == "TIME") {
      time_t now = time(nullptr);
      struct tm* timeinfo = localtime(&now);
      char tStr[10];
      strftime(tStr, sizeof(tStr), "%H:%M", timeinfo);
      targetText = String(tStr);
    }
    else if (slides[slideIdx].type == "IP") targetText = WiFi.localIP().toString();
    else if (slides[slideIdx].type == "MEM") targetText = "MEM: " + String(ESP.getFreeHeap()/1024) + "K";

    strncpy(dispBuffer, targetText.c_str(), sizeof(dispBuffer)-1);
    
    // 무조건 PA_SCROLL_LEFT를 사용하여 우 -> 좌 흐름 유지
    P.setTextEffect(PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    P.displayReset();
  }

  // 데이터 업데이트 (5분마다)
  static uint32_t lastWeather = 0;
  if (WiFi.status() == WL_CONNECTED && (millis() - lastWeather > 300000 || lastWeather == 0)) {
    lastWeather = millis();
    WiFiClient client;
    HTTPClient http;
    String url = "http://api.openweathermap.org/data/2.5/weather?q=Seoul&appid=" + String(weather_api_key) + "&units=metric";
    if (http.begin(client, url)) {
      if (http.GET() == 200) {
        DynamicJsonDocument doc(1024);
        deserializeJson(doc, http.getString());
        temp = doc["main"]["temp"];
        humidity = doc["main"]["humidity"];
        windSpeed = doc["wind"]["speed"];
        weatherMain = doc["weather"][0]["main"].as<String>();
        weatherMain.toUpperCase();
      }
      http.end();
    }
  }

  // OLED 상시 표시
  static uint32_t lastOled = 0;
  if (millis() - lastOled > 500) {
    lastOled = millis();
    oled.clear();
    oled.setFont(ArialMT_Plain_10);
    oled.drawString(0, 0, "STATUS: " + weatherMain);
    oled.drawString(85, 0, String(WiFi.RSSI()) + "dB");
    oled.drawLine(0, 12, 128, 12);
    oled.drawString(0, 15, "SEOUL TEMP: " + String(temp, 1) + "C");
    oled.drawString(0, 27, "HUMIDITY : " + String((int)humidity) + "%");
    oled.drawString(0, 39, "IP: " + WiFi.localIP().toString());
    
    time_t now = time(nullptr);
    struct tm* t = localtime(&now);
    char buf[30];
    strftime(buf, sizeof(buf), "%Y.%m.%d  %H:%M:%S", t);
    oled.drawString(0, 52, String(buf));
    oled.display();
  }
}
