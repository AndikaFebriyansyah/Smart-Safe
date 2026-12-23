#include <Ultrasonic.h> //5V
#define PIN_TRIGGER  17
#define PIN_ECHO     16

Ultrasonic ultrasonic(PIN_TRIGGER, PIN_ECHO);

void setup() {
  Serial.begin(9600);
}

void loop() {
  float msecToCM;
  long microsec = ultrasonic.timing();

  msecToCM = ultrasonic.convert(microsec, Ultrasonic::CM);
  Serial.print(", CM: ");
  Serial.println(msecToCM);
  delay(1000);
  if (msecToCM <= 15){
     Serial.println("Ada barang");
  }
  else if (msecToCM > 15){
     Serial.println("Tidak Ada barang");
  }
  delay(3000);
}