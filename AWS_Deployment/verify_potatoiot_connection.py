"""Verify PotatoIoT device TLS and MQTT authorization, without publishing readings.

Uses only Python's standard library. Private credentials stay in local/.
Run before enabling this same client ID on the S3: AWS allows one connection/ID.
"""
import json
from pathlib import Path
import socket
import ssl

ROOT = Path(__file__).resolve().parent


def verify():
    config = json.loads((ROOT / "PotatoIoT_config.json").read_text(encoding="utf-8"))
    context = ssl.create_default_context(cafile=str(ROOT / "local/AmazonRootCA1.pem"))
    context.load_cert_chain(
        str(ROOT / "local/PotatoIoT_certificate.pem.crt"),
        str(ROOT / "local/PotatoIoT_private.pem.key"),
    )
    client = config["client_id"].encode("utf-8")
    body = b"\x00\x04MQTT\x04\x02\x00\x1e" + len(client).to_bytes(2, "big") + client
    if len(body) >= 128:
        raise ValueError("PotatoIoT test client ID is too long")
    with socket.create_connection((config["endpoint"], 8883), timeout=10) as tcp:
        with context.wrap_socket(tcp, server_hostname=config["endpoint"]) as channel:
            channel.sendall(b"\x10" + bytes([len(body)]) + body)
            reply = bytearray()
            while len(reply) < 4:
                chunk = channel.recv(4 - len(reply))
                if not chunk:
                    raise RuntimeError("AWS closed the connection before MQTT authorization")
                reply.extend(chunk)
            if reply != b"\x20\x02\x00\x00":
                raise RuntimeError(f"AWS MQTT connection rejected: {reply.hex()}")
            print(f"PotatoIoT: TLS {channel.version()} and MQTT CONNECT accepted by AWS.")
            print("Source: this PC; no sensor readings or photos published.")
            channel.sendall(b"\xe0\x00")


if __name__ == "__main__":
    verify()
