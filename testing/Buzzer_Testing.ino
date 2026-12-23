#define PIN_BUZZER 27 //3.3V

void setup() {
  pinMode(PIN_BUZZER, OUTPUT);

  // Suara OK
  Serial.begin(9600);
  Serial.println("Sukses");
  bunyiOK();
  delay(2000);
  Serial.println("Gagal");
  bunyitidakOK();
  delay(2000);
}

void loop() {
  // Tidak ada aksi berulang
}

void bunyiOK() {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(100);  // pendek
    digitalWrite(PIN_BUZZER, LOW);
    delay(100);
  }

void bunyitidakOK() {
  for (int i = 0; i < 2; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(100);  // pendek
    digitalWrite(PIN_BUZZER, LOW);
    delay(100);
  }
}