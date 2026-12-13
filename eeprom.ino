/*
  Almacenamiento de la configuracion (Kp, Ki, Kd y Setpoint) en EEPROM
  con wear leveling.

  La EEPROM se divide en N registros (slots) del tamano de EepromConfig.
  Cada guardado escribe en el slot siguiente al ultimo utilizado y, al
  llegar al final, vuelve a empezar desde el principio. De este modo no se
  escribe siempre en la misma direccion y la memoria dura mucho mas.

  Cada registro guarda un numero de secuencia creciente, por lo que al leer
  siempre se puede identificar cual es el ultimo guardado.

  Un registro solo se considera valido si su MAGIC y su CRC son correctos:
    - una EEPROM vacia (0xFF) o inicializada en 0 no tiene configuracion;
    - un guardado interrumpido (corte de energia) se descarta y se sigue
      usando el ultimo registro valido anterior.
*/

#include <EEPROM.h>
#include <stddef.h>
#include "eeprom.h"

// definidas en pid.ino
extern double Kp, Ki, Kd;

// cantidad de registros que entran en la EEPROM
uint16_t eeprom_config_slot_count() {
  return EEPROM.length() / sizeof(EepromConfig);
}

// CRC16-CCITT de todos los bytes del registro anteriores al propio CRC
uint16_t eeprom_config_crc16(const EepromConfig &config) {
  const uint8_t *data = (const uint8_t *)&config;
  uint16_t crc = 0xFFFF;

  for(size_t i = 0; i < offsetof(EepromConfig, crc); i++) {
    crc ^= (uint16_t)data[i] << 8;

    for(byte bit = 0; bit < 8; bit++) {
      if(crc & 0x8000) {
        crc = (crc << 1) ^ 0x1021;
      } else {
        crc <<= 1;
      }
    }
  }

  return crc;
}

bool eeprom_config_is_valid(const EepromConfig &config) {
  return config.magic == EEPROM_CONFIG_MAGIC &&
         config.sequence != 0 &&
         config.crc == eeprom_config_crc16(config);
}

// busca el ultimo registro valido y devuelve tambien su slot.
// devuelve false si no hay ninguno guardado.
bool eeprom_config_find_last(EepromConfig &last, uint16_t &lastSlot) {
  uint16_t slotCount = eeprom_config_slot_count();
  bool found = false;

  for(uint16_t slot = 0; slot < slotCount; slot++) {
    EepromConfig config;
    EEPROM.get(slot * sizeof(EepromConfig), config);

    if(!eeprom_config_is_valid(config)) {
      continue;
    }

    if(!found || config.sequence > last.sequence) {
      last = config;
      lastSlot = slot;
      found = true;
    }
  }

  return found;
}

// guarda Kp, Ki, Kd y Setpoint en el proximo slot libre (circular).
// devuelve false si no se pudo guardar o si la relectura no coincide.
bool eeprom_save_config() {
  uint16_t slotCount = eeprom_config_slot_count();

  if(slotCount == 0) {
    return false;
  }

  EepromConfig last;
  uint16_t lastSlot = 0;
  bool found = eeprom_config_find_last(last, lastSlot);

  // siguiente slot, volviendo al principio al llegar al final
  uint16_t nextSlot = found ? (uint16_t)((lastSlot + 1) % slotCount) : 0;

  EepromConfig config;
  config.magic = EEPROM_CONFIG_MAGIC;
  config.sequence = found ? last.sequence + 1 : 1;
  config.kp = Kp;
  config.ki = Ki;
  config.kd = Kd;
  config.setpoint = Setpoint;
  config.crc = eeprom_config_crc16(config);

  EEPROM.put(nextSlot * sizeof(EepromConfig), config);

  // relectura para confirmar que el registro quedo bien guardado
  EepromConfig saved;
  EEPROM.get(nextSlot * sizeof(EepromConfig), saved);

  return eeprom_config_is_valid(saved) && saved.sequence == config.sequence;
}

// obtiene la ultima configuracion guardada y la aplica a las variables
// globales. devuelve false si no hay ninguna configuracion guardada.
bool eeprom_load_config() {
  EepromConfig config;
  uint16_t slot;

  if(!eeprom_config_find_last(config, slot)) {
    return false;
  }

  Kp = config.kp;
  Ki = config.ki;
  Kd = config.kd;
  Setpoint = config.setpoint;

  // aplica las constantes recobradas al objeto PID
  pid_set_tunings(Kp, Ki, Kd);

  return true;
}

// deja toda la EEPROM en 0 (borra todos los registros guardados).
// se usa EEPROM.update para no reescribir las celdas que ya estan en 0.
void eeprom_clear() {
  for(uint16_t i = 0; i < EEPROM.length(); i++) {
    EEPROM.update(i, 0);
  }
}

// DEBUG: imprime por Serial el contenido de todos los slots de la EEPROM.
// Sirve para verificar la rotacion (wear leveling) y cual es el ultimo
// registro guardado. El slot marcado con '*' es el que se cargaria con
// eeprom_load_config().
// Llamar, por ejemplo, desde setup(): eeprom_debug_print_slots();
void eeprom_debug_print_slots() {
  uint16_t slotCount = eeprom_config_slot_count();

  EepromConfig last;
  uint16_t lastSlot = 0;
  bool found = eeprom_config_find_last(last, lastSlot);
  uint16_t validCount = 0;

  Serial.println(F("---- EEPROM config ----"));
  Serial.print(F("registro="));
  Serial.print(sizeof(EepromConfig));
  Serial.print(F(" bytes, slots="));
  Serial.println(slotCount);
  Serial.println(F("  slot\taddr\tvalido\tseq\tKp\tKi\tKd\tSP\tCRC"));

  for(uint16_t slot = 0; slot < slotCount; slot++) {
    EepromConfig config;
    EEPROM.get(slot * sizeof(EepromConfig), config);

    bool valid = eeprom_config_is_valid(config);
    if(valid) {
      validCount++;
    }

    if(found && slot == lastSlot) {
      Serial.print('*');
    } else {
      Serial.print(' ');
    }

    Serial.print(slot);
    Serial.print('\t');
    Serial.print(slot * sizeof(EepromConfig));
    Serial.print('\t');
    Serial.print(valid ? F("si") : F("--"));
    Serial.print('\t');
    Serial.print(config.sequence);
    Serial.print('\t');
    Serial.print(config.kp, 2);
    Serial.print('\t');
    Serial.print(config.ki, 2);
    Serial.print('\t');
    Serial.print(config.kd, 2);
    Serial.print('\t');
    Serial.print(config.setpoint, 2);
    Serial.print('\t');
    Serial.println(config.crc, HEX);
  }

  Serial.print(F("validos="));
  Serial.print(validCount);
  Serial.print(F(", ultimo="));

  if(found) {
    Serial.print(F("slot "));
    Serial.print(lastSlot);
    Serial.print(F(" (seq "));
    Serial.print(last.sequence);
    Serial.print(')');
    Serial.print(F(", proximo guardado=slot "));
    Serial.println((lastSlot + 1) % slotCount);
  } else {
    Serial.println(F("ninguno, proximo guardado=slot 0"));
  }

  Serial.println(F("-----------------------"));
}
