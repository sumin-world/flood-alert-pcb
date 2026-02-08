"""MQTT subscriber that logs telemetry data from Crab's Ark sensor nodes.

Subscribes to all device telemetry topics, parses incoming JSON payloads,
and stores readings in a SQLite database for historical analysis and
trend detection.

Usage:
    python telemetry_logger.py --broker <host> --db ./telemetry.db
"""

import argparse
import json
import sqlite3
import time
from datetime import datetime, timezone

import paho.mqtt.client as mqtt

TOPIC_TELEMETRY = "crabs-ark/+/telemetry"
TOPIC_ALERT = "crabs-ark/+/alert"
TOPIC_STATUS = "crabs-ark/+/status"


def init_db(db_path: str) -> sqlite3.Connection:
    """Create tables if they do not exist."""
    conn = sqlite3.connect(db_path)
    conn.execute("PRAGMA journal_mode=WAL")
    conn.executescript("""
        CREATE TABLE IF NOT EXISTS telemetry (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            device_id TEXT NOT NULL,
            timestamp TEXT NOT NULL,
            water_level_cm REAL,
            water_distance_cm REAL,
            water_valid INTEGER,
            temp_c REAL,
            humidity_pct REAL,
            pressure_hpa REAL,
            pressure_delta_hpa REAL,
            env_valid INTEGER
        );

        CREATE TABLE IF NOT EXISTS alerts (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            device_id TEXT NOT NULL,
            timestamp TEXT NOT NULL,
            level TEXT NOT NULL,
            prev_level TEXT,
            water_cm REAL,
            rise_rate_cm_min REAL,
            pressure_delta_hpa REAL,
            escalated INTEGER
        );

        CREATE TABLE IF NOT EXISTS device_status (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            device_id TEXT NOT NULL,
            timestamp TEXT NOT NULL,
            uptime_s INTEGER,
            heap_kb REAL,
            wifi_rssi INTEGER
        );

        CREATE INDEX IF NOT EXISTS idx_telemetry_device_ts
            ON telemetry(device_id, timestamp);
        CREATE INDEX IF NOT EXISTS idx_alerts_device_ts
            ON alerts(device_id, timestamp);
    """)
    conn.commit()
    return conn


def extract_device_id(topic: str) -> str:
    """Extract device ID from MQTT topic: crabs-ark/{device_id}/..."""
    parts = topic.split("/")
    return parts[1] if len(parts) >= 3 else "unknown"


class TelemetryLogger:
    def __init__(self, db_conn: sqlite3.Connection):
        self.db = db_conn

    def on_connect(self, client, userdata, flags, rc, properties=None):
        if rc == 0:
            print(f"[Logger] Connected to broker")
            client.subscribe(TOPIC_TELEMETRY)
            client.subscribe(TOPIC_ALERT)
            client.subscribe(TOPIC_STATUS)
            print(f"[Logger] Subscribed to telemetry, alert, and status topics")
        else:
            print(f"[Logger] Connection failed: rc={rc}")

    def on_message(self, client, userdata, msg):
        try:
            payload = json.loads(msg.payload.decode("utf-8"))
        except (json.JSONDecodeError, UnicodeDecodeError) as e:
            print(f"[Logger] Parse error on {msg.topic}: {e}")
            return

        device_id = extract_device_id(msg.topic)
        now = datetime.now(timezone.utc).isoformat()

        if "/telemetry" in msg.topic:
            self._store_telemetry(device_id, now, payload)
        elif "/alert" in msg.topic:
            self._store_alert(device_id, now, payload)
        elif "/status" in msg.topic:
            self._store_status(device_id, now, payload)

    def _store_telemetry(self, device_id: str, ts: str, data: dict):
        water = data.get("water", {})
        env = data.get("env", {})
        self.db.execute(
            """INSERT INTO telemetry
               (device_id, timestamp, water_level_cm, water_distance_cm, water_valid,
                temp_c, humidity_pct, pressure_hpa, pressure_delta_hpa, env_valid)
               VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)""",
            (
                device_id, ts,
                water.get("level_cm"), water.get("distance_cm"), water.get("valid", False),
                env.get("temp_c"), env.get("humidity_pct"),
                env.get("pressure_hpa"), env.get("pressure_delta_hpa"), env.get("valid", False),
            ),
        )
        self.db.commit()

    def _store_alert(self, device_id: str, ts: str, data: dict):
        self.db.execute(
            """INSERT INTO alerts
               (device_id, timestamp, level, prev_level, water_cm,
                rise_rate_cm_min, pressure_delta_hpa, escalated)
               VALUES (?, ?, ?, ?, ?, ?, ?, ?)""",
            (
                device_id, ts,
                data.get("level"), data.get("prev_level"),
                data.get("water_cm"), data.get("rise_rate_cm_min"),
                data.get("pressure_delta_hpa"), data.get("escalated", False),
            ),
        )
        self.db.commit()
        level = data.get("level", "UNKNOWN")
        print(f"[Alert] {device_id}: {level} (water={data.get('water_cm', '?')}cm)")

    def _store_status(self, device_id: str, ts: str, data: dict):
        self.db.execute(
            """INSERT INTO device_status
               (device_id, timestamp, uptime_s, heap_kb, wifi_rssi)
               VALUES (?, ?, ?, ?, ?)""",
            (
                device_id, ts,
                data.get("uptime_s"), data.get("heap_kb"), data.get("wifi_rssi"),
            ),
        )
        self.db.commit()


def main():
    parser = argparse.ArgumentParser(description="Crab's Ark telemetry logger")
    parser.add_argument("--broker", required=True, help="MQTT broker hostname")
    parser.add_argument("--port", type=int, default=1883)
    parser.add_argument("--db", default="./telemetry.db", help="SQLite database path")
    args = parser.parse_args()

    db = init_db(args.db)
    logger = TelemetryLogger(db)

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.on_connect = logger.on_connect
    client.on_message = logger.on_message

    print(f"[Logger] Connecting to {args.broker}:{args.port}")
    client.connect(args.broker, args.port, keepalive=60)

    try:
        client.loop_forever()
    except KeyboardInterrupt:
        print("\n[Logger] Shutting down")
    finally:
        client.disconnect()
        db.close()


if __name__ == "__main__":
    main()
