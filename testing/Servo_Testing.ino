#include <ESP32Servo.h> // 5V
#define PIN_SG90 13

Servo sg90;

void setup()
{
  delay(2000);
  sg90.setPeriodHertz(70);          // PWM frequency for SG90
  sg90.attach(PIN_SG90, 500, 2500); // Minimum and maximum pulse width (in µs) to go from 0° to 180
}
void loop()
{
  // rotation from 0 to 180°
  for (int pos = 0; pos <= 180; pos += 1)
  {
    Serial.println("Buka");
    sg90.write(pos);
    delay(8);
  }
  // Rotation from 180° to 0
  for (int pos = 180; pos >= 0; pos -= 1)
  {
    Serial.println("Tutup");
    sg90.write(pos);
    delay(8);
  }
}