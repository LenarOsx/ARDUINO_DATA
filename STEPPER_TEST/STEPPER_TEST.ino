#define dirPin PD3
#define stepPin PD2
#define tiempo 500
void setup() {
  // put your setup code here, to run once:
  pinMode(dirPin, OUTPUT);
  pinMode(stepPin, OUTPUT);

  digitalWrite(dirPin, HIGH);
}

void loop() {
  // put your main code here, to run repeatedly:
  delayMicroseconds(tiempo);
  digitalWrite(stepPin, HIGH);
  delayMicroseconds(tiempo);
  digitalWrite(stepPin, LOW);
}
