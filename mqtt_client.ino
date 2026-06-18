// ═══════════════════════════════════════════════════════════════════════════════
// mqtt_client.ino — Cliente MQTT + OTA ThingsBoard mejorado
//
// Responsabilidades:
//   • Conexión MQTT con ThingsBoard
//   • Publicación de telemetría
//   • Gestión OTA por chunks MQTT
//   • Reporte de estados OTA a ThingsBoard
//   • Watchdog OTA
//   • Manejo robusto de errores
//
// Integrado correctamente con:
//   • ota.ino
//   • leds.ino
//   • MedioAmbien.ino
// ═══════════════════════════════════════════════════════════════════════════════

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Update.h>
#include "config.h"

// ─────────────────────────────────────────────────────────────────────────────
// CLIENTE MQTT
// ─────────────────────────────────────────────────────────────────────────────
WiFiClient clienteWifi;
PubSubClient mqtt(clienteWifi);

// ─────────────────────────────────────────────────────────────────────────────
// FUNCIONES EXTERNAS
// ─────────────────────────────────────────────────────────────────────────────
extern bool otaInProgress;

extern void otaStarted();
extern void otaFinished();
extern void otaError();

// ─────────────────────────────────────────────────────────────────────────────
// TOPICS THINGSBOARD
// ─────────────────────────────────────────────────────────────────────────────
#define TB_ATTR_TOPIC        "v1/devices/me/attributes"

#define TB_ATTR_REQ_TOPIC    "v1/devices/me/attributes/request/1"

#define TB_ATTR_RES_TOPIC    "v1/devices/me/attributes/response/+"

#define TB_TELEMETRY_TOPIC   "v1/devices/me/telemetry"

#define TB_CHUNK_REQ         "v2/fw/request/0/chunk/"

#define TB_CHUNK_RES         "v2/fw/response/0/chunk/+"

// ─────────────────────────────────────────────────────────────────────────────
// CONFIG OTA
// ─────────────────────────────────────────────────────────────────────────────
#define FW_CHUNK_SIZE        4096

#define OTA_TIMEOUT_MS       15000

// ─────────────────────────────────────────────────────────────────────────────
// ESTADO OTA
// ─────────────────────────────────────────────────────────────────────────────
static int           tamanoFirmware      = 0;

static int           indiceChunkActual   = 0;

static int           bytesEscritos       = 0;

static bool          descargandoFirmware = false;

static unsigned long momentoUltimoChunk  = 0;

// ═══════════════════════════════════════════════════════════════════════════════
// REPORTAR ESTADO OTA A THINGSBOARD
// ═══════════════════════════════════════════════════════════════════════════════
void reportarEstadoOTA(const char* estado) {

  if (!mqtt.connected()) return;

  StaticJsonDocument<256> doc;

  doc["fw_state"]           = estado;
  doc["current_fw_version"] = FW_CURRENT_VERSION;

  char buffer[256];

  serializeJson(doc, buffer);

  mqtt.publish(TB_TELEMETRY_TOPIC, buffer);

  mqtt.loop();

  Serial.printf("[OTA] Estado enviado: %s\n", estado);
}

// ═══════════════════════════════════════════════════════════════════════════════
// REPORTAR VERSION ACTUAL
// ═══════════════════════════════════════════════════════════════════════════════
void reportarVersionActual() {

  if (!mqtt.connected()) return;

  StaticJsonDocument<128> doc;

  doc["current_fw_version"] = FW_CURRENT_VERSION;

  char buffer[128];

  serializeJson(doc, buffer);

  mqtt.publish(TB_TELEMETRY_TOPIC, buffer);

  mqtt.loop();

  Serial.printf("[OTA] Version actual: %s\n", FW_CURRENT_VERSION);
}

// ═══════════════════════════════════════════════════════════════════════════════
// SOLICITAR CHUNK OTA
// ═══════════════════════════════════════════════════════════════════════════════
void requestChunk(int indice) {

  if (!mqtt.connected()) return;

  String topic = String(TB_CHUNK_REQ) + String(indice);

  String payload = String(FW_CHUNK_SIZE);

  mqtt.publish(topic.c_str(), payload.c_str());
}

// ═══════════════════════════════════════════════════════════════════════════════
// CALLBACK MQTT
// ═══════════════════════════════════════════════════════════════════════════════
void mqttCallback(char* topic, byte* payload, unsigned int longitud) {

  String topicRecibido = String(topic);

  // ═══════════════════════════════════════════════════════════════════════════
  // ATRIBUTOS OTA
  // ═══════════════════════════════════════════════════════════════════════════
  if (topicRecibido == TB_ATTR_TOPIC ||
      topicRecibido.startsWith("v1/devices/me/attributes/response")) {

    StaticJsonDocument<512> doc;

    DeserializationError error =
      deserializeJson(doc, payload, longitud);
    if (error) {
      Serial.println("[OTA] JSON invalido");
      return;
    }
    const char* versionServidor =
      doc["fw_version"] |
      doc["shared"]["fw_version"] |
      "";
    int tamanoServidor =
      doc["fw_size"] |
      doc["shared"]["fw_size"] |
      0;
    // Validar atributos
    if (strlen(versionServidor) == 0 ||
        tamanoServidor <= 0) {
      return;
    }
    // Ya actualizado
    if (String(versionServidor) == FW_CURRENT_VERSION) {
      Serial.println("[OTA] Firmware actualizado");
      return;
    }
    // OTA ya activa
    if (descargandoFirmware) {
      Serial.println("[OTA] OTA ya en progreso");
      return;
    }
    Serial.println("══════════════════════════════");
    Serial.println("[OTA] NUEVO FIRMWARE");
    Serial.printf("[OTA] Version : %s\n", versionServidor);
    Serial.printf("[OTA] Tamano  : %d bytes\n", tamanoServidor);
    Serial.println("══════════════════════════════");
    // Inicializar OTA
    tamanoFirmware      = tamanoServidor;
    indiceChunkActual   = 0;
    bytesEscritos       = 0;
    descargandoFirmware = true;
    momentoUltimoChunk  = millis();
    // Callback visual OTA
    otaStarted();
    // Reportar inicio OTA
    reportarEstadoOTA("DOWNLOADING");
    // Inicializar Update
    if (!Update.begin(tamanoFirmware)) {
      Serial.println("[OTA] Error Update.begin");
      descargandoFirmware = false;
      reportarEstadoOTA("FAILED");
      otaError();
      return;
    }
    // Escuchar chunks
    mqtt.subscribe(TB_CHUNK_RES);
    // Solicitar primer chunk
    requestChunk(0);
    return;
  }
  // ═══════════════════════════════════════════════════════════════════════════
  // RECEPCION CHUNKS OTA
  // ═══════════════════════════════════════════════════════════════════════════
  if (topicRecibido.startsWith("v2/fw/response/0/chunk/")) {
    if (!descargandoFirmware) {
      return;
    }
    // Watchdog OTA
    if (millis() - momentoUltimoChunk > OTA_TIMEOUT_MS) {
      Serial.println("[OTA] Timeout");
      goto falloOTA;
    }
    // MQTT desconectado
    if (!mqtt.connected()) {
      Serial.println("[OTA] MQTT desconectado");
      goto falloOTA;
    }
    momentoUltimoChunk = millis();
    // Ajustar ultimo chunk
    if (bytesEscritos + (int)longitud > tamanoFirmware) {
      longitud = tamanoFirmware - bytesEscritos;
    }
    // Escribir chunk
    size_t escritos = Update.write(payload, longitud);
    if (escritos != longitud) {
      Serial.println("[OTA] Error escritura flash");
      goto falloOTA;
    }
    bytesEscritos += escritos;
    // Progreso OTA
    int porcentaje = (bytesEscritos * 100) / tamanoFirmware;
    Serial.printf("[OTA] %d%%\n", porcentaje);
    // Firmware completo
    if (bytesEscritos >= tamanoFirmware) {
      reportarEstadoOTA("DOWNLOADED");
      // Finalizar Update
      if (!Update.end(true)) {
        Serial.println("[OTA] Error Update.end");
        goto falloOTA;
      }
      descargandoFirmware = false;
      // OTA exitosa
      reportarEstadoOTA("UPDATED");
      mqtt.loop();
      delay(1500);
      otaFinished();
      return;
    }
    // Solicitar siguiente chunk
    indiceChunkActual++;
    requestChunk(indiceChunkActual);
    return;
  }
  return;
// ════════════════════════════════════════════════════════════════════════════
// ERROR OTA
// ════════════════════════════════════════════════════════════════════════════
falloOTA:
  Serial.println("[OTA] FAIL");
  Update.abort();
  descargandoFirmware = false;
  reportarEstadoOTA("FAILED");
  otaError();
  return;
}
// ═══════════════════════════════════════════════════════════════════════════════
// CONECTAR MQTT
// ═══════════════════════════════════════════════════════════════════════════════
bool mqttConnect() {
  mqtt.setServer(TB_SERVER, TB_PORT);
  mqtt.setCallback(mqttCallback);
  // Buffer grande para chunks OTA
  mqtt.setBufferSize(8192);
  Serial.println("[MQTT] Conectando...");
  if (mqtt.connect("ESP32", TB_TOKEN, "")) {
    Serial.println("[MQTT] Conectado");
    // Suscripciones
    mqtt.subscribe(TB_ATTR_TOPIC);
    mqtt.subscribe(TB_ATTR_RES_TOPIC);
    // Solicitar atributos OTA
    mqtt.publish(
      TB_ATTR_REQ_TOPIC,
      "{\"sharedKeys\":\"fw_version,fw_size\"}"
    );
    // Reportar firmware actual
    reportarVersionActual();
    return true;
  }
  Serial.println("[MQTT] Error conexion");
  return false;
}
// ═══════════════════════════════════════════════════════════════════════════════
// LOOP MQTT
// ═══════════════════════════════════════════════════════════════════════════════
void mqttLoop() {
  mqtt.loop();
  // Watchdog OTA
  if (descargandoFirmware) {
    if (millis() - momentoUltimoChunk > OTA_TIMEOUT_MS) {
      Serial.println("[OTA] Watchdog timeout");
      Update.abort();
      descargandoFirmware = false;
      reportarEstadoOTA("FAILED");
      otaError();
    }
  }
}
// ═══════════════════════════════════════════════════════════════════════════════
// ESTADO MQTT
// ═══════════════════════════════════════════════════════════════════════════════
bool mqttConnected() {
  return mqtt.connected();
}
// ═══════════════════════════════════════════════════════════════════════════════
// PUBLICAR TELEMETRIA
// ═══════════════════════════════════════════════════════════════════════════════
bool mqttPublish(float temperature,
                 float humidity,
                 float pressure) {
  StaticJsonDocument<256> doc;
  doc["temperature"] = temperature;
  doc["humidity"] = humidity;
  doc["pressure"] = pressure;
  doc["rssi"] = WiFi.RSSI();
  char buffer[256];
  serializeJson(doc, buffer);
  return mqtt.publish(TB_TELEMETRY_TOPIC, buffer);
}
//═══════════════════════════════════════════════════════════════════════════════
// DESCONECTAR MQTT
// ═══════════════════════════════════════════════════════════════════════════════
void mqttDisconnect() {
  if (mqtt.connected()) {
    mqtt.disconnect();
    Serial.println("[MQTT] Desconectado");
  }
}