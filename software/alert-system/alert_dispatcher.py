"""Alert notification dispatcher for Crab's Ark.

Subscribes to alert topics and dispatches notifications through configured
channels (console, webhook, push notification) based on alert severity.

Usage:
    python alert_dispatcher.py --broker <host> --webhook <url>
"""

import argparse
import json
import time
from datetime import datetime, timezone
from urllib.request import Request, urlopen
from urllib.error import URLError

import paho.mqtt.client as mqtt

TOPIC_ALERT = "crabs-ark/+/alert"

ALERT_MESSAGES = {
    "NONE": "Conditions have returned to normal.",
    "WATCH": "Elevated water level detected. Monitor the situation.",
    "WARNING": "Significant flood risk. Prepare to evacuate.",
    "CRITICAL": "Imminent flood danger. Evacuate immediately.",
}


def send_webhook(url: str, payload: dict) -> bool:
    """Send alert payload to a webhook endpoint."""
    try:
        data = json.dumps(payload).encode("utf-8")
        req = Request(url, data=data, headers={"Content-Type": "application/json"})
        with urlopen(req, timeout=10) as resp:
            return resp.status == 200
    except (URLError, OSError) as e:
        print(f"[Webhook] Failed: {e}")
        return False


class AlertDispatcher:
    def __init__(self, webhook_url: str | None = None):
        self.webhook_url = webhook_url
        self.last_alert_level: dict[str, str] = {}  # device_id -> level

    def on_connect(self, client, userdata, flags, rc, properties=None):
        if rc == 0:
            client.subscribe(TOPIC_ALERT)
            print("[Dispatcher] Connected and subscribed to alert topics")

    def on_message(self, client, userdata, msg):
        try:
            payload = json.loads(msg.payload.decode("utf-8"))
        except (json.JSONDecodeError, UnicodeDecodeError):
            return

        device_id = msg.topic.split("/")[1] if len(msg.topic.split("/")) >= 3 else "unknown"
        level = payload.get("level", "UNKNOWN")
        prev_level = payload.get("prev_level", "UNKNOWN")
        water_cm = payload.get("water_cm", -1)
        escalated = payload.get("escalated", False)

        # Deduplicate: only dispatch on level changes
        if self.last_alert_level.get(device_id) == level:
            return
        self.last_alert_level[device_id] = level

        ts = datetime.now(timezone.utc).strftime("%Y-%m-%d %H:%M:%S UTC")
        message = ALERT_MESSAGES.get(level, f"Unknown alert level: {level}")

        # Console notification
        severity_prefix = {
            "NONE": "INFO",
            "WATCH": "WATCH",
            "WARNING": "WARN",
            "CRITICAL": "CRIT",
        }.get(level, "????")

        print(f"\n[{severity_prefix}] [{ts}] Device: {device_id}")
        print(f"  Level: {prev_level} -> {level}")
        print(f"  Water: {water_cm:.1f} cm")
        print(f"  {message}\n")

        # Webhook notification for WARNING and CRITICAL
        if self.webhook_url and level in ("WARNING", "CRITICAL"):
            notification = {
                "device_id": device_id,
                "level": level,
                "message": message,
                "water_level_cm": water_cm,
                "rise_rate_cm_min": payload.get("rise_rate_cm_min", 0),
                "timestamp": ts,
            }
            success = send_webhook(self.webhook_url, notification)
            if success:
                print(f"[Webhook] Notification sent for {device_id} ({level})")


def main():
    parser = argparse.ArgumentParser(description="Crab's Ark alert dispatcher")
    parser.add_argument("--broker", required=True, help="MQTT broker hostname")
    parser.add_argument("--port", type=int, default=1883)
    parser.add_argument("--webhook", default=None, help="Webhook URL for WARNING/CRITICAL alerts")
    args = parser.parse_args()

    dispatcher = AlertDispatcher(webhook_url=args.webhook)

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.on_connect = dispatcher.on_connect
    client.on_message = dispatcher.on_message

    print(f"[Dispatcher] Connecting to {args.broker}:{args.port}")
    client.connect(args.broker, args.port, keepalive=60)

    try:
        client.loop_forever()
    except KeyboardInterrupt:
        print("\n[Dispatcher] Shutting down")
    finally:
        client.disconnect()


if __name__ == "__main__":
    main()
