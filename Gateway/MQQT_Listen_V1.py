
import json
from datetime import datetime
from threading import Event

from wirepas_mqtt_library import WirepasNetworkInterface

# Raspberry Pi MQTT settings
MQTT_HOST = "localhost"
MQTT_PORT = 1883
GATEWAY_ID = "EC-6"


def on_data_received(data):
    """Called whenever a device sends an uplink packet."""

    timestamp = datetime.now().strftime("%H:%M:%S")
    payload = bytes(data.data_payload or b"")

    print("\n" + "=" * 50)
    print(f"Time:         {timestamp}")
    print(f"Gateway:      {data.gw_id}")
    print(f"Sink:         {data.sink_id}")
    print(f"Device:       {data.source_address}")
    print(f"Network:      {data.network_address}")
    print(f"Source EP:    {data.source_endpoint}")
    print(f"Dest EP:      {data.destination_endpoint}")
    print(f"Hop count:    {data.hop_count}")
    print(f"Payload size: {len(payload)} bytes")

    # Always show raw payload
    print(f"Payload HEX:  {payload.hex()}")

    # Try to decode text / JSON
    if payload:
        try:
            text = payload.decode("utf-8")

            try:
                sensor_data = json.loads(text)
                print("Sensor data:")
                print(json.dumps(sensor_data, indent=2))
            except json.JSONDecodeError:
                print(f"Payload text: {text!r}")

        except UnicodeDecodeError:
            print("Binary payload (requires custom decoder)")

    print("=" * 50, flush=True)


def main():
    print("Connecting to Wirepas MQTT...")

    wni = WirepasNetworkInterface(
        MQTT_HOST,
        MQTT_PORT,
        "",
        "",
        insecure=True
    )

    wni.register_uplink_traffic_cb(
        on_data_received,
        gateway=GATEWAY_ID
    )

    print("Listening for live sensor data...")
    print("Press Ctrl+C to stop.")

    try:
        Event().wait()
    except KeyboardInterrupt:
        print("\nSubscriber stopped.")


if __name__ == "__main__":
    main()
