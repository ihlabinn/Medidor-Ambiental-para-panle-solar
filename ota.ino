// ═══════════════════════════════════════════════════════════════════════════════
//  ota.ino — Control de estado de actualización OTA (Over-The-Air)
//  OTA significa "Over-The-Air": la capacidad de instalar un firmware nuevo
//  en el ESP32 de forma remota, sin conectar un cable USB.
//  Arquitectura OTA de este proyecto:
//    • La lógica de descarga real (chunks por MQTT) vive en mqtt_client.ino
//    • Este archivo gestiona el estado global otaInProgress y expone callbacks
//      visuales (LEDs) que pueden reutilizarse si se añaden otros métodos OTA.
//  La bandera otaInProgress es leída por el loop principal (MedioAmbien.ino)
//  para pausar toda la lógica normal y dejar libre la CPU para la descarga.
// ═══════════════════════════════════════════════════════════════════════════════
#include <WiFi.h>
#include "config.h"
extern void ledSolid(uint8_t indice, uint32_t color);  // Declarada en leds.ino
// true mientras se está descargando e instalando un nuevo firmware.
// El loop principal en MedioAmbien.ino lo comprueba para ceder el control a MQTT.
bool otaInProgress = false;
// ════════════════════════════════════════════════════════════════════════════
//  otaBegin()
//  Punto de inicialización del módulo OTA. Se llama en setup() después de
//  conectar el WiFi.
//  Actualmente sólo imprime un mensaje de confirmación. Puede extenderse
//  para registrar callbacks de ArduinoOTA si se añade OTA por puerto 3232,
//  o para arrancar un watchdog de tiempo máximo de descarga.
// ════════════════════════════════════════════════════════════════════════════
void otaBegin() {
  Serial.println("[OTA] Inicializado");
}
// ════════════════════════════════════════════════════════════════════════════
//  otaLoop()
//  Gestiona la animación de "carga" durante OTA: un LED encendido a la vez
//  avanza en secuencia (0→1→2→0→...) cada BLINK_MS ms.
// ════════════════════════════════════════════════════════════════════════════
void otaLoop() {
  if (!otaInProgress) return;
  static unsigned long ultimoCambio = 0;
  static uint8_t ledActivo = 0;
  if (millis() - ultimoCambio >= BLINK_MS) {
    ultimoCambio = millis();
    // Apagar todos, encender solo el activo
    for (uint8_t i = 0; i < NEO_COUNT; i++) {
      ledSolid(i, (i == ledActivo) ? C_VIOLET : C_OFF);
    }
    ledActivo = (ledActivo + 1) % NEO_COUNT;
  }
}
void otaStarted() {
  Serial.println("[OTA] Inicio");
  otaInProgress = true;
  // La animación de carga la maneja otaLoop(); apagamos todo al arrancar
  for (uint8_t i = 0; i < NEO_COUNT; i++) ledSolid(i, C_OFF);
}
void otaFinished() {
  Serial.println("[OTA] Fin OK");
  otaInProgress = false;
  // Verde: actualización exitosa
  ledSolid(0, C_GREEN);
  ledSolid(1, C_GREEN);
  ledSolid(2, C_GREEN);
  delay(1000);
  ESP.restart();
}
void otaError() {
  Serial.println("[OTA] Error");
  otaInProgress = false;
  ledSolid(0, C_RED);
  ledSolid(1, C_RED);
  ledSolid(2, C_RED);
}