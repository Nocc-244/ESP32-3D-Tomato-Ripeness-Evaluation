#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_TCS34725.h>
#include <Adafruit_SGP30.h>
#include <Adafruit_BME280.h>

// ================= CẤU HÌNH WI-FI & MQTT =================
const char* ssid        = "Kocho";
const char* password    = "24042005";
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;
const char* mqtt_topic  = "cachua/status";

// ================= CHÂN ĐIỀU KHIỂN =================
const int LED_PIN = 2;   // LED luôn bật

WiFiClient espClient;
PubSubClient client(espClient);

// Khởi tạo 3 cảm biến
Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_600MS, TCS34725_GAIN_1X);
Adafruit_SGP30 sgp;
Adafruit_BME280 bme;

bool tcsOk = false;
bool sgpOk = false;
bool bmeOk = false;

// Hàm phân loại độ chín cà chua (Accuracy: 92.31%)
String predictTomatoRipeness(float RG_ratio, float TVOC, float Clear, float eCO2) {
  // Nếu TVOC bằng 0 -> phân loại là nền (chưa có cà chua)
  if (TVOC <= 0.0f) {
    return "Nen";
  }

  if (RG_ratio <= 1.74f) {
    if (Clear <= 637.50f) {
      if (eCO2 <= 415.50f) {
        return "Ca chua Uong";
      } else {
        if (TVOC <= 224.50f) {
          return "Ca chua Xanh";
        } else {
          return "Ca chua Uong";
        }
      }
    } else {
      return "Ca chua Uong";
    }
  } else {
    if (Clear <= 121.00f) {
      if (TVOC <= 12.00f) {
        if (RG_ratio <= 3.01f) {
          return "Ca chua Hong/Qua chin";
        } else {
          return "Ca chua Chin do";
        }
      } else {
        return "Ca chua Chin do";
      }
    } else {
      if (RG_ratio <= 3.05f) {
        return "Ca chua Hong/Qua chin";
      } else {
        if (Clear <= 193.50f) {
          return "Ca chua Uong";
        } else {
          return "Ca chua Chin do";
        }
      }
    }
  }
}

void setup_wifi() {
  delay(10);
  Serial.print("Dang ket noi Wi-Fi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n[OK] Da ket noi Wi-Fi! IP ESP32: ");
  Serial.println(WiFi.localIP());
}

void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("Dang ket noi MQTT HiveMQ...");
    String clientId = "ESP32-CaChua-";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println(" [OK] Thanh cong!");
    } else {
      Serial.print(" [LOI] rc=");
      Serial.print(client.state());
      Serial.println(" - thu lai sau 2 giay");
      delay(2000);
    }
  }
}

void publishToNodeRed(float rg_ratio, uint16_t tvoc, uint16_t eco2, float temp, float hum, String ketQua) {
  if (!client.connected()) {
    reconnectMQTT();
  }
  client.loop();

  String payload = "{";
  payload += "\"rg\":" + String(rg_ratio, 2) + ",";
  payload += "\"tvoc\":" + String(tvoc) + ",";
  payload += "\"eco2\":" + String(eco2) + ",";
  payload += "\"temp\":" + String(temp, 1) + ",";
  payload += "\"hum\":" + String(hum, 1) + ",";
  payload += "\"label\":\"" + ketQua + "\",";
  payload += "\"led\":\"BAT\",";
  payload += "\"fan\":\"Thu cong (5V VIN)\"";
  payload += "}";

  client.publish(mqtt_topic, payload.c_str());
  Serial.println("Da gui MQTT: " + payload);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  Wire.setTimeOut(50);

  // LED luôn bật ngay khi khởi động
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);

  delay(500);
  Serial.println("\n=== KHOI DONG HE THONG PHAN LOAI CA CHUA ===");

  if (tcs.begin()) {
    tcs.setInterrupt(false);
    tcsOk = true;
    Serial.println("OK: TCS34725");
  } else {
    Serial.println("LOI: Khong tim thay TCS34725!");
  }

  if (sgp.begin()) {
    sgpOk = true;
    Serial.println("OK: SGP30");
  } else {
    Serial.println("LOI: Khong tim thay SGP30!");
  }

  if (bme.begin(0x76) || bme.begin(0x77)) {
    bmeOk = true;
    Serial.println("OK: BME280");
  } else {
    Serial.println("LOI: Khong tim thay BME280!");
  }

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  uint16_t r = 0, g = 0, b = 0, c = 0;
  uint16_t tvoc = 0, eco2 = 0;
  float temp = 0.0f, hum = 0.0f;

  if (tcsOk) {
    tcs.setInterrupt(false);
    tcs.getRawData(&r, &g, &b, &c);
  }

  if (sgpOk && sgp.IAQmeasure()) {
    tvoc = sgp.TVOC;
    eco2 = sgp.eCO2;
  }

  if (bmeOk) {
    temp = bme.readTemperature();
    hum = bme.readHumidity();
  }

  float rg_ratio = (g > 0) ? ((float)r / (float)g) : 0.0f;

  String ketQua = "Loi cam bien";
  if (tcsOk && sgpOk && c > 0) {
    ketQua = predictTomatoRipeness(rg_ratio, (float)tvoc, (float)c, (float)eco2);
  }

  // Đảm bảo LED luôn giữ trạng thái bật
  digitalWrite(LED_PIN, HIGH);

  // Gửi đủ 8 thông số lên Node-RED
  publishToNodeRed(rg_ratio, tvoc, eco2, temp, hum, ketQua);

  delay(2000);
}