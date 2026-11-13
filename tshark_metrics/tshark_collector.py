#!/usr/bin/env python3
"""
tshark_collector.py
===================
Runs tshark on the network interface, aggregates packet statistics
over a time window, and inserts one summary row per window into
PostgreSQL.

Metrics captured per window:
  - tcp_retransmits   (tcp.analysis.retransmission)
  - dup_acks          (tcp.analysis.duplicate_ack)
  - lost_segments     (tcp.analysis.lost_segment)
  - crc_errors        (eth.fcs_bad)
  - packets_total
  - bytes_total
  - throughput_bps
  - jitter_ms         (mean absolute deviation of inter-packet arrival times)

Dependencies:
    pip install psycopg2-binary
    sudo apt install tshark
    sudo usermod -aG wireshark $USER   # then log out and back in
"""

import os
import json
import time
import subprocess
import logging
from datetime import datetime, timezone

import psycopg2

# ---------------------------------------------------------------------------
# CONFIG
# ---------------------------------------------------------------------------
CFG = {
    # --- PostgreSQL ---
    "pg_host":     os.getenv("PG_HOST", "192.168.x.x"),   # <-- DB server IP (use localhost when testing locally)
    "pg_port":     int(os.getenv("PG_PORT", 5432)),
    "pg_db":       os.getenv("PG_DB", "metrics"),
    "pg_user":     os.getenv("PG_USER", "postgres"),
    "pg_password": os.getenv("PG_PASSWORD", ""),

    # --- tshark ---
    # Network interface to capture on. Run `ip link show` to list them.
    "tshark_iface":   os.getenv("TSHARK_IFACE", "eth0"),
    # IP of the PostgreSQL server. Leave blank to capture all traffic on db_port.
    "db_host_ip":     os.getenv("DB_HOST_IP", ""),
    "db_port":        os.getenv("DB_PORT_TSHARK", "5432"),
    # Seconds per aggregation window (one DB row is written per window).
    "tshark_flush_s": int(os.getenv("TSHARK_FLUSH", 10)),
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
# PostgreSQL
# ---------------------------------------------------------------------------

def pg_connect():
    return psycopg2.connect(
        host=CFG["pg_host"],
        port=CFG["pg_port"],
        dbname=CFG["pg_db"],
        user=CFG["pg_user"],
        password=CFG["pg_password"],
    )


def pg_init(conn):
    """Create the tshark_metrics table if it doesn't exist."""
    with conn.cursor() as cur:
        cur.execute("""
            CREATE TABLE IF NOT EXISTS tshark_metrics (
                id              BIGSERIAL PRIMARY KEY,
                ts              TIMESTAMPTZ NOT NULL DEFAULT NOW(),
                window_start    TIMESTAMPTZ,
                window_end      TIMESTAMPTZ,
                tcp_retransmits INTEGER,
                dup_acks        INTEGER,
                crc_errors      INTEGER,
                packets_total   INTEGER,
                bytes_total     BIGINT,
                throughput_bps  DOUBLE PRECISION,
                jitter_ms       DOUBLE PRECISION,
                lost_segments   INTEGER
            );
        """)
        cur.execute("""
            CREATE INDEX IF NOT EXISTS idx_tshark_ts ON tshark_metrics (ts DESC);
        """)
    conn.commit()
    log.info("PostgreSQL table ready.")


def insert_row(conn, row):
    sql = """
        INSERT INTO tshark_metrics
          (window_start, window_end, tcp_retransmits, dup_acks, crc_errors,
           packets_total, bytes_total, throughput_bps, jitter_ms, lost_segments)
        VALUES
          (%(window_start)s, %(window_end)s, %(tcp_retransmits)s, %(dup_acks)s,
           %(crc_errors)s, %(packets_total)s, %(bytes_total)s,
           %(throughput_bps)s, %(jitter_ms)s, %(lost_segments)s)
    """
    with conn.cursor() as cur:
        cur.execute(sql, row)
    conn.commit()

# ---------------------------------------------------------------------------
# tshark
# ---------------------------------------------------------------------------

def build_tshark_cmd():
    if CFG["db_host_ip"]:
        cap_filter = f"host {CFG['db_host_ip']} and port {CFG['db_port']}"
    else:
        cap_filter = f"port {CFG['db_port']}"

    return [
        "tshark",
        "-i", CFG["tshark_iface"],
        "-f", cap_filter,           # BPF capture filter
        "-T", "ek",                 # one JSON object per line
        "-e", "frame.time_epoch",
        "-e", "frame.len",
        "-e", "tcp.analysis.retransmission",
        "-e", "tcp.analysis.duplicate_ack",
        "-e", "tcp.analysis.lost_segment",
        "-e", "eth.fcs_bad",
        "-l",                       # flush stdout after each packet
    ]


def parse_line(line):
    """Parse one tshark -T ek JSON line into a flat dict."""
    try:
        obj = json.loads(line)
    except json.JSONDecodeError:
        return None

    layers = obj.get("layers", {})
    if not layers:
        return None   # tshark -T ek also emits {"index": ...} lines; ignore them

    def get(field, default=None):
        val = layers.get(field)
        if isinstance(val, list):
            val = val[0]
        return val if val is not None else default

    try:
        return {
            "ts":         float(get("frame_time_epoch", 0)),
            "length":     int(get("frame_len", 0)),
            "retransmit": get("tcp_analysis_retransmission") == "1",
            "dup_ack":    get("tcp_analysis_duplicate_ack") == "1",
            "lost_seg":   get("tcp_analysis_lost_segment") == "1",
            "crc_bad":    get("eth_fcs_bad") == "1",
        }
    except (ValueError, TypeError):
        return None


def summarize(packets, window_start, window_end):
    """Turn a list of packets into one summary row."""
    duration_s = (window_end - window_start).total_seconds() or 1.0
    bytes_total = sum(p["length"] for p in packets)

    # Jitter: mean absolute deviation of inter-packet arrival times (ms)
    timestamps = sorted(p["ts"] for p in packets)
    if len(timestamps) > 1:
        deltas = [(timestamps[i + 1] - timestamps[i]) * 1000
                  for i in range(len(timestamps) - 1)]
        mean_d = sum(deltas) / len(deltas)
        jitter_ms = sum(abs(d - mean_d) for d in deltas) / len(deltas)
    else:
        jitter_ms = 0.0

    return {
        "window_start":    window_start,
        "window_end":      window_end,
        "tcp_retransmits": sum(1 for p in packets if p["retransmit"]),
        "dup_acks":        sum(1 for p in packets if p["dup_ack"]),
        "crc_errors":      sum(1 for p in packets if p["crc_bad"]),
        "packets_total":   len(packets),
        "bytes_total":     bytes_total,
        "throughput_bps":  (bytes_total * 8) / duration_s,
        "jitter_ms":       jitter_ms,
        "lost_segments":   sum(1 for p in packets if p["lost_seg"]),
    }

# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main():
    log.info("Connecting to PostgreSQL...")
    pg = pg_connect()
    pg_init(pg)

    cmd = build_tshark_cmd()
    log.info(f"Starting tshark: {' '.join(cmd)}")
    proc = subprocess.Popen(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.DEVNULL,
        text=True,
    )

    window_packets = []
    window_start   = datetime.now(timezone.utc)
    last_flush     = time.monotonic()

    try:
        for line in proc.stdout:
            line = line.strip()
            if not line:
                continue

            pkt = parse_line(line)
            if pkt:
                window_packets.append(pkt)

            if time.monotonic() - last_flush >= CFG["tshark_flush_s"]:
                window_end = datetime.now(timezone.utc)
                if window_packets:
                    row = summarize(window_packets, window_start, window_end)
                    insert_row(pg, row)
                    log.info(
                        f"flush: {row['packets_total']} pkts | "
                        f"retx={row['tcp_retransmits']} crc={row['crc_errors']} "
                        f"jitter={row['jitter_ms']:.2f}ms "
                        f"bps={row['throughput_bps']:.0f}"
                    )
                window_packets = []
                window_start   = window_end
                last_flush     = time.monotonic()
    except KeyboardInterrupt:
        log.info("Shutting down.")
    finally:
        proc.terminate()
        pg.close()


if __name__ == "__main__":
    main()