#define BLYNK_PRINT Serial
#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_DEVICE_NAME "Tempat Sampah Cerdas"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>

// --- KREDENSIAL PENGGUNA ---
char auth[] = "YOUR_BLYNK_AUTH_TOKEN";
char ssid[] = "NAMA_WIFI_ANDA";
char pass[] = "PASSWORD_WIFI_ANDA";

// --- KONFIGURASI PIN ---
const int PIN_TRIG = 13;
const int PIN_ECHO = 12;
const int PIN_SERVO = 18;
const int PIN_LED_R = 25;
const int PIN_LED_G = 26;
const int PIN_LED_B = 27;

// --- KONFIGURASI FISIK TEMPAT SAMPAH (WAJIB DISESUAIKAN!) ---
const int TINGGI_TEMPAT_SAMPAH_CM = 30; // Ukur tinggi total dari sensor ke dasar

// --- KONFIGURASI DEEP SLEEP ---
// ESP32 akan bangun setiap 1 jam (3600e6 microseconds)
// Untuk testing, gunakan nilai lebih kecil, misal 60e6 (1 menit)
#define WAKTU_TIDUR_US 3600e6 

Servo servoTutup;

void setup() {
  Serial.begin(115200);
  
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_B, OUTPUT);
  servoTutup.attach(PIN_SERVO);
  
  servoTutup.write(0); // Posisi tutup tertutup
  setLEDColor(0, 255, 0); // Warna hijau saat mulai

  // Koneksi ke Blynk
  Blynk.begin(auth, ssid, pass);

  // --- PROSES UTAMA ---
  int levelKeterisian = ukurKeterisian();
  Blynk.virtualWrite(V0, levelKeterisian);

  // Kirim notifikasi jika penuh
  if (levelKeterisian > 85) {
    Blynk.logEvent("sampah_penuh", "Tempat Sampah di Lobi perlu dikosongkan!");
    setLEDColor(255, 0, 0); // Merah
  } else if (levelKeterisian > 50) {
    setLEDColor(255, 255, 0); // Kuning
  } else {
    setLEDColor(0, 255, 0); // Hijau
  }

  // Sinkronisasi data dengan server Blynk, beri waktu 5 detik
  Blynk.run();
  delay(5000); 

  // --- PERINTAH UNTUK TIDUR ---
  Serial.println("Mengirim data selesai. Masuk ke mode deep sleep...");
  esp_sleep_enable_timer_wakeup(WAKTU_TIDUR_US);
  esp_deep_sleep_start();
}

void loop() {
  // Loop ini tidak akan pernah dijalankan karena ESP32
  // akan langsung masuk ke mode deep sleep setelah setup selesai.
}

// --- FUNGSI-FUNGSI BANTUAN ---

int ukurKeterisian() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_G, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  
  long durasi = pulseIn(PIN_ECHO, HIGH, 30000); // Timeout 30ms
  long jarak = durasi * 0.034 / 2;

  if (jarak <= 0 || jarak > TINGGI_TEMPAT_SAMPAH_CM) {
    return 0; // Anggap kosong jika pembacaan aneh
  }

  int persentase = 100 * (float(TINGGI_TEMPAT_SAMPAH_CM - jarak) / TINGGI_TEMPAT_SAMPAH_CM);
  return persentase > 100 ? 100 : persentase;
}

void setLEDColor(int r, int g, int b) {
  digitalWrite(PIN_LED_R, r > 0 ? HIGH : LOW);
  digitalWrite(PIN_LED_G, g > 0 ? HIGH : LOW);
  digitalWrite(PIN_LED_B, b > 0 ? HIGH : LOW);
}

// Fungsi ini hanya untuk demo, karena dengan deep sleep, 
// ESP32 tidak bisa menerima perintah real-time.
// Untuk mengaktifkannya, hapus bagian deep sleep.
BLYNK_WRITE(V2) {
  if(param.asInt() == 1) {
    servoTutup.write(90); // Buka
    delay(3000);
    servoTutup.write(0);  // Tutup
  }
}
