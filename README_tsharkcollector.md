# tshark_collector Guide

`tshark_collector.py` runs `tshark` on a network interface, aggregates packet statistics over a time window (default 10 s), and inserts one summary row per window into the `tshark_metrics` table in PostgreSQL.

| Metric | Source field | Meaning |
|---|---|---|
| `tcp_retransmits` | `tcp.analysis.retransmission` | Packets that had to be re-sent |
| `dup_acks` | `tcp.analysis.duplicate_ack` | Duplicate ACKs (a sign of loss) |
| `lost_segments` | `tcp.analysis.lost_segment` | TCP segments detected as missing |
| `crc_errors` | `eth.fcs_bad` | Ethernet frames with a bad checksum |
| `packets_total` | | Packets seen in the window |
| `bytes_total` | | Bytes seen in the window |
| `throughput_bps` | | `bytes_total * 8 / window seconds` |
| `jitter_ms` | | Mean absolute deviation of inter-packet arrival times |

## What this does and does not measure

- It measures the **IP/TCP link between the Pi and the database**, not the DECT NR+ radio link.
- **True BER cannot be measured with tshark.** Bit errors happen at the radio PHY layer. Frames that fail the CRC check are dropped before they become IP packets, so tshark never sees them. The metrics above are transport-layer symptoms of a bad link, not BER.
- `crc_errors` only counts Ethernet FCS failures, and many network cards discard bad frames before tshark can see them, so expect this to be 0 most of the time.
- On the **loopback interface** (used for testing), nothing is ever dropped or corrupted, so `tcp_retransmits`, `dup_acks`, `lost_segments`, and `crc_errors` will always be 0.

---

# Part 1: Typical use on the Raspberry Pi

## Architecture

```
Pi (tshark_collector.py)                    Laptop / DB server
  tshark watches eth0 (port 5432)  ------>  PostgreSQL (port 5432)
  psycopg2 inserts one row / window ----->  tshark_metrics table
```

The script runs on the Pi. tshark captures the traffic between the Pi and the database, and psycopg2 sends the summary rows over that same connection. Note that **the collector's own inserts are part of the traffic it measures**.

## 1. Prepare the database server (the laptop)

**Create the database and set a password for the `postgres` user:**

```bash
sudo -u postgres psql -c "CREATE DATABASE metrics;"
sudo -u postgres psql -c "ALTER USER postgres PASSWORD 'choose-a-password';"
```

(On Windows, use SQL Shell (psql) or pgAdmin instead.)

**Allow remote connections.** In `postgresql.conf`:

```
listen_addresses = '*'
```

In `pg_hba.conf`, add a line for the Pi (replace `<pi-ip>`):

```
host    metrics    postgres    <pi-ip>/32    scram-sha-256
```

Restart PostgreSQL after changing either file.

**Open port 5432** to the Pi in the laptop's firewall:

```bash
# Linux (ufw)
sudo ufw allow from <pi-ip> to any port 5432
```

On Windows, add an inbound rule for TCP port 5432 in Windows Defender Firewall.

## 2. Prepare the Pi

```bash
sudo apt update
sudo apt install tshark python3-venv
```

When asked whether non-root users may capture packets, answer **Yes**. Then add your user to the capture group and log out and back in:

```bash
sudo usermod -aG wireshark $USER
```

Install the Python dependency in a virtual environment (recent Raspberry Pi OS blocks system-wide pip installs):

```bash
python3 -m venv ~/venv
source ~/venv/bin/activate
pip install psycopg2-binary
```

Copy `tshark_collector.py` to the Pi, for example with `scp`.

## 3. Check connectivity before running

From the Pi:

```bash
nc -zv <laptop-ip> 5432
psql -h <laptop-ip> -U postgres -d metrics -c "SELECT 1;"
```

If `nc` fails, it is a firewall or `listen_addresses` problem. If `psql` fails, check `pg_hba.conf` and the password. (`sudo apt install postgresql-client` if `psql` is missing.)

## 4. Find the right interface

```bash
ip link show
```

Use `eth0` for wired, `wlan0` for Wi-Fi.

## 5. Configuration

All settings are read from environment variables, with defaults in the `CFG` block at the top of the script.

| Variable | Meaning | Example |
|---|---|---|
| `PG_HOST` | IP of the machine running PostgreSQL | `192.168.1.50` |
| `PG_PORT` | PostgreSQL port | `5432` |
| `PG_DB` | Database name | `metrics` |
| `PG_USER` | Database user | `postgres` |
| `PG_PASSWORD` | Database password | |
| `TSHARK_IFACE` | Interface to capture on | `eth0` |
| `DB_HOST_IP` | Only capture traffic to/from this IP (optional) | `192.168.1.50` |
| `DB_PORT_TSHARK` | Port used in the capture filter | `5432` |
| `TSHARK_FLUSH` | Seconds per aggregation window | `10` |

## 6. Run it

```bash
source ~/venv/bin/activate
PG_HOST=192.168.1.50 PG_PASSWORD='choose-a-password' \
TSHARK_IFACE=eth0 DB_HOST_IP=192.168.1.50 \
python3 tshark_collector.py
```

You should see `PostgreSQL table ready.` followed by a `flush:` line about every 10 seconds.

## 7. Run it in the background

**Quick option:**

```bash
nohup env PG_HOST=192.168.1.50 PG_PASSWORD='choose-a-password' \
  TSHARK_IFACE=eth0 DB_HOST_IP=192.168.1.50 \
  ~/venv/bin/python tshark_collector.py > collector.log 2>&1 &
```

**Better option: a systemd service that starts on boot and restarts on failure.** Create `/etc/systemd/system/tshark-collector.service` (replace `pi` and the paths with your own):

```ini
[Unit]
Description=tshark metrics collector
After=network-online.target
Wants=network-online.target

[Service]
User=pi
Group=wireshark
WorkingDirectory=/home/pi
Environment=PG_HOST=192.168.1.50
Environment=PG_PASSWORD=choose-a-password
Environment=TSHARK_IFACE=eth0
Environment=DB_HOST_IP=192.168.1.50
ExecStart=/home/pi/venv/bin/python /home/pi/tshark_collector.py
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target
```

Then:

```bash
sudo systemctl daemon-reload
sudo systemctl enable --now tshark-collector
sudo systemctl status tshark-collector
journalctl -u tshark-collector -f      # live logs
```

The script does not restart tshark by itself if tshark crashes, so using systemd's `Restart=on-failure` is recommended. Because the password is stored in the unit file, restrict who can read it.

## 8. Verify the data

On the laptop:

```sql
SELECT ts, packets_total, throughput_bps, jitter_ms,
       tcp_retransmits, dup_acks, crc_errors
FROM tshark_metrics
ORDER BY ts DESC
LIMIT 10;
```

## Notes for the real deployment

- Windows firewall on the laptop is the most common reason the Pi cannot connect.
- Rows are written about every 10 seconds, but the window can run slightly longer because the script only checks the clock when a packet arrives.
- If there is no traffic in a window, no row is written for it.
- `throughput_bps` is calculated with the actual window length, so it stays correct even when the window runs long.

---

# Part 2: Testing with simulator_v2.py (Windows / Linux / macOS)

You can test the whole collector on one machine with no Pi. `simulator_v2.py` keeps a persistent connection to PostgreSQL and fires a burst of `SELECT` queries every 3 seconds. That gives tshark real TCP traffic on port 5432, and `tshark_collector.py` measures it.

```
simulator_v2.py  --SELECT queries-->  PostgreSQL (localhost:5432)
                                           ^
tshark (on loopback) watches this traffic  |
tshark_collector.py  --INSERT summary rows-+
```

MQTT in the simulator is optional. If no broker is running, it prints a warning and carries on with PostgreSQL traffic only.

## Step 1: Install the requirements

**Linux (Debian/Ubuntu):**

```bash
sudo apt install postgresql tshark python3-pip
sudo usermod -aG wireshark $USER      # then log out and back in
pip install psycopg2-binary paho-mqtt
```

Answer **Yes** if the installer asks whether non-root users can capture packets.

**macOS:**

```bash
brew install postgresql@16
brew services start postgresql@16
brew install --cask wireshark
pip3 install psycopg2-binary paho-mqtt
```

The Wireshark package includes an installer called **ChmodBPF**. Run it so your user can capture packets without sudo, and make sure `tshark` is on your PATH (`tshark -v`).

**Windows:**

1. Install PostgreSQL from postgresql.org. Choose a password for the `postgres` user and remember it.
2. Install Wireshark from wireshark.org with the **Npcap** option ticked. Npcap is what allows loopback capture.
3. Install Python from python.org and tick **"Add python.exe to PATH"**.
4. Make sure `tshark` is on your PATH. Test with `tshark -v`. If it is not found, add `C:\Program Files\Wireshark` to PATH and restart VS Code.
5. In the VS Code terminal: `python -m pip install psycopg2-binary paho-mqtt`

## Step 2: Create the database and set a password

**Linux:**

```bash
sudo -u postgres psql -c "CREATE DATABASE metrics;"
sudo -u postgres psql -c "ALTER USER postgres PASSWORD 'testpass';"
```

**macOS:** Homebrew creates a superuser named after your macOS username, not `postgres`. Create the `postgres` role the scripts expect:

```bash
createdb metrics
createuser -s postgres
psql -d metrics -c "ALTER USER postgres PASSWORD 'testpass';"
```

**Windows:** open **SQL Shell (psql)** from the Start menu, press Enter through the defaults, enter your password, then run:

```sql
CREATE DATABASE metrics;
```

The password is required because the scripts connect to `localhost` over TCP.

## Step 3: Find the loopback interface

Both scripts talk to PostgreSQL on the same machine, so the traffic stays on loopback. tshark must listen there, not on `eth0` or Wi-Fi.

```
tshark -D
```

| OS | What to look for | Value for `TSHARK_IFACE` |
|---|---|---|
| Linux | `lo` | `lo` |
| macOS | `lo0` | `lo0` |
| Windows | `Adapter for loopback traffic capture` (a numbered entry) | that number, e.g. `8` |

