import paho.mqtt.client as mqtt
import json
import time
import random

# Configurações do broker
MQTT_SERVER = "broker.hivemq.com"
MQTT_PORT = 1883

# Lista de MAC addresses fixos
macaddresses = [
    "AA:BB:CC:DD:EE:01",
    "AA:BB:CC:DD:EE:02"
]


# Cliente MQTT
client = mqtt.Client(client_id="publisher-multi")
client.connect(MQTT_SERVER, MQTT_PORT, 60)
client.loop_start()

try:
    while True:
        for mac in macaddresses:
            weights = [round(random.uniform(0, 10), 2) for _ in range(7)]

            topic = f"devices/{mac}/weight"
            payload = {
                "weights": weights,
                "timestamp": time.time()
            }

            client.publish(topic, json.dumps(payload))
            print(f"Enviado -> {payload} em {topic}")
        time.sleep(3)

except KeyboardInterrupt:
    print("Finalizando publisher...")
    client.loop_stop()
    client.disconnect()
