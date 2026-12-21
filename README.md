# Smart Plant Watering System

An Arduino-based IoT system that looks after a plant automatically. It waters the soil when it gets dry, cools the plant when it gets hot and switches on a grow light when it gets dark, while a web dashboard shows live sensor readings and lets you control the pump remotely.

<p align="center"><img src="images/finished_model.jpg" alt="The finished smart plant model" width="500"></p>
<p align="center"><em>The finished model: soil moisture, light and temperature sensors, an LCD display, a cooling fan, and a pump that waters the basil from the tank.</em></p>

## Why this project matters

Plants need regular attention, and busy schedules or a week away often lead to dry soil, yellowing leaves and poor growth. This system takes care of the routine work using real-time sensor data, and only waters the plant when the soil is actually dry and there is water in the tank. The tank is refilled from a rainwater collector, so the system saves effort and also uses water more sustainably.

## How it works

![System diagram](images/system_diagram.jpg)
*How the parts connect: the sensors feed the Arduino, which controls the pump, fan, grow light and LCD, and sends data over Wi-Fi to the dashboard via MQTT. (The Wi-Fi boxes labelled "ESP8266" are the UNO R4 WiFi's built-in Wi-Fi; no separate module is needed.)*


1. **Sensing:** the Arduino reads soil moisture, temperature, light level and the water tank level.
2. **Decision logic:**
   - Soil moisture below the threshold and water in the tank → the pump turns on
   - Temperature above 24 °C → the cooling fan turns on
   - Too dark → the LED grow light turns on
   - Tank empty → a warning appears on the LCD and the pump stays off
3. **IoT connection:** readings are published over Wi-Fi using **MQTT** (Mosquitto broker).
4. **Web dashboard:** a Flask app receives the readings, shows them live with charts, saves them to the **Firebase Realtime Database**, and has buttons to turn the pump on or off manually.

## Hardware

- Arduino UNO R4 WiFi
- Soil moisture sensor
- DHT11 temperature sensor
- Light sensor (LDR)
- Water level sensor (2-wire contact)
- Water pump and cooling fan, each switched by an N-channel MOSFET
- LED (grow light)
- 16×2 I2C LCD display
- Rainwater collector feeding the water tank

## Tools used

- **Arduino IDE** (C++), with the libraries `DHT`, `LiquidCrystal_I2C`, `WiFiS3` and `PubSubClient`
- **Mosquitto** MQTT broker
- **Python / Flask** for the dashboard backend, with `paho-mqtt` and `firebase-admin`
- **HTML, CSS, JavaScript and Chart.js** for the dashboard
- **Firebase Realtime Database** for storing sensor history

## Project structure

```
arduino/Whole_Project_with_MQTT/   Arduino code (sensors, decision logic, LCD, MQTT)
dashboard/app.py                   Flask web dashboard and MQTT / Firebase connection
dashboard/templates/index.html     Dashboard page with live charts and pump controls
dashboard/.env.example             Template for your private settings
```

## How to run it

**1. Start an MQTT broker.** Install [Mosquitto](https://mosquitto.org/) on your computer and start it (it listens on port 1883).

**2. Upload the Arduino code.**
Open `arduino/Whole_Project_with_MQTT/Whole_Project_with_MQTT.ino` in the Arduino IDE, install the libraries listed above, and replace the placeholders with your own details:

```cpp
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";
const char* mqtt_server = "YOUR_PC_IP_ADDRESS";   // the computer running Mosquitto
```

Don't commit your real Wi-Fi details back to GitHub.

**3. Set up Firebase.** Create a Firebase project with a Realtime Database, then download a service-account key (Project settings → Service accounts → Generate new private key). Save it as `dashboard/firebase_key.json`. This file is private and is excluded by `.gitignore`.

**4. Run the dashboard.**

```
cd dashboard
pip install -r requirements.txt
copy .env.example .env      # Mac/Linux: cp .env.example .env
```

Fill in your Firebase database URL in `.env`, then:

```
python app.py
```

Open http://localhost:5000 to see the dashboard.
