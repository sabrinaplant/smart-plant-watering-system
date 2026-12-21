// Include libraries for sensors, display, WiFi and MQTT
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFiS3.h>
#include <PubSubClient.h>


// WiFi network details (used to connect the Arduino to the network)
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";


// MQTT broker settings (this is the IP of my PC running Mosquitto)
const char* mqtt_server = "YOUR_PC_IP_ADDRESS";
const int mqtt_port = 1883;

// MQTT topic names (this is where my data gets published or listened to)
const char* moistureTopic = "plant/moisture";
const char* temperatureTopic = "plant/temperature";
const char* lightTopic = "plant/light";
const char* waterLevelTopic = "plant/waterLevel";
const char* pumpControlTopic = "plant/pump";

// Pins
const int moisturePin = A0; // Moisture sensor analog pin
const int pumpPin = 2; // Relay pin controlling the pump
const int fanPin = 3; // Fan to cool plant if it's hot
const int ldrPin = A1; // Light sensor (LDR) analog pin
const int ledPin = 7;  // LED to simulate lighting
const int dhtPin = 5; // DHT sensor digital pin
const int waterLevelPin = 8; // Digital pin for water tank level sensor

#define DHTTYPE DHT11
DHT dht(dhtPin, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

WiFiClient wifiClient;
PubSubClient client(wifiClient);

// Thresholds
const int moistureThreshold = 400; // Below this, plant needs water
const int lightThreshold = 900; // Below this, it’s too dark
const float tempThreshold = 24.0; // Above this, fan should turn on

// Manual override for pump (controlled via MQTT)
bool manualPumpOverride = false;

void setup() {
  Serial.begin(9600);
  dht.begin();
  lcd.init();
  lcd.backlight();

  pinMode(pumpPin, OUTPUT);
  pinMode(fanPin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(waterLevelPin, INPUT_PULLUP);

// Connect to WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.println(WiFi.localIP());

  // Connect to MQTT server and define callback
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

// Reconnect if we lose MQTT connection
void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Sensor readings
  int moistureValue = analogRead(moisturePin);
  int ldrValue = analogRead(ldrPin);
  float temperature = dht.readTemperature();
  bool waterTankEmpty = digitalRead(waterLevelPin) == HIGH;

// Skip loop if DHT fails
  if (isnan(temperature)) {
    Serial.println("DHT sensor error!");
    return;
  }

  // Debug prints
  Serial.print("Moisture: ");
  Serial.println(moistureValue);
  Serial.print("Water Level Pin: ");
  Serial.println(digitalRead(waterLevelPin));
  Serial.print("Water Tank Empty: ");
  Serial.println(waterTankEmpty);

  // Pump Control Logic
  if (manualPumpOverride) {
    digitalWrite(pumpPin, HIGH);
    Serial.println("Pump ON (manual override)");
  } else if (moistureValue < moistureThreshold && !waterTankEmpty) {
    digitalWrite(pumpPin, HIGH);
    Serial.println("Pump ON (automatic)");
  } else {
    digitalWrite(pumpPin, LOW);
    Serial.println("Pump OFF");
  }

  // Fan
  digitalWrite(fanPin, temperature > tempThreshold ? HIGH : LOW);

  // Light 
  digitalWrite(ledPin, ldrValue < lightThreshold ? HIGH : LOW);

  // Publish sensor data to MQTT
  client.publish(moistureTopic, String(moistureValue).c_str());
  client.publish(temperatureTopic, String(temperature).c_str());
  client.publish(lightTopic, String(ldrValue).c_str());
  client.publish(waterLevelTopic, waterTankEmpty ? "1" : "0");

  // LCD display
  lcd.clear();
  if (waterTankEmpty) {
    lcd.setCursor(0, 0);
    lcd.print("WATER TANK EMPTY");
  } else {
    lcd.setCursor(0, 0);
    lcd.print("Moist:");
    lcd.print(moistureValue);
    lcd.setCursor(0, 1);
    lcd.print("Temp:");
    lcd.print(temperature);
    lcd.print("C ");
  }

  delay(5000);
}

void callback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("MQTT message [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);

// Control the pump manually if a message is received
  if (String(topic) == pumpControlTopic) {
    if (message == "ON") {
      manualPumpOverride = true;
      Serial.println("Pump override: ON");
    } else if (message == "OFF") {
      manualPumpOverride = false;
      Serial.println("Pump override: OFF");
    }
  }
}

// Attempt to reconnect to MQTT broker
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect("ArduinoR4Client")) {
      Serial.println("connected!");
      client.subscribe(pumpControlTopic);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" trying again in 5 seconds...");
      delay(5000);
    }
  }
}

