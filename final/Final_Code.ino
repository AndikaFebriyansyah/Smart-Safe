// === LIBRARY ===
#include <Ultrasonic.h>           // Ultrasonic (HC-SR04) 
#include <ESP32Servo.h>           // Servo SG90           
#include <Adafruit_Fingerprint.h> // Fingerprint (AS608)  
#include <Adafruit_GFX.h>         // OLED 0.96                 
#include <Adafruit_SSD1306.h>    
#include <WiFi.h>                 // WiFi                
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h> // Telegram
#include <ArduinoJson.h>
#include <EEPROM.h>               // EEPROM

#include "bitmaps.h"

// === PIN ===
#define PIN_SG90     13 // PIN Servo SG90           // 5 V
#define PIN_RX       16 // PIN Fingerprint (AS608)  // 3.3 V // GPIO16 (RX (KABEL OREN), GPIO17 (KABEL PUTIH)
#define PIN_TX       17 
#define PIN_TRIGGER  18 // PIN Ultrasonic (HC-SR04) // 5 V
#define PIN_ECHO     19 
#define PIN_BUZZER   27 // PIN Buzzer               // 3.3 V
#define PIN_IR       32 // Sensor IR                // 3.3 V
// PIN SDA           21 // PIN OLED                 // 3.3 V & 5 V
// PIN SCL           22

// === Ultrasonic (HC-SR04) Setup ===
Ultrasonic ultrasonic(PIN_TRIGGER, PIN_ECHO);
bool adaBarang        = false;
int pemilikBarangID   = 0;
const int ambangJarak = 20; // CM

// === Servo SG90 Setup ===
Servo sg90;
bool servoTerbuka                  = false;
unsigned long waktuBukaTerakhir    = 0;
const unsigned long batasWaktuBuka = 3 * 60 * 1000UL; // 3 menit

// === Fingerprint (AS608) Setup ===
HardwareSerial mySerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&mySerial);

// === Buzzer Setup ===
int salahCount = 0;

// === OLED Setup ===
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// === WiFi & Telegram Setup ===
const char* SSID      = "...";
const char* PASS      = "12345689"; 
const char* BOTTOKEN  = "7836085645:AAH0qyl-H6Edoe7A38Lfih004UGpBIBCkC8";
String CHAT_ID        = "7350580687";
const String ADMIN_ID = "7350580687";
WiFiClientSecure client;
UniversalTelegramBot bot(BOTTOKEN, client);

// === OLED Utama Setup ===
enum State { IDLE, SCAN, ERROR, INVALID, VALID };
State state                  = IDLE;
bool offlineMode             = false;
unsigned long stateStartTime = 0;
int lastValidID              = -1;

// === Enroll dan Delete Setup ===
bool modeEnroll      = false;
bool modeDelete      = false;
bool menungguIDe     = false;
bool menungguIDd     = false;
bool menungguNamae   = false;
bool scanPertamae    = false;
bool scanKeduae      = false;
int pendingEnrollID  = -1;
String namaSementara = "";

int enrollState = 0;
unsigned long waktuEnrollTimeout = 0;

unsigned long lastCheckTelegram = 0;
const unsigned long intervalTelegram = 1000;

// === SETUP AWAL ===
void setup() {
  Serial.begin(115200);
  mySerial.begin(57600, SERIAL_8N1, PIN_RX, PIN_TX);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_IR, INPUT_PULLUP);
  sg90.setPeriodHertz(70);
  sg90.attach(PIN_SG90, 500, 2500);
  sg90.write(0);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED gagal");
    while (true);
  }

  EEPROM.begin(512);

  tampilkanGambar(Wifi_start_bits, Wifi_start_width, Wifi_start_height, "Menghubungkan...");
  WiFi.begin(SSID, PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000);
  delay(500);

  if (WiFi.status() == WL_CONNECTED) {
    tampilkanGambar(Wifi_connected_bits, Wifi_connected_width, Wifi_connected_height, "Wifi Terhubung");
    offlineMode = false;
  } else {
    tampilkanGambar(Wifi_start_bits, Wifi_start_width, Wifi_start_height, "Mode Offline");
    offlineMode = true;
  }

  finger.begin(57600);
  delay(1000);
  if (!finger.verifyPassword()) {
    display.clearDisplay();
    tulisTengah("FP Tidak Terbaca", 29, 1);
    display.display();
    while (true);
  }

  client.setInsecure();
  if (!offlineMode) {
    bot.sendMessage(CHAT_ID, "🔐 Brankas siap digunakan! Ketik /start untuk melihat fitur", "Markdown");
  }
}

// === LOOP UTAMA ===
void loop() {
  if (!offlineMode && millis() - lastCheckTelegram > intervalTelegram) {
    pesanTelegram();
    lastCheckTelegram = millis();
  }

  if (!modeEnroll && !modeDelete) {
   normal();
  }
  
  if (modeEnroll){ 
  prosesEnroll();
 }
}

void normal (){
if (!servoTerbuka) {
      switch (state) {
        case IDLE:
          tampilkanGambar(FinPr_start_bits, FinPr_start_width, FinPr_start_height, "Mulai");
          if (finger.getImage() == FINGERPRINT_OK) {
            state = SCAN;
            stateStartTime = millis();
            tampilkanGambar(FinPr_scan_bits, FinPr_scan_width, FinPr_scan_height, "Scan...");
          }
          break;

        case SCAN:
          if (millis() - stateStartTime > 500) {
            if (finger.image2Tz() != FINGERPRINT_OK) {
              tampilkanGambar(FinPr_failed_bits, FinPr_failed_width, FinPr_failed_height, "Error");
              bunyitidakOK();
              state = ERROR;
              stateStartTime = millis();
            } else if (finger.fingerFastSearch() != FINGERPRINT_OK) {
              tampilkanGambar(FinPr_invalid_bits, FinPr_invalid_width, FinPr_invalid_height, "Invalid");
              bunyitidakOK();
              salahCount++;
              if (salahCount >= 3) {
                bunyiAlarm();
                if (!offlineMode) bot.sendMessage(CHAT_ID, "🚨 BAHAYAAA! Ada yang coba membobol brankas", "Markdown");
                salahCount = 0;
              }
              state = INVALID;
              stateStartTime = millis();
            } else {
              lastValidID = finger.fingerID;
              tampilkanValid(lastValidID);
              state = VALID;
              stateStartTime = millis();
            }
          }
          break;

        case ERROR:
        case INVALID:
          if (millis() - stateStartTime > 1000) state = IDLE;
          break;

        case VALID:
          if (millis() - stateStartTime > 1000) state = IDLE;
          break;
      }
    }

    if (servoTerbuka) cekIR();

    if (servoTerbuka && millis() - waktuBukaTerakhir >= batasWaktuBuka) {
      kunciServo();
      if (!offlineMode) bot.sendMessage(CHAT_ID, "⏱ Kunci ditutup otomatis setelah 3 menit", "Markdown");
    }
  }

// === PESAN TELEGRAM ===
void pesanTelegram() {
  int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  while (numNewMessages) {
    for (int i = 0; i < numNewMessages; i++) {
      String text = bot.messages[i].text;
      String senderID = bot.messages[i].from_id;

      if (senderID != ADMIN_ID) {
        bot.sendMessage(CHAT_ID, "❌ Kamu tidak punya akses ke fitur ini.");
        continue;
      }

      if (text.startsWith("/")) resetEnroll();

      if (text == "/start") {
        String welcome = "🔐 Smart Safe Bot\n";
        welcome += "Selamat datang! Berikut fitur yang tersedia:\n\n";
        welcome += "🆕  /enroll  = Daftarkan sidik jari\n";
        welcome += "🗑  /delete = Hapus data pengguna\n";
        welcome += "📋  /list      = Lihat semua ID terdaftar\n";
        welcome += "\nKetik perintah sesuai kebutuhan.";
        bot.sendMessage(CHAT_ID, welcome, "Markdown");
        continue;
      }

      if (text == "/list") {
        String pesan = "📋 Daftar ID Terdaftar:\n";
        for (int id = 1; id <= 10; id++) {
          String nama = getNamaByID(id);
          bool sidikAda = (finger.loadModel(id) == FINGERPRINT_OK);
          if (nama.length() > 0 && sidikAda) {
            pesan += "✅ ID " + String(id) + ": " + nama + "\n";
          } else {
            pesan += "❌ ID " + String(id) + ": Kosong\n";
          }
        }
        bot.sendMessage(CHAT_ID, pesan, "Markdown");
        continue;
      }

      if (text == "/enroll") {
        modeEnroll = true;
        menungguIDe = true;
        display.clearDisplay();
        tulisTengah("ENROLL MODE", 29, 1);
        display.display();
        bot.sendMessage(CHAT_ID, "❗ Kirim ID antara (1-10):");
        continue;
      }

      if (menungguIDe) {
        int id = text.toInt();
        if (id < 1 || id > 10) {
          bot.sendMessage(CHAT_ID, "❗ ID harus 1-10. Kirim ulang ID.");
          display.clearDisplay();
          tulisTengah("ID 1-10", 25, 2);
          display.display();
        } else {
          pendingEnrollID = id;
          menungguIDe = false;
          menungguNamae = true;
          bot.sendMessage(CHAT_ID, "✍ Kirimkan nama pengguna untuk ID " + String(id) + " (Maks 10 huruf dan huruf Kapital).");
          display.clearDisplay();
          tulisTengah("KIRIM NAMA", 29, 1);
          display.display();
        }
        continue;
      }

      if (menungguNamae) {
        namaSementara = text;
        menungguNamae = false;
        scanPertamae = true;
        enrollState = 0;
        waktuEnrollTimeout = millis();
        bot.sendMessage(CHAT_ID, "✋ Tempelkan sidik jari...");
        tampilkanGambar(FinPr_start_bits, FinPr_start_width, FinPr_start_height, "Tempel");
        stateStartTime = millis();
        if (millis() - stateStartTime > 1000);
        continue;
      }

      if (text == "/delete") {
        modeDelete = true;
        menungguIDd = true;
        display.clearDisplay();
        tulisTengah("DELETE MODE", 29, 1);
        display.display();
        bot.sendMessage(CHAT_ID, "🗑 Kirim ID antara (1-10) yang ingin dihapus:");
        continue;
      }

      if (menungguIDd) {
        int id = text.toInt();
        if (id < 1 || id > 10) {
          bot.sendMessage(CHAT_ID, "❗ ID harus antara 1-10. Kirim ulang ID.");
          display.clearDisplay();
          tulisTengah("ID 1-10", 25, 2);
          display.display();
          return;
        }

        bool sukses = (finger.deleteModel(id) == FINGERPRINT_OK);
        simpanNamaKeEEPROM(id, "");

        if (sukses) {
          bot.sendMessage(CHAT_ID, "🗑 ID " + String(id) + " berhasil dihapus.");
          display.clearDisplay();
          tulisTengah("ID Dihapus", 29, 1);
        } else {
          bot.sendMessage(CHAT_ID, "❌ Gagal menghapus ID " + String(id));
          display.clearDisplay();
          tulisTengah("Gagal Dihapus", 29, 1);
        }
        display.display();
        resetEnroll();
        continue;
      }  
    }
    numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  }
  lastCheckTelegram = millis();
}

