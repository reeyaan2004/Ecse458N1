# DECT NR+ Wireless Mesh for Smart Building Management Systems

## Project Overview

This capstone project explores the design, implementation, and evaluation of a multi-node **DECT NR+ wireless mesh network** tailored for smart building applications including HVAC control, lighting automation, and indoor air quality (IAQ) monitoring.

The goal is to demonstrate that DECT NR+ can serve as a unified, low-power, long-range, and secure wireless backbone for building management systems (BMS)—replacing fragmented proprietary networks with a single, manageable platform.

### Key Vision

Traditional building networks rely on a mix of wired and wireless sensors, controllers, and ballasts using various protocols, each with their own gateways. This increases:
- Installation costs and complexity
- Network management overhead
- Cybersecurity risks

**DECT NR+** offers a single wireless protocol that addresses smart building sensing and control use cases in one cohesive system.

---

## Project Objectives

1. **Set up and operate** a DECT NR+ mesh network using vendor development kits
2. **Develop embedded firmware** to simulate building sensors (temperature, etc.) and an HVAC controller (thermostat logic)
3. **Design and implement** a data pipeline to collect device and network metrics (MQTT → time-series database → dashboards)
4. **Quantitatively evaluate** latency, packet loss, throughput, range, energy consumption, reliability, and self-healing behavior
5. **Document best-practice** application patterns for robust BMS communications over DECT NR+

---

## Success Criteria

- ✅ Stable multi-node DECT NR+ mesh with simulated sensors and a controller responding to commands
- ✅ Automated data collection with live dashboards presenting latency, reliability, and energy metrics
- ✅ Evidence of self-healing after induced node/link failures, with measured recovery times
- ✅ Clear documentation and code repository with build/run instructions

---

## Project Timeline

### Winter 2026 (Jan–Apr)

- Hardware procurement and vendor toolkit setup
- Toolchain & SDK configuration
- Initial mesh network bring-up and validation
- Basic sensor firmware and controller command path implementation
- MQTT broker and initial data sink deployment
- First dashboard prototypes
- Test plan definition and measurement script development

### Fall 2026 (Sep–Dec)

- Multi-node expansion and firmware feature hardening
- Formal test campaigns:
  - Latency and packet loss measurements
  - Reliability assessment
  - Energy consumption profiling
  - Range testing
- Dashboard refinement and diagnostics integration
- Mid-project presentation
- Final poster and engineering playbook preparation
- Final report submission and code repository completion

---

## Repository Structure

```
Ecse458N1/
├── README.md                 # This file
├── firmware/                 # Embedded firmware for sensors and controller
├── pipeline/                 # Data collection and ingestion scripts
├── dashboards/               # Visualization and monitoring dashboards
├── tests/                    # Automated test scripts and test plans
├── docs/                     # Project documentation and engineering playbook
└── config/                   # Configuration files (MQTT, network, etc.)
```

---

## Scope & Non-Goals

### Scope
- Functional prototype and engineering analysis suitable for public demonstration and final report
- Multi-node mesh network with simulated BMS applications

### Non-Goals
- Publication-quality research
- Custom hardware PCB design (unless time permits)

---

## Getting Started

*(Add detailed setup instructions as the project progresses)*

### Prerequisites
- DECT NR+ vendor development kits
- MQTT broker (e.g., Mosquitto)
- Time-series database (e.g., InfluxDB, Prometheus)
- Python 3.8+ (for data pipeline and scripts)

### Installation

1. Clone this repository
2. See [`docs/SETUP.md`](docs/SETUP.md) for detailed hardware and software setup instructions
3. Follow [`firmware/README.md`](firmware/README.md) to build and flash the device firmware
4. Deploy the data pipeline: see [`pipeline/README.md`](pipeline/README.md)
5. Access dashboards at `http://localhost:3000` (or configured host)

---

## Key Performance Metrics

This project will evaluate and document:

- **Latency**: End-to-end message delivery times
- **Packet Loss**: Reliability under normal and degraded conditions
- **Throughput**: Maximum sustained data rate per node and mesh
- **Range**: Effective communication distance in indoor environments
- **Energy Consumption**: Battery life and power profiles per device
- **Self-Healing**: Network recovery time after node/link failures
- **Scalability**: Performance as the mesh expands

---

## Documentation

- **[Setup Guide](docs/SETUP.md)** – Hardware procurement, SDK installation, and network configuration
- **[Firmware Guide](firmware/README.md)** – Embedded code structure and build instructions
- **[Data Pipeline](pipeline/README.md)** – MQTT broker setup, data ingestion, and storage
- **[Testing & Measurements](tests/README.md)** – Test plans, automation scripts, and result interpretation
- **[Engineering Playbook](docs/PLAYBOOK.md)** – Best practices and design patterns for BMS over DECT NR+

---

## Team & Contact

**Capstone Project:** ECSE 458, Winter–Fall 2026  
**Repository:** [reeyaan2004/Ecse458N1](https://github.com/reeyaan2004/Ecse458N1)

For questions or contributions, please open an issue or pull request.

---

## License

*(Specify license as appropriate for your institution and team)*

---

## Acknowledgments

- DECT NR+ vendors and development kit providers
- Advisor and lab support
- Building management system domain expertise and references
