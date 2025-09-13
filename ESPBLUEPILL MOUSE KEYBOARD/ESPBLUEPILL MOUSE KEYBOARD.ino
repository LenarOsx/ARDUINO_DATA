#include <USBComposite.h>
/*
 * This example types which cardinal direction the mouse will be moved
 * and then moves the mouse in that direction. If the mouse doesn't recenter
 * at the end, it is probably due to mouse acceleration 
 */

USBHID HID;
HIDKeyboard Keyboard(HID);
HIDMouse Mouse(HID); 
//USBCompositeSerial CompositeSerial;
 
void setup() {
  HID.begin(HID_KEYBOARD_MOUSE);
  while(!USBComposite);
  //CompositeSerial.begin(9600);
  delay(5000);
}

void loop() {
  Keyboard.println("UP");
  Mouse.move(0,-25);
  delay(1500);

  Keyboard.println("CENTER");
  Mouse.move(0,25);
  delay(1500);  
  
  Keyboard.println("DOWN");  
  Mouse.move(0,25);  //Movement cannot be greater than a byte
  delay(1500);
  
  Keyboard.println("CENTER");
  Mouse.move(0,-25);
  delay(1500);
  
  Keyboard.println("LEFT");
  Mouse.move(-25,0);
  delay(1500);

  Keyboard.println("CENTER");
  Mouse.move(25,0);
  delay(1500);  

  Keyboard.println("RIGHT");
  Mouse.move(25,0);
  delay(1500);

  Keyboard.println("CENTER");
  Mouse.move(-25,0);
  delay(1500);

  int time = 0;
  int timer = random(15);
  //CompositeSerial.println(time);
  while(time <= timer){
    Mouse.move(0,0,-1);    
    delay(100);
    time++;
  }
  time = 0;
  timer = random(15);
  //CompositeSerial.println(time);
  while(time <= timer){
    Mouse.move(0,0,1);    
    delay(100);
    time++;
  }
  
  delay(5000);
}
