// ═══════════════════════════════════════════════════════════════════════════════
//  wakeup.ino — Determina la causa del último despertar del deep sleep
// ═══════════════════════════════════════════════════════════════════════════════
#include <Arduino.h>
#include "esp_sleep.h"
#include "config.h"
// true si el último despertar fue por el botón (EXT0), false si fue por
// timer o por un primer arranque (power-on / reset normal).
// Otros módulos pueden consultarla, por ejemplo para saltarse el envío de
// telemetría cuando el usuario solo quiere ver el estado en los LEDs.
bool wakeupPorBoton = false;
void leerWakeup()
{
  esp_sleep_wakeup_cause_t causa = esp_sleep_get_wakeup_cause();
  switch (causa)
  {
    case ESP_SLEEP_WAKEUP_EXT0:
      Serial.println("[WAKEUP] Causa: boton (EXT0)");
      wakeupPorBoton = true;
      break;

    case ESP_SLEEP_WAKEUP_TIMER:
      Serial.println("[WAKEUP] Causa: timer");
      wakeupPorBoton = false;
      break;

    default:
      Serial.println("[WAKEUP] Causa: arranque normal / reset");
      wakeupPorBoton = false;
      break;
  }
}