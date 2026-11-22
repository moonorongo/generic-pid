#include <SPI.h>
#include <SD.h>
#include <stdio.h>
#include <ctype.h>
#include <limits.h>

#define SD_CS 6

File logFile;
char nextLog[16];
char timeBuffer[16];

// esta funcion solo la llamaremos cuando se cambie a modo LOGGER
// (en vez de llamarla desde el setup principal)
void sd_setup() {
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);

  if (!SD.begin(SD_CS)) {
    // MOSTRAR ERROR EN DISPLAY?? ver (algun alerta que dure unos segundos)
    return;
  }

  if (!sd_next_log(nextLog, sizeof(nextLog))) {
    Serial.println("Error al obtener siguiente archivo");
  } else {
    logFile = SD.open(nextLog, FILE_WRITE);
    logFile.println("Timestamp,Temperatura");
    
    millis_to_time(millis(), timeBuffer, sizeof(timeBuffer));
    logFile.print(timeBuffer);
    
    logFile.print(",");
    logFile.println(temperature);
    logFile.close();
  }


}


void sd_log_temperature() {
  logFile = SD.open(nextLog, FILE_WRITE);

  millis_to_time(millis(), timeBuffer, sizeof(timeBuffer));
  logFile.print(timeBuffer);

  logFile.print(",");
  logFile.println(temperature);
  logFile.close();
}


void millis_to_time(unsigned long ms, char *buffer, size_t bufferSize) {

  unsigned long totalSeconds = ms / 1000;

  unsigned long hours = totalSeconds / 3600;
  unsigned long minutes = (totalSeconds % 3600) / 60;
  unsigned long seconds = totalSeconds % 60;

  snprintf(buffer, bufferSize, "%02lu:%02lu:%02lu",
           hours, minutes, seconds);
}

bool sd_next_log(char *filename, size_t bufferSize) {

  File root = SD.open("/");
  if (!root) return false;

  unsigned long maxNumber = 0;

  File entry = root.openNextFile();

  while (entry) {

    if (!entry.isDirectory()) {

      const char *name = entry.name();
      size_t len = strlen(name);

      // Verificar extension .log
      if (len > 4 &&
          name[len - 4] == '.' &&
          tolower(name[len - 3]) == 'l' &&
          tolower(name[len - 2]) == 'o' &&
          tolower(name[len - 1]) == 'g') {

        // Verificar que el nombre sea exclusivamente numerico
        unsigned long number = 0;
        bool valid = true;

        for (size_t i = 0; i < len - 4; i++) {

          if (!isdigit(name[i])) {
            valid = false;
            break;
          }

          unsigned int digit = name[i] - '0';

          // Evitar overflow
          if (number > (ULONG_MAX - digit) / 10) {
            valid = false;
            break;
          }

          number = number * 10 + digit;
        }

        if (valid && number > maxNumber) {
          maxNumber = number;
        }
      }
    }

    entry.close();
    entry = root.openNextFile();
  }

  root.close();

  // Evitar overflow al sumar 1
  if (maxNumber == ULONG_MAX) return false;

  // Construir nombre del siguiente archivo
  int written = snprintf(filename, bufferSize,
                         "%lu.log", maxNumber + 1);

  return written > 0 && (size_t)written < bufferSize;
}
