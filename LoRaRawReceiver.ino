/*
  Heltec WiFi LoRa 32 V4 — Приём данных от датчиков (RX)
  Совместим с передатчиком на 869 МГц (код, что ты уже сделал)
*/

#include "LoRaWan_APP.h"
#include "Arduino.h"

// ---------- Настройки радиоканала ----------
#define RF_FREQUENCY        869000000 // Гц
#define TX_OUTPUT_POWER     5         // dBm

#define LORA_BANDWIDTH      0         // 125 kHz
#define LORA_SPREADING_FACTOR 7       // [SF7..SF12]
#define LORA_CODINGRATE     1         // 4/5
#define LORA_PREAMBLE_LENGTH 8
#define LORA_SYMBOL_TIMEOUT 0
#define LORA_FIX_LENGTH_PAYLOAD_ON false
#define LORA_IQ_INVERSION_ON false

#define RX_TIMEOUT_VALUE    1000
#define BUFFER_SIZE         128

// ---------- Глобальные переменные ----------
char rxpacket[BUFFER_SIZE];
bool lora_idle = true;
static RadioEvents_t RadioEvents;

// ---------- Прототипы ----------
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr);

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("=== Heltec LoRa Sensor RX ===");

  // Инициализация платы Heltec
  Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);

  // Регистрируем событие приёма
  RadioEvents.RxDone = OnRxDone;

  // Инициализация радио
  Radio.Init(&RadioEvents);
  Radio.SetChannel(RF_FREQUENCY);

  // Конфигурация LoRa-приёмника
  Radio.SetRxConfig(
    MODEM_LORA, LORA_BANDWIDTH, LORA_SPREADING_FACTOR,
    LORA_CODINGRATE, 0, LORA_PREAMBLE_LENGTH,
    LORA_SYMBOL_TIMEOUT, LORA_FIX_LENGTH_PAYLOAD_ON,
    0, true, 0, 0, LORA_IQ_INVERSION_ON, true
  );

  Serial.println("LoRa инициализирована, приём данных...");
  lora_idle = true;
}

void loop() {
  Radio.IrqProcess(); // Обработка прерываний

  if (lora_idle) {
    lora_idle = false;
    Serial.println("Ожидание пакета...");
    Radio.Rx(0); // 0 = слушать бесконечно
  }
}

// ---------- Обработчик приёма ----------
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr) {
  memcpy(rxpacket, payload, size);
  rxpacket[size] = '\0'; // закрываем строку

  Radio.Sleep();

  Serial.println("📦 Получен пакет:");
  Serial.printf("  Данные: %s\n", rxpacket);
  Serial.printf("  RSSI: %d dBm | SNR: %d dB\n", rssi, snr);
  Serial.println("---------------------------");

  lora_idle = true; // готов к приёму следующего пакета
}
