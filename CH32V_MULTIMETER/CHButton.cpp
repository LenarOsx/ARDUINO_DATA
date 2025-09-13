#include "Arduino.h"
#include "CHButton.h"

CHButton::CHButton(int buttonPin){
  pinMode(buttonPin,INPUT_PULLUP);
  _buttonPin = buttonPin;
  // Serial.print("button init...");
  // Serial.println(buttonPin);
}
void CHButton::AttachLongPress(void (*callback)(int)){
  _longPressCallback = callback;
  // Serial.print("long press attached...");
}
void CHButton::AttachLongPressStart(void (*callback)(int)){
  _longPressStartCallback = callback;
  // Serial.print("long press attached...");
}
void CHButton::AttachClick(int clickNum,void (*callback)(void)){
  if(clickNum > MaxClicks || clickNum == 0){
    return;
  }
  _buttonCalls[clickNum-1].callback = callback;
}
void CHButton::Tick(){
  int read = digitalRead(_buttonPin);//LOW=Pressed//HIHG=Released
  // Serial.print("button:");
  // Serial.println(_buttonPin);
  // Serial.print("button read:");
  // Serial.println(read);
  if(read == LOW && !IsButtonPressed){
    IsButtonPressed = true;
    _buttonStartPressTime = millis();
    // Serial.print("button low:");
    // Serial.print(_buttonPin);
  }

  if(!IsButtonPressed && (millis() - _lastButtonStartPressTime >= _maxIdleTime)){ //teimpo maximo entre cada pulsacion
    _isCountingClicks = false;
    _lastButtonStartPressTime = 0;
  }

  if(IsButtonPressed && ((millis() - _buttonStartPressTime) >= _longPressTime) && !IsButtonLongPressed){
    if (_longPressStartCallback != NULL) {
      _longPressStartCallback(clickCount);
    }
    IsButtonLongPressed = true;
  }

  if(read == HIGH && IsButtonPressed){
    // Serial.print("button high:");
    // Serial.print(_buttonPin);
    _buttonPressTime = millis() - _buttonStartPressTime;

    // if(_buttonPressTime >= _longPressTime && clickCount == 0){
    if(_buttonPressTime >= _longPressTime){
      _isCountingClicks = false;
      _lastButtonStartPressTime = 0;
      //CALL LONG PRESS FUNC
      if (_longPressCallback != NULL) {
        _longPressCallback(clickCount+1);
      }
      IsButtonLongPressed = false;
      clickCount = 0;
    }
    else if(_buttonPressTime >= _clickTime){
      _isCountingClicks = true;
      _lastButtonStartPressTime = millis();
      clickCount++;
    }
    else{
      _isCountingClicks = false;
      IsButtonPressed = false;
      //NO ES CLICK O ES RUIDO
    }
    _buttonPressTime = 0;
    _buttonStartPressTime = 0;
    IsButtonPressed = false;
    delay(10);
  }

  if(!_isCountingClicks && clickCount > 0){
      if(clickCount <= MaxClicks){
        if (_buttonCalls[clickCount-1].callback != NULL) {
          _buttonCalls[clickCount-1].callback();
        }
      }
      _isCountingClicks = false;
      _lastButtonStartPressTime = 0;
      _buttonStartPressTime = 0;
      clickCount = 0;
      IsButtonPressed = false;
      _buttonPressTime = 0;
      delay(10);
      //interrupAwake =false;
  }
}

void CHButton::Reset(){
  clickCount = 0;
  _buttonStartPressTime = 0;
  _lastButtonStartPressTime = 0;
  _buttonPressTime = 0;
  _isCountingClicks = false;
  IsButtonPressed = false;
}