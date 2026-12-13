// #include <EEPROM.h>
#include "eeprom.h"

/*
    PENDIENTE: 
        - CONFIGURACION: definir un codigo generico que me permita navega un menu con 2 niveles
            ** el primero con las opciones principales
            ** el segundo con los valores de la configuracion  a editar
            el tercero tendria el numero a modificar - este no es un nivel, sino que surge del nivel 2 (el valor parpadeando que queremos editar)

            con esto ya tenemos la estructura de configuracion
                DE MOMENTO NO LO VOY A IMPLEMENTAR...

        - EEPROM: implementar un salvado inteligente que no sobreescriba siempre la misma parte de la memoria EEPROM (si no no me va a durar nada)
           VER COMO LO IMPLEMENTE EN EL PROGRAMA DE MEDIDAS
           (nota: no hay nada inteligente en el programa de medidas)

    HECHO:
        MODOS DE TRABAJO: 
            - PID
            - CONTROL
            * LOGGER: implementada la logica, falta que guarde en un archivo en la tarjeta SD
                        tiene que guardar en la carpeta raiz un archivo data___.log
                        listar todos los data___.log, obtener el mas grande (si no lo encuentra comenzar con data000.log)
                        sumarle 1, establecer ese nombre,
                        cada vez que se seleccione MODO LOGGER el sistema generara un nuevo archivo, pero conservando el timestamp (obtenido desde now en pid.ino)
                            el timestamp guardarlo como HH:MM:SS

                        asi logramos una serie de archivos consecutivos, pero en los que el timestamps se conserven.
*/

// struct ConfigStructure {
//     unsigned int MOTOR_STEPS; // CANTIDAD DE PASOS POR VUELTA
//     unsigned int CONFIG_STEPS; // FACTOR STEP - MM 
//     unsigned int STEPPER_DELAY; // DELAY PARA NO SATURAR EL STEPPER
//     unsigned long ZERO_POSITION; // posicion del sensor de 0. utilizada para restar la posicion.
// };

// usado en display
#define latchPin 3

// constantes utilizadas por HID
#define K_UP 0
#define K_DOWN 1
#define K_ENTER 2

// modos de trabajo del controlador
#define MODE_SHOW_TEMPERATURE 0             // muestra temperatura - modo por defecto
#define MODE_SET_POINT 1                    // establece Setpoint (usado en PID, CONTROL)
#define MODE_PID 2                          // modo PID
#define MODE_CONTROL 3                      // modo control (control de temperatura mas simple, similar a camara fermento)
#define MODE_LOGGER 4                       // modo data logger, para analizar funcionamiento heladeras
#define MODE_SETTINGS_LVL_1 10              // LVL1: nivel 1 settings
#define MODE_SETTINGS_LVL_2_CONST 20        // LVL2: nivel 2 valores
#define MODE_SETTINGS_LVL_2_MODO 30         // LVL1: nivel 3 edicion
#define MODE_SETTINGS_LVL_2_CONST_EDIT 40   // edicion de una constante (Kp, Ki o Kd)


// variables globales
float temperature;              // temperatura global, sensada por temperature2.ino
double Setpoint;                // utilizado por pid.ino    
double new_SetPoint = 0;        // utilizado temporalmente en el modo SET_POINT (actions.ino y temperature2.ino)
long new_ConstValueTenths = 0;  // valor temporal de la constante en edicion, en decimas (evita errores de redondeo de float)
byte mode = 0;                  // modo de trabajo (SHOW TEMP, SET POINT)
byte controlMode = MODE_PID;    // PID, CONTROL, LOGGER

void setup() {
    Serial.begin(9600); 
    display_setup();
    temperature2_setup();
    pid_setup();
    hid_setup();
    actions_setup();

    eeprom_load_config();

    // debug eeprom.ino
    // eeprom_debug_print_slots();
}

void loop() {
    temperature2_loop();
    display_loop();
    pid_loop();
    hid_loop();
    actions_loop();
}
