#!/usr/bin/env python3
"""
simulator_v2.py  —  runs on your laptop for testing
====================================================
Pretends to be the Raspberry Pi by:
  1. Publishing fake Wirepas sensor data to the local MQTT broker
  2. Making real psycopg2 connections to PostgreSQL every few seconds

The real PostgreSQL traffic on port 5432 gives tshark something genuine
to capture and measure — retransmits, throughput, jitter, CRC errors.

Dependencies:
    pip install paho-mqtt psycopg2-binary

Usage:
    python3 simulator_v2.py
"""

import json
import time
import random
import logging
from datetime import datetime, timezone

import paho.mqtt.client as mqtt
import psycopg2

# ---------------------------------------------------------------------------
# CONFIG
# ---------------------------------------------------------------------------
CFG = {
    # MQTT
    "mqtt_host": "localhost",
    "mqtt_port": 1883,

    # Must match the topics metrics_collector_v2.py subscribes to
    "topic_wirepas": "gw-event/received_data/test-gateway/sink0",

    # How often to publish a fake Wirepas message (seconds)
    "interval_s": 3,

    # PostgreSQL — generates real TCP traffic on port 5432 for tshark to capture
    "pg_host":     "localhost",
    "pg_port":     5432,
    "pg_db":       "metrics",
    "pg_user":     "postgres",
    "pg_password": "",

    # How many extra queries to fire per cycle to bulk up traffic for tshark
    # More queries = more packets = more interesting tshark metrics
    "pg_queries_per_cycle": 5,
}

# ---------------------------------------------------------------------------
# Logging
# ---------------------------------------------------------------------------
logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s %(levelname)s — %(message)s",
)
log = logging.getLogger(__name__)

# ---------------------------------------------------------------------------
# Fake data generators
# ---------------------------------------------------------------------------

# Fixed sensor addresses so they look like real devices
SENSOR_ADDRESSES = [1001, 1002, 1003, 1004, 1005]

def fake_wirepas_payload(source_address: int) -> dict:
    """
    Generates a fake Wirepas received_data payload in JSON format.
    metrics_collector_v2.py will parse this via its JSON fallback path.
    """
    return {
        "source_address":      source_address,
        "destination_address": 1,                        # gateway address
        "network_id":          42,
        "source_ep":           1,                        # source endpoint
        "dest_ep":             1,                        # destination endpoint
        "travel_time_ms":      random.randint(10, 300),  # mesh travel time
        "hop_count":           random.randint(1, 5),     # hops through mesh
        "rssi":                random.randint(-90, -40), # signal strength dBm
        "payload_size":        random.randint(8, 128),   # bytes
    }

# ---------------------------------------------------------------------------
# PostgreSQL traffic generator
# ---------------------------------------------------------------------------

def pg_connect():
    return psycopg2.connect(
        host=CFG["pg_host"],
        port=CFG["pg_port"],
        dbname=CFG["pg_db"],
        user=CFG["pg_user"],
        password=CFG["pg_password"],
    )

def generate_pg_traffic(conn):
    """
    Fires a burst of real SELECT queries against PostgreSQL.
    Each query opens a TCP connection, sends data, receives a response —
    all of which tshark captures on port 5432.

    We use SELECT queries (not INSERTs) so this doesn't pollute your
    metrics tables with fake simulator data.
    """
    queries_sent = 0
    try:
        with conn.cursor() as cur:
            for _ in range(CFG["pg_queries_per_cycle"]):
                # Simple query — just enough to generate real TCP traffic
                cur.execute("SELECT count(*) FROM tshark_metrics;")
                cur.fetchone()
                queries_sent += 1
    except Exception as e:
        log.warning(f"pg traffic error: {e}")
    return queries_sent


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main():
    # Connect to MQTT broker
    # MQTT is optional: if no broker is running, the simulator carries on
    # and only generates PostgreSQL traffic.
    try:
        client = mqtt.Client(client_id="simulator")
        client.connect(CFG["mqtt_host"], CFG["mqtt_port"])
        client.loop_start()
        log.info(f"MQTT connected. Publishing every {CFG['interval_s']}s.")
    except Exception as e:
        log.warning(f"No MQTT broker available ({e}). Skipping MQTT publishing.")
        client = None

    # Connect to PostgreSQL — keeps one persistent connection open
    # so tshark sees ongoing TCP traffic rather than a new handshake each time
    log.info("Connecting to PostgreSQL for traffic generation...")
    try:
        pg = pg_connect()
        log.info("PostgreSQL connected. Traffic generation active.")
    except Exception as e:
        log.error(f"PostgreSQL connection failed: {e}")
        log.warning("Continuing without PostgreSQL traffic — tshark will have nothing to capture.")
        pg = None

    message_count = 0

    try:
        while True:
            # --- Wirepas MQTT message ---
            source  = random.choice(SENSOR_ADDRESSES)
            payload = fake_wirepas_payload(source)
            message_count += 1
            if client:
                client.publish(CFG["topic_wirepas"], json.dumps(payload), qos=1)
                log.info(
                    f"[{message_count}] MQTT → sensor={source} "
                    f"rssi={payload['rssi']}dBm "
                    f"hops={payload['hop_count']} "
                    f"travel={payload['travel_time_ms']}ms"
                )

            # --- PostgreSQL traffic for tshark ---
            if pg:
                queries = generate_pg_traffic(pg)
                log.info(f"[{message_count}] PG   → {queries} queries fired (port 5432 traffic generated)")

            time.sleep(CFG["interval_s"])

    except KeyboardInterrupt:
        log.info(f"Stopped after {message_count} cycles.")
        if client:
            client.loop_stop()
        if pg:
            pg.close()


if __name__ == "__main__":
    main()