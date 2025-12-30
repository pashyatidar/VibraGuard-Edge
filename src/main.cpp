#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

#define WOKWI_SIMULATION

#ifdef WOKWI_SIMULATION
  const char* ssid = "Wokwi-GUEST";
  const char* password = "";
#else 
  const char* ssid = "FAC_101";
  const char* password = "fac_pass";
#endif

const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

const char* mqtt_topic = "yp/vibraguard/edge/data";

WiFiClient espClient;
PubSubClient client(espClient);
Adafruit_MPU6050 mpu;

unsigned long lastMsgTime = 0;
const long interval = 500;

void setup_wifi(){
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect(){
  while (!client.connected()){
    Serial.print("Attempting MQTT connection...");
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())){
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void setup(){
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);

  Serial.println("Initializing MPU6050...");
  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip");
    while (1) { delay(10); }
  }
  Serial.println("MPU6050 Found!");

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
}

void loop(){
  if (!client.connected()){
    reconnect();
  }

  client.loop();

  unsigned long now = millis();
  if (now-lastMsgTime > interval){
    lastMsgTime = now;
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    float total_accel = sqrt (a.acceleration.x * a.acceleration.x +
                              a.acceleration.y * a.acceleration.y +
                              a.acceleration.z * a.acceleration.z);
    float vibration = abs(total_accel - 9.81);
    if (vibration < 0) vibration = 0;
    char msg[10];
    dtostrf(vibration, 4, 2, msg);
    Serial.print("Publishing: ");
    Serial.println(msg);
    client.publish(mqtt_topic, msg);
  }
}