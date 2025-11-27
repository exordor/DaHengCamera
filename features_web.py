#!/usr/bin/env python3
"""Serve a simple web UI plus JSON APIs for PTP stats and feature snapshots."""

from http.server import HTTPServer, SimpleHTTPRequestHandler
from pathlib import Path
import json
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
WEB_DIR = ROOT / "web"
CAMERA_BIN = ROOT / "camera_test"


class CameraRequestHandler(SimpleHTTPRequestHandler):
    """Adds /api/* endpoints on top of the static file handler."""

    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(WEB_DIR), **kwargs)

    def do_GET(self):
        if self.path.startswith("/api/ptp"):
            self._proxy_camera(["--ptp-json", "--no-capture", "--no-dump-features"])
        elif self.path.startswith("/api/features"):
            self._proxy_camera(["--features-json", "--no-capture", "--no-dump-features"])
        else:
            super().do_GET()

    def do_POST(self):
        if self.path.startswith("/api/feature"):
            self._handle_feature_update()
        else:
            self.send_error(404, "Endpoint not found")

    def log_message(self, format, *args):  # noqa: D401 - keep default style quiet
        sys.stdout.write("[http] " + format % args + "\n")

    def _proxy_camera(self, extra_args):
        if not CAMERA_BIN.exists():
            self.send_error(500, "camera_test binary not found. Build it before starting the server.")
            return

        cmd = [str(CAMERA_BIN), *extra_args]
        try:
            completed = subprocess.run(
                cmd,
                capture_output=True,
                text=True,
                check=False,
            )
        except FileNotFoundError as exc:
            self.send_error(500, f"Failed to launch camera_test: {exc}")
            return

        if completed.returncode != 0:
            payload = {
                "error": "camera_test failed",
                "stderr": completed.stderr,
            }
            body = json.dumps(payload)
            self.send_response(500)
            self.send_header("Content-Type", "application/json")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body.encode())
            return

        body = completed.stdout.strip() or "{}"
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body.encode())

    def _handle_feature_update(self):
        if not CAMERA_BIN.exists():
            self.send_error(500, "camera_test binary not found. Build it before starting the server.")
            return

        length = int(self.headers.get("Content-Length", "0"))
        raw_body = self.rfile.read(length) if length > 0 else b""
        try:
            payload = json.loads(raw_body.decode() or "{}")
        except json.JSONDecodeError as exc:
            self.send_error(400, f"Invalid JSON payload: {exc}")
            return

        name = payload.get("name")
        value = payload.get("value")
        if not name:
            self.send_error(400, "Missing 'name' in body")
            return

        if value is None:
            self.send_error(400, "Missing 'value' in body")
            return

        if isinstance(value, bool):
            value_token = "true" if value else "false"
        else:
            value_token = str(value)

        cmd = [
            str(CAMERA_BIN),
            "--set-feature",
            f"{name}={value_token}",
            "--features-json",
            "--no-capture",
            "--no-dump-features",
        ]

        try:
            completed = subprocess.run(
                cmd,
                capture_output=True,
                text=True,
                check=False,
            )
        except FileNotFoundError as exc:
            self.send_error(500, f"Failed to launch camera_test: {exc}")
            return

        if completed.returncode != 0:
            payload = {
                "error": "camera_test failed",
                "stderr": completed.stderr,
            }
            body = json.dumps(payload)
            self.send_response(500)
            self.send_header("Content-Type", "application/json")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body.encode())
            return

        body = completed.stdout.strip() or "{}"
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body.encode())


def run_server(host: str, port: int):
    server = HTTPServer((host, port), CameraRequestHandler)
    print(f"Camera web server listening on http://{host}:{port} (serving {WEB_DIR})")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nShutting down...")
    finally:
        server.server_close()


if __name__ == "__main__":
    host = "0.0.0.0"
    port = 8000
    if len(sys.argv) > 1:
        host = sys.argv[1]
    if len(sys.argv) > 2:
        port = int(sys.argv[2])

    if not WEB_DIR.exists():
        print(f"Creating web directory at {WEB_DIR}")
        WEB_DIR.mkdir(parents=True, exist_ok=True)

    run_server(host, port)
