import struct
import json
import argparse

HEADER = struct.Struct('<BBIH')
RX = struct.Struct('<6I4B2b2HB')
NEIGHBOR = struct.Struct('<IHBbBBBbbB')
ROUTE = struct.Struct('<BIIBB')
assert sum(s.size for s in (HEADER, RX, NEIGHBOR, ROUTE)) == 68


def decode_packet(packet: bytes) -> dict:
    if len(packet) < 68:
        raise ValueError(f'Expected at least 68 bytes, got {len(packet)}')
    msg_id, flags, report_id, rx_offset = HEADER.unpack_from(packet)
    if msg_id != 4:
        raise ValueError(f'Unexpected message ID: {msg_id:#04x}')
    rx = None
    neighbor = None
    route = None
    if flags & 0x01:
        rx = dict(zip('num_bytes src_address dest_address mac_src_address delay delay_hp qos src_endpoint dest_endpoint hops tx_power rssi packet_id fragment_offset last_fragment'.split(), RX.unpack_from(packet, 8)))
        rx['delay_ms'] = rx['delay'] * 1000 / 128
        rx['delay_hp_ms'] = rx['delay_hp'] * 1000 / 1024
        if not flags & 0x02:
            for key in ('packet_id', 'fragment_offset', 'last_fragment'):
                rx.pop(key)
        else:
            rx['last_fragment'] = bool(rx['last_fragment'])
    if flags & 0x04:
        neighbor = dict(zip('address last_update link_reliability norm_rssi cost channel type tx_power rx_power diradv_support'.split(), NEIGHBOR.unpack_from(packet, 43)))
    if flags & 0x08:
        route = dict(zip('state sink next_hop channel cost'.split(), ROUTE.unpack_from(packet, 57)))
    return dict(message_id=msg_id, flags=flags, report_id=report_id,
                rx_offset=rx_offset, rx_truncated=bool(flags & 0x10),
                rx=rx, neighbor=neighbor, route=route,
                rx_payload_hex=packet[68:].hex())


def receive():
    import os, time
    import paho.mqtt.client as mqtt
    import wirepas_mesh_messaging as wmm
    from db import connect
    from psycopg.types.json import Jsonb
    def on_connect(client, userdata, flags, reason_code, properties):
        if not reason_code.is_failure:
            client.subscribe("gw-event/received_data/#", qos=1)
        print("MQTT:", reason_code, flush=True)
    def on_message(client, userdata, msg):
        try:
            event = wmm.ReceivedDataEvent.from_payload(msg.payload)
            packet = event.data_payload
            if not packet or packet[0] != 4: return
            data = decode_packet(packet)
            with connect() as conn:
                conn.execute("INSERT INTO wirepas_reports (node_address, topic, report_id, rx_offset, payload) VALUES (%s,%s,%s,%s,%s)", (event.source_address, msg.topic, data['report_id'], data['rx_offset'], Jsonb(data)))
            print(event.source_address, json.dumps(data), flush=True)
        except Exception as exc:
            print("Packet not stored:", exc, flush=True)
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    if os.getenv('MQTT_USERNAME'):
        client.username_pw_set(os.environ['MQTT_USERNAME'], os.getenv('MQTT_PASSWORD'))
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(os.getenv('MQTT_HOST','localhost'), int(os.getenv('MQTT_PORT','1883')), 60)
    client.loop_forever()

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--hex')
    group.add_argument('--file')
    args = parser.parse_args()
    if args.hex is not None or args.file:
        from pathlib import Path
        print(json.dumps(decode_packet(bytes.fromhex(args.hex) if args.hex is not None else Path(args.file).read_bytes()), indent=2))
    else:
        receive()
