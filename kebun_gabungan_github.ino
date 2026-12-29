// =============================================================
//  Penyiram Otomatis + Solar Tracker (gabungan)
//  Board : Arduino Uno + Sensor Shield V5.0
//  Proyek: Kebun pintar - Sir Alif
// =============================================================

#include <Servo.h>

Servo sg90;

// ===================== KONFIGURASI PIN =====================
// --- Solar tracker (sama seperti kode tracker Sir) ---
const int LDR1      = A0;   // Kabel kuning
const int LDR2      = A1;   // Kabel orange
const int SERVO_PIN = 4;    // Signal servo tetap D4

// --- Penyiram ---
// DIUBAH: sensor tanah pindah dari A0 ke A2, karena A0 sudah dipakai LDR1
const int PIN_SENSOR_TANAH = A2;   // AOUT sensor tanah kapasitif v2.0
const int PIN_RELAY        = 7;    // IN relay (jumper relay di posisi H)

// Jumper relay di H: HIGH = relay nyala, LOW = relay mati
const int RELAY_NYALA = HIGH;
const int RELAY_MATI  = LOW;

// ===================== PENGATURAN SERVO =====================
const int SERVO_MIN     = 10;   // batas mekanik servo
const int SERVO_MAX     = 170;
const int LANGKAH_SERVO = 1;    // besar gerakan tiap kali tracking
const int TOLERANSI     = 30;   // selisih minimum LDR agar servo bergerak

// ===================== KALIBRASI SENSOR TANAH ===============
// Ganti dua angka ini setelah kalibrasi (lihat nilai "raw" di Serial Monitor)
const int NILAI_KERING = 600;   // raw saat sensor di udara / tanah kering
const int NILAI_BASAH  = 280;   // raw saat sensor dicelup air

// ===================== PENGATURAN PENYIRAMAN =================
const int BATAS_KERING = 35;                    // % : di bawah ini pompa nyala
const int BATAS_CUKUP  = 60;                    // % : di atas ini pompa berhenti
const unsigned long LAMA_SIRAM_MAKS    = 10000; // ms: pompa maksimal 10 detik sekali siram
const unsigned long JEDA_SETELAH_SIRAM = 30000; // ms: tunggu air meresap sebelum siram lagi
const unsigned long LAMA_SIRAM_MANUAL  = 3000;  // ms: siram manual lewat perintah 'p'

// ===================== JADWAL (millis) =====================
// DIUBAH: delay(100) di loop diganti jadwal millis supaya tracker
// dan penyiram bisa jalan bersamaan tanpa saling menunggu
const unsigned long INTERVAL_TRACKER = 100;   // ms: servo dicek tiap 0,1 detik
const unsigned long INTERVAL_TANAH   = 1000;  // ms: sensor tanah dibaca tiap 1 detik
const unsigned long INTERVAL_LAPORAN = 1000;  // ms: kirim laporan ke Serial tiap 1 detik

const int JUMLAH_SAMPEL = 10;   // jumlah sampel untuk rata-rata

// ===================== VARIABEL STATUS ======================
int posisiServo = 90;
int nilaiLDR1   = 0;
int nilaiLDR2   = 0;
const char* statusCahaya = "SEIMBANG";

bool pompaNyala = false;
bool modeManual = false;
unsigned long waktuMulaiSiram   = 0;
unsigned long waktuSelesaiSiram = 0;
unsigned long lamaSiramSaatIni  = 0;

int nilaiRawTanah = 0;
int persenTanah   = 0;

unsigned long waktuTrackerTerakhir = 0;
unsigned long waktuTanahTerakhir   = 0;
unsigned long waktuLaporanTerakhir = 0;

// ===================== FUNGSI SENSOR ======================
// Membaca pin analog beberapa kali lalu dirata-rata supaya stabil
int bacaAnalogRata(int pin) {
  long total = 0;
  for (int i = 0; i < JUMLAH_SAMPEL; i++) {
    total += analogRead(pin);
    delay(2);  // jeda sangat singkat antar sampel
  }
  return total / JUMLAH_SAMPEL;
}

int bacaLDR(int pin) {
  return bacaAnalogRata(pin);
}

int bacaKelembapanTanahRaw() {
  return bacaAnalogRata(PIN_SENSOR_TANAH);
}

// Ubah nilai raw tanah jadi persen (0% = kering, 100% = basah)
int ubahKePersen(int raw) {
  int persen = map(raw, NILAI_KERING, NILAI_BASAH, 0, 100);
  return constrain(persen, 0, 100);
}

// ===================== FUNGSI SOLAR TRACKER ================
// Logika sama dengan kode tracker Sir, hanya tanpa delay
void jalankanTracker() {
  nilaiLDR1 = bacaLDR(LDR1);
  nilaiLDR2 = bacaLDR(LDR2);

  int beda = abs(nilaiLDR1 - nilaiLDR2);

  if (beda <= TOLERANSI) {
    statusCahaya = "SEIMBANG";                        // servo diam
  } else if (nilaiLDR1 > nilaiLDR2) {
    posisiServo -= LANGKAH_SERVO;                     // bergerak ke arah LDR1
    statusCahaya = "LDR1 lebih terang";
  } else {
    posisiServo += LANGKAH_SERVO;                     // bergerak ke arah LDR2
    statusCahaya = "LDR2 lebih terang";
  }

  posisiServo = constrain(posisiServo, SERVO_MIN, SERVO_MAX);
  sg90.write(posisiServo);
}

