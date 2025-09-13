//Incluye las librerías
#include "HX711.h"
#include <Wire.h>
//#include <LiquidCrystal_I2C.h>
#include <EEPROM.h>

//LiquidCrystal_I2C lcd(0x27, 16, 2);
void initSerial(){
  Serial.begin(57600);
}
HX711 balanza;

const int zero = 15;
int DT = 16;
int CLK = 4;

int peso_calibracion = 169; // Es el peso referencial a poner, en mi caso mi celular pesa 185g (SAMSUMG A20)
long escala;

int state_zero = 0;
int last_state_zero = 0;

//Función calibración
void calibration() { // despues de hacer la calibracion puedes borrar toda la funcion "void calibration()"

  bool conf = true;
  long adc_lecture;

  // restamos el peso de la base de la balaza
  //lcd.setCursor(0, 0);
  Serial.println("Calibrando base");
  //lcd.setCursor(4, 1);
  Serial.println("Balanza");
  delay(3000);
  balanza.read();
  balanza.set_scale(); //La escala por defecto es 1
  balanza.tare(20);  //El peso actual es considerado zero.
  //lcd.clear();

  //Iniciando calibración
  while (conf == true) {

    //lcd.setCursor(1, 0);
    Serial.println("Peso referencial:");
    //lcd.setCursor(1, 1);
    Serial.println(peso_calibracion);
    Serial.println(" g        ");
    delay(3000);
    //lcd.clear();
    //lcd.setCursor(1, 0);
    Serial.println("Ponga el Peso");
    //lcd.setCursor(1, 1);
    Serial.println("Referencial");
    delay(3000);

    //Lee el valor del HX711
    adc_lecture = balanza.get_value(100);

    //Calcula la escala con el valor leido dividiendo el peso conocido
    escala = adc_lecture / peso_calibracion;

    //Guarda la escala en la EEPROM
    EEPROM.put( 0, escala );
    delay(100);
    //lcd.setCursor(1, 0);
    Serial.println("Retire el Peso");
    //lcd.setCursor(1, 1);
    Serial.println("referencial");
    delay(3000);
    //lcd.clear();
    //lcd.setCursor(1, 0);
    Serial.println("READY!!....");
    delay(3000);
    //lcd.clear();
    conf = false; //para salir de while
    //lcd.clear();

  }
}

void setup() {
  initSerial();
  pinMode(zero, INPUT_PULLDOWN);
  balanza.begin(DT, CLK);//asigana los pines para el recibir el trama del pulsos que viene del modulo
  pinMode(zero, INPUT);//declaramos el pin2 como entrada del pulsador
  pinMode(13,OUTPUT);
  //lcd.init(); // Inicializamos el lcd
  //lcd.backlight(); // encendemos la luz de fondo del lcd

  EEPROM.get( 0, escala );//Lee el valor de la escala en la EEPROM

  if (digitalRead(zero) == 1) { //esta accion solo sirve la primera vez para calibrar la balanza, es decir se presionar ni bien se enciende el sistema
    calibration();
  }
  balanza.set_scale(escala); // Establecemos la escala
  balanza.tare(20);  //El peso actual de la base es considerado zero.

}

void loop() {

  int state_zero = digitalRead(zero);
  float peso;
  peso = balanza.get_units(20);  //Mide el peso de la balanza
  //Muestra el peso
  //lcd.setCursor(1, 0);
  Serial.println("Peso: ");
  Serial.println(peso, 2);
  Serial.println(" g        ");
  delay(5);

  //Botón de zero, esto sirve para restar el peso de un recipiente 
  if ( state_zero != last_state_zero) {

    if (state_zero == LOW) {
      balanza.tare(10);  //El peso actual es considerado zero.
    }
  }
  last_state_zero  = state_zero;

  if (peso>=500)digitalWrite(13,1);
  else if(peso<=500)digitalWrite(13,0);

}