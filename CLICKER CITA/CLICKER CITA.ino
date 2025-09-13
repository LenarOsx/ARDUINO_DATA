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
  Mouse.click();
  delay(2000);
  Keyboard.press(KEY_LEFT_CTRL);
  Keyboard.press(KEY_TAB);
  delay(100);
  Keyboard.releaseAll();
  delay(1000);
  Keyboard.press(KEY_F5);
  delay(100);
  Keyboard.release(KEY_F5);
  delay(1000);
  Keyboard.press(KEY_RETURN);
  delay(100);
  Keyboard.release(KEY_RETURN);
  delay(2000);
  Mouse.click();
  delay(300000);  
  Keyboard.press(KEY_LEFT_CTRL);
  Keyboard.press(KEY_TAB);
  delay(100);
  Keyboard.releaseAll(); 
  delay(1000);   
}
