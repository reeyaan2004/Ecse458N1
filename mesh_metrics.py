#!/usr/bin/env python3
"""Log Wirepas 80-byte uplinks and per-node cumulative metrics.
Run with --help for options. Commands: fail ADDRESS/all, restore ADDRESS/all, quit.
"""
import argparse
import csv
import math
import queue
import statistics
import threading
import time
from datetime import datetime, timezone
from pathlib import Path


def utc():
    return datetime.now(timezone.utc).isoformat(timespec='milliseconds')


def address(value):
    return int(value, 16) if value.lower().startswith('0x') else int(value)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--host', default='localhost')
    p.add_argument('--port', type=int, default=1883)
    p.add_argument('--gateway', default='EC-6')
    p.add_argument('--network', type=address, default=0xD8D42B)
    p.add_argument('--location', default='unspecified')
    p.add_argument('--node', action='append', default=[], metavar='ADDRESS:DISTANCE_M',
                   help='Repeat for every monitored node; decimal or 0x address')
    p.add_argument('--interval', type=float, default=3)
    p.add_argument('--summary-every', type=float, default=30)
    p.add_argument('--duration', type=float, default=600, help='Seconds; 0 runs until quit')
    p.add_argument('--sequence', action='store_true', help='Enable ONLY if payload bytes 2-5 hold a little-endian uint32 counter')
    p.add_argument('--output', default='mesh_results')
    args = p.parse_args()
    if args.interval <= 0 or args.summary_every <= 0 or args.duration < 0:
        p.error('Invalid timing parameters')
    try:
        distances = {address(s.split(':')[0]): float(s.split(':')[1]) for s in args.node}
        if any(not math.isfinite(d) or d < 0 for d in distances.values()):
            raise ValueError()
    except (ValueError, IndexError):
        p.error('Use --node ADDRESS:DISTANCE_M with a nonnegative distance')

    from wirepas_mqtt_library import WirepasNetworkInterface
    out = Path(args.output) / datetime.now(timezone.utc).strftime('%Y%m%d_%H%M%S_%f')
    out.mkdir(parents=True)
    q = queue.Queue()
    state = {n: dict(count=0, hops=[], latency=[], seq=set(), failure=None,
                     before=None, last_hop=None, recovery=None) for n in distances}

    def on_data_received(data):
        payload = bytes(data.data_payload or b'')
        if data.gw_id != args.gateway or len(payload) != 80:
            return
        q.put(('packet', time.monotonic(), utc(), data, payload))

    def console():
        while True:
            try:
                cmd = input().strip()
            except EOFError:
                return
            q.put(('command', time.monotonic(), utc(), cmd))
            if cmd == 'quit':
                return

    with (out/'mesh_packets.csv').open('w', newline='') as pf, \
         (out/'mesh_summary.csv').open('w', newline='') as sf, \
         (out/'mesh_events.csv').open('w', newline='') as ef:
        packets, summary, events = map(csv.writer, (pf, sf, ef))
        packets.writerow(['timestamp_utc','elapsed_s','location','node_address','distance_m','gateway','sink','source_ep','destination_ep','payload_bytes','sequence','duplicate_sequence','hop_count','mesh_latency_ms','payload_hex'])
        summary.writerow(['timestamp_utc','elapsed_s','location','node_address','distance_m','received_packets','unique_packets','nominal_expected_packets','received_payload_bps','mean_hops','max_hops','mean_latency_ms','p95_latency_ms','max_latency_ms','sequence_gap_packets','sequence_gap_loss_pct','estimated_delivery_pct','last_recovery_s','relay_failure_pending'])
        events.writerow(['timestamp_utc','elapsed_s','event','node_address','distance_m','hop_before','hop_after','seconds_since_failure'])
        for f in (pf,sf,ef): f.flush()
        wni = WirepasNetworkInterface(args.host, args.port, None, None)
        start = time.monotonic()
        wni.register_data_cb(on_data_received, network=args.network)
        threading.Thread(target=console, daemon=True).start()
        print(f'Logging to {out}\nCommands: fail ADDRESS/all | restore ADDRESS/all | quit', flush=True)
        print('Mark fail when you physically power off a relay; ADDRESS is the affected SOURCE, not the relay.', flush=True)
        next_summary = start + args.summary_every
        deadline = start + args.duration if args.duration else float('inf')

        def snapshot(now):
            elapsed = max(now-start, 0.001)
            expected = elapsed / args.interval
            for n, s in state.items():
                h, l, seq = s['hops'], s['latency'], s['seq']
                unique = len(seq) if args.sequence else s['count']
                span = max(seq)-min(seq)+1 if seq else 0
                gaps = span-len(seq) if span else ''
                loss = round(100*gaps/span, 3) if span else ''
                # Nominal rate estimate, not a true PDR without sender logs.
                delivery = round(100*unique/expected, 3)
                p95 = sorted(l)[math.ceil(.95*len(l))-1] if l else ''
                summary.writerow([utc(),round(elapsed,3),args.location,n,distances[n],s['count'],unique if args.sequence else '',round(expected,3),round(640*unique/elapsed,3),round(statistics.mean(h),3) if h else '',max(h) if h else '',round(statistics.mean(l),3) if l else '',p95,max(l) if l else '',gaps,loss,delivery,s['recovery'] if s['recovery'] is not None else '',s['failure'] is not None])
            sf.flush()

        try:
            while True:
                now = time.monotonic()
                if now >= deadline: break
                if now >= next_summary:
                    snapshot(now)
                    next_summary = now + args.summary_every
                try:
                    item = q.get(timeout=min(0.5, max(0.001, deadline-now)))
                except queue.Empty:
                    continue
                kind, t, stamp, *values = item
                if t < start or t > deadline: continue
                elapsed = round(t-start,3)
                if kind == 'command':
                    parts = values[0].split()
                    if parts == ['quit']: break
                    try:
                        if len(parts) != 2 or parts[0] not in ('fail','restore'): raise ValueError()
                        targets = list(state) if parts[1] == 'all' else [address(parts[1])]
                        if not targets or any(n not in state for n in targets): raise ValueError()
                    except (ValueError, KeyError):
                        print('Use fail ADDRESS/all, restore ADDRESS/all, or quit'); continue
                    for n in targets:
                        s = state[n]
                        if parts[0] == 'fail':
                            s['failure'], s['before'], s['recovery'] = t, s['last_hop'], None
                        events.writerow([stamp,elapsed,'relay_failure_marked' if parts[0]=='fail' else 'relay_restored_marked',n,distances[n],s['last_hop'],'',''])
                        ef.flush(); print(f'Event saved for node {n}', flush=True)
                    continue
                data, payload = values
                n = data.source_address
                if n not in state:
                    distances[n] = ''
                    state[n] = dict(count=0, hops=[], latency=[], seq=set(), failure=None, before=None, last_hop=None, recovery=None)
                    print(f'Discovered node {n}', flush=True)
                s = state[n]
                hop, lat = data.hop_count, data.travel_time_ms
                seq = int.from_bytes(payload[2:6],'little') if args.sequence else None
                duplicate = seq in s['seq'] if args.sequence else False
                s['count'] += 1
                if args.sequence: s['seq'].add(seq)
                if not duplicate:
                    if hop is not None: s['hops'].append(hop)
                    if lat is not None: s['latency'].append(lat)
                    s['last_hop'] = hop
                    if s['failure'] is not None and t >= s['failure']:
                        s['recovery'] = round(t-s['failure'],3)
                        events.writerow([stamp,elapsed,'first_packet_after_failure',n,distances[n],s['before'],hop,s['recovery']]); ef.flush()
                        s['failure'] = None
                packets.writerow([stamp,elapsed,args.location,n,distances[n],data.gw_id,data.sink_id,data.source_endpoint,data.destination_endpoint,80,seq if args.sequence else '',duplicate if args.sequence else '',hop,lat,payload.hex()]); pf.flush()
                print(f'{stamp} node={n} hops={hop} latency={lat} ms seq={seq}', flush=True)
        except KeyboardInterrupt:
            pass
        finally:
            snapshot(min(time.monotonic(),deadline))
            print(f'CSV files saved in {out}', flush=True)


if __name__ == '__main__':
    main()
