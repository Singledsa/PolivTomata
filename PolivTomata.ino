#include <ESP8266WiFi.h>
#include <ArduinoOTA.h>
#include <UniversalTelegramBot.h>
#include <WiFiClientSecure.h>
#include <ESP8266WebServer.h>
#include <time.h>
#include "config.h"
#include "secrets.h"  // Секретные данные

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);
ESP8266WebServer server(80);

const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600;
const int daylightOffset_sec = 0;

struct Schedule {
  int startHour;
  int startMinute;
  int duration;
};

Schedule schedules[3] = {
  {8, 0, 1800},
  {14, 0, 2700},  
  {20, 0, 3600}
};

bool relay1State = false;
bool relay2State = false;
unsigned long relay1OffTime = 0;
unsigned long relay2OffTime = 0;
const int lightDuration = 11 * 3600;

void handleRoot() {
  String html = R"(
    <html>
    <head><title>ESP Control</title>
    <meta charset="UTF-8">
    <script>
    function updateSchedule(i) {
      var start = document.getElementById('start'+i).value;
      var dur = document.getElementById('dur'+i).value;
      fetch('/set?i='+i+'&start='+start+'&dur='+dur);
    }
    </script>
    </head>
    <body>
    <h1>Управление реле</h1>
    <p>Реле 1: )" + String(relay1State ? "ON" : "OFF") + R"(</p>
    <p>Реле 2: )" + String(relay2State ? "ON" : "OFF") + R"(</p>
    <h2>Расписание реле 1:</h2>
    )";
  
  for(int i=0; i<3; i++) {
    html += "<p>Расписание " + String(i+1) + ":<br>";
    html += "<input type='time' id='start"+String(i)+"' value='";
    if(schedules[i].startHour < 10) html += "0";
    html += String(schedules[i].startHour) + ":";
    if(schedules[i].startMinute < 10) html += "0";
    html += String(schedules[i].startMinute) + "'> ";
    html += "<input type='number' id='dur"+String(i)+"' value='"+String(schedules[i].duration)+"' placeholder='секунды'> ";
    html += "<button onclick='updateSchedule("+String(i)+")'>Сохранить</button></p>";
  }
  
  html += R"(
    </body>
    </html>
  )";
  server.send(200, "text/html", html);
}

void handleSet() {
  if(server.hasArg("i") && server.hasArg("start") && server.hasArg("dur")) {
    int i = server.arg("i").toInt();
    String start = server.arg("start");
    schedules[i].startHour = start.substring(0,2).toInt();
    schedules[i].startMinute = start.substring(3,5).toInt();
    schedules[i].duration = server.arg("dur").toInt();
  }
  server.send(200, "text/plain", "OK");
}

void setup() {
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);
  
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) delay(500);
  
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  client.setInsecure();
  bot.sendMessage(CHAT_ID, "ESP started! IP: " + WiFi.localIP().toString(), "");

  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.begin();

  // Убираем пароль OTA полностью
  ArduinoOTA.begin();
}

int getSunsetHour() {
  time_t now;
  time(&now);
  struct tm* timeinfo = localtime(&now);
  int month = timeinfo->tm_mon + 1;
  if (month >= 4 && month <= 8) return 21;
  if (month == 3 || month == 9) return 20;
  return 17;
}

void checkSchedules() {
  time_t now;
  time(&now);
  struct tm* timeinfo = localtime(&now);
  
  int currentHour = timeinfo->tm_hour;
  int currentMinute = timeinfo->tm_min;
  int currentSecond = timeinfo->tm_sec;
  unsigned long currentTimeSec = currentHour * 3600 + currentMinute * 60 + currentSecond;

  for (int i = 0; i < 3; i++) {
    unsigned long scheduleStart = schedules[i].startHour * 3600 + schedules[i].startMinute * 60;
    unsigned long scheduleEnd = scheduleStart + schedules[i].duration;
    
    if (currentTimeSec >= scheduleStart && currentTimeSec < scheduleEnd) {
      if (!relay1State) {
        digitalWrite(RELAY1_PIN, LOW);
        relay1State = true;
        relay1OffTime = scheduleEnd;
      }
      break;
    } else if (relay1State && currentTimeSec >= relay1OffTime) {
      digitalWrite(RELAY1_PIN, HIGH);
      relay1State = false;
    }
  }

  int sunsetHour = getSunsetHour();
  unsigned long lightStart = sunsetHour * 3600;
  unsigned long lightEnd = lightStart + lightDuration;
  
  if (currentTimeSec >= lightStart && currentTimeSec < lightEnd) {
    if (!relay2State) {
      digitalWrite(RELAY2_PIN, LOW);
      relay2State = true;
      relay2OffTime = lightEnd;
    }
  } else if (relay2State && currentTimeSec >= relay2OffTime) {
    digitalWrite(RELAY2_PIN, HIGH);
    relay2State = false;
  }
}

void loop() {
  ArduinoOTA.handle();
  server.handleClient();
  checkSchedules();
  delay(1000);
}