// === ENROLL PROSES ===
void prosesEnroll() {
  switch (enrollState) {
    case 0:
      if (scanPertamae && finger.getImage() == FINGERPRINT_OK) {
        tampilkanGambar(FinPr_scan_bits, FinPr_scan_width, FinPr_scan_height, "Scan...");
        if (finger.image2Tz(1) == FINGERPRINT_OK) {
          scanPertamae = false;
          scanKeduae = true;
          enrollState = 1;
          tampilkanGambar(FinPr_start_bits, FinPr_start_width, FinPr_start_height, "Tempel");
          bot.sendMessage(CHAT_ID, "Lepas dan tempel lagi...");
          stateStartTime = millis();
          if (millis() - stateStartTime > 1000);
          waktuEnrollTimeout = millis();
          bunyiOK();
        }
      }
      break;

    case 1:
      if (scanKeduae && finger.getImage() == FINGERPRINT_OK) {
        tampilkanGambar(FinPr_scan_bits, FinPr_scan_width, FinPr_scan_height, "Scan...");
        if (finger.image2Tz(2) == FINGERPRINT_OK && finger.createModel() == FINGERPRINT_OK) {
          if (finger.storeModel(pendingEnrollID) == FINGERPRINT_OK) {
            simpanNamaKeEEPROM(pendingEnrollID, namaSementara);
            tampilkanGambar(FinPr_valid_bits, FinPr_valid_width, FinPr_valid_height, "Sukses");
            bot.sendMessage(CHAT_ID, "✅ ID " + String(pendingEnrollID) + " " + namaSementara + " disimpan");
            bunyiOK();
          }
        }
        resetEnroll();
      }
      break;

    default:
      resetEnroll();
      break;
  }

  if ((scanPertamae || scanKeduae) && millis() - waktuEnrollTimeout > 30000) {
    bot.sendMessage(CHAT_ID, "⏱ Timeout proses enroll. Silakan ulangi.");
    resetEnroll();
  }
}

// === RESET ENROLL STATE ===
void resetEnroll() {
  modeEnroll      = false;
  modeDelete      = false;
  menungguIDe     = false; 
  menungguIDd     = false;
  menungguNamae   = false;
  scanPertamae    = false;
  scanKeduae      = false;
  pendingEnrollID = -1;
  namaSementara   = "";
  enrollState     = 0;
  normal();
}

// === FUNGSI PENDUKUNG ===
void tampilkanGambar(const uint8_t *bitmap, uint8_t w, uint8_t h, String label) {
  display.clearDisplay();
  display.drawBitmap((SCREEN_WIDTH - w) / 2, 0, bitmap, w, h, WHITE);
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, SCREEN_HEIGHT - 10);
  display.print(label);
  display.display();
}

