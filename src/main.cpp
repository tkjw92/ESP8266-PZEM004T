#include <Arduino.h>
#include <FileManager.h>
#include <PZEM004Tv30.h>
#include <Emitter.h>
#include <ESP8266WiFi.h>

// Konstanta Pin
#define ON LOW
#define OFF HIGH
#define PZEM_AC_SERIAL Serial

// Konfigurasi MQTT
String MQTT_SERVER = "192.168.24.7";
String MQTT_PORT = "3000";
String MQTT_USERNAME = "testing";
String MQTT_PASSWORD = "123";
String MQTT_CLIENT_ID = "kpo";

// Interval timing (ms)
const unsigned long MQTT_INTERVAL = 3000;
const unsigned long PZEM_INTERVAL = 1000;
const unsigned long WIFI_WATCHDOG = 120000;

// Struktur data sensor
struct SensorData
{
  float voltage = 0;
  float current = 0;
  float power = 0;
  float energy = 0;
  float frequency = 0;
  float pf = 0;
} sensorData;

// Objek global
PZEM004Tv30 pzemAC(PZEM_AC_SERIAL);
WiFiClient espClient;
Emitter emitter;
FileManager file;

// Variabel timing
unsigned long lastMqttTime = 0;
unsigned long lastPzemTime = 0;
unsigned long disconnectedTime = 0;

// Variable global
String WIFI_SSID = "AltaFocus";
String WIFI_PASSWORD = "12345678";

// Fungsi callback MQTT (kosong untuk sekarang)
void mqttCallback(String topic, String payload)
{
  if (topic == "wifi_ssid")
  {
    WIFI_SSID = payload;
    file.write("wifi_ssid", payload);
  }

  if (topic == "wifi_password")
  {
    WIFI_PASSWORD = payload;
    file.write("wifi_password", payload);
  }

  if (topic == "mqtt_server")
  {
    MQTT_SERVER = payload;
    file.write("mqtt_server", payload);
  }

  if (topic == "mqtt_port")
  {
    MQTT_PORT = payload;
    file.write("mqtt_port", payload);
  }

  if (topic == "mqtt_username")
  {
    MQTT_USERNAME = payload;
    file.write("mqtt_username", payload);
  }

  if (topic == "mqtt_password")
  {
    MQTT_PASSWORD = payload;
    file.write("mqtt_password", payload);
  }
}

// Fungsi helper untuk validasi nilai sensor
inline float validateSensorValue(float value)
{
  return isnan(value) ? 0.0f : value;
}

// Fungsi membaca semua data dari PZEM
void readPzemData()
{
  float tmpVoltage = pzemAC.voltage();

  if (isnan(tmpVoltage))
  {
    // Reset semua nilai jika voltage tidak valid
    sensorData = {0, 0, 0, 0, 0, 0};
  }
  else
  {
    sensorData.voltage = tmpVoltage;
    sensorData.current = validateSensorValue(pzemAC.current());
    sensorData.power = validateSensorValue(pzemAC.power());
    sensorData.energy = validateSensorValue(pzemAC.energy());
    sensorData.frequency = validateSensorValue(pzemAC.frequency());
    sensorData.pf = validateSensorValue(pzemAC.pf());
  }
}

// Fungsi publish data ke MQTT
void publishSensorData()
{
  emitter.publish("mqtt_status", "ok");
  emitter.publish("wifi_ssid", WIFI_SSID);
  emitter.publish("wifi_password", WIFI_PASSWORD);

  emitter.publish("mqtt_server", MQTT_SERVER);
  emitter.publish("mqtt_port", MQTT_PORT);
  emitter.publish("mqtt_username", MQTT_USERNAME);
  emitter.publish("mqtt_password", MQTT_PASSWORD);

  emitter.publish("voltage", String(sensorData.voltage));
  emitter.publish("current", String(sensorData.current));
  emitter.publish("power", String(sensorData.power));
  emitter.publish("energy", String(sensorData.energy));
  emitter.publish("frequency", String(sensorData.frequency));
  emitter.publish("pf", String(sensorData.pf));
}

// Fungsi cek koneksi WiFi dengan LED indikator
void checkWiFiConnection()
{
  static bool ledState = false;
  static unsigned long lastBlinkTime = 0;
  const unsigned long BLINK_INTERVAL = 500;

  if (!WiFi.isConnected())
  {
    pinMode(LED_BUILTIN, OUTPUT);
    unsigned long currentTime = millis();

    if (currentTime - lastBlinkTime >= BLINK_INTERVAL)
    {
      lastBlinkTime = currentTime;
      ledState = !ledState;
      digitalWrite(LED_BUILTIN, ledState ? ON : OFF);
    }

    if (currentTime - disconnectedTime >= WIFI_WATCHDOG)
    {
      ESP.restart();
    }
  }
  else
  {
    disconnectedTime = millis();
    digitalWrite(LED_BUILTIN, ON);
  }
}

void setup()
{
  // Inisialisasi LED
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, OFF);

  // File Manager
  file.init();
  if (file.exists("wifi_ssid") && file.exists("wifi_password"))
  {
    WIFI_SSID = file.read("wifi_ssid").c_str();
    WIFI_PASSWORD = file.read("wifi_password").c_str();
  }

  if (
      file.exists("mqtt_server") &&
      file.exists("mqtt_port") &&
      file.exists("mqtt_username") &&
      file.exists("mqtt_password"))
  {
    MQTT_SERVER = file.read("mqtt_server");
    MQTT_PORT = file.read("mqtt_port");
    MQTT_USERNAME = file.read("mqtt_username");
    MQTT_PASSWORD = file.read("mqtt_password");
  }

  emitter(espClient, MQTT_SERVER.c_str(), MQTT_PORT.toInt(), MQTT_USERNAME.c_str(), MQTT_PASSWORD.c_str(), MQTT_CLIENT_ID);

  // Koneksi WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID.c_str(), WIFI_PASSWORD.c_str());

  // Tunggu koneksi WiFi
  while (!WiFi.isConnected())
  {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(500);
  }

  digitalWrite(LED_BUILTIN, ON);

  // Inisialisasi MQTT
  std::vector<String> subscribe = {"wifi_ssid", "wifi_password", "mqtt_server", "mqtt_port", "mqtt_username", "mqtt_password"};
  emitter.init(mqttCallback, subscribe);
}

void loop()
{
  unsigned long currentMillis = millis();

  // Cek koneksi WiFi
  checkWiFiConnection();

  // Loop MQTT
  emitter.loop();

  // Baca data PZEM secara periodik
  if (currentMillis - lastPzemTime >= PZEM_INTERVAL)
  {
    lastPzemTime = currentMillis;
    readPzemData();
  }

  // Publish data ke MQTT secara periodik
  if (currentMillis - lastMqttTime >= MQTT_INTERVAL)
  {
    lastMqttTime = currentMillis;
    publishSensorData();
  }
}