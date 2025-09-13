/*
	Capitulo 34 de Arduino desde cero en Español.
	Visualiza en monitor serie el valor de temperatura leido por un termistor
	tipo NTC en configuracion de divisor de tension con resistencia de 100 K.
	Se aplica la ecuacion de Steinhart-Hart y sus coeficientes mediante
	la pagina web indica en el comentario.

	Autor: bitwiseAr  

*/

int Vo;
float R1 = 988;              // resistencia fija del divisor de tension              // resistencia fija del divisor de tension 
float logR2, R2, TEMPERATURA;
float c1 = 0.6660824105e-03, c2 = 2.239282041e-04, c3 = 0.7199518820e-07;
// coeficientes de S-H en pagina: 
// http://www.thinksrs.com/downloads/programs/Therm%20Calc/NTCCalibrator/NTCcalculator.htm

void setup() {
Serial.begin(9600);		// inicializa comunicacion serie a 9600 bps
pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH);  // turn the LED on (HIGH is the voltage level)
  Vo = analogRead(A0);			// lectura de A0
  R2 = R1 * (1024.0 / (float)Vo - 1.0);	// conversion de tension a resistencia
  logR2 = log(R2);			// logaritmo de R2 necesario para ecuacion
  TEMPERATURA = (1.0 / (c1 + c2*logR2 + c3*logR2*logR2*logR2)); 	// ecuacion S-H
  TEMPERATURA = TEMPERATURA - 273.15;   // Kelvin a Centigrados (Celsius)

  Serial.print("Temperatura: "); 	// imprime valor en monitor serie
  Serial.print(TEMPERATURA);
  Serial.println(" C"); 
  Serial.print("Resistencia: "); 	// imprime valor en monitor serie
  Serial.print(R2);
  Serial.println(" Ohm"); 
  delay(500);				// demora de medio segundo entre lecturas
  digitalWrite(LED_BUILTIN, LOW);   // turn the LED off by making the voltage LOW
  delay(500);
}