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
        void AttachLongPressStart(void (*callback)(int));
        void AttachClick(int clickNum,void (*callback)(void));
        bool IsButtonPressed = false;
        bool IsButtonLongPressed = false;
        int clickCount = 0;

  private:
        int _clickTime = 50;//50
        int _longPressTime = 1000;
        int _maxIdleTime = 550;
        //Variables
        int _buttonPin;
        unsigned long _buttonStartPressTime = 0;
        unsigned long _lastButtonStartPressTime = 0;
        unsigned long _buttonPressTime = 0;
        bool _isCountingClicks = false;
        typedef struct {
          void (*callback)(void);
        } buttonCallsTypeDef;

        void (*_longPressCallback)(int);
        void (*_longPressStartCallback)(int);
        buttonCallsTypeDef _buttonCalls[MaxClicks] = {
          {.callback = NULL}, //Click_1
          {.callback = NULL}, //Click_2
          {.callback = NULL}, //Click_3
          {.callback = NULL}, //Click_4
          {.callback = NULL}, //Click_5
        };
        
};
#endif