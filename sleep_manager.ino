#include <Arduino.h>
#include <WiFi.h>
#include "esp_sleep.h"
#include "driver/rtc_io.h"
#include "config.h"
extern void mqttDisconnect();
extern void ledsOff();
void prepararDeepSleep()
{
  Serial.println();
  Serial.println("======================");
  Serial.println("ENTRANDO DEEP SLEEP");
  Serial.println("======================");
  // desconectar MQTT
  mqttDisconnect();
  delay(200);
  // apagar WiFi
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  // Apagar los LEDs antes de dormir: el NeoPixel retiene el último color
  // recibido aunque no haya señal, así que si no se apaga explícitamente
  // se queda encendido (mostrando un color "viejo") durante todo el sleep.
  ledsOff();
  // Pasar WAKE_BUTTON_PIN (GPIO25) al dominio RTC.
  // Sin esto, rtc_gpio_pullup_en puede no surtir efecto porque el pin
  // sigue bajo control del GPIO matrix digital (usado por buttonBegin()
  // vía pinMode(BTN_PIN_2, INPUT_PULLUP)).
  rtc_gpio_init(WAKE_BUTTON_PIN);
  rtc_gpio_set_direction(WAKE_BUTTON_PIN, RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en(WAKE_BUTTON_PIN);
  rtc_gpio_pulldown_dis(WAKE_BUTTON_PIN);

  // Microswitch GND->NC, pin->COM: en reposo el pin está en LOW (contacto
  // a GND). Al presionar, el switch abre y el pin flota a HIGH por el
  // pull-up. Por lo tanto el wakeup debe dispararse en nivel HIGH.
  esp_sleep_enable_ext0_wakeup(WAKE_BUTTON_PIN, 1);
  // despertar cada SLEEP_MINUTES minutos
  uint64_t tiempoSleep = SLEEP_MINUTES * 60ULL * 1000000ULL;
  esp_sleep_enable_timer_wakeup(tiempoSleep);
  delay(200);
  Serial.println("Durmiendo...");
  esp_deep_sleep_start();
}