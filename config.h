#ifndef CONFIG_H
#define CONFIG_H

// ПИНЫ ESP-01S
// У ESP-01S всего 4 пина: GPIO0, GPIO2, TX, RX
// GPIO0 - часто используется для кнопки/реле
// GPIO2 - тоже можно использовать

#define RELAY1_PIN 0           // GPIO0 - управление реле полива
#define RELAY2_PIN 2

// НАСТРОЙКИ TELEGRAM
const unsigned long BOT_MTBS = 1000; // Время между проверками сообщений

#endif