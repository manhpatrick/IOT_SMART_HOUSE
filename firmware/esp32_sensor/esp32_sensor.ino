#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Preferences.h>
#include <time.h>
#include "secrets.h"

// ================= CẤU HÌNH CHÂN PHẦN CỨNG =================
#define DHTPIN        16
#define DHTTYPE       DHT11
#define MQ2_PIN       34
#define LDR_PIN       35
#define RELAY_FAN_PIN 23
#define BUZZER_PIN    18
#define LED_PIN       19

#define RELAY_ON      HIGH
#define RELAY_OFF     LOW

#define FIRMWARE_VER  "1.0.0"

// ================= ĐỐI TƯỢNG & BIẾN TOÀN CỤC =================
DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);
Preferences prefs;

// Cấu hình mặc định (đồng bộ từ NODO Backend)
String mode = "AUTO";
float fanOn = 30.0;
float fanOff = 27.0;
float temperatureAlert = 38.0;
int gasThreshold = 1200;
int gasClearThreshold = 1000;
int lightOn = 30;
int lightOff = 45;

// Trạng thái thiết bị chấp hành
bool fanState = false;
bool buzzerState = false;
bool lightState = false;
bool gasAlarmActive = false;

// Ghi đè thủ công vô thời hạn (giữ nguyên cho đến khi người dùng bấm đổi lại hoặc lưu cấu hình AUTO)
bool manualFanLock = false;
bool manualLightLock = false;
bool manualBuzzerLock = false;

// Định danh phiên khởi động & bộ đếm bản tin
String bootId = "";
unsigned long seqCounter = 0;
unsigned long lastTelemetryMs = 0;
unsigned long lastSensorReadMs = 0;

float currentTemp = 28.0;
float currentHum = 65.0;
int currentLightPercent = 50;
int currentGasRaw = 400;
bool dhtFault = false;

// ================= HÀM ĐỒNG BỘ THỜI GIAN ISO-8601 =================
void setupTime() {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.print("Dang dong bo gio NTP");
  struct tm timeinfo;
  int retry = 0;
  while (!getLocalTime(&timeinfo) && retry < 20) {
    delay(500);
    Serial.print(".");
    retry++;
  }
  Serial.println(retry < 20 ? " OK!" : " Timeout!");
}

String getIsoTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "2026-11-15T08:00:00Z";
  }
  char buf[30];
  strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  return String(buf);
}

// ================= LƯU / TẢI CẤU HÌNH NVS =================
void loadConfig() {
  prefs.begin("nodo-cfg", true);
  mode = prefs.getString("mode", "AUTO");
  fanOn = prefs.getFloat("fanOn", 30.0);
  fanOff = prefs.getFloat("fanOff", 27.0);
  temperatureAlert = prefs.getFloat("tempAlert", 38.0);
  gasThreshold = prefs.getInt("gasThresh", 1200);
  gasClearThreshold = prefs.getInt("gasClear", 1000);
  lightOn = prefs.getInt("lightOn", 30);
  lightOff = prefs.getInt("lightOff", 45);
  prefs.end();
}

void saveConfig() {
  prefs.begin("nodo-cfg", false);
  prefs.putString("mode", mode);
  prefs.putFloat("fanOn", fanOn);
  prefs.putFloat("fanOff", fanOff);
  prefs.putFloat("tempAlert", temperatureAlert);
  prefs.putInt("gasThresh", gasThreshold);
  prefs.putInt("gasClear", gasClearThreshold);
  prefs.putInt("lightOn", lightOn);
  prefs.putInt("lightOff", lightOff);
  prefs.end();
}

// ================= ĐIỀU KHIỂN PHẦN CỨNG =================
void applyOutputs() {
  digitalWrite(RELAY_FAN_PIN, fanState ? RELAY_ON : RELAY_OFF);
  digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
  digitalWrite(LED_PIN, lightState ? HIGH : LOW);
}

void readSensors() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t) && !isnan(h) && t >= -40.0 && t <= 80.0 && h >= 0.0 && h <= 100.0) {
    currentTemp = round(t * 10.0) / 10.0;
    currentHum = round(h * 10.0) / 10.0;
    dhtFault = false;
  } else {
    dhtFault = true;
  }

  int ldrRaw = analogRead(LDR_PIN);
  currentLightPercent = constrain(map(ldrRaw, 0, 4095, 100, 0), 0, 100);
  currentGasRaw = constrain(analogRead(MQ2_PIN), 0, 4095);
}

void evaluateAutomation() {
  // 1. Đánh giá cảnh báo Gas có trễ (Hysteresis)
  if (currentGasRaw >= gasThreshold) {
    gasAlarmActive = true;
  } else if (gasAlarmActive && currentGasRaw <= gasClearThreshold) {
    gasAlarmActive = false;
  }

  // 2. Logic tự động khi ở chế độ AUTO và đầu ra chưa bị người dùng khóa thủ công
  if (mode == "AUTO") {
    if (!manualFanLock) {
      if (currentTemp >= fanOn) fanState = true;
      else if (currentTemp <= fanOff) fanState = false;
    }

    if (!manualLightLock) {
      if (currentLightPercent <= lightOn) lightState = true;
      else if (currentLightPercent >= lightOff) lightState = false;
    }

    if (!manualBuzzerLock) {
      buzzerState = false;
    }
  }

  // 3. Ưu tiên an toàn cao nhất (Safety Override)
  if (currentTemp >= temperatureAlert) {
    fanState = true;
    buzzerState = true;
  }
  if (gasAlarmActive) {
    buzzerState = true;
  }

  applyOutputs();
}

// ================= GỬI BẢN TIN MQTT ĐÚNG SCHEMA =================
void publishStatus(bool isOnline) {
  StaticJsonDocument<192> doc;
  doc["online"] = isOnline;
  doc["firmware"] = FIRMWARE_VER;
  if (dhtFault) {
    doc["fault"] = "Cam bien DHT11 khong phan hoi";
  } else {
    doc["fault"] = nullptr;
  }

  char payload[192];
  serializeJson(doc, payload);
  client.publish(TOPIC_STATUS, payload, true);
}

void publishAck(const char* commandId, const char* status, const char* message) {
  StaticJsonDocument<384> doc;
  doc["commandId"] = commandId;
  doc["status"] = status;
  doc["message"] = message;

  JsonObject state = doc.createNestedObject("state");
  state["fan"] = fanState;
  state["buzzer"] = buzzerState;
  state["light"] = lightState;
  state["mode"] = mode;

  char payload[384];
  serializeJson(doc, payload);
  client.publish(TOPIC_ACK, payload, false);
}

void publishTelemetry() {
  StaticJsonDocument<512> doc;
  doc["deviceId"] = DEVICE_ID;
  doc["bootId"] = bootId;
  doc["seq"] = seqCounter++;
  doc["timestamp"] = getIsoTimestamp();

  JsonObject readings = doc.createNestedObject("readings");
  readings["temperature"] = currentTemp;
  readings["humidity"] = currentHum;
  readings["lightPercent"] = currentLightPercent;
  readings["gasRaw"] = currentGasRaw;

  JsonObject state = doc.createNestedObject("state");
  state["fan"] = fanState;
  state["buzzer"] = buzzerState;
  state["light"] = lightState;
  state["mode"] = mode;

  char payload[512];
  serializeJson(doc, payload);
  bool ok = client.publish(TOPIC_TELEMETRY, payload, false);
  Serial.print(ok ? "[Telemetry OK] " : "[Telemetry FAIL] ");
  Serial.println(payload);
}

