# ESP8266 Smart Dashboard v1.0

## 기능 요약
- **MAX7219 (4x1):** "HELLO VIBE", 날씨, 기온, 습도, 풍속, 시간, IP, 메모리 등 8개 정보를 우->좌 방향으로 스크롤하여 출력.
- **OLED (SSD1306):** 실시간 대시보드 (날씨 요약, RSSI, 기온/습도, IP, 날짜/시간 상시 표시).
- **자동 동기화:** OpenWeatherMap API(날씨) 및 NTP(시간) 자동 업데이트.

![Smart Dashboard v1.0](screenshots/main_view.jpg)

## 하드웨어 연결 (v1.0 기준)
- **보드:** ESP8266 NodeMCU v2
- **전원:** USB 포트 (4개 패널 기준 안정적 구동)

| MAX7219 핀 | ESP8266 핀 | 비고 |
| :--- | :--- | :--- |
| **VCC** | **Vin (5V)** | USB 5V 직접 공급 |
| **GND** | **GND** | 공통 접지 |
| **DIN** | **D7** | 데이터 입력 |
| **CS** | **D8** | 장치 선택 |
| **CLK** | **D4** | 클럭 신호 |

- **OLED (내장):** SDA(D5), SCL(D6) 사용.

## 소프트웨어 설정
- **기본 타입:** MD_MAX72XX::FC16_HW
- **방향:** OLED 및 LED 매트릭스 모두 180도 회전 설정 완료.
- **라이브러리:** MD_Parola, MD_MAX72XX, SSD1306, ArduinoJson 등.

---
*Created on 2026-03-03*