On Windows, if no loopback adapter is listed, reinstall the latest Npcap from npcap.com.

## Step 4: Set the password in the simulator

Open `simulator_v2.py` and edit the `CFG` block:

```python
"pg_password": "testpass",
```

On macOS, if your `postgres` role does not exist, set `"pg_user"` to the role you created. Python does not treat `$` specially, so special characters are fine in this file.

## Step 5: Start the collector first (terminal 1)

Start the collector before the simulator because it creates the `tshark_metrics` table that the simulator queries.

**Linux / macOS (bash/zsh):**

```bash
PG_HOST=localhost PG_PASSWORD='testpass' TSHARK_IFACE=lo python3 tshark_collector.py
```

(Use `TSHARK_IFACE=lo0` on macOS.)

**Windows (PowerShell):**

```powershell
$env:PG_HOST = 'localhost'
$env:PG_PASSWORD = 'testpass'
$env:TSHARK_IFACE = '8'      # the loopback number from tshark -D
python tshark_collector.py
```

Two PowerShell rules that cause most errors:

- Use `=` to assign (not `:`).
- Put passwords in **single quotes**. In double quotes, PowerShell expands `$` sequences, so a password such as `abc$$` is silently changed and authentication fails.

Environment variables only last for the terminal where you set them. Set them in the same terminal where you run the script, or edit the defaults in the `CFG` block.

You should see:

```
PostgreSQL table ready.
Starting tshark: tshark -i lo -f port 5432 ...
```

## Step 6: Start the simulator (terminal 2)

```
python3 simulator_v2.py        # Linux / macOS
python simulator_v2.py         # Windows
```

You will see an MQTT warning, which is expected, then:

```
PostgreSQL connected. Traffic generation active.
[1] PG -> 5 queries fired (port 5432 traffic generated)
```

## Step 7: Check the results

Within roughly 10 to 15 seconds the collector prints a line such as:

```
flush: 92 pkts | retx=0 crc=0 jitter=189.44ms bps=5722
```

Query the table:

```bash
psql -h localhost -U postgres -d metrics -c "SELECT ts, packets_total, throughput_bps, jitter_ms, tcp_retransmits, crc_errors FROM tshark_metrics ORDER BY ts DESC LIMIT 5;"
```

**Windows:** `psql` is not on PATH by default. Use the full path (change `18` to your version) and set the password first:

```powershell
$env:PGPASSWORD = 'testpass'
& "C:\Program Files\PostgreSQL\18\bin\psql.exe" -U postgres -d metrics -c "SELECT ts, packets_total, throughput_bps, jitter_ms FROM tshark_metrics ORDER BY ts DESC LIMIT 5;"
```

You can also use pgAdmin's Query Tool.

## What to expect

| Column | Expected in the loopback test |
|---|---|
| `packets_total` | About 90 to 120 per window |
| `throughput_bps` | A few thousand to about 8000 |
| `jitter_ms` | Roughly 100 to 200 ms. This is mostly an artifact of the simulator, which sends bursts about 3 s apart, so treat it as a relative trend only |
| `tcp_retransmits`, `dup_acks`, `lost_segments` | 0 (loopback never drops packets) |
| `crc_errors` | 0 (loopback has no Ethernet FCS) |

If `packets_total` looks roughly double what you expect, or `jitter_ms` is in the billions, your copy of `tshark_collector.py` is missing this fix in `parse_line`, right after `layers = obj.get("layers", {})`:

```python
if not layers:
    return None   # tshark -T ek also emits {"index": ...} lines; ignore them
```

To clear bad rows: `TRUNCATE tshark_metrics;`

## Seeing non-zero error counters (optional)

Loopback cannot produce errors. To exercise those columns you can either run the collector on the Pi over a real link, or inject artificial loss on Linux with `tc`/`netem` (for example on a real interface, not loopback):

```bash
sudo tc qdisc add dev eth0 root netem loss 5%
# ...run the test...
sudo tc qdisc del dev eth0 root netem
```

On Windows there is no built-in equivalent. Use WSL or a tool such as Clumsy.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| `could not translate host name "192.168.x.x"` | `PG_HOST` was not set in this terminal, so the placeholder default was used |
| `password authentication failed for user "postgres"` | Wrong password, or on Windows a password in double quotes that contains `$` |
| `FileNotFoundError` for tshark | `tshark` is not on PATH, or the terminal/VS Code was not restarted after changing PATH |
| tshark `permission denied` (Linux) | You have not logged out and back in after joining the `wireshark` group |
| tshark permission denied (macOS) | ChmodBPF is not installed |
| tshark cannot capture (Windows) | Npcap missing, or run VS Code as Administrator |
| Collector runs but no `flush:` lines | Wrong interface in `TSHARK_IFACE`. Check `tshark -D` |
| `relation "tshark_metrics" does not exist` in the simulator | Simulator started before the collector |
| `pip` is not recognized (Windows) | Use `python -m pip ...`, or reinstall Python with "Add to PATH" ticked |
| Pi cannot connect to the laptop's database | `listen_addresses`, `pg_hba.conf`, or the laptop firewall (see Part 1) |
