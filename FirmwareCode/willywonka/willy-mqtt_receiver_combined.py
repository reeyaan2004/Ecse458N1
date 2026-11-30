import json
import paho.mqtt.client as mqtt
import wirepas_mesh_messaging as wmm
from decode_wirepas_combined import decode_packet

MQTT_HOST = "localhost"
MQTT_PORT = 1883
MQTT_TOPIC = "gw-event/received_data/#"

def on_connect(client, userdata, flags, reason_code, properties):
    print(f"Connected: {reason_code}")
    if reason_code == 0:
        client.subscribe(MQTT_TOPIC)

def on_message(client, userdata, msg):
    try:
        event = wmm.ReceivedDataEvent.from_payload(msg.payload)
        packet = event.data_payload
        if len(packet) < 68 or packet[0] not in (4, 5):
            return
        data = decode_packet(packet)
        print(json.dumps(dict(node_address=event.source_address, packet_size=len(packet), **data), indent=2))
    except Exception as exc:
        print(f"Decoding error: {exc}")

if __name__ == "__main__":
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(MQTT_HOST, MQTT_PORT, 60)
    client.loop_forever()
