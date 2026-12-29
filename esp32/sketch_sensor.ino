#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <DHT.h>

const char* ssid = "";
const char* password = "";

const char* supabaseUrl = "https://dvnlyjntxuxogzoqofop.supabase.co/rest/v1/sensor_data";

const char* supabaseKey = "sb_publishable_sAoaCbvQOnkajnq_RIH0GA_SAmaXz64";

#define DHTPIN 33
#define DHTTYPE DHT11

#define MQ2_PIN 32
#define BUZZER_PIN 25

#define BATAS_SUHU 35.0
#define BATAS_GAS 1500

DHT dht(DHTPIN, DHTTYPE);

// interval pengiriman data ke supabase
unsigned long previousMillis = 0;
const unsigned long interval = 10000;

// koneksi wifi
void connectWiFi() {
  WiFi.begin(ssid, password);
  Serial.print("Menghubungkan WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Terhubung!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

// mengirim data ke supabase

void sendToSupabase(float suhu,
                    float kelembapan,
                    int nilaigas) {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi terputus!");
    return;
  }
  
  WiFiClientSecure client;

  client.setInsecure();

  HTTPClient http;

  if (!http.begin(client, supabaseUrl)) {
    Serial.println("Gagal memulai koneksi HTTP!");
    return;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("apikey", supabaseKey);
  http.addHeader("Authorization",
                 String("Bearer ") + supabaseKey);

  String jsonData = "{";
  jsonData += "\"suhu\":" + String(suhu, 2) + ",";
  jsonData += "\"kelembapan\":" + String(kelembapan, 2) + ",";
  jsonData += "\"nilaigas\":" + String(nilaigas);
  jsonData += "}";

  Serial.println("\n========== SUPABASE ==========");
  Serial.println("Mengirim data:");
  Serial.println(jsonData);

  int httpResponseCode = http.POST(jsonData);

  Serial.print("HTTP Response: ");
  Serial.println(httpResponseCode);

  if (httpResponseCode >= 200 &&
      httpResponseCode < 300) {

    Serial.println("Data berhasil disimpan!");

    String response = http.getString();

    if (response.length() > 0) {
      Serial.println(response);
    }

  } else {
    Serial.println("Gagal menyimpan data!");

    if (httpResponseCode > 0) {
      Serial.println(http.getString());
    }
  }
  Serial.println("==============================");
  http.end();
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(MQ2_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  connectWiFi();

  Serial.println("\n================================");
  Serial.println("       DETEKSI SUHU DAN GAS");
  Serial.println("================================");

  delay(2000);
}

void loop() {
// Membaca sensor
  float suhu = dht.readTemperature();
  float kelembapan = dht.readHumidity();
  int nilaigas = analogRead(MQ2_PIN);

// tampilan hasil sensor
  Serial.println("\n========== HASIL SENSOR ==========");
  if (isnan(suhu) || isnan(kelembapan)) {
    Serial.println("DHT22      : GAGAL DIBACA");
  } else {
    Serial.print("Suhu       : ");
    Serial.print(suhu);
    Serial.println(" °C");

    Serial.print("Kelembapan : ");
    Serial.print(kelembapan);
    Serial.println(" %");
  }

  Serial.print("Gas MQ2    : ");
  Serial.println(nilaigas);

// periksa kondisi bahaya
  bool suhuBahaya =
      !isnan(suhu) && suhu >= BATAS_SUHU;

  bool gasBahaya =
      nilaigas >= BATAS_GAS;

  if (suhuBahaya || gasBahaya) {
    digitalWrite(BUZZER_PIN, HIGH);
    Serial.println("STATUS     : BAHAYA!");

    if (suhuBahaya) {
      Serial.println("PERINGATAN : SUHU TINGGI!");
    }

    if (gasBahaya) {
      Serial.println("PERINGATAN : GAS TERDETEKSI!");
    }
  } else {
    digitalWrite(BUZZER_PIN, LOW);
    Serial.println("STATUS     : AMAN");
    Serial.println("Kondisi lingkungan normal.");
  }
  Serial.println("==================================");

// mengirim data setiap 10 detik
  if (millis() - previousMillis >= interval) {
    previousMillis = millis();

    if (!isnan(suhu) && !isnan(kelembapan)) {
      sendToSupabase(
        suhu,
        kelembapan,
        nilaigas
      );
    } else {
      Serial.println("DHT22 gagal dibaca!");
      Serial.println("Data tidak dikirim ke Supabase.");
    }
  }
  delay(2000);
}