//Divisor Resistivo IN+ --> 200k --> (+A) --> 1k --> (-A) --> IN-
//Medicion Flotante
#include "HX711.h"              //https://github.com/bogde/HX711
// #include <Wire.h> 
// #include<LiquidCrystal_I2C.h>
// LiquidCrystal_I2C lcd(0x27, 16, 2);
const double calibrationFactorA = 488.5f;// 250726.45f;
long offsetChannelA = 0;
const uint8_t HX711_dout = PC1; 
const uint8_t HX711_sck = PC2; 
HX711 scale;

void setup(){
  Serial.begin(115200);
  //  lcd.begin();
  //  lcd.backlight();
  //  lcd.clear();
  //  lcd.setCursor(0, 0);
  //  lcd.print("Calibrando 0...");
   scale.begin(HX711_dout, HX711_sck);
   scale.set_gain(64);
   offsetChannelA = scale.read_average(32);
   scale.set_offset(offsetChannelA);
  //  scale.set_scale(calibrationFactorA); 
  //  lcd.setCursor(0, 1);
  //  lcd.print("Finalizado");
  delay(500);
  //  lcd.clear();
}

void loop(){
   scale.set_gain(64);
   scale.set_offset(offsetChannelA);
   scale.set_scale();
   long valor = 0.0;  
   for(int i=0; i<10; i++){
      //valor = valor + scale.get_units(1);      
      //valor = valor + scale.read_average(1);      
      valor = valor + scale.get_value(1);      
   }
  Serial.print("valor uv");
  Serial.println(valor/10);
  // float amperes = (valor/10)/2;
  Serial.print("valor ua");
  Serial.println((0.04/pow(2,24))*(valor/10.0)/2.0);
  //  lcd.clear();
  //  lcd.setCursor(0, 0);
  //  lcd.print("uV: ");
  //  lcd.print(valor/10);
  delay(100);
}