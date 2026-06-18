#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include "config.h"
// Flag de provisioning BLE, definido en ble_prov.ino
extern bool bleProvisioningActivo;
// Objeto global que representa la tira de 3 LEDs NeoPixel en formato GRB a 800 kHz
Adafruit_NeoPixel tiraLeds(NEO_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
// Arrays indexados por número de LED (0, 1 o 2) para el parpadeo no bloqueante
unsigned long momentoUltimoParpadeo[3];  // Marca de tiempo del último cambio de estado
bool          estadoParpadeo[3];         // Estado actual del parpadeo: true = encendido, false = apagado
// ── ESTADO PERSISTENTE (sobrevive deep sleep, se borra solo en power-on) ──────
RTC_DATA_ATTR bool rtcWifiOk   = false;
RTC_DATA_ATTR bool rtcMqttOk   = false;
RTC_DATA_ATTR bool rtcSensorOk = false;
// ════════════════════════════════════════════════════════════════════════════
//  Setters de estado: llamar desde main.ino justo después de cada intento
//  real de conexión/lectura, para que el estado persistido sea siempre el
//  resultado del último ciclo completo.
// ════════════════════════════════════════════════════════════════════════════
void setEstadoWifi(bool ok)   { rtcWifiOk = ok; }
void setEstadoMqtt(bool ok)   { rtcMqttOk = ok; }
void setEstadoSensor(bool ok) { rtcSensorOk = ok; }

// ════════════════════════════════════════════════════════════════════════════
//  ledsBegin()
//  Inicializa la tira NeoPixel: configura el pin, aplica el brillo global
//  definido en config.h y apaga todos los LEDs.
//  Debe llamarse una única vez en setup().
// ════════════════════════════════════════════════════════════════════════════
void ledsBegin() {
  tiraLeds.begin();
  tiraLeds.setBrightness(NEO_BRIGHTNESS);
  tiraLeds.clear();
  tiraLeds.show();
}
// ════════════════════════════════════════════════════════════════════════════
//  ledSolid(indice, color)
//  Pone el LED indicado en un color fijo y actualiza la tira inmediatamente.
// ════════════════════════════════════════════════════════════════════════════
void ledSolid(uint8_t indice, uint32_t color) {
  tiraLeds.setPixelColor(indice, color);
  tiraLeds.show();
}
// ════════════════════════════════════════════════════════════════════════════
//  ledBlink(indice, color)
//  Hace parpadear un LED de forma no bloqueante a la frecuencia BLINK_MS.
// ════════════════════════════════════════════════════════════════════════════
void ledBlink(uint8_t indice, uint32_t color) {
  if (millis() - momentoUltimoParpadeo[indice] < BLINK_MS) return;  // Aún no toca cambiar
  momentoUltimoParpadeo[indice] = millis();
  estadoParpadeo[indice]        = !estadoParpadeo[indice];  // Invierte el estado
  tiraLeds.setPixelColor(indice, estadoParpadeo[indice] ? color : 0);
  tiraLeds.show();
}
// ════════════════════════════════════════════════════════════════════════════
//  ledSendingPulse()
//  Produce un flash amarillo de 250 ms en el LED 1 para indicar visualmente
//  que se está enviando telemetría al servidor.
// ════════════════════════════════════════════════════════════════════════════
void ledSendingPulse() {
  if (WiFi.status() != WL_CONNECTED) return;  // No interrumpir colores de error
  tiraLeds.setPixelColor(1, C_YELLOW);
  tiraLeds.show();
  delay(250);  // Flash breve; sólo se llama cada 15 min, delay aceptable aquí
  tiraLeds.setPixelColor(1, C_OFF);
  tiraLeds.show();
}
void updateLeds() {
  uint32_t color;
  if (bleProvisioningActivo) {
    color = C_BLUE;
  } else if (!rtcWifiOk || !rtcMqttOk) {
    color = C_YELLOW;
  } else if (!rtcSensorOk) {
    color = C_VIOLET;
  } else {
    color = C_GREEN;
  }
  ledSolid(0, color);
  ledSolid(1, color);
  ledSolid(2, color);
}
void ledsOff() {
  tiraLeds.clear();
  tiraLeds.show();
}