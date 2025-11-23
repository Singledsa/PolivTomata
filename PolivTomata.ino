#include <ESP8266WiFi.h>
#include <ArduinoOTA.h>
#include <UniversalTelegramBot.h>
#include <WiFiClientSecure.h>
#include "config.h"
#include "secrets.h"  // Секретные данные

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

void setup() {
  Serial.begin(115200);
  
  // Подключаемся к WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());

  // Настраиваем Telegram Bot
  client.setInsecure();
  
  // Отправляем сообщение о старте
  String startMessage = "🚀 ESP started!\n";
  startMessage += "📡 IP: " + WiFi.localIP().toString() + "\n";
  startMessage += "💾 Free heap: " + String(ESP.getFreeHeap()) + " bytes";
  
  bot.sendMessage(CHAT_ID, startMessage, "");

  // Настраиваем OTA
  ArduinoOTA.setHostname("polivtomata");
  ArduinoOTA.begin();
  
  Serial.println("OTA update ready");
}

void loop() {
  ArduinoOTA.handle();
  
  // Основная логика будет здесь
  // Проверка времени, управление реле и т.д.
  
  delay(1000);
}