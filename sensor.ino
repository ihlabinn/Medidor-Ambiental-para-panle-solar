
//  sensor.ino — Lectura del sensor ambiental BME280
//  El BME280 es un sensor de temperatura, humedad y presión atmosférica
//  que se comunica con el ESP32 por el protocolo I²C.
//  Puede estar en la dirección 0x76 o 0x77 según cómo esté conectado el pin SDO.
//  Responsabilidades:
//    • Detectar e inicializar el BME280 al arrancar
//    • Leer los tres valores ambientales y validarlos contra rangos físicos reales
//    • Exponer la bandera sensorOk para que el resto del sistema sepa si el
//      sensor está funcionando correctamente
// ═══════════════════════════════════════════════════════════════════════════════
#include <Adafruit_BME280.h>
Adafruit_BME280 sensorBME;   // Objeto que representa el sensor BME280 en el bus I²C
bool sensorOk = false;       // true si el sensor respondió correctamente en la última lectura
// ════════════════════════════════════════════════════════════════════════════
//  sensorBegin()
//  Intenta inicializar el BME280 en la dirección I²C 0x76 y, si falla,
//  lo intenta con 0x77 (la segunda dirección posible del chip).
//  Actualiza sensorOk según el resultado e imprime el estado en el Monitor Serie.
//  Debe llamarse una única vez en setup().
// ════════════════════════════════════════════════════════════════════════════
void sensorBegin() {
  if (sensorBME.begin(0x76)) {
    sensorOk = true;
    Serial.println("[BME280] OK en 0x76");
  } else if (sensorBME.begin(0x77)) {
    sensorOk = true;
    Serial.println("[BME280] OK en 0x77");
  } else {
    sensorOk = false;
    Serial.println("[BME280] NO DETECTADO");
  }
}
// ════════════════════════════════════════════════════════════════════════════
//  sensorRead(temperatura, humedad, presion)
//  Lee los tres valores del BME280 y los valida contra los rangos físicos
//  del datasheet del sensor.
//  Validaciones aplicadas:
//    Temperatura : -40 °C a  85 °C  (rango operativo del BME280)
//    Humedad     :   0 %  a 100 %
//    Presión     : 300 hPa a 1100 hPa (desde alta montaña hasta nivel del mar)
//  Parámetros (por referencia, se sobreescriben con los valores leídos):
//    temperatura → grados Celsius
//    humedad     → porcentaje de humedad relativa (%RH)
//    presion     → hectopascales (hPa); se convierte desde Pa dividiendo entre 100
//  Retorna:
//    true  → lectura válida; sensorOk = true
//    false → valor NaN o fuera de rango; sensorOk = false
// ════════════════════════════════════════════════════════════════════════════
bool sensorRead(float &temperature, float &humidity, float &pressure) {
  temperature = sensorBME.readTemperature();          // °C
  humidity    = sensorBME.readHumidity();             // %RH
  pressure     = sensorBME.readPressure() / 100.0F;   // Convierte Pa → hPa
  // Verificar que ningún valor sea NaN (Not a Number) y que estén dentro del rango físico válido
  bool lecturaInvalida =
    isnan(temperature) || isnan(humidity) || isnan(pressure) ||
    temperature < -40  || temperature > 85  ||
    humidity     <   0  || humidity    > 100 ||
    pressure     < 300  || pressure     > 1100;
  if (lecturaInvalida) {
    sensorOk = false;
    return false;
  }
  sensorOk = true;
  return true;
}