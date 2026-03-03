#ifndef CONFIG_H
#define CONFIG_H

// Wi-Fi 설정
const char* ssid = "MIHO-2.4G";
const char* password = "20140312";

// OpenWeatherMap API Key
const char* weather_api_key = "1aef8f525b5be0bc4ab1ba0c3d558701";

// 핀 및 장치 설정
#define MAX_DEVICES 4
#define DATA_PIN  D7
#define CLK_PIN   D4
#define CS_PIN    D8

#endif
