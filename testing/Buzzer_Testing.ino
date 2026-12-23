#define PIN_BUZZER 27 // 3.3V

void bunyiOK()
{
  digitalWrite(PIN_BUZZER, HIGH);
  delay(100);
  digitalWrite(PIN_BUZZER, LOW);
  delay(100);
}

void bunyitidakOK()
{
  for (int i = 0; i < 2; i++)
  {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(100);
    digitalWrite(PIN_BUZZER, LOW);
    delay(100);
  }
}

void setup()
{
  pinMode(PIN_BUZZER, OUTPUT);

  Serial.begin(9600);
  Serial.println("Sukses");
  bunyiOK();
  delay(2000);
  Serial.println("Gagal");
  bunyitidakOK();
  delay(2000);
}

void loop()
{
}