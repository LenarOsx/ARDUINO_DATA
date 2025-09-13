#include <Arduino.h>
#include <BLEMidi.h>
#define BUILDIN_LED 22
#define BUTTON 19

int state = 0;
void setup() {
  pinMode(BUILDIN_LED,OUTPUT);
  //pinMode(BUTTON,INPUT);
  Serial.begin(115200);
  Serial.println("Initializing bluetooth");
  BLEMidiServer.begin("Basic MIDI device");
  Serial.println("Waiting for connections...");
  //BLEMidiServer.enableDebugging(); // Uncomment if you want to see some debugging output from the library (not much for the server class...)
  while(!BLEMidiServer.isConnected())
  {
    Serial.println("Waiting...");
    delay(1000);
  }
  //digitalWrite(BUILDIN_LED,HIGH);
}

void loop() {
  if(BLEMidiServer.isConnected()) {  
      int buttonRead = 0;//digitalRead(BUTTON);
      delay(1000);
      if(state = 0){
        buttonRead = 1;
      }
      else{
        buttonRead = 0;
      }
      if(buttonRead != state)
      {
        state = buttonRead;
        if(state){
         //digitalWrite(BUILDIN_LED,HIGH);
         BLEMidiServer.noteOn(0, 36, 127);
        }
        else{
         //digitalWrite(BUILDIN_LED,LOW);
         BLEMidiServer.noteOff(0, 36, 127);        // Then we make a delay of one second before returning to the beginning of the loop
        }
      }
  }
  else{
    digitalWrite(BUILDIN_LED,LOW);
  }
}
