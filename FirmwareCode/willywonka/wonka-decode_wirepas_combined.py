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
    if msg_id not in (4, 5):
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
    header_size = 104 if msg_id == 5 else 68
    if len(packet) < header_size:
        raise ValueError(f'Expected at least {header_size} bytes')
    sensor = None
    if msg_id == 5 and flags & 0x20:
        t, seq, temp, pressure, humidity, gas, mv, ma, bt = struct.unpack_from('<IIiIIIiii', packet, 68)
        sensor = dict(timestamp_ms=t, packet_number=seq, temperature_C=temp / 1000,
                      pressure_Pa=pressure, pressure_hPa=pressure / 100,
                      humidity_percent=humidity / 100,
                      gas_resistance_ohm=gas if flags & 0x40 else None,
                      battery_mV=None, battery_mA=None, battery_temperature_C=None)
    return dict(sensor=sensor, message_id=msg_id, flags=flags, report_id=report_id,
                rx_offset=rx_offset, rx_truncated=bool(flags & 0x10),
                rx=rx, neighbor=neighbor, route=route,
                rx_payload_hex=packet[header_size:].hex())


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Decode a Wirepas custom report')
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument('--hex', help='Packet as hexadecimal text')
    group.add_argument('--file', help='File containing one raw binary packet')
    args = parser.parse_args()
    try:
        if args.hex is not None:
            packet = bytes.fromhex(args.hex)
        else:
            with open(args.file, 'rb') as f:
                packet = f.read()
        print(json.dumps(decode_packet(packet), indent=2))
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
