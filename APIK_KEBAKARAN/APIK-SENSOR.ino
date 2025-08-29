#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ESP8266HTTPClient.h>
#include <WiFiManager.h>

// MQTT config
const char* mqtt_server = "195.35.23.135";
const int mqtt_port = 1883;
const char* mqtt_user = "/vh_jojoalvin:jojo_alvin";
const char* mqtt_pass = "77665544";
const char* mqtt_topic = "RK.SENSORGAS";

// Telegram config
const String BOTtoken = "7700338491:AAE5p09D24KC5wcmUueKR_c21_R5iG3wPcg"; // AMBIL DARI TOKEN BOT DARI BOTFATHER
const String CHAT_ID = "7664896355";  // AMBIL DARI ID CEK LEWAT @userinfobot di telegram

#define MQ2_PIN A0

WiFiClient wifiClient;               // client non-SSL untuk MQTT
WiFiClientSecure secureClient;      // client SSL untuk Telegram HTTPS
PubSubClient mqttClient(wifiClient);

unsigned long lastTelegram = 0;
const unsigned long interval = 2000; // delay 1 menit

void setup_wifi() {
  WiFiManager wifiManager;
  if (!wifiManager.autoConnect("APIK - DETECTOR")) {
    Serial.println("Gagal terhubung, mereset...");
    delay(3000);
    ESP.restart();
  }
  Serial.println("Terhubung ke Wi-Fi");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!mqttClient.connected()) {
    Serial.print("Menghubungkan ke MQTT...");
    if (mqttClient.connect("ESP8266Client", mqtt_user, mqtt_pass)) {
      Serial.println("Terhubung ke RabbitMQ");
    } else {
      Serial.print("Gagal, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" -> coba lagi dalam 5 detik");
      delay(5000);
    }
  }
}

// URL encode sederhana untuk pesan Telegram
String urlEncode(const String &msg) {
  String encoded = "";
  char c;
  char bufHex[5];
  for (int i = 0; i < msg.length(); i++) {
    c = msg.charAt(i);
    if (('a' <= c && c <= 'z') ||
        ('A' <= c && c <= 'Z') ||
        ('0' <= c && c <= '9')) {
      encoded += c;
    } else if (c == ' ') {
      encoded += "%20";
    } else {
      sprintf(bufHex, "%%%02X", c);
      encoded += bufHex;
    }
  }
  return encoded;
}

void sendTelegramMessage(int gasValue) {
  if (WiFi.status() == WL_CONNECTED) {
    secureClient.setInsecure();  // Bypass sertifikat SSL

    HTTPClient http;
    String message = "⚠️ Peringatan dari APIK!! Gas terdeteksi dengan nilai: " + String(gasValue);
    String encodedMessage = urlEncode(message);
    String url = "https://api.telegram.org/bot" + BOTtoken + "/sendMessage?chat_id=" + CHAT_ID + "&text=" + encodedMessage;

    http.begin(secureClient, url);
    int httpCode = http.GET();
    if (httpCode == 200) {
      Serial.println("Notifikasi Telegram terkirim");
    } else {
      Serial.print("Gagal kirim Telegram, code: ");
      Serial.println(httpCode);
    }
    http.end();
  }
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  mqttClient.setServer(mqtt_server, mqtt_port);
  pinMode(MQ2_PIN, INPUT);
}

void loop() {
  if (!mqttClient.connected()) reconnect();
  mqttClient.loop();

  int gasValue = analogRead(MQ2_PIN);
  Serial.print("Nilai Gas MQ-2: ");
  Serial.println(gasValue);

  if (mqttClient.publish(mqtt_topic, String(gasValue).c_str())) {
    Serial.println("Data gas terkirim ke MQTT");
  } else {
    Serial.println("Gagal mengirim data ke MQTT");
  }

  if (gasValue > 100 && millis() - lastTelegram > interval) {
    sendTelegramMessage(gasValue);
    lastTelegram = millis();
  }
  delay(2000);
}
