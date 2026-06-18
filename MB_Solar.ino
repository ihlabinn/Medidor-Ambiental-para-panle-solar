#include <WiFi.h>
#include "config.h"
extern bool mqttConnect();
extern bool mqttPublish(float, float, float);
extern bool mqttConnected();
extern bool sensorRead(float&, float&, float&);
extern void sensorBegin();
extern void otaBegin();
extern void otaLoop();
extern bool otaInProgress;
extern void ledsBegin();
extern void buttonBegin();
extern void buttonCheckSleep();
extern void buttonCheckWakeup();
extern bool botonLargoDetectado;
extern void prepararDeepSleep();
extern void bleProvReset();
extern void bleProvStart();
extern void leerWakeup();
extern bool wakeupPorBoton;
extern volatile bool wifiReady;
extern void setEstadoWifi(bool ok);
extern void setEstadoMqtt(bool ok);
extern void setEstadoSensor(bool ok);
float t;
float h;
float p;
void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("====================");
  Serial.println("ESP32 DEEP SLEEP");
  Serial.println("====================");
  ledsBegin();
  buttonBegin();
  leerWakeup();
  // -------------------------
  // Si el wakeup fue por el botón, no hacemos WiFi/MQTT/sensor:
  // solo mostramos estado en LEDs (pulsación corta) o reseteamos
  // BLE (pulsación larga). buttonCheckWakeup() nunca retorna.
  // -------------------------
  if (wakeupPorBoton)
  {
    buttonCheckWakeup();
  }
  sensorBegin();
  // -------------------------
  // WIFI
  // -------------------------
  WiFi.mode(WIFI_STA);
  WiFi.begin();
  Serial.println("Conectando WiFi...");
  uint32_t inicio = millis();
  bool wifiOk = true;
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(200);
    Serial.print(".");
    // Pulsación larga durante el intento de conexión -> reset de credenciales
    buttonCheckSleep();
    if (botonLargoDetectado)
    {
      bleProvReset(); // hace ESP.restart(), no retorna
    }
    if (millis() - inicio > 20000)
    {
      Serial.println("WiFi fallo");
      wifiOk = false;
      break;
    }
  }
  setEstadoWifi(wifiOk);
  if (!wifiOk){
    bleProvStart();
    while (!wifiReady)
    {
        delay(100);
    }
    prepararDeepSleep();
    ESP.restart();
}
  Serial.println();
  Serial.println("WiFi OK");
  // -------------------------
  // MQTT
  // -------------------------
  bool mqttOk = mqttConnect();
  setEstadoMqtt(mqttOk);
  if (mqttOk)
  {
    Serial.println("MQTT OK");
  }
  else
  {
    Serial.println("MQTT ERROR");
  }
  // -------------------------
  // OTA (ventana despierta donde también se vigila el botón)
  // -------------------------
  otaBegin();
  uint32_t inicioOTA = millis();
  while (millis() - inicioOTA < 5000)
  {
    otaLoop();
    delay(10);
    buttonCheckSleep();
    if (botonLargoDetectado)
    {
      bleProvReset(); // hace ESP.restart(), no retorna
    }
    if (otaInProgress)
    {
      while (otaInProgress)
      {
        otaLoop();
        delay(10);
      }
      break;
    }
  }
  // -------------------------
  // SENSOR
  // -------------------------
  bool sensorLecturaOk = sensorRead(t, h, p);
  setEstadoSensor(sensorLecturaOk);
  if (sensorLecturaOk)
  {
    Serial.println("Sensor OK");
    Serial.println(t);
    Serial.println(h);
    Serial.println(p);
  }
  else
  {
    Serial.println("Error sensor");
  }
  // -------------------------
  // MQTT ENVIO
  // -------------------------
  if (sensorLecturaOk && mqttConnected())
  {
    mqttPublish(t, h, p);
    Serial.println("Datos enviados");
  }
  delay(500);
  // dormir
  prepararDeepSleep();
}
void loop()
{
  // nunca entra
}