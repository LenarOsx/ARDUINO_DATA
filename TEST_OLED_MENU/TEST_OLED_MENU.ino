#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Menu_Button.h"
#define SDA A4
#define SCL A5
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET     -1 // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define BUTTON_WIDTH 40
#define BUTTON_HEIGHT 24
OLED_MENU oledMenu(&display);
void setup() {

  Serial.begin(9600);
  Serial.println("SSD1306 allocation begin");
  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever
  }
  Serial.println("SSD1306 allocation success");
  display.clearDisplay();
  display.display();
  oledMenu.new_button(0,0,0,BUTTON_WIDTH,BUTTON_HEIGHT," 9.1v");
  oledMenu.new_button(1,41,0,BUTTON_WIDTH,BUTTON_HEIGHT," Menu");
  oledMenu.new_button(2,82,0,BUTTON_WIDTH,BUTTON_HEIGHT,"90.0v");
  delay(100);
  dibuja();
  //put your setup code here, to run once:

}
void dibuja(){
  oledMenu.buttons[0].draw();
  oledMenu.buttons[1].draw();
  oledMenu.buttons[2].draw();
  oledMenu.buttons[1].select();
  delay(1000);
  oledMenu.buttons[2].select();
  delay(1000);
  oledMenu.buttons[0].select();
  delay(1000);
  oledMenu.buttons[1].unselect();

}
void loop() {
  // put your main code here, to run repeatedly:

}
