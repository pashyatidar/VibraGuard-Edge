import time
import math
import paho.mqtt.client as mqtt

BROKER = "broker.hivemq.com"
PORT = 1883
TOPIC = "yp/vibraguard/edge/data"

window_size = 50
data_buffer = []
def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print(f"Connected to HiveMQ! Subscribing to: {TOPIC}")
        client.subscribe(TOPIC)
    else:
        print(f"Connection Failed. Error code: {rc}")

def on_message(client, userdata, msg):
    try:
        payload_str=msg.payload.decode("utf-8")
        vibration_value = float(payload_str)
        process_data(vibration_value)
    except ValueError:
        print(f"Error: Could not convert '{msg.payload}' to a number.")

def calculate_rms(data_list):
    if not data_list:
        return 0.0
    
    squares = [x**2 for x in data_list]

    mean_square = sum(squares) / len(squares)
    return math.sqrt(mean_square)

def process_data(new_value):
    global data_buffer

    data_buffer.append(new_value)

    if len(data_buffer) > window_size:
        data_buffer.pop(0)

    current_rms = calculate_rms(data_buffer)

    status = "Normal"
    if current_rms > 10.0:
        status = "Critical Failure"
    elif current_rms > 5.0:
        status = "Warning"
    
    timestamp = time.strftime('%H:%M:%S')

    print(f"[{timestamp}] Incoming: {new_value: .2f} G | RMS: {current_rms:.2f} | Status: {status}")

if __name__ == "__main__":
    client = mqtt.Client()
    client.on_connect = on_connect
    client.on_message = on_message

    print("Connecting to Ground Station...")
    client.connect(BROKER, PORT, 60)
    try:
        client.loop_forever()
    except KeyboardInterrupt:
        print("\nDisconnected.")