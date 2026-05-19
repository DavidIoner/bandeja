#include <WiFi.h>
#include <PubSubClient.h>
#include "HX711.h"
#include <time.h>  // <-- Para NTP e timestamp real

// ---- WIFI ----
const char* WIFI_SSID_2 = "Orion*Fibra_David";
const char* WIFI_PASSWORD_2 = "ioner004";
const char* WIFI_SSID_1 = "david";
const char* WIFI_PASSWORD_1 = "123quatro";

const int MAX_ATTEMPTS = 20;

// ---- MQTT ----
const char* MQTT_BROKER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;

WiFiClient espClient;
PubSubClient mqttClient(espClient);
String mac;

// ---- MUX e HX711 ----
const int MUX_S0 = 19;
const int MUX_S1 = 18;
const int MUX_S2 = 17;
const int MUX_S3 = 16;

const int HX_DATA = 35;
const int HX_SCK  = 14;

HX711 scale;

const int CH_A = 2;
const int CH_B = 6;

float cal_A = -214473.56250;
float cal_B = -208422.95313;

long offset_A = 0;
long offset_B = 0;

// ---- Funções auxiliares ----
void selectMux(int ch) {
  digitalWrite(MUX_S0, ch & 1);
  digitalWrite(MUX_S1, (ch >> 1) & 1);
  digitalWrite(MUX_S2, (ch >> 2) & 1);
  digitalWrite(MUX_S3, (ch >> 3) & 1);
  delayMicroseconds(50);
}

long readRaw(int channel) {
  selectMux(channel);
  delay(30);
  return scale.read();
}

// ---- WIFI ----
void connectWiFi() {
  Serial.println("Conectando ao WiFi primário...");
  WiFi.begin(WIFI_SSID_1, WIFI_PASSWORD_1);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < MAX_ATTEMPTS) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  // Se falhou, tenta o secundário
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nFalha ao conectar no WiFi primário.");
    Serial.println("Tentando WiFi secundário...");

    WiFi.begin(WIFI_SSID_2, WIFI_PASSWORD_2);
    attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < MAX_ATTEMPTS) {
      delay(500);
      Serial.print(".");
      attempts++;
    }
  }

  // Resultado final
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi conectado!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    String mac = WiFi.macAddress();
    Serial.print("MAC: ");
    Serial.println(mac);
  } else {
    Serial.println("\nFalha ao conectar em ambas as redes WiFi.");
  }
}

// ---- MQTT ----
void connectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Conectando ao broker MQTT...");
    if (mqttClient.connect(mac.c_str())) {
      Serial.println(" conectado!");
    } else {
      Serial.print(" falhou, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" tentando novamente...");
      delay(2000);
    }
  }
}

// ---- NTP ----
void syncTime() {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov"); // UTC
  Serial.print("Sincronizando hora via NTP");
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nHora sincronizada!");
}

// ---- Obtém timestamp atual (epoch em segundos) ----
unsigned long getTimestamp() {
  time_t now;
  time(&now);
  return now;
}

// ---- SETUP ----
void setup() {
  Serial.begin(115200);

  pinMode(MUX_S0, OUTPUT);
  pinMode(MUX_S1, OUTPUT);
  pinMode(MUX_S2, OUTPUT);
  pinMode(MUX_S3, OUTPUT);

  scale.begin(HX_DATA, HX_SCK);

  connectWiFi();
  mac = "AA:AB:CC:DD:EE:01";
  syncTime();

  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  connectMQTT();

  Serial.println("Calibrando (sem peso)...");
  offset_A = readRaw(CH_A);
  offset_B = readRaw(CH_B);
  Serial.println("Pronto!");
}

// ---- LOOP ----
void loop() {
  if (!mqttClient.connected()) {
    connectMQTT();
  }
  mqttClient.loop();

  long rawA = readRaw(CH_A);
  long rawB = readRaw(CH_B);

  float pesoA = (float)(rawA - offset_A) / cal_A;
  float pesoB = (float)(rawB - offset_B) / cal_B;

  unsigned long timestamp = getTimestamp();

  // JSON payload
  String topic = "devices/" + mac + "/weight";
  String payload = "{\"weights\": [" + String(pesoA, 3) + "," + String(pesoB, 3) + "], \"timestamp\": " + String(timestamp) + "}";

  mqttClient.publish(topic.c_str(), payload.c_str());

  Serial.print("Publicou: ");
  Serial.println(payload);

  delay(1000);
}
