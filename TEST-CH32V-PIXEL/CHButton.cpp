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
void CHButton::AttachClick(int clickNum,void (*callback)(void)){
  if(clickNum > MaxClicks || clickNum == 0){
    return;
  }
  _buttonCalls[clickNum-1].callback = callback;
}
void CHButton::Tick(){
  int read = digitalRead(_buttonPin);
  // Serial.print("button:");
  // Serial.println(_buttonPin);
  // Serial.print("button read:");
  // Serial.println(read);
  if(read == LOW && !_isButtonPressed){
    _isButtonPressed = true;
    _buttonStartPressTime = millis();
    // Serial.print("button low:");
    // Serial.print(_buttonPin);
  }

  if(!_isButtonPressed && (millis() - _lastButtonStartPressTime >= _maxIdleTime)){ //teimpo maximo entre cada pulsacion
    _isCountingClicks = false;
    _lastButtonStartPressTime = 0;
  }

  if(read == HIGH && _isButtonPressed){
    // Serial.print("button high:");
    // Serial.print(_buttonPin);
    _buttonPressTime = millis() - _buttonStartPressTime;
    if(_buttonPressTime >= _longPressTime && _clickCount == 0){
      _isCountingClicks = false;
      _lastButtonStartPressTime = 0;
      //CALL LONG PRESS FUNC
      if (_longPressCallback != NULL) {
        _longPressCallback(_clickCount);
      }
    }
    else if(_buttonPressTime >= _clickTime){
      _isCountingClicks = true;
      _buttonStartPressTime = 0;
      _lastButtonStartPressTime = millis();
      _clickCount++;
    }
    else{
      _isCountingClicks = false;
      _isButtonPressed = false;
      //NO ES CLICK O ES RUIDO
    }
    _buttonPressTime = 0;
    _buttonStartPressTime = 0;
    _isButtonPressed = false;
    delay(10);
  }

  if(!_isCountingClicks && _clickCount > 0){
      if(_clickCount <= MaxClicks){
        if (_buttonCalls[_clickCount-1].callback != NULL) {
          _buttonCalls[_clickCount-1].callback();
        }
      }
      _isCountingClicks = false;
      _lastButtonStartPressTime = 0;
      _buttonStartPressTime = 0;
      _clickCount = 0;
      _isButtonPressed = false;
      _buttonPressTime = 0;
      delay(10);
      //interrupAwake =false;
  }
}

void CHButton::Reset(){
  _clickCount = 0;
  _buttonStartPressTime = 0;
  _lastButtonStartPressTime = 0;
  _buttonPressTime = 0;
  _isCountingClicks = false;
  _isButtonPressed = false;
}