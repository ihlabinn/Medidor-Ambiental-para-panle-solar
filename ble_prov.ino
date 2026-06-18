// ═══════════════════════════════════════════════════════════════════════════════
//  ble_prov.ino — Provisioning WiFi por BLE ROBUSTO
// ═══════════════════════════════════════════════════════════════════════════════
#include <WiFi.h>
#include <WiFiProv.h>
#include "config.h"
extern void mqttDisconnect();
// ─────────────────────────────────────────────────────────────────────────────
// FLAGS GLOBALES
// ─────────────────────────────────────────────────────────────────────────────
volatile bool wifiReady = false;
bool bleProvisioningActivo = false;
// ─────────────────────────────────────────────────────────────────────────────
// PROTECCIÓN CONTRA REINICIO REDUNDANTE DE BLE
// Se usa para evitar que el handler de DISCONNECT dispare bleProvStart()
// mientras setup() ya lo está iniciando.
// ─────────────────────────────────────────────────────────────────────────────
static bool _bleArranqueEnCurso = false;
// ─────────────────────────────────────────────────────────────────────────────
// EVENTOS WIFI / BLE
// ─────────────────────────────────────────────────────────────────────────────
void provEvent(arduino_event_t *evento) {
  switch (evento->event_id) {
    case ARDUINO_EVENT_PROV_START:
      Serial.println("[BLE] Provisioning iniciado");
      break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.println("[WiFi] Conectado");
      Serial.print("[WiFi] IP: ");
      Serial.println(WiFi.localIP());
      wifiReady = true;
      bleProvisioningActivo = false;
      _bleArranqueEnCurso = false;
      break;
    case ARDUINO_EVENT_PROV_END:
      Serial.println("[BLE] Provisioning finalizado");
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      Serial.println("[WiFi] Desconectado");
      // ── FIX BUG 1 ──────────────────────────────────────────────────────────
      // Solo reiniciamos BLE si:
      //   a) WiFi nunca llegó a conectarse (credenciales inválidas), Y
      //   b) No estamos ya en medio de un arranque de BLE iniciado desde
      //      setup() u otro contexto — evita doble inicio que corrompe el stack.
      // ──────────────────────────────────────────────────────────────────────
      if (!wifiReady && !_bleArranqueEnCurso) {
        Serial.println("[BLE] Credenciales inválidas — reiniciando BLE");
        delay(1000);
        WiFi.disconnect(true, true);
        delay(1000);
        bleProvisioningActivo = false;
        bleProvStart();
      }
      break;
    default:
      break;
  }
}
// ─────────────────────────────────────────────────────────────────────────────
// INICIAR BLE PROVISIONING
// ─────────────────────────────────────────────────────────────────────────────
void bleProvStart() {
  if (bleProvisioningActivo) {
    Serial.println("[BLE] Ya activo, ignorando llamada duplicada");
    return;
  }
  Serial.println("[BLE] Iniciando provisioning...");
  // Marcamos AMBOS flags antes de cualquier llamada asíncrona para que el
  // handler DISCONNECT que se puede disparar durante WiFi.mode() no provoque
  // un segundo arranque en paralelo.
  bleProvisioningActivo = true;
  _bleArranqueEnCurso = true;
  wifiReady = false;
  WiFi.mode(WIFI_STA);
  // Elimina handlers duplicados antes de registrar el nuevo
  WiFi.removeEvent(provEvent);
  WiFi.onEvent(provEvent);
  WiFiProv.beginProvision(
      NETWORK_PROV_SCHEME_BLE,
      NETWORK_PROV_SCHEME_HANDLER_NONE,   // NO liberar BTDM
      NETWORK_PROV_SECURITY_1,
      BLE_POP,
      BLE_NAME
  );
  delay(500);
  // Una vez que beginProvision retornó, el BLE ya está estable.
  // Bajamos la guardia de arranque para que futuros DISCONNECT
  // por credenciales incorrectas puedan reiniciar BLE normalmente.
  _bleArranqueEnCurso = false;
  WiFiProv.printQR(BLE_NAME, BLE_POP, "ble");
  Serial.println("═══════════════════════════════");
  Serial.printf("BLE NAME : %s\n", BLE_NAME);
  Serial.printf("BLE POP  : %s\n", BLE_POP);
  Serial.println("═══════════════════════════════");
}
// ─────────────────────────────────────────────────────────────────────────────
// RESET WIFI + BLE
// ─────────────────────────────────────────────────────────────────────────────
void bleProvReset() {
  Serial.println("[BLE] Reset credenciales");
  mqttDisconnect();
  delay(500);
  WiFiProv.endProvision();
  delay(500);
  WiFi.disconnect(true, true);
  delay(1000);
  ESP.restart();
}
