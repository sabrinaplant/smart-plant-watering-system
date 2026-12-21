import os
from dotenv import load_dotenv
from flask import Flask, render_template, request, jsonify
import paho.mqtt.client as mqtt
import time
import threading

# Private settings (Firebase and MQTT) are read from a .env file that is not included in the repository
load_dotenv()
import firebase_admin
from firebase_admin import credentials, db

app = Flask(__name__)

# Firebase setup
cred = credentials.Certificate(os.getenv("FIREBASE_KEY_PATH", "firebase_key.json"))
firebase_admin.initialize_app(cred, {
    'databaseURL': os.getenv("FIREBASE_DB_URL")
})
db.reference("test_connection").set({"status": "working"})

# Global sensor data
data = {
    "moisture": None,
    "temperature": None,
    "light": None,
    "waterLevel": None
}

# MQTT setup
broker_address = os.getenv("MQTT_BROKER", "localhost")
broker_port = 1883
mqtt_client = mqtt.Client()

def on_connect(client, userdata, flags, rc):
    print("Connected to MQTT:", rc)
    client.subscribe("plant/#")

def on_message(client, userdata, msg):
    topic = msg.topic
    value = msg.payload.decode()
    try:
        timestamp = time.time()
        if "moisture" in topic:
            data["moisture"] = value
            db.reference("plant_data/moisture").push({"timestamp": timestamp, "value": value})
        elif "temperature" in topic:
            data["temperature"] = value
            db.reference("plant_data/temperature").push({"timestamp": timestamp, "value": value})
        elif "light" in topic:
            data["light"] = value
            db.reference("plant_data/light").push({"timestamp": timestamp, "value": value})
        elif "waterLevel" in topic:
            data["waterLevel"] = "Empty" if value == "1" else "OK"
            db.reference("plant_data/waterLevel").push({"timestamp": timestamp, "value": data["waterLevel"]})
    except Exception as e:
        print("Firebase write error:", e)

mqtt_client.on_connect = on_connect
mqtt_client.on_message = on_message
mqtt_client.connect(broker_address, broker_port, 60)

@app.route("/")
def index():
    return render_template("index.html", data=data)

@app.route("/api/data")
def api_data():
    return jsonify(data)

@app.route("/api/history/<sensor>")
def sensor_history(sensor):
    try:
        ref = db.reference(f"plant_data/{sensor}")
        records = ref.order_by_child("timestamp").limit_to_last(20).get()
        cleaned = [r for r in records.values() if "timestamp" in r and "value" in r]
        cleaned.sort(key=lambda x: x["timestamp"])
        return jsonify(cleaned)
    except Exception as e:
        return jsonify({"error": str(e)}), 500

@app.route("/control", methods=["POST"])
def control():
    command = request.form.get("command")
    if command in ["ON", "OFF"]:
        mqtt_client.publish("plant/pump", command)
    return ("", 204)

def mqtt_loop():
    mqtt_client.loop_forever()

if __name__ == "__main__":
    threading.Thread(target=mqtt_loop).start()
    app.run(host="0.0.0.0", port=5000, debug=True, use_reloader=False)