void tulisTengah(String teks, int y, int ukuran) {
  display.setTextSize(ukuran);
  int lebarHuruf = 6 * ukuran;
  int x = (SCREEN_WIDTH - teks.length() * lebarHuruf) / 2;
  display.setCursor(x, y);
  display.print(teks);
}

void bukaServo() {
  sg90.write(180);
  waktuBukaTerakhir = millis();
  servoTerbuka = true;
}

void kunciServo() {
  sg90.write(0);
  servoTerbuka = false;
  display.clearDisplay();
  tulisTengah("SAMPAI", 16, 2);
  tulisTengah("JUMPA", 34, 2);
  display.display();
}

void bunyiOK() {
  digitalWrite(PIN_BUZZER, HIGH); 
  delay(100);
  digitalWrite(PIN_BUZZER, LOW); 
  delay(100);
}

void bunyitidakOK() {
  for (int i = 0; i < 2; i++) {
    digitalWrite(PIN_BUZZER, HIGH); 
    delay(100);
    digitalWrite(PIN_BUZZER, LOW); 
    delay(100);
  }
}

void bunyiAlarm() {
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_BUZZER, HIGH); 
    delay(3000);
    digitalWrite(PIN_BUZZER, LOW); 
    delay(150);
  }
}

void tampilkanValid(int id) {
  tampilkanGambar(FinPr_valid_bits, FinPr_valid_width, FinPr_valid_height, "Valid");
  bunyiOK();
  salahCount = 0;
  bukaServo();
  display.clearDisplay();
  tulisTengah("HALO", 16, 2);
  String nama = (id >= 1 && id <= 10) ? getNamaByID(id) : bacaNamaDariEEPROM(id);
  tulisTengah(nama, 34, 2);
  display.display();
  if (!offlineMode) bot.sendMessage(CHAT_ID, "✅ Diakses oleh: " + nama, "Markdown");
  periksaIsiBrankas(id);
}

float bacaJarakCM() {
  return ultrasonic.convert(ultrasonic.timing(), Ultrasonic::CM);
}

void periksaIsiBrankas(int idUser) {
  float jarak = bacaJarakCM();
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  String nama = (idUser >= 1 && idUser <= 10) ? getNamaByID(idUser) : bacaNamaDariEEPROM(idUser);

  if (jarak <= ambangJarak) {
    if (!adaBarang) {
      adaBarang = true;
      pemilikBarangID = idUser;
      tulisTengah("Ada Barang", 24, 1);
      tulisTengah(nama, 41, 1);
      if (!offlineMode) bot.sendMessage(CHAT_ID, "📦 " + nama + " menaruh barang", "Markdown");
    } else if (pemilikBarangID == idUser) {
      tulisTengah("Ada Barang", 24, 1);
      tulisTengah(nama, 41, 1);
    } else {
      tulisTengah("Ada Barang", 24, 1);
      tulisTengah(getNamaByID(pemilikBarangID), 41, 1);
      String msg = "⚠ Barang milik " + getNamaByID(pemilikBarangID) + " dibuka oleh " + nama;
      if (!offlineMode) bot.sendMessage(CHAT_ID, msg, "Markdown");
}
  } else {
    adaBarang = false;
    pemilikBarangID = 0;
    tulisTengah("Tidak ada barang", 29, 1);
  }

  display.display();
}

void cekIR() {
  static bool menungguTutup = false;
  static unsigned long waktuMulaiTutup = 0;
  if (digitalRead(PIN_IR) == LOW) {
    if (!menungguTutup) {
      waktuMulaiTutup = millis();
      menungguTutup = true;
    }
    if (millis() - waktuMulaiTutup >= 3000) {
      kunciServo();
      menungguTutup = false;
      delay(1000);
    }
  } else {
    menungguTutup = false;
  }
}

void simpanNamaKeEEPROM(int id, String nama) {
  int startAddr = id * 12;
  for (int i = 0; i < 12; i++) {
    EEPROM.write(startAddr + i, i < nama.length() ? nama[i] : 0);
  }
  EEPROM.commit();
}

String bacaNamaDariEEPROM(int id) {
  int startAddr = id * 12;
  char nama[13];
  for (int i = 0; i < 12; i++) {
    nama[i] = EEPROM.read(startAddr + i);
  }
  nama[12] = '\0';
  return String(nama);
}

String getNamaByID(int id) {
  if (id == 1) return "ANDIKA";
  if (id == 2) return "NABIL";
  if (id == 3) return "HASBULLAH";
  return bacaNamaDariEEPROM(id);
}
