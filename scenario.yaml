# ============================================================
# PROJECT: MonitorIoT
# HERTZBENCH SCENARIO
# ESP32 SMART FAN CONTROLLER
# ============================================================

name: monitoriot-fan-wifi

seed: 42

duration: 60s

# ------------------------------------------------------------
# RADIO ENVIRONMENT
# ------------------------------------------------------------

environment:
  preset: indoor_office
  shadowing_sigma_db: 0
  noise_figure_db: 10
  base_latency_ms: 1
  retry_limit: 7

  obstacles:
    - polygon:
        - [10, -5]
        - [10, 5]
      attenuation_db: 8

# ------------------------------------------------------------
# NETWORK
# ------------------------------------------------------------

network:
  subnet: 192.168.4.0/24

# ------------------------------------------------------------
# ESP32 NODES
# ------------------------------------------------------------

nodes:

  # ESP32 SENSOR
  - id: sensor
    board: esp32
    firmware: ./Arduino/Sensor
    position: [0, 0]

    radios:
      - phy: wifi
        channel: 6
        tx_power_dbm: 15

  # ESP32 CONTROL
  - id: control
    board: esp32
    firmware: ./Arduino/Control
    position: [5, 0]

    radios:
      - phy: wifi
        channel: 6
        tx_power_dbm: 15

# ------------------------------------------------------------
# TIMELINE
# ------------------------------------------------------------

timeline:

  # INITIAL CONNECTION
  - at: 0s
    label: initial-connection

  # CONTROLLER MOVES AWAY
  - at: 20s
    label: controller-moving-away
    move:
      node: control
      to: [15, 0]

  # SIGNAL DEGRADATION
  - at: 40s
    label: weak-signal
    move:
      node: control
      to: [35, 0]

# ------------------------------------------------------------
# OUTPUT FILES
# ------------------------------------------------------------

outputs:
  metrics: ./out/metrics.json
  pcap: ./out/air.pcap
  events: ./out/events.jsonl
