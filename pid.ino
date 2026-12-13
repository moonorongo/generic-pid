/*
  utilizo PID by Brett Beauregard
  version 1.2.0
*/

#include <PID_v1.h>

#define RELAY_PIN 8

double Input, Output;

// SINTONIZACIÓN OPTIMIZADA PARA 1500W EN 10 LITROS:
// Kp = 45.0 (Reacciona con fuerza si está lejos)
// Ki = 1.5  (Muy lento para evitar que la inercia térmica cause sobrecalentamiento)
// Kd = 15.0 (Freno predictivo para anticipar el apagado antes de pasarse)
double Kp = 45.0, Ki = 1.5, Kd = 15.0; 
PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);

// Ventana reducida a 4 segundos por la alta potencia del calefactor
unsigned long windowSize = 4000; 
unsigned long windowStartTime;

bool actionFlag = false;
byte actionFlagCounter = 0;

// actualiza las constantes del PID en tiempo de ejecucion (usado desde el menu de configuracion)
void pid_set_tunings(double kp, double ki, double kd) {
  Kp = kp;
  Ki = ki;
  Kd = kd;

  Serial.print("Kp:");
  Serial.println(Kp);

  Serial.print("Ki:");
  Serial.println(Ki);

  Serial.print("Kd:");
  Serial.println(Kd);


  myPID.SetTunings(Kp, Ki, Kd);
}

void pid_setup()
{
  Setpoint = 28;
  windowStartTime = millis();

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  myPID.SetOutputLimits(0, windowSize);
  myPID.SetMode(AUTOMATIC);

  actionFlag = false;
  actionFlagCounter = 0;
}

void pid_loop()
{
  Input = temperature; // temperature es una variable global con la temperatura obtenida desde temperature.ino

  // Control PWM Lento para el relé mecánico
  actionFlag = false;
  unsigned long now = millis();
  if (now - windowStartTime > windowSize) {
    windowStartTime += windowSize;
    actionFlag = true;
  }

  if(controlMode == MODE_PID) { // PID CONTROLLER MODE
    myPID.Compute();

    // 2. CUANTIZACIÓN: Redondear a los pasos de 1000 ms más cercanos
    // Sumamos 500 para lograr un redondeo simétrico antes de la división entera
    unsigned long quantizedOutput = ((unsigned long)Output + 500) / 1000;
    quantizedOutput = quantizedOutput * 1000; 

    if (quantizedOutput > windowSize) {
      quantizedOutput = windowSize;
    }

    if (quantizedOutput  < (now - windowStartTime)) {
      digitalWrite(RELAY_PIN, HIGH);  // Apaga
    } else {
      digitalWrite(RELAY_PIN, LOW); // Enciende
    }
  } else if(controlMode == MODE_CONTROL) { // BASIC CONTROLLER MODE
    if(actionFlag) {
      if (temperature < Setpoint) {
        digitalWrite(RELAY_PIN, LOW); // Enciende
      } else {
        digitalWrite(RELAY_PIN, HIGH);  // Apaga
      }
    }

  } else if(controlMode == MODE_LOGGER) {  // LOGGER CONTROLLER MODE
    if(actionFlag) {
      // si contador de actionFlagCounter es menor que 15 entonces incrementarlo
      // si es igual o mayor mostrar la temperatura (o guardar en SD)
      // y luego ponerlo en cero
      if(actionFlagCounter < 15) {  // un minuto
        actionFlagCounter++;
      } else {
        actionFlagCounter = 0;
        sd_log_temperature();
      }
    }
  } 
}

