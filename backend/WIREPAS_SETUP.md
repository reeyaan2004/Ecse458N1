# Wirepas database integration

The existing Home, Analytics and Network pages remain demo views. Open the new **Wirepas** sidebar page in the dashboard for real data. Node addresses are not mapped to building locations because no mapping was supplied. The firmware reports network metadata, not temperature/humidity/pressure; raw RX bytes are retained without guessing their format.

## PostgreSQL server
Create a database named `wirepas` and a login role named `wirepas` (or choose your own names). Configure PostgreSQL to accept TLS connections from the collector and API hosts only; restrict firewall and pg_hba.conf accordingly. Run the schema as the database owner or grant the collector INSERT and sequence privileges and the API SELECT privileges. Example from a machine with psql:

```
psql -h PUTSERVERIP -U wirepas -d wirepas -f backend/schema.sql
```

## Python (from project root, Linux/macOS shell)
```
python3 -m venv .venv
source .venv/bin/activate
pip install -r backend/requirements.txt
export DB_HOST=PUTSERVERIP      //PUTSERVERIP is whatever IP your server has, or change manually in the code
export DB_NAME=wirepas
export DB_USER=wirepas
export DB_PASSWORD='REPLACE_WITH_PASSWORD'
export DB_SSLMODE=require
export MQTT_HOST=localhost
python backend/wirepas_receiver.py
```
Set MQTT_PORT, MQTT_USERNAME and MQTT_PASSWORD if required. Use verify-full and a trusted server certificate for production. On Windows use PowerShell `$env:DB_HOST='PUTSERVERIP'` etc. Run the collector on the host that can reach the MQTT broker. In another terminal activate the environment and set the same DB variables (prefer a separate read-only API user), then run `python backend/api.py`.

## Dashboard
In a third terminal from project root:
```
npm ci
npm run dev
```
Open the Vite URL (typically http://localhost:5173), select Wirepas, choose a node and time range. Vite proxies API calls to localhost:5000. Alternatively `npm run build` then open http://localhost:5000 with the API running. Do not expose the development servers to untrusted networks; add authentication and a production WSGI server/reverse proxy before remote deployment.

## Behavior and limitations
Every valid custom packet part is stored with UTC-capable database receipt timestamp, MQTT topic, node address, report ID, offset and full decoded JSON. Graphs use offset zero only to avoid repeated metadata across multipart reports; raw parts are not reassembled. MQTT redeliveries can still duplicate rows; report IDs can reset on reboot so no global unique constraint is imposed. Failed inserts are logged, not buffered or retried; add durable buffering for loss-sensitive deployment. Each packet opens a database connection. Graphs show latest 20,000 first parts within the selected range. Missing presence flags produce gaps, not zero values. RX fields describe the last received message captured by firmware, not necessarily the uplink itself. Node addresses must be unique across monitored networks for the node selector; topic is retained for future network separation.

Offline decode still works: `python backend/wirepas_receiver.py --hex HEX` or `--file PATH`.

Validation: Python syntax and synthetic packet decode checked; live MQTT, PostgreSQL and browser integration require your environment.
