# ESP8266 Smart Dashboard

ESP8266 NodeMCU v2 기반의 IoT 스마트 대시보드.
MAX7219 LED 매트릭스에 날씨·시간·시스템 정보를 스크롤 표시하고,
SSD1306 OLED에 실시간 대시보드를 상시 출력한다.

![Smart Dashboard v1.0](screenshots/main_view.jpg)

---

## 목차

1. [프로젝트 구조](#프로젝트-구조)
2. [하드웨어](#하드웨어)
3. [소프트웨어 아키텍처](#소프트웨어-아키텍처)
4. [라이브러리 의존성](#라이브러리-의존성)
5. [설정 (config.h)](#설정-configh)
6. [빌드 및 업로드](#빌드-및-업로드)
7. [동작 설명](#동작-설명)
8. [버전 이력](#버전-이력)
9. [보안 주의사항](#보안-주의사항)
10. [트러블슈팅](#트러블슈팅)

---

## 프로젝트 구조

```
ESO8266_MAX7219_HELLO/
├── ESO8266_MAX7219.ino       # 테스트/데모 스케치 (4가지 애니메이션 모드)
├── MainApp/
│   ├── MainApp.ino           # 메인 앱 (WiFi + 날씨 API + NTP + 슬라이드)
│   └── config.h              # 민감 정보 분리 (WiFi, API키, 핀 정의)
├── versions/
│   └── v1.0/
│       └── MainApp_v1.0.ino  # v1.0 스냅샷 (크레덴셜 인라인, 레퍼런스용)
├── screenshots/
│   └── main_view.jpg
├── README_v1.0.md            # v1.0 릴리스 노트
└── .gitignore
```

---

## 하드웨어

### 보드

| 항목 | 사양 |
|---|---|
| MCU | ESP8266 (NodeMCU v2) |
| Flash | 4 MB |
| 동작 전압 | 3.3 V (GPIO), 5 V (Vin) |
| 통신 | WiFi 802.11 b/g/n (2.4 GHz) |

### 핀 연결

**MAX7219 LED 매트릭스 (FC16_HW, 4모듈 기준)**

| MAX7219 핀 | ESP8266 핀 | GPIO | 비고 |
|---|---|---|---|
| VCC | Vin | — | USB 5V 직접 공급 |
| GND | GND | — | 공통 접지 |
| DIN | D7 | GPIO13 | MOSI (SPI 데이터) |
| CS | D8 | GPIO15 | SS (칩 선택) |
| CLK | D4 | GPIO2 | SPI 클럭 |

> **주의:** D8(CS)은 부트 시 LOW여야 한다. 풀다운 저항이 내장되어 있어 일반적으로 문제없으나,
> 부트 루프가 발생하면 CS 라인을 점검할 것.

**SSD1306 OLED (128×64, I2C)**

| OLED 핀 | ESP8266 핀 | GPIO |
|---|---|---|
| VCC | 3.3V | — |
| GND | GND | — |
| SDA | D5 | GPIO14 |
| SCL | D6 | GPIO12 |

> I2C 주소: `0x3C` (대부분의 SSD1306 모듈 기본값)

### 전원 설계

- **4모듈 구성:** USB 전원(500 mA)으로 안정 구동 가능
- **8모듈 구성 (테스트 스케치):** 전류 소비 증가 — 외부 5V 어댑터(1A 이상) 권장
- 밝기가 낮거나 깜빡임이 발생하면 전원 용량 부족이 원인일 가능성이 높음

---

## 소프트웨어 아키텍처

### 1. 테스트 스케치 (`ESO8266_MAX7219.ino`)

MD_MAX72xx 라이브러리를 직접 제어하는 하드웨어 검증용 스케치.
WiFi 없이 동작하며, 4가지 애니메이션 모드를 순환한다.

```
setup()
 ├─ delay(800)          // 전원 안정화
 ├─ MAX7219 초기화
 │   ├─ SCANLIMIT = 7  // 8행 전체 스캔
 │   ├─ INTENSITY = 15 // 최대 밝기
 │   └─ TEST 모드 1초  // 하드웨어 점등 확인
 └─ OLED 초기화 + "MAX7219 + ESP8266" 출력

loop()
 └─ 모드 순환 (modeStartTime 기준 타임아웃으로 자동 전환)
     ├─ MODE_ALL_ON     (2초)  : 전체 LED 점등
     ├─ MODE_ONE_BY_ONE (8초)  : 좌상단부터 1픽셀씩 순차 점등
     ├─ MODE_ALL_BLINK  (3초)  : 전체 200ms 주기 깜빡임
     └─ MODE_ONE_BLINK  (10초) : 1픽셀씩 이동하며 깜빡임
```

**모드 타이밍 요약**

| 모드 | 지속 시간 | 업데이트 주기 |
|---|---|---|
| ALL_ON | 2 s | 100 ms |
| ONE_BY_ONE | 8 s | 30 ms |
| ALL_BLINK | 3 s | 200 ms |
| ONE_BLINK | 10 s | 50 ms |

> 8모듈 기준 `colCount = 64`, `totalPixels = 512`

---

### 2. 메인 앱 (`MainApp/MainApp.ino`)

MD_Parola 라이브러리 기반의 슬라이드 스크롤 대시보드.
WiFi, OpenWeatherMap API, NTP 시간 동기화를 활용한다.

#### 전체 흐름

```
setup()
 ├─ Serial 115200 baud
 ├─ OLED 초기화 + flipScreenVertically() (180° 회전)
 ├─ WiFi.begin(ssid, password)
 ├─ MD_Parola 초기화
 │   ├─ setZone(0, 0, MAX_DEVICES-1)
 │   ├─ setIntensity(1)
 │   └─ displayText("BOOTING...", PA_SCROLL_LEFT)
 └─ configTime(UTC+9, 0, "pool.ntp.org", "time.nist.gov")

loop()
 ├─ [항상] P.displayAnimate() → 슬라이드 완료 시 다음 슬라이드 준비
 ├─ [5분마다] 날씨 API 호출 (WiFi 연결 상태일 때만)
 └─ [500ms마다] OLED 화면 갱신
```

#### 슬라이드 목록 (8개, 순환)

| 인덱스 | 타입 | 표시 예시 |
|---|---|---|
| 0 | HELLO | `HELLO VIBE!` |
| 1 | WEATHER | `CLOUDS` |
| 2 | TEMP | `TEMP: 12.3C` |
| 3 | HUMID | `HUM: 65%` |
| 4 | WIND | `WIND: 3.2m/s` |
| 5 | TIME | `14:30` |
| 6 | IP | `192.168.1.42` |
| 7 | MEM | `MEM: 36K` |

> 모든 슬라이드는 `PA_SCROLL_LEFT` (우→좌) 방향 고정.
> 속도 파라미터: `displayText(..., speed=60, pause=2000ms, ...)`

#### OLED 레이아웃 (128×64)

```
┌─────────────────────────────┐
│ STATUS: CLOUDS       -55dB  │  ← 날씨 상태 + WiFi RSSI
├─────────────────────────────┤  ← 구분선 (y=12)
│ SEOUL TEMP: 12.3C           │  ← 온도 (y=15)
│ HUMIDITY : 65%              │  ← 습도 (y=27)
│ IP: 192.168.1.42            │  ← IP 주소 (y=39)
│ 2026.03.03  14:30:25        │  ← 날짜/시각 (y=52)
└─────────────────────────────┘
```

갱신 주기: 500 ms

#### 날씨 API 호출

- **엔드포인트:** `http://api.openweathermap.org/data/2.5/weather`
- **파라미터:** `q=Seoul`, `units=metric`, `appid=<key>`
- **갱신 주기:** 300,000 ms (5분)
- **파싱 필드:**

| JSON 경로 | 변수 | 타입 |
|---|---|---|
| `main.temp` | `temp` | `float` |
| `main.humidity` | `humidity` | `float` |
| `wind.speed` | `windSpeed` | `float` |
| `weather[0].main` | `weatherMain` | `String` (대문자 변환) |

- `DynamicJsonDocument` 크기: 1024 bytes

#### NTP 시간 동기화

```cpp
configTime(9 * 3600, 0, "pool.ntp.org", "time.nist.gov");
// UTC+9 (KST), DST 없음
```

부팅 직후 WiFi 연결이 완료되면 자동 동기화. 동기화 전에는 `time()` 반환값이 0에 가까움.

---

## 라이브러리 의존성

Arduino IDE 라이브러리 매니저 또는 수동 설치.

| 라이브러리 | 용도 | 설치 경로 |
|---|---|---|
| `MD_MAX72XX` | MAX7219 하드웨어 제어 | Arduino Library Manager |
| `MD_Parola` | 텍스트 애니메이션 / 스크롤 | Arduino Library Manager |
| `ESP8266WiFi` | WiFi 연결 | ESP8266 Arduino Core 내장 |
| `ESP8266HTTPClient` | HTTP GET 요청 | ESP8266 Arduino Core 내장 |
| `ArduinoJson` | JSON 파싱 (v6) | Arduino Library Manager |
| `SSD1306Wire` | OLED 드라이버 (I2C) | `ThingPulse/esp8266-oled-ssd1306` |
| `Wire` | I2C 통신 | Arduino Core 내장 |
| `SPI` | SPI 통신 | Arduino Core 내장 |
| `time.h` | POSIX 시간 함수 | C 표준 라이브러리 내장 |

### 보드 패키지

Arduino IDE → 보드 매니저 URL 추가:
```
http://arduino.esp8266.com/stable/package_esp8266com_index.json
```
설치: `esp8266 by ESP8266 Community` (3.x 권장)

---

## 설정 (config.h)

`MainApp/config.h`에 민감 정보 및 핀 설정이 집중되어 있다.

```cpp
// Wi-Fi 설정
const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

// OpenWeatherMap API Key
// https://home.openweathermap.org/api_keys 에서 발급
const char* weather_api_key = "YOUR_API_KEY";

// 핀 및 장치 설정
#define MAX_DEVICES 4   // 연결된 MAX7219 모듈 수
#define DATA_PIN  D7    // GPIO13 (MOSI)
#define CS_PIN    D8    // GPIO15
#define CLK_PIN   D4    // GPIO2
```

> **`config.h`는 절대 공개 저장소에 커밋하지 말 것.**
> `.gitignore`에 `MainApp/config.h`를 추가하거나,
> `config.h.example` 파일을 템플릿으로 제공할 것.

---

## 빌드 및 업로드

### Arduino IDE 설정

| 항목 | 값 |
|---|---|
| 보드 | NodeMCU 1.0 (ESP-12E Module) |
| CPU 주파수 | 80 MHz |
| Flash 크기 | 4MB (FS:2MB OTA:~1019KB) |
| Upload Speed | 115200 |
| 포트 | /dev/cu.usbserial-\* (macOS) |

### 업로드 순서

1. `MainApp/config.h` 내 WiFi SSID, 비밀번호, API 키 입력
2. `MAX_DEVICES`를 실제 연결된 모듈 수에 맞게 수정
3. 하드웨어 타입 확인: `#define HARDWARE_TYPE MD_MAX72XX::FC16_HW`
   (모듈에 따라 `ICSTATION_HW` 또는 `GENERIC_HW`로 변경 필요)
4. Arduino IDE에서 `MainApp/MainApp.ino` 열기
5. 보드 선택 후 업로드

### 시리얼 모니터 확인

업로드 후 시리얼 모니터(115200 baud)에서 동작 로그 확인 가능.
(현재 코드에서 시리얼 출력은 초기화만 하고 별도 로그는 없음)

---

## 동작 설명

### 부팅 시퀀스

```
1. OLED 초기화 + 180° 뒤집기
2. WiFi 연결 시작 (논블로킹)
3. LED 매트릭스 초기화 → "BOOTING..." 스크롤 시작
4. NTP 시간 동기화 시작
5. loop() 진입
6. 첫 번째 loop()에서 날씨 API 즉시 호출 (lastWeather == 0 조건)
```

### LED 매트릭스 제어 방식

MD_Parola의 논블로킹 방식을 사용한다.

```cpp
if (P.displayAnimate()) {
    // 슬라이드 완료 → 다음 슬라이드 준비
    slideIdx = (slideIdx + 1) % SLIDE_COUNT;
    // 텍스트 조립 후
    P.setTextEffect(PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    P.displayReset();
}
```

`delay()` 없이 다른 작업(날씨 갱신, OLED 업데이트)과 병행 실행된다.

### LED 방향 설정 (FC16_HW vs 물리적 배치)

패널이 뒤집혀 장착된 경우:
- `PA_FLIP_UD` / `PA_FLIP_LR` zone effect 적용으로 보정 가능
- 현재 코드에서는 두 효과 모두 **제거**되어 있음 (주석 처리)
- OLED는 `flipScreenVertically()`로 180° 회전 적용 중

---

## 버전 이력

| 버전 | 날짜 | 주요 변경사항 |
|---|---|---|
| v1.0 | 2026-03-03 | 최초 릴리스. WiFi/API 크레덴셜 코드 내 인라인 |
| current | 2026-03-03 | 보안 강화: 크레덴셜을 `config.h`로 분리 |

---

## 보안 주의사항

- `config.h`에 WiFi 비밀번호와 OpenWeatherMap API 키가 평문으로 저장됨
- 공개 저장소 사용 시 반드시 `.gitignore`에 `MainApp/config.h` 추가
- `versions/v1.0/MainApp_v1.0.ino`에는 크레덴셜이 인라인으로 남아 있음 — 공개 전 삭제 또는 난독화 필요
- OpenWeatherMap 무료 플랜 API 키는 분당 60회 호출 제한 (현 구현의 5분 주기는 안전)

---

## 트러블슈팅

### LED 매트릭스가 전혀 안 켜짐

- 전원 전압 확인 (VCC = 5V)
- 핀 연결 순서 재확인 (특히 DIN과 CLK 혼동 주의)
- 테스트 스케치(`ESO8266_MAX7219.ino`)로 먼저 하드웨어 검증
- 부팅 시 TEST 모드 1초 점등 확인: 희미하면 전원 부족

### 글자가 뒤집히거나 반전됨

- `HARDWARE_TYPE`을 `FC16_HW` → `ICSTATION_HW` → `GENERIC_HW` 순으로 변경하며 테스트
- Zone effect로 미세 조정:
  ```cpp
  P.setZoneEffect(0, true, PA_FLIP_UD);
  P.setZoneEffect(0, true, PA_FLIP_LR);
  ```

### 날씨 데이터가 "Wait.." 상태로 고정

- WiFi 연결 상태 확인 (OLED의 RSSI 값 확인)
- API 키 유효성 확인 (OpenWeatherMap 대시보드)
- HTTP (비HTTPS) 사용 중 — ESP8266 기본 설정에서 정상 동작하나, 일부 네트워크에서 차단될 수 있음

### OLED가 안 보임

- I2C 주소 확인: 일부 모듈은 `0x3D` 사용
- SDA/SCL 핀 확인 (D5=GPIO14, D6=GPIO12)
- `oled.flipScreenVertically()` 제거/추가로 방향 조정

### 부팅 루프 (Boot loop)

- D8(GPIO15)이 부팅 시 LOW여야 함 — CS 연결 라인 점검
- D4(GPIO2)는 부팅 시 HIGH여야 함 — CLK 라인 점검
- `delay(800)` (테스트 스케치)이 전원 안정화에 도움됨
