#include "CHButton.h"
#include <PID_v1.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

double Temperatura;
int Vo;
float R1 = 1000;              // resistencia fija del divisor de tension 
float logR2, R2;
double TEMPERATURA;
double TEMPERATURAPANTALLA;
float c1 = 0, c2 = 0, c3 = 0;
// coeficientes de S-H en pagina: 
// http://www.thinksrs.com/downloads/programs/Therm%20Calc/NTCCalibrator/NTCcalculator.htm

int c = 0;
int EN_ANT = LOW;
int ESTAT = 0;
float TEMPERATURAANT = 0;
unsigned long tiempoAnterior = 0;
int contador = 0;
int contador2 = 0;
int tempo = 0;
int conta1 = 0;
int conta2 = 0;
uint8_t selectedOption = 1;
uint8_t numOptions = 2;
double Setpoint ; // will be the desired value
double Input; //
double Output ; //LED
double OutputPWM ; //LED
//PID parameters
double agrKp=6,agrKi=0,agrKd=0;
double conKp=12,conKi=0.3,conKd=0.5;
double Max = 240;

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET     -1 // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
#define dirPin 7
#define stepPin 8
#define enablePin 10
#define hotendPin 3
#define thermistorPin A0
#define downButtonPin 5
#define upButtonPin 2
#define mainButtonPin 6
int stepperTime = 300;
bool stepperState = false;
bool stepperPowerOn = false;
bool stepperClockDir = false;


bool heaterPowerOn = false;

PID myPID(&Input, &Output, &Setpoint, conKp, conKi, conKd, DIRECT);

CHButton buttonDown(downButtonPin);
CHButton buttonUp(upButtonPin);
CHButton buttonMain(mainButtonPin);

void drawBackground(){
  display.drawRoundRect(70, 0,54,13,2, SSD1306_WHITE);
  display.drawRoundRect(70, 14,54,13,2, SSD1306_WHITE);
  display.drawRoundRect(70, 28,54,13,2, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE); 
  display.setCursor(72,2);
  display.println(F("ST "));   
  display.setCursor(72,16);    
  display.println(F("DR "));   
  display.setCursor(72,30);    
  display.println(F("US "));

  display.fillRoundRect(2, 44,103,20,2, SSD1306_WHITE);  
  display.setTextSize(2);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(4,48); 
  display.println(F("CT "));
  
  display.display();


}
void drawCurrentTemperature(){
  display.setTextSize(2); 
  display.fillRoundRect(30,45,74,18,2, SSD1306_BLACK);  
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(32,48); 
  display.println(TEMPERATURA<240?String(TEMPERATURAPANTALLA):"MAX!");  
  display.display();
}
void drawSetTemperature(){
  display.setTextSize(1); 
  display.setTextColor(SSD1306_BLACK); 
   display.fillRoundRect(87, 1,36,11,2, SSD1306_WHITE);
  display.setCursor(90,3);
  display.println(String((int)Setpoint));  
  display.display();
}
void drawStepperDirection(){
  digitalWrite(dirPin, stepperClockDir?HIGH:LOW);
  display.setTextSize(1); 
  display.setTextColor(SSD1306_BLACK); 
  display.fillRoundRect(87, 15,36,11,2, SSD1306_WHITE); 
  display.setCursor(90,17);    
  display.println(stepperClockDir?"CW":"ACW");  
  display.display();
}
void drawStepperTime(){
  display.setTextSize(1); 
  display.setTextColor(SSD1306_BLACK); 
  display.fillRoundRect(87, 29,36,11,2, SSD1306_WHITE);  
  display.setCursor(90,31);    
  display.println(stepperTime); 
  display.display();
}
void drawMotor(){
  uint8_t x = 0;
  uint8_t y = 0;
  display.fillRect(x+1, y+30, 22, 2,selectedOption == 1? SSD1306_WHITE:SSD1306_BLACK);
  display.display();

  display.setTextSize(3);             // Normal 1:1 pixel scale
  display.drawRoundRect(x+1, y+1,22,28,2, SSD1306_WHITE);
  display.fillRoundRect(x+2, y+2,20,26,2,stepperPowerOn?SSD1306_WHITE:SSD1306_BLACK);
  
  display.setCursor(x+4,y+4);             // Start at top-left corner
  display.setTextColor(stepperPowerOn?SSD1306_BLACK:SSD1306_WHITE);        // Draw white text
  display.println(F("M"));
  display.display();
  
}
void drawHeater(){
  uint8_t x = 30;
  uint8_t y = 0;
  display.fillRect(x+1, y+30, 22, 2,selectedOption == 2? SSD1306_WHITE:SSD1306_BLACK);
  display.display();
    
  display.setTextSize(3);             // Normal 1:1 pixel scale
  display.drawRoundRect(x+1, y+1,22,28,2, SSD1306_WHITE);
  display.fillRoundRect(x+2, y+2,20,26,2,heaterPowerOn?SSD1306_WHITE:SSD1306_BLACK);
  display.setCursor(x+4,y+4);             // Start at top-left corner
  display.setTextColor(heaterPowerOn?SSD1306_BLACK:SSD1306_WHITE);        // Draw white text
  display.println(F("H"));
  display.display();

}