// ===================== FUNGSI POMPA =======================
void nyalakanPompa(unsigned long lamaMs, bool manual) {
  digitalWrite(PIN_RELAY, RELAY_NYALA);
  pompaNyala       = true;
  modeManual       = manual;
  waktuMulaiSiram  = millis();
  lamaSiramSaatIni = lamaMs;
  Serial.println(manual ? ">> Pompa NYALA (manual)" : ">> Pompa NYALA (otomatis, tanah kering)");
}

void matikanPompa(const char* alasan) {
  digitalWrite(PIN_RELAY, RELAY_MATI);
  pompaNyala        = false;
  waktuSelesaiSiram = millis();
  Serial.print(">> Pompa MATI: ");
  Serial.println(alasan);
}

void jalankanPenyiram() {
  nilaiRawTanah = bacaKelembapanTanahRaw();
  persenTanah   = ubahKePersen(nilaiRawTanah);

  if (!pompaNyala) {
    bool sudahLewatJeda = (millis() - waktuSelesaiSiram >= JEDA_SETELAH_SIRAM);
    if (persenTanah < BATAS_KERING && sudahLewatJeda) {
      nyalakanPompa(LAMA_SIRAM_MAKS, false);
    }
  } else if (!modeManual && persenTanah >= BATAS_CUKUP) {
    matikanPompa("tanah sudah cukup basah");
  }
}

// ===================== FUNGSI PERINTAH SERIAL ==============
// 'p' = siram manual 3 detik, 's' = hentikan pompa
void cekPerintahSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'p' || c == 'P') {
    if (!pompaNyala) nyalakanPompa(LAMA_SIRAM_MANUAL, true);
  } else if (c == 's' || c == 'S') {
    if (pompaNyala) matikanPompa("dihentikan manual");
  }
}

// ===================== FUNGSI LAPORAN SERIAL ===============
// DIUBAH: laporan dicetak tiap 1 detik (bukan tiap 0,1 detik)
// supaya Serial Monitor tidak banjir dan mudah dibaca laptop
void kirimLaporan() {
  Serial.println("---------------------------------");

  Serial.print("Tanah   : ");
  Serial.print(persenTanah);
  Serial.print("% (raw ");
  Serial.print(nilaiRawTanah);
  Serial.println(")");

  Serial.print("Pompa   : ");
  Serial.println(pompaNyala ? "NYALA" : "MATI");

  Serial.print("LDR1 A0 : ");
  Serial.print(nilaiLDR1);
  Serial.print(" | LDR2 A1 : ");
  Serial.println(nilaiLDR2);

  Serial.print("Cahaya  : ");
  Serial.println(statusCahaya);

  Serial.print("Servo   : ");
  Serial.print(posisiServo);
  Serial.println(" derajat");

  // Peringatan sensor dari kode tracker asli
  if (nilaiLDR1 >= 1020) Serial.println("WARNING : LDR1 hampir 1023");
  if (nilaiLDR2 >= 1020) Serial.println("WARNING : LDR2 hampir 1023");
  if (nilaiLDR1 <= 3)    Serial.println("WARNING : LDR1 hampir 0");
  if (nilaiLDR2 <= 3)    Serial.println("WARNING : LDR2 hampir 0");

  // Baris data CSV untuk program laptop nanti:
  // DATA,rawTanah,persenTanah,pompa,ldr1,ldr2,servo
  Serial.print("DATA,");
  Serial.print(nilaiRawTanah); Serial.print(",");
  Serial.print(persenTanah);   Serial.print(",");
  Serial.print(pompaNyala ? 1 : 0); Serial.print(",");
  Serial.print(nilaiLDR1);     Serial.print(",");
  Serial.print(nilaiLDR2);     Serial.print(",");
  Serial.println(posisiServo);
}

// ===================== SETUP ==============================
void setup() {
  // DIUBAH: baud 9600 -> 115200, samakan dengan program penyiram
  Serial.begin(115200);

  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, RELAY_MATI);   // pastikan pompa mati saat mulai

  pinMode(LDR1, INPUT);
  pinMode(LDR2, INPUT);

  sg90.attach(SERVO_PIN);
  sg90.write(posisiServo);               // servo mulai di tengah (90 derajat)

  Serial.println();
  Serial.println("=================================");
  Serial.println("  KEBUN PINTAR: PENYIRAM + TRACKER");
  Serial.println("=================================");
  Serial.println("LDR1        : A0 / KUNING");
  Serial.println("LDR2        : A1 / ORANGE");
  Serial.println("SENSOR TANAH: A2");
  Serial.println("SERVO       : D4");
  Serial.println("RELAY       : D7");
  Serial.println("Perintah    : 'p' = siram 3 detik, 's' = stop pompa");
  Serial.println("Penyiraman otomatis aktif setelah 30 detik pertama.");
  Serial.println("=================================");
}

// ===================== LOOP ===============================
void loop() {
  unsigned long sekarang = millis();

  cekPerintahSerial();

  // Pengaman waktu: pompa tidak boleh nyala lebih lama dari batasnya
  if (pompaNyala && sekarang - waktuMulaiSiram >= lamaSiramSaatIni) {
    matikanPompa("batas waktu siram tercapai");
  }

  if (sekarang - waktuTrackerTerakhir >= INTERVAL_TRACKER) {
    waktuTrackerTerakhir = sekarang;
    jalankanTracker();
  }

  if (sekarang - waktuTanahTerakhir >= INTERVAL_TANAH) {
    waktuTanahTerakhir = sekarang;
    jalankanPenyiram();
  }

  if (sekarang - waktuLaporanTerakhir >= INTERVAL_LAPORAN) {
    waktuLaporanTerakhir = sekarang;
    kirimLaporan();
  }
}
