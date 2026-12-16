/*
  utilizo PID by Brett Beauregard
  version 1.2.0
*/

#include <PID_v1.h>

#define RELAY_PIN 8

// ---- Configuracion de la salida de control ----
// Nivel que enciende/apaga la salida:
//   rele mecanico: ON = LOW,  OFF = HIGH
//   SSR:           ON = HIGH, OFF = LOW
#define RELAY_ON_LEVEL LOW
#define RELAY_OFF_LEVEL HIGH

// Ventana del PWM lento en ms. Representa el 100% de potencia.
//   rele mecanico: 4000 o mas (menos conmutaciones)
//   SSR:           2000-5000 (la inercia termica del agua no necesita mas)
#define PID_WINDOW_MS 4000

// Resolucion (paso) de la salida en ms. Debe dividir exactamente a PID_WINDOW_MS.
//   rele mecanico: 1000 (evita desgastar los contactos)
//   SSR:           100-250 (mejor resolucion a baja potencia)
#define PID_OUTPUT_STEP_MS 1000

// Periodo de actualizacion de los modos CONTROL y LOGGER (ms).
// Es independiente de la ventana del PID. El LOGGER guarda cada 15 ticks
// (15 * 4000 ms = 1 minuto), asi que si se cambia hay que ajustar el contador.
#define CONTROL_TICK_MS 4000

#if PID_OUTPUT_STEP_MS <= 0
#error "PID_OUTPUT_STEP_MS debe ser mayor que 0"
#endif

#if PID_OUTPUT_STEP_MS > PID_WINDOW_MS
#error "PID_OUTPUT_STEP_MS no puede ser mayor que PID_WINDOW_MS"
#endif

#if (PID_WINDOW_MS % PID_OUTPUT_STEP_MS) != 0
#error "PID_OUTPUT_STEP_MS debe dividir exactamente a PID_WINDOW_MS"
#endif

double Input, Output;

// SINTONIZACIÓN OPTIMIZADA PARA 1500W EN 10 LITROS:
// Kp = 45.0 (Reacciona con fuerza si está lejos)
// Ki = 1.5  (Muy lento para evitar que la inercia térmica cause sobrecalentamiento)
// Kd = 15.0 (Freno predictivo para anticipar el apagado antes de pasarse)
double Kp = 45.0, Ki = 1.5, Kd = 15.0; 
PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);

const unsigned long pidWindowSize = PID_WINDOW_MS;
unsigned long pidWindowStartTime;
unsigned long controlTickStartTime;

bool actionFlag = false;
byte actionFlagCounter = 0;

// actualiza las constantes del PID en tiempo de ejecucion (usado desde el menu de configuracion)
void pid_set_tunings(double kp, double ki, double kd) {
  Kp = kp;
  Ki = ki;
  Kd = kd;

  myPID.SetTunings(Kp, Ki, Kd);
}

void pid_setup()
{
  Setpoint = 28;
  pidWindowStartTime = millis();
  controlTickStartTime = millis();

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF_LEVEL);

  myPID.SetOutputLimits(0, pidWindowSize);
  myPID.SetMode(AUTOMATIC);

  actionFlag = false;
  actionFlagCounter = 0;
}

void pid_loop()
{
  Input = temperature; // temperature es una variable global con la temperatura obtenida desde temperature.ino

  unsigned long now = millis();

  // ventana del PWM lento del PID (rele mecanico o SSR)
  if (now - pidWindowStartTime > pidWindowSize) {
    pidWindowStartTime += pidWindowSize;
  }

  // tick independiente para los modos CONTROL y LOGGER
  actionFlag = false;
  if (now - controlTickStartTime >= CONTROL_TICK_MS) {
    controlTickStartTime += CONTROL_TICK_MS;
    actionFlag = true;
  }

  if(controlMode == MODE_PID) { // PID CONTROLLER MODE
    myPID.Compute();

    // 2. CUANTIZACION: redondear a los pasos de PID_OUTPUT_STEP_MS mas cercanos
    // Sumamos medio paso para lograr un redondeo simetrico antes de la division entera
    unsigned long quantizedOutput = ((unsigned long)Output + PID_OUTPUT_STEP_MS / 2) / PID_OUTPUT_STEP_MS;
    quantizedOutput = quantizedOutput * PID_OUTPUT_STEP_MS;

    if (quantizedOutput > pidWindowSize) {
      quantizedOutput = pidWindowSize;
    }

    if (quantizedOutput < (now - pidWindowStartTime)) {
      digitalWrite(RELAY_PIN, RELAY_OFF_LEVEL);  // Apaga
    } else {
      digitalWrite(RELAY_PIN, RELAY_ON_LEVEL);   // Enciende
    }
  } else if(controlMode == MODE_CONTROL) { // BASIC CONTROLLER MODE
    if(actionFlag) {
      if (temperature < Setpoint) {
        digitalWrite(RELAY_PIN, RELAY_ON_LEVEL);  // Enciende
      } else {
        digitalWrite(RELAY_PIN, RELAY_OFF_LEVEL); // Apaga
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