void setup() {
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    // Serial.begin(115200);
    // Serial.println(F("SSD1306 allocation failed"));
    // Serial.end();
    while(1); // Don't proceed, loop forever
  }
  display.setRotation(2);
  pinMode(downButtonPin, INPUT_PULLUP);
  pinMode(upButtonPin, INPUT_PULLUP);
  pinMode(dirPin, OUTPUT);
  pinMode(stepPin, OUTPUT);
  pinMode(enablePin, OUTPUT);
  digitalWrite(dirPin, stepperClockDir?HIGH:LOW);
  digitalWrite(enablePin, HIGH);
  buttonDown.AttachClick(1,buttonDownClick1);
  buttonDown.AttachClick(2,buttonDownClick2);
  buttonUp.AttachClick(1,buttonUpClick1);
  buttonUp.AttachClick(2,buttonUpClick2);
  buttonUp.AttachClick(3,buttonUpClick3);
  buttonMain.AttachClick(1,buttonMainClick1);
  buttonMain.AttachClick(2,buttonMainClick2);
  Setpoint = 216;
  myPID.SetMode(AUTOMATIC);
  myPID.SetOutputLimits(hotendPin,Max);
  display.clearDisplay();
  drawBackground();
  drawMotor();
  drawHeater();
  drawCurrentTemperature();
  drawSetTemperature();
  drawStepperDirection();
  drawStepperTime();
}
unsigned long lastmillis = 0;
unsigned long lastStepperMillis = 0;
void loop(){
  
  buttonDown.Tick();
  buttonUp.Tick();
  buttonMain.Tick();
  if(millis()-lastmillis > 2500){
    lastmillis = millis();
    DISPLAY_OLED();
  }
  THERMISTOR();
  PIDCONTROL();
  // if(//Serial.available() > 2){
  //   Setpoint = //Serial.parseInt();
  // }
  if(micros()-lastStepperMillis > stepperTime){
    lastStepperMillis = micros();
    stepperState = !stepperState;
    digitalWrite(stepPin, stepperState?HIGH:LOW);
  }
}

void buttonDownClick1(){
  switch(selectedOption)
  {
    case 1:
      stepperTime -=50;
      if (stepperTime <= 100) {
        stepperTime = 100;
      }
      drawStepperTime();
    break;
    case 2:
      Setpoint -=1;
      drawSetTemperature();
    break;
  }
}
void buttonDownClick2(){
  switch(selectedOption)
  {
    case 1:
      stepperClockDir = false;
      drawStepperDirection();
    break;
    case 2:
    break;
  }
}

void buttonUpClick1(){
  switch(selectedOption)
  {
    case 1:
      stepperTime +=50;
      drawStepperTime();
    break;
    case 2:
      Setpoint +=1;
      drawSetTemperature();
    break;
  }
}
void buttonUpClick2(){
  switch(selectedOption)
  {
    case 1:
      stepperClockDir = true;
      drawStepperDirection();
    break;
    case 2:
    break;
  }
}
void buttonUpClick3(){
  stepperTime -= 50;
}
void buttonMainClick1(){
  selectedOption += 1;
  if(selectedOption > numOptions){
    selectedOption = 1;
  }
  drawHeater();
  drawMotor();
  // DISPLAY_OLED();
}
void buttonMainClick2(){
  switch(selectedOption)
  {
    case 1:
      stepperPowerOn = !stepperPowerOn;
      digitalWrite(enablePin,stepperPowerOn?LOW:HIGH);
    break;
    case 2:heaterPowerOn = !heaterPowerOn;
    break;
  }
  drawHeater();
  drawMotor();
}
void DISPLAY_OLED() {
  
    
      if (TEMPERATURAPANTALLA >= 100) {
       
      }
      else{
        if(TEMPERATURAPANTALLA < 10){
          
        }
        else{
          
        }
      }
      drawCurrentTemperature();
}


void THERMISTOR() {
  Vo = analogRead(thermistorPin);      // lectura de A0
  R2 = R1 * ((1023.0) / (float)Vo - 1.0); // conversion de tension a resistencia
  logR2 = log(R2);
  ////Serial.println(R2);
  if (R2 < 10500) {c1 = 1.369358582e-03, c2 = 1.026280639e-04, c3 = 5.585196447e-07;}
  else{c1 = -3.532779690e-03, c2 = 8.606773781e-04, c3 = -19.80406727e-07;}
  
  TEMPERATURA = (1.0 / (c1 + c2 * logR2 + c3 * logR2 * logR2 * logR2)); // temperature in Kelvin
  TEMPERATURA = TEMPERATURA - 273.15; //convert Kelvin to Celcius
  ////Serial.println(TEMPERATURA);
  if (TEMPERATURA < 0) {TEMPERATURA = 0;}
    if (-2<= (TEMPERATURA - TEMPERATURAANT) <= 2){
  }
  else{
    TEMPERATURA = TEMPERATURAANT;
  }
TEMPERATURAANT = TEMPERATURA;
  
  contador = contador + 1;
  if (contador == 5){
    TEMPERATURAPANTALLA = TEMPERATURA;
    contador = 0;
  }
}



void PIDCONTROL() {
  Input = TEMPERATURA;
  if (heaterPowerOn){
    contador2 = contador2 + 1;
    if (contador2 == 2){
      double gap = abs(Setpoint-TEMPERATURA);
      if (gap < 20){
        myPID.SetTunings(conKp, conKi, conKd);
      }
      else {
        myPID.SetTunings(agrKp, agrKi, agrKd);
        
      }
      // if(TEMPERATURA<Setpoint){
      //     if(OutputPWM>0){
      //       delay(10);
      //       OutputPWM--;
      //     }
      //   }
      //   else{
      //     if(OutputPWM<255){
      //       delay(10);
      //       OutputPWM++;
      //     }
      //   }
      myPID.Compute();
      contador2 = 0;
    }
    analogWrite(hotendPin,255-Output);
  }
  if (!heaterPowerOn){
    analogWrite(hotendPin, 255);
  }
}