// ================= NHẬN LỆNH & CẤU HÌNH TỪ WEB =================
void mqttCallback(char* topic, byte* message, unsigned int length) {
  StaticJsonDocument<512> doc;
  DeserializationError err = deserializeJson(doc, message, length);
  if (err) {
    Serial.println("[MQTT] Loi parse JSON");
    return;
  }

  const char* commandId = doc["commandId"] | "";
  const char* kind = doc["kind"] | "";
  JsonObject payload = doc["payload"];

  if (String(kind) == "config" && !payload.isNull()) {
    if (payload.containsKey("mode")) mode = payload["mode"].as<String>();
    if (payload.containsKey("fanOn")) fanOn = payload["fanOn"].as<float>();
    if (payload.containsKey("fanOff")) fanOff = payload["fanOff"].as<float>();
    if (payload.containsKey("temperatureAlert")) temperatureAlert = payload["temperatureAlert"].as<float>();
    if (payload.containsKey("gasThreshold")) gasThreshold = payload["gasThreshold"].as<int>();
    if (payload.containsKey("gasClearThreshold")) gasClearThreshold = payload["gasClearThreshold"].as<int>();
    if (payload.containsKey("lightOn")) lightOn = payload["lightOn"].as<int>();
    if (payload.containsKey("lightOff")) lightOff = payload["lightOff"].as<int>();

    // Khi người dùng lưu lại cấu hình AUTO thì nhả khóa thủ công để chạy lại theo ngưỡng
    if (mode == "AUTO") {
      manualFanLock = false;
      manualLightLock = false;
      manualBuzzerLock = false;
    }

    saveConfig();
    evaluateAutomation();
    if (strlen(commandId) > 0) publishAck(commandId, "applied", "Da cap nhat cau hinh");
    publishTelemetry();
    return;
  }

  if (String(kind) == "actuator" && !payload.isNull()) {
    String actuator = payload["actuator"] | "";
    bool value = payload["value"] | false;

    // Chặn tắt còi/quạt nếu đang báo động nguy hiểm
    if (!value && actuator == "buzzer" && (gasAlarmActive || currentTemp >= temperatureAlert)) {
      if (strlen(commandId) > 0) publishAck(commandId, "failed", "Dang bao dong an toan, khong cho phep tat coi");
      return;
    }
    if (!value && actuator == "fan" && currentTemp >= temperatureAlert) {
      if (strlen(commandId) > 0) publishAck(commandId, "failed", "Nhiet do dang vuot nguong bao dong");
      return;
    }

    // Bật/tắt thiết bị và khóa trạng thái thủ công vô thời hạn cho đến khi người dùng bấm đổi lại
    if (actuator == "fan") {
      fanState = value;
      manualFanLock = true;
    } else if (actuator == "light") {
      lightState = value;
      manualLightLock = true;
    } else if (actuator == "buzzer") {
      buzzerState = value;
      manualBuzzerLock = true;
    }

    applyOutputs();
    if (strlen(commandId) > 0) publishAck(commandId, "applied", "Da thuc thi lenh");
    publishTelemetry();
  }
}

// ================= KẾT NỐI WI-FI & MQTT =================
void setupWiFi() {
  Serial.print("Dang ket noi WiFi ");
  Serial.println(ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected! IP: " + WiFi.localIP().toString());
}

void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("Dang ket noi MQTT Broker... ");
    // Last Will Testament (LWT) đúng chuẩn 3 trường của Backend
    const char* lwtPayload = "{\"online\":false,\"firmware\":\"1.0.0\",\"fault\":\"Mat ket noi dot ngot\"}";
    if (client.connect(DEVICE_ID, DEVICE_ID, DEVICE_TOKEN, TOPIC_STATUS, 1, true, lwtPayload)) {
      Serial.println("Thanh cong!");
      client.subscribe(TOPIC_COMMAND, 1);
      client.subscribe(TOPIC_CONFIG, 1);
      publishStatus(true);
      publishTelemetry();
    } else {
      Serial.print("That bai, rc=");
      Serial.print(client.state());
      Serial.println(" -> Thu lai sau 3s");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_FAN_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  applyOutputs();

  dht.begin();
  loadConfig();

  // Tạo bootId duy nhất mỗi lần khởi động
  bootId = String(DEVICE_ID) + "-" + String((uint32_t)esp_random(), HEX);

  setupWiFi();
  setupTime();

  client.setServer(mqtt_server, mqtt_port);
  client.setBufferSize(1024);
  client.setCallback(mqttCallback);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    setupWiFi();
  }
  if (!client.connected()) {
    reconnectMQTT();
  }
  client.loop();

  unsigned long now = millis();
  if (now - lastSensorReadMs >= 2000) {
    lastSensorReadMs = now;
    readSensors();
    evaluateAutomation();
  }

  if (now - lastTelemetryMs >= 5000) {
    lastTelemetryMs = now;
    publishTelemetry();
  }
}