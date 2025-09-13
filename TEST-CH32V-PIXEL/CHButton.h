#ifndef CHButton_h
#define CHButton_h
#include "Arduino.h"
#define MaxClicks  5

class CHButton{
  public:
        CHButton(int buttonPin);
        void Tick();
        void Reset();
        void AttachLongPress(void (*callback)(int));
        void AttachClick(int clickNum,void (*callback)(void));

  private:
        int _clickTime = 35;//50
        int _longPressTime = 1000;
        int _maxIdleTime = 400;
        //Variables
        int _buttonPin;
        int _clickCount = 0;
        unsigned long _buttonStartPressTime = 0;
        unsigned long _lastButtonStartPressTime = 0;
        unsigned long _buttonPressTime = 0;
        bool _isCountingClicks = false;
        bool _isButtonPressed = false;
        typedef struct {
          void (*callback)(void);
        } buttonCallsTypeDef;

        void (*_longPressCallback)(int);
        buttonCallsTypeDef _buttonCalls[MaxClicks] = {
          {.callback = NULL}, //Click_1
          {.callback = NULL}, //Click_2
          {.callback = NULL}, //Click_3
          {.callback = NULL}, //Click_4
          {.callback = NULL}, //Click_5
        };
        
};
#endif