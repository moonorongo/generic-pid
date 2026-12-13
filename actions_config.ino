#include"display.h"

// constantes de edicion de Kp, Ki y Kd (en decimas, para no acumular errores de redondeo con float)
#define CONST_EDIT_STEP_KP 10       // 1.0
#define CONST_EDIT_STEP_KI 1        // 0.1
#define CONST_EDIT_STEP_KD 10       // 1.0
#define CONST_EDIT_MAX_TENTHS 99999L // 9999.9 (maximo representable en el display)

// definidas en pid.ino
extern double Kp, Ki, Kd;

void actions_config_main_handler(byte lastKeyPressed) {
  switch(lastKeyPressed) {
    case K_UP:
      if(indexLvl1 > 0) {
        indexLvl1--;
      } 
      break;

    case K_DOWN:
      if(indexLvl1 < configLvl1Length) {
        indexLvl1++;
      } 
      break;

    case K_ENTER:
      actions_config_lvl1_handler(); 
      break;
  }

  refreshDisplay();
}

void actions_config_lvl1_handler() {
  switch(indexLvl1) {
    case 0: // UP
      // BACK to SHOW TEMP
      mode = MODE_SHOW_TEMPERATURE;
      break;

    case 1: // CONST
      // muestra menu Constantes
      mode = MODE_SETTINGS_LVL_2_CONST;
      break;

    case 2: // CONST
      // muestra menu Constantes
      mode = MODE_SETTINGS_LVL_2_MODO;
      break;
  }
}


// Seccion Constantes
void actions_config_lvl2_const_handler(byte lastKeyPressed, unsigned long &actionsEllapsedTime) {
  switch(lastKeyPressed) {
    case K_UP:
      if(indexLvl2Const > 0) {
        indexLvl2Const--;
      } 
      break;

    case K_DOWN:
      if(indexLvl2Const < configLvl2ConstLength) {
        indexLvl2Const++;
      } 
      break;

    case K_ENTER:
      actions_config_lvl2_const_actions_handler(actionsEllapsedTime);
      break;
  }

  refreshDisplay();
}

void actions_config_lvl2_const_actions_handler(unsigned long &actionsEllapsedTime) {
  switch(indexLvl2Const) {
    case 0: // UP
      // BACK to LVL 1
      mode = MODE_SETTINGS_LVL_1;
      break;

    case 1: // P
      new_ConstValueTenths = (long)(Kp * 10.0 + 0.5);
      mode = MODE_SETTINGS_LVL_2_CONST_EDIT;
      actionsEllapsedTime = millis();
      break;

    case 2: // I
      new_ConstValueTenths = (long)(Ki * 10.0 + 0.5);
      mode = MODE_SETTINGS_LVL_2_CONST_EDIT;
      actionsEllapsedTime = millis();
      break;

    case 3: // D
      new_ConstValueTenths = (long)(Kd * 10.0 + 0.5);
      mode = MODE_SETTINGS_LVL_2_CONST_EDIT;
      actionsEllapsedTime = millis();
      break;
  }
}

// paso de edicion (en decimas) segun la constante seleccionada
byte actions_config_lvl2_const_step() {
  switch(indexLvl2Const) {
    case 1: // P
      return CONST_EDIT_STEP_KP;
    case 2: // I
      return CONST_EDIT_STEP_KI;
    case 3: // D
      return CONST_EDIT_STEP_KD;
    default:
      return CONST_EDIT_STEP_KP;
  }
}

// edicion del valor de la constante seleccionada (similar a actions_setpoint_handler)
void actions_config_lvl2_const_edit_handler(byte lastKeyPressed, unsigned long &actionsEllapsedTime) {
  if(lastKeyPressed != K_ENTER) { // Se incrementa o decrementa el valor TEMPORARIO de la constante
    actionsEllapsedTime = millis();

    if(lastKeyPressed == K_UP) {
      new_ConstValueTenths -= actions_config_lvl2_const_step();

      if(new_ConstValueTenths > CONST_EDIT_MAX_TENTHS) {
        new_ConstValueTenths = CONST_EDIT_MAX_TENTHS;
      }
    } else {
      new_ConstValueTenths += actions_config_lvl2_const_step();

      if(new_ConstValueTenths < 0) {
        new_ConstValueTenths = 0;
      }
    }
  }

  if(lastKeyPressed == K_ENTER) { // se confirma el valor editado
    switch(indexLvl2Const) {
      case 1: // P
        Kp = new_ConstValueTenths / 10.0;
        break;
      case 2: // I
        Ki = new_ConstValueTenths / 10.0;
        break;
      case 3: // D
        Kd = new_ConstValueTenths / 10.0;
        break;
    }

    eeprom_save_config();
    pid_set_tunings(Kp, Ki, Kd); // aplica las nuevas constantes al PID

    mode = MODE_SETTINGS_LVL_2_CONST; // vuelve al menu de constantes
    actionsEllapsedTime = millis();
  }
}



// Seccion MODO
void actions_config_lvl2_mode_handler(byte lastKeyPressed) {
  switch(lastKeyPressed) {
    case K_UP:
      if(indexLvl2Mode > 0) {
        indexLvl2Mode--;
      } 
      break;

    case K_DOWN:
      if(indexLvl2Mode < configLvl2ModeLength) {
        indexLvl2Mode++;
      } 
      break;

    case K_ENTER:
      actions_config_lvl2_mode_actions_handler();
      break;
  }

  refreshDisplay();
}

void actions_config_lvl2_mode_actions_handler() {
  switch(indexLvl2Mode) {
    case 0: // UP
      // BACK to LVL 1
      mode = MODE_SETTINGS_LVL_1;
      break;

    case 1: // PID
      mode = MODE_SETTINGS_LVL_1;
      controlMode = MODE_PID;
      break;
    case 2: // FIJO
      mode = MODE_SETTINGS_LVL_1;
      controlMode = MODE_CONTROL;
      break;
    case 3: // Logger
      mode = MODE_SETTINGS_LVL_1;
      controlMode = MODE_LOGGER;
      sd_setup(); // inicializa el archivo de log
      break;
  }

}

