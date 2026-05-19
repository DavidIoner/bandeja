import paho.mqtt.client as mqtt

# Callback quando chega mensagem
def on_message(client, userdata, msg):
    print(f"{msg.topic} -> {msg.payload.decode()}")

# Configurações do broker
MQTT_SERVER = "test.mosquitto.org"
MQTT_PORT = 1883

# Cliente subscriber
client = mqtt.Client(client_id="subscriber-test")
client.on_message = on_message
client.connect(MQTT_SERVER, MQTT_PORT, 60)

# Inscreve em todos os dispositivos
client.subscribe("devices/+/weight")

print("Aguardando mensagens em 'devices/+/weight'...\n")
client.loop_forever()