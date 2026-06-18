#pragma once
// ═══════════════════════════════════════════════════════════════════════════════
//  config.h — Configuración global del proyecto MedioAmbiente IHLAB
//  Todos los parámetros ajustables del sistema se definen aquí para que
//  cualquier cambio se propague automáticamente a todos los módulos.
// ═══════════════════════════════════════════════════════════════════════════════
// ── SERVIDOR THINGSBOARD (MQTT) ──────────────────────────────────────────────
#define TB_SERVER   "34.174.159.207"   // IP del servidor ThingsBoard (broker MQTT)
#define TB_PORT     1883               // Puerto MQTT estándar (sin TLS)
#define TB_TOKEN    "OFICINA"        // Token de autenticación del dispositivo en ThingsBoard
// ── PROVISIONING BLE ─────────────────────────────────────────────────────────
#define BLE_NAME    "PROV_IHLAB_MB01"  // Nombre BLE visible desde la app de provisioning
#define BLE_POP     "ihlab_mb01"       // Proof-of-Possession: código de emparejamiento BLE
// ── HARDWARE: LEDs NeoPixel ───────────────────────────────────────────────────
#define NEO_PIN        4               // Pin GPIO al que está conectada la tira NeoPixel
#define NEO_COUNT      3               // Cantidad de LEDs en la tira (LED 0, 1 y 2)
#define NEO_BRIGHTNESS 255           // Brillo global de los LEDs (0 = apagado, 255 = máximo)
// ── HARDWARE: BOTÓN DE RESET ──────────────────────────────────────────────────
#define BTN_PIN        23
#define BTN_PIN_2       25          // Pin GPIO del botón físico de reset WiFi
// =====================================================
// DEEP SLEEP
// =====================================================
#define SLEEP_MINUTES 15
// GPIO25 despierta el ESP32
#define WAKE_BUTTON_PIN GPIO_NUM_25
// =====================================================
// TIEMPOS LED
// =====================================================
#define LED_STATUS_TIME 5000
// ── TIEMPOS DE COMPORTAMIENTO ────────────────────────────────────────────────
#define BUTTON_HOLD_MS 2000            // Tiempo mínimo (ms) que debe mantenerse pulsado el botón para ejecutar el reset WiFi
#define BLINK_MS       500             // Período de parpadeo de los LEDs (ms entre encendido y apagado)
// ── COLORES NeoPixel (formato 0xRRGGBB) ──────────────────────────────────────
#define C_OFF     0x000000             // LED apagado
#define C_BLUE    0x0000B4             // Azul  → provisioning BLE en curso
#define C_YELLOW  0xB48C00             // Amarillo → flash al enviar telemetría
#define C_GREEN   0x009900             // Verde → conexión OK / sensor OK
#define C_RED     0xB50000             // Rojo  → error de conexión o sensor fallido
#define C_VIOLET  0x8F00FF             // Violeta → actualización exitosa
#define C_ORANGE  0xB46000
// ── OTA (Over-The-Air updates) ────────────────────────────────────────────────
#define OTA_PASSWORD        "ihlab_ota_2026"  // Contraseña para autorizar actualizaciones OTA
#define FW_CURRENT_VERSION  "1.0.8"           // Versión del firmware actualmente flasheada; se compara con la del servidor para decidir si actualizar
