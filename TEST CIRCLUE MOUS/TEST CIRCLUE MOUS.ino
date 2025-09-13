#include <USBComposite.h>
#include <math.h>
/*
 * This example types which cardinal direction the mouse will be moved
 * and then moves the mouse in that direction. If the mouse doesn't recenter
 * at the end, it is probably due to mouse acceleration 
 */

USBHID HID;
HIDKeyboard Keyboard(HID);
HIDMouse Mouse(HID); 
// int r = 10;
// int yc = 0;
// int lyc = 0;
// int xc = 0;

float angle = 0.0;
int x, y;
int diameter = 20;
void setup() {
  HID.begin(HID_KEYBOARD_MOUSE);
  while(!USBComposite);
  //CompositeSerial.begin(9600);
  delay(5000);
}

void loop() {
  // for( int x = -r ; x <= r; x++){
  //   xc = 1;
  //   yc = sqrt(-(exp(x)) + exp(r));
  //   int y = 0;
  //   if(x > 0){
  //     y = lyc - yc;
  //   }
  //   else{
  //     y = yc - lyc;      
  //   }
  //   Mouse.move(xc,y);
  //   delay(100);
  // }
  // delay(2000);
  // Mouse.move(-(r*2),0);


    while (angle < 2 * PI)  // calculate and move the mouse in a circle

      {
          x = diameter * cos (angle);
          y = diameter * sin (angle);
          angle += .2; // increment the angle
        Mouse.move(x, y, 0);
        delay(20);
    }

    angle = 0; // reset the angle ready for another circle
    delay(5000); // pause for some time to add more confusion
}