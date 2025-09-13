#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#define NUM_BUTTONS 6
class OLED_MENU_BUTTON {
	public:
  Adafruit_SSD1306 *displayPtr;
  uint8_t _btnId = 0;
  uint16_t _posX = 0;
  uint16_t _posY = 0;
  uint16_t _btnW= 40;
  uint16_t _btnH = 24;
  uint8_t _txtSize = 1;
  uint8_t _txtLen = 5;
  uint16_t _btnBgColor = SSD1306_BLACK;
  uint16_t _btnFgColor = SSD1306_WHITE;
  bool _btnSelected = false;
  char _btnText[10] = "00.0v";
  void create(Adafruit_SSD1306 *ptr,uint8_t btnId,uint16_t posX,uint16_t posY, uint16_t btnW, uint16_t btnH, char *btnText){
	displayPtr = ptr;
	_btnId = btnId;
    strcpy(_btnText, btnText);
    _posX = posX;
    _posY = posY;
    _btnH = btnH;
    _btnW = btnW;
  }

  void draw(){
	//displayPtr->fillRoundRect(41, 2, 40, 24,42/4, bcolor);
	uint16_t tpx = (_posX + (int)(_btnW / 2)) - (int)((_txtLen * 6) /2);
    uint16_t tpy = (_posY + (int)(_btnH / 2)) - (int)(7/2);
    displayPtr->setCursor(tpx,tpy); 
	Serial.print("Id:");
	Serial.println(_btnId);
	Serial.print("len:");
	Serial.println(sizeof(_btnText));
	Serial.print("tpx:");
	Serial.println(tpx);
	Serial.print("tpy:");
	Serial.println(tpy);
	
	if(_btnSelected){
		displayPtr->fillRect(_posX, _posY, _btnW, _btnH, _btnBgColor);
		displayPtr->drawRect(_posX + 1 , _posY + 1, _btnW-2, _btnH-2, _btnFgColor);
	}
	else{
		displayPtr->fillRect(_posX, _posY, _btnW, _btnH, _btnBgColor);
		displayPtr->drawRect(_posX, _posY, _btnW, _btnH, _btnFgColor);
	}
    displayPtr->cp437(true);
    //displayPtr->setTextColor(SSD1306_BLACK);// Start at top-left corner
    displayPtr->setTextColor(_btnFgColor);// Start at top-left corner
    displayPtr->println(_btnText);
	displayPtr->display();
  }
  void select(){
	_btnSelected = true;
	_btnFgColor = SSD1306_BLACK;
  _btnBgColor = SSD1306_WHITE;
	draw();
  }
  void unselect(){
	_btnSelected = false;
	_btnFgColor = SSD1306_WHITE;
	_btnBgColor = SSD1306_BLACK;
	draw();
  }
};

class OLED_MENU{
	public:
	Adafruit_SSD1306 *displayPtr;
	OLED_MENU_BUTTON buttons[5];
	OLED_MENU(Adafruit_SSD1306 *ptr){
		displayPtr = ptr;
	}
	void new_button(uint8_t btnId,uint16_t posX,uint16_t posY, uint16_t btnW, uint16_t btnH, char btnText[] = ""){
		OLED_MENU_BUTTON button;
		button.create(displayPtr, btnId, posX, posY, btnW, btnH, btnText);
		buttons[btnId] = button;
	}
};
