#include <heltec.h>

/*
  Heltec WiFi LoRa 32 V4 — Симуляция датчиков (передатчик)
  Использует библиотеку LoRaWan_APP.h (официальная Heltec)
*/

#include "LoRaWan_APP.h"
#include "Arduino.h"

// ---------- Настройки радиоканала ----------
#define RF_FREQUENCY        869000000 // Гц - частота радиосигнала 
#define TX_OUTPUT_POWER     5         // dBm - мощность передатчика

#define LORA_BANDWIDTH      0         // 125 kHz - ширина радиоканала
#define LORA_SPREADING_FACTOR 7       // [SF7..SF12] - растяжка сигнала
#define LORA_CODINGRATE     1         // 4/5 - коэффициент коррекции ошибок
#define LORA_PREAMBLE_LENGTH 8        // Преамбула — «заставка» перед пакетом. Помогает приёмнику синхронизироваться.

#define LORA_SYMBOL_TIMEOUT 0         // Время ожидания символов при приёме
#define LORA_FIX_LENGTH_PAYLOAD_ON false // Указывает, фиксированная ли длина пакета
#define LORA_IQ_INVERSION_ON false    // Используется в LoRaWAN, чтобы различать uplink/downlink

#define RX_TIMEOUT_VALUE    1000      // Время ожидания при приёме пакета
#define BUFFER_SIZE         128       // Размер буфера для текста

// ---------- Глобальные переменные ----------
char txpacket[BUFFER_SIZE];
bool lora_idle = true;
static RadioEvents_t RadioEvents;

// ---------- Прототипы ----------
void OnTxDone(void);
void OnTxTimeout(void);

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("=== Heltec LoRa Sensor TX ===");

  // Инициализация платы Heltec
  Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);

  // Настраиваем события радиомодуля
  RadioEvents.TxDone = OnTxDone;
  RadioEvents.TxTimeout = OnTxTimeout;

  // Инициализация LoRa
  Radio.Init(&RadioEvents);
  Radio.SetChannel(RF_FREQUENCY);

  Radio.SetTxConfig(
    MODEM_LORA, TX_OUTPUT_POWER, 0, LORA_BANDWIDTH,
    LORA_SPREADING_FACTOR, LORA_CODINGRATE,
    LORA_PREAMBLE_LENGTH, LORA_FIX_LENGTH_PAYLOAD_ON,
    true, 0, 0, LORA_IQ_INVERSION_ON, 3000
  );

  Serial.println("LoRa инициализирована, готов к передаче!");
}

void loop() {
  Radio.IrqProcess(); // обработка прерываний LoRa

  if (lora_idle) {
    // ---------- Имитация данных ----------
    float temp = random(200, 300) / 10.0;
    float pressure = random(1000, 1020);
    int vibration = random(0, 100);

    // ---------- Формируем JSON ----------
    snprintf(txpacket, BUFFER_SIZE,
      "{\"temp\":%.1f,\"pressure\":%.1f,\"vibration\":%d}",
      temp, pressure, vibration
    );

    // ---------- Отправка ----------
    Serial.printf("Отправка пакета: %s\n", txpacket);
    Radio.Send((uint8_t *)txpacket, strlen(txpacket));
    lora_idle = false;

    delay(5000); // интервал между передачами
  }
}

void OnTxDone(void) {
  Serial.println("Передача завершена ✅");
  lora_idle = true;
}

void OnTxTimeout(void) {
  Serial.println("⛔ Ошибка: таймаут передачи");
  Radio.Sleep();
  lora_idle = true;
}
