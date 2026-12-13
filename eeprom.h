#ifndef EEPROM_CONFIG_H
#define EEPROM_CONFIG_H

#include <Arduino.h>

// Identifica un registro de configuracion valido en EEPROM ("PID1")
#define EEPROM_CONFIG_MAGIC 0x50494431UL

// Registro tal como se guarda en EEPROM. Empaquetado para que no tenga
// relleno (padding) y el CRC cubra exactamente los mismos bytes siempre.
struct EepromConfig {
  uint32_t magic;       // identifica un registro valido
  uint32_t sequence;    // numero de guardado (el mayor es el mas reciente)
  float kp;
  float ki;
  float kd;
  float setpoint;
  uint16_t crc;         // CRC16 de todos los campos anteriores
} __attribute__((packed));

#endif
