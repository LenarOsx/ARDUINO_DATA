#include "OneButton.h"

float setVoltage = 8;
float r1 = 4660.0;
float r2 = 2130.0;
float factor = 0.01;//(r2/(r1+r2));
float currentVoltage = 0.0;
int pwmVal = 254;
float readVoltageVal = 0;
float vRef = 4.75;
#define PIN_INPUT PD2
#define PIN_LED 13
#define PIN_ADC A0
#define analogOutPin PD5

// OneButton button(PIN_INPUT, true);
int ledState = LOW;
void setup() {
  analogWrite(analogOutPin, 254);
  Serial.begin(115200);
  //Serial.println(setVoltage);
  // USART_Printf_Init(115200);
  // printf("This is printf example\r\n");
  pinMode(PIN_LED, OUTPUT); // sets the digital pin as output
  // put your setup code here, to run once:
  // button.attachDoubleClick(doubleClick);
  // button.attachClick(click);

  // while (currentVoltage < setVoltage) {
  //   // calculateVoltage();
  //   // delay(4);
  // }
}

void calculateVoltage(){
  //readVoltageVal = (9.0 * readVoltageVal + analogRead(PIN_ADC))/10.0;
  readVoltageVal = analogRead(PIN_ADC);
  currentVoltage =  (readVoltageVal*(vRef/1023.0))/(factor);

  if(currentVoltage > (setVoltage + 0.01)){
    if(pwmVal < 254)
      pwmVal++;
  }
  else if (currentVoltage < (setVoltage - 0.01)) {
    if(pwmVal > 1)
      pwmVal--;
  }
  
  //analogWrite(analogOutPin, pwmVal);
}

void showVoltage(){
  // Serial.print("Voltaje: ");
  // Serial.println(setVoltage);
  // Serial.print("Current Voltaje: ");
  // Serial.println(currentVoltage);
  // Serial.print("PWM: ");
  // Serial.println(pwmVal);
  // Serial.print("read Voltage: ");
  // Serial.println(readVoltageVal);
}

unsigned long prevMillis = 0;
int tick = 0;
void loop() {
  unsigned long currentMillis = millis();
  // put your main code here, to run repeatedly:
  if((currentMillis - prevMillis) >= 10){
    if(tick > 200){
      tick = 0;
    }
    else {
      tick++;
    }
    showVoltage();
    prevMillis = currentMillis;
  }
  // button.tick();
  if(tick >= 200){
  }
  calculateVoltage();
   

  delay(2); 
  
}


void click()
{
  ledState = !ledState; // reverse the LED
  digitalWrite(PIN_LED, ledState);
  setVoltage += 0.1;
  showVoltage();
}

void doubleClick()
{
  ledState = !ledState; // reverse the LED
  digitalWrite(PIN_LED, ledState);
  setVoltage -= 0.1;
  showVoltage();
}

