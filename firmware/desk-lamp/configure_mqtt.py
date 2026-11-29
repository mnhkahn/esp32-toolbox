#!/usr/bin/env python3
"""Set the Home Assistant MQTT broker over USB without changing Wi-Fi credentials."""
import argparse
from getpass import getpass
from urllib.parse import urlsplit

from mcp_bridge import Hardware


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="ESP32-S3 serial port")
    parser.add_argument("--broker", required=True, help="mqtt://host:1883 or mqtts://host:8883")
    parser.add_argument("--username", default="", help="MQTT account (prompts for password)")
    args = parser.parse_args()
    address = urlsplit(args.broker)
    if (address.scheme not in {"mqtt", "mqtts"} or not address.hostname
            or address.username is not None or address.path not in ("", "/")
            or address.query or address.fragment):
        parser.error("use a broker URL without credentials, path, query or fragment")
    password = getpass("MQTT password: ") if args.username else ""
    board = Hardware(args.port)
    try:
        board.call("mqtt.configure", {"uri": args.broker, "username": args.username, "password": password})
        board.call("network.restart", {})
    finally:
        board.close()
    print("MQTT settings saved. The board will announce its lamp after reconnecting.")


if __name__ == "__main__":
    main()
