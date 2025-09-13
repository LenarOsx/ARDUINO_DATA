#include <BLEMIDI_Transport.h>
#include <hardware/BLEMIDI_ESP32.h>
BLEMIDI_CREATE_INSTANCE("E-Drum",MIDI);
  
int tempo = 1000;
void setup()
{
  MIDI.begin();
  pinMode(22, OUTPUT);
}

void loop()
{
   digitalWrite(22, HIGH);
    MIDI.sendNoteOn(36, 100, 10);
    delay(tempo);
    MIDI.sendNoteOff(36, 0, 10);
      delay(tempo);
    MIDI.sendNoteOn(44, 100, 10);
    delay(tempo);
    MIDI.sendNoteOff(44, 0, 10);
    delay(tempo);
    MIDI.sendNoteOn(44, 100, 10);
    delay(tempo);    
    MIDI.sendNoteOff(44, 0, 10);
    delay(tempo);
    MIDI.sendNoteOn(38, 100, 10);
    delay(tempo);
    MIDI.sendNoteOff(38, 0, 10);
    delay(tempo);
    MIDI.sendNoteOn(44, 100, 10);
    delay(tempo);
    MIDI.sendNoteOff(44, 0, 10);
    delay(tempo);
    digitalWrite(22, LOW);
    delay(tempo);
    MIDI.sendNoteOn(44, 100, 10);
    delay(tempo);
    MIDI.sendNoteOff(44, 0, 10);
    delay(tempo);
}
