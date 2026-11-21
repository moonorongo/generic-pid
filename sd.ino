#include <SPI.h>
#include <SD.h>

#define SD_CS 6

File logFile;

// esta funcion solo la llamaremos cuando se cambie a modo LOGGER
// (en vez de llamarla desde el setup principal)
void sd_setup() {
Serial.println("Iniciando SD...");

  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);

  if (!SD.begin(SD_CS)) {
    Serial.println("Error: no se pudo inicializar SD");
    return;
  }

  Serial.println("SD inicializada correctamente");

  if (!SD.exists("test.log")) {
    Serial.println("El archivo test.log no existe");
    return;
  }

  File logFile = SD.open("test.log", FILE_READ);

  if (logFile) {

    Serial.println("Contenido del archivo:");

    while (logFile.available()) {
      Serial.write(logFile.read());
    }

    logFile.close();

  } else {
    Serial.println("Error al abrir archivo");
  }

}

void sd_loop() {}

void sd_log_temperature() {
  Serial.print(("Temperature: "));
  Serial.println(temperature);
  
}