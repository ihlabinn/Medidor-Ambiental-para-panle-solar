#include <Arduino.h>
#include "driver/rtc_io.h"
#include "config.h"
extern void updateLeds();
extern void bleProvReset();
extern void prepararDeepSleep();

bool botonLargoDetectado = false;

void buttonBegin()
{
  // El pin de wakeup quedó bajo control del dominio RTC desde
  // prepararDeepSleep() (rtc_gpio_init + ext0 wakeup). Hay que liberarlo
  // explícitamente antes de usarlo como GPIO digital normal, o digitalRead()
  // va a devolver lecturas incorrectas justo después de despertar.
  rtc_gpio_deinit(WAKE_BUTTON_PIN);

  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(BTN_PIN_2, INPUT_PULLUP);
}

bool botonActivo()
{
  // Microswitch cableado: GND -> NC, pin -> COM.
  // Reposo: COM-NC cerrado -> pin conectado a GND -> LOW.
  // Presionado: COM-NC se abre (pasa a COM-NO, que está al aire) ->
  //             el pin queda flotando y el pull-up interno lo sube -> HIGH.
  return (digitalRead(BTN_PIN) == HIGH || digitalRead(BTN_PIN_2) == HIGH);
}

void buttonCheckSleep()
{
  static uint32_t inicioPresion = 0;
  static bool presionando = false;
  if (botonActivo())
  {
    if (!presionando)
    {
      presionando = true;
      inicioPresion = millis();
      Serial.println("[BTN] Presionado");
    }

    if (millis() - inicioPresion >= BUTTON_HOLD_MS)
    {
      botonLargoDetectado = true;
    }
  }
  else
  {
    if (presionando)
    {
      uint32_t tiempo = millis() - inicioPresion;
      presionando = false;

      if (tiempo < BUTTON_HOLD_MS)
      {
        Serial.println("[BTN] Pulsacion corta");
        // mostrar estados
        updateLeds();
        delay(LED_STATUS_TIME);
        prepararDeepSleep();
      }
    }
  }
}

// ════════════════════════════════════════════════════════════════════════════
//  buttonCheckWakeup()
//  Se llama desde setup() cuando wakeupPorBoton == true, es decir, cuando el
//  ESP32 se despertó porque el usuario presionó el botón mientras dormía.
//  Mide cuánto tiempo se mantiene la presión y actúa en consecuencia.
//  No retorna: termina en bleProvReset() o en prepararDeepSleep().
// ════════════════════════════════════════════════════════════════════════════
void buttonCheckWakeup()
{
  uint32_t inicio = millis();
  bool largo = false;

  // Espera mientras el botón siga presionado, midiendo la duración.
  while (botonActivo())
  {
    if (millis() - inicio >= BUTTON_HOLD_MS)
    {
      largo = true;
      break;
    }
    delay(20);
  }

  if (largo)
  {
    Serial.println("[BTN] Pulsacion larga en wakeup -> reset BLE");
    bleProvReset(); // ESP.restart(), no retorna
  }

  Serial.println("[BTN] Pulsacion corta en wakeup -> mostrar LEDs");
  updateLeds();
  delay(LED_STATUS_TIME);
  prepararDeepSleep(); // vuelve a dormir, no retorna
}