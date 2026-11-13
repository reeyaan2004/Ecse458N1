# Wirepas Evaluation Application - Firmware Versions

## V1 — Default Evaluation Application

The original Wirepas evaluation application, with no custom payload modifications. It sends the standard 13-byte periodic message (every 10 seconds by default) and a 3-byte button-event message when the button is pressed.

## V2 — Custom 80-Byte Payload

Based on V1, but uses a custom function (`NIKHIL()`) to construct a sample **80-byte button-event payload**. The first three bytes contain the original button-event information, and the remaining 77 bytes are initialized to zero. The original periodic messaging behavior is preserved.

## V3 — Custom 80-Byte Payload with Device ID

Same as V2, with one additional field: a **Device ID in byte 3**. Assign a different `DEVICE_ID` to each Thingy:91X before building and flashing, so their payloads can be distinguished. The packet remains 80 bytes long.

## V3 Payload Structure

| Byte | Meaning |
|---|---|
| 0 | Message ID = `1` (button event) |
| 1 | Button ID |
| 2 | Button state = `2` |
| 3 | Device ID = `1`, `4`, `5`, etc. |
| 4–79 | Zero padding |
