#define PIN_TMP36 A0
#define PIN_BUTTON 2
#define PIN_LED_GREEN 6
#define PIN_LED_BLUE 7
#define PIN_LED_RED 8
#define PIN_BUZZER 9
#define PIN_AC 10

#define MAX_SAMPEL 6
#define MAX_LOG 10
#define INTERVAL_SAMPEL 5000UL
#define INTERVAL_DEBOUNCE 200UL

struct LogBatch {
  char status[24];
  char aksiAC[40];
  float rataSuhu;
  unsigned long waktuDetik;
};

struct CircularSuhuQueue {
  float data[MAX_SAMPEL];
  int front, rear, count;
  float total;

  void init() { front = rear = count = 0; total = 0.0f; }
  bool isEmpty() const { return count == 0; }
  bool isFull() const { return count == MAX_SAMPEL; }
  float rataRata() const { return count == 0 ? 0.0f : total / (float)count; }
  void clear() { init(); }

  bool enqueue(float nilai) {
    if (isFull()) return false;
    data[rear] = nilai;
    rear = (rear + 1) % MAX_SAMPEL;
    count++;
    total += nilai;
    return true;
  }
};

CircularSuhuQueue suhuQueue;
LogBatch riwayat[MAX_LOG];
int jumlahRiwayat = 0;

bool sistemAktif = true;
int lastButtonState = HIGH;
unsigned long lastDebounceTime = 0, lastSampleTime = 0;

void salinTeks(char* dst, const char* src, int cap) {
  int i = 0;
  while (i < cap - 1 && src[i] != '\0') { dst[i] = src[i]; i++; }
  dst[i] = '\0';
}

void simpanRiwayat(const char* status, const char* aksiAC, float rataSuhu, unsigned long detik) {
  int idx = jumlahRiwayat;
  if (jumlahRiwayat < MAX_LOG) jumlahRiwayat++;
  else {
    for (int i = 0; i < MAX_LOG - 1; i++) riwayat[i] = riwayat[i + 1];
    idx = MAX_LOG - 1;
  }
  salinTeks(riwayat[idx].status, status, sizeof(riwayat[idx].status));
  salinTeks(riwayat[idx].aksiAC, aksiAC, sizeof(riwayat[idx].aksiAC));
  riwayat[idx].rataSuhu = rataSuhu;
  riwayat[idx].waktuDetik = detik;
}

float bacaSuhuTMP36() {
  float v = (analogRead(PIN_TMP36) * 5.0f) / 1023.0f;
  return (v - 0.5f) * 100.0f;
}

void matikanOutput() {
  digitalWrite(PIN_LED_GREEN, LOW);
  digitalWrite(PIN_LED_BLUE, LOW);
  digitalWrite(PIN_LED_RED, LOW);
  digitalWrite(PIN_AC, LOW);
  noTone(PIN_BUZZER);
  digitalWrite(PIN_BUZZER, LOW);
}

void terapkanKondisiSuhu(float rata) {
  unsigned long detik = millis() / 1000UL;
  matikanOutput();
  Serial.print(F("[PERIODE SELESAI] Rata-rata: "));
  Serial.print(rata, 2);
  Serial.print(F(" C | "));

  if (rata < 22.0f) {
    digitalWrite(PIN_LED_BLUE, HIGH);
    simpanRiwayat("DINGIN", "Matikan AC atau naikin suhunya", rata, detik);
    Serial.println(F("Dingin banget, matiin AC atau naikin suhunya ya"));
  } else if (rata <= 28.0f) {
    digitalWrite(PIN_LED_GREEN, HIGH);
    simpanRiwayat("NORMAL", "Suhu udah pas", rata, detik);
    Serial.println(F("Suhu ruangan normal dan nyaman"));
  } else {
    digitalWrite(PIN_LED_RED, HIGH);
    digitalWrite(PIN_AC, HIGH);
    tone(PIN_BUZZER, 1000, 600);
    simpanRiwayat("PANAS", "Nyalain AC atau turunin suhunya", rata, detik);
    Serial.println(F("BUZZER BUNYI!!, nyalain AC atau turunin suhunya"));
  }
}

void cekTombol() {
  int reading = digitalRead(PIN_BUTTON);
  unsigned long now = millis();
  if (reading != lastButtonState && (now - lastDebounceTime) > INTERVAL_DEBOUNCE) {
    lastDebounceTime = now;
    if (lastButtonState == HIGH && reading == LOW) {
      sistemAktif = !sistemAktif;
      unsigned long detik = now / 1000UL;
      suhuQueue.clear();
      if (sistemAktif) {
        lastSampleTime = now;
        simpanRiwayat("SISTEM ON", "Mulai Membaca", 0.0f, detik);
        Serial.println(F("[TOMBOL] Sistem Menyala lagi, antrian sudah di-reset."));
      } else {
        matikanOutput();
        simpanRiwayat("SISTEM OFF", "Sistem Dimatikan", 0.0f, detik);
        Serial.println(F("[TOMBOL] Sistem di istirahatkan."));
      }
    }
  }
  lastButtonState = reading;
}

void setup() {
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_BLUE, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_AC, OUTPUT);
  matikanOutput();
  suhuQueue.init();
  Serial.begin(9600);
  Serial.println(F("Sistem Pemantau Suhu Ruangan (Circular Queue + Struct)"));
  lastSampleTime = millis();
}

void loop() {
  cekTombol();
  if (!sistemAktif) return;

  unsigned long now = millis();
  if (now - lastSampleTime >= INTERVAL_SAMPEL) {
    lastSampleTime = now;
    float suhu = bacaSuhuTMP36();
    if (suhuQueue.enqueue(suhu)) {
      Serial.print(F("[QUEUE] Sampel "));
      Serial.print(suhuQueue.count);
      Serial.print(F("/"));
      Serial.print(MAX_SAMPEL);
      Serial.print(F(": "));
      Serial.print(suhu, 2);
      Serial.println(F(" C"));
    }
    if (suhuQueue.isFull()) {
      terapkanKondisiSuhu(suhuQueue.rataRata());
      suhuQueue.clear();
    }
  }
}