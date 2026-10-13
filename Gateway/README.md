
# GATEWAY
### 1. MQTT Subscriber (Initial Version)

This is the initial version of the MQTT subscriber script for the building management system.

The script connects to the **Mosquitto MQTT broker** running on the Raspberry Pi and subscribes to **Wirepas uplink messages** from the gateway.

Whenever a message is received, the script displays its contents in a human-readable format in the terminal, including:

- Timestamp
- Gateway and sink information
- Device address
- Network address
- Source and destination endpoints
- Hop count
- Payload size
- Payload content (HEX, text, or JSON)

This initial version is intended for basic testing and monitoring of incoming sensor data. Future versions will include additional data processing and integration with the building management dashboard.

#### 2. Requirements

- Python 3
- Running Mosquitto MQTT broker
- Wirepas Gateway services configured and running
- `wirepas-mqtt-library` Python package

#### Dependencies

The following dependency is included in `requirements.txt`:

```txt
wirepas-mqtt-library
```

The `json`, `datetime`, and `threading` modules are included in Python's standard library and do not require separate installation.

#### 3. Installation

From the directory containing the subscriber script:

#### Step 1: Create a virtual environment

```bash
python3 -m venv .venv
```

#### Step 2: Activate the virtual environment

```bash
source .venv/bin/activate
```

#### Step 3: Install dependencies

```bash
pip install -r requirements.txt
```

### 4. Configuration

The MQTT connection settings are defined at the beginning of the Python script:

```python
MQTT_HOST = "localhost"
MQTT_PORT = 1883
GATEWAY_ID = "EC-6"
```

These settings assume the script runs directly on the Raspberry Pi, where the Mosquitto broker is accessible through port `1883`.

### 5. Running the Subscriber

Make sure the Mosquitto broker and Wirepas Gateway services are running.

With the virtual environment activated, execute:

```bash
python3 subscriber.py
```

The script will connect to Mosquitto and begin listening for incoming Wirepas uplink messages.

Press `Ctrl+C` to stop the subscriber.
