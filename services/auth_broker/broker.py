#!/usr/bin/env python3
"""DZ LIVE STUDIO Auth Broker.

Stdlib-only Python 3.11+ service that proxies TikTok Login Kit QR-code
endpoints so the TikTok client secret never ships inside the desktop app.

Configuration comes from the environment ONLY:
  TIKTOK_CLIENT_KEY, TIKTOK_CLIENT_SECRET, BROKER_ALLOWED_ORIGIN, PORT

Security properties:
  - Refuses to start when the client secret (or key) is missing.
  - Tokens from upstream are passed through to the caller, never stored
    and never logged. Any secret-shaped field is stripped from responses.
  - Logging is method/path/status only: never bodies, secrets, or tokens.
  - Per-IP rate limiting, request size limit, upstream timeouts.
  - CORS is emitted only for the configured BROKER_ALLOWED_ORIGIN.

NOTE: the exact upstream payload must be verified against the current
TikTok Login Kit documentation before production use.
"""

from __future__ import annotations

import json
import logging
import os
import sys
import threading
import time
import urllib.error
from collections import defaultdict, deque
from dataclasses import dataclass
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.request import Request, urlopen

QR_START_URL = "https://open.tiktokapis.com/v2/oauth/get_qrcode/"
QR_CHECK_URL = "https://open.tiktokapis.com/v2/oauth/check_qrcode/"

MAX_REQUEST_BYTES = 16 * 1024
UPSTREAM_TIMEOUT_SECONDS = 10
RATE_LIMIT_PER_MINUTE = 30

logger = logging.getLogger("auth_broker")


@dataclass(frozen=True)
class Config:
    client_key: str
    client_secret: str
    allowed_origin: str = ""
    port: int = 8787
    rate_limit_per_minute: int = RATE_LIMIT_PER_MINUTE


class ConfigError(Exception):
    """Raised when required environment configuration is missing/invalid."""


def load_config(env=None) -> Config:
    """Load configuration from the environment only.

    Raises ConfigError with a clear message if the secret/key is missing,
    so the service refuses to start instead of running unconfigured.
    """
    env = os.environ if env is None else env
    client_key = (env.get("TIKTOK_CLIENT_KEY") or "").strip()
    client_secret = (env.get("TIKTOK_CLIENT_SECRET") or "").strip()
    if not client_secret:
        raise ConfigError(
            "TIKTOK_CLIENT_SECRET is not set; refusing to start. "
            "Set it in the environment (never commit it to source control)."
        )
    if not client_key:
        raise ConfigError(
            "TIKTOK_CLIENT_KEY is not set; refusing to start. "
            "Set it in the environment (never commit it to source control)."
        )
    raw_port = (env.get("PORT") or "8787").strip()
    try:
        port = int(raw_port)
    except ValueError:
        raise ConfigError("PORT must be an integer.") from None
    if not (0 <= port <= 65535):
        raise ConfigError("PORT must be between 0 and 65535.")
    return Config(
        client_key=client_key,
        client_secret=client_secret,
        allowed_origin=(env.get("BROKER_ALLOWED_ORIGIN") or "").strip(),
        port=port,
    )


class RateLimiter:
    """Fixed-window-ish per-IP limiter: at most N requests per 60 seconds."""

    def __init__(self, limit_per_minute: int = RATE_LIMIT_PER_MINUTE):
        self.limit = limit_per_minute
        self._hits = defaultdict(deque)
        self._lock = threading.Lock()

    def allow(self, ip: str, now: float | None = None) -> bool:
        now = time.monotonic() if now is None else now
        with self._lock:
            window = self._hits[ip]
            while window and window[0] <= now - 60.0:
                window.popleft()
            if len(window) >= self.limit:
                return False
            window.append(now)
            return True


def _strip_secrets(value):
    """Recursively drop secret-shaped keys from an upstream payload."""
    if isinstance(value, dict):
        cleaned = {}
        for key, item in value.items():
            lowered = str(key).lower()
            if "secret" in lowered:
                continue
            cleaned[key] = _strip_secrets(item)
        return cleaned
    if isinstance(value, list):
        return [_strip_secrets(item) for item in value]
    return value


def post_upstream(url: str, payload: dict, timeout: float = UPSTREAM_TIMEOUT_SECONDS):
    """POST JSON to TikTok and return the parsed JSON response.

    Kept as a small module-level function so tests can monkeypatch
    ``broker.urlopen``. Raises urllib.error.URLError / TimeoutError /
    ValueError on failure; callers translate that to an honest 502.
    """
    body = json.dumps(payload).encode("utf-8")
    request = Request(
        url,
        data=body,
        method="POST",
        headers={"Content-Type": "application/json", "Accept": "application/json"},
    )
    with urlopen(request, timeout=timeout) as response:
        raw = response.read()
    return json.loads(raw.decode("utf-8"))


class BrokerHandler(BaseHTTPRequestHandler):
    server_version = "DZLiveStudioAuthBroker/1.0"
    protocol_version = "HTTP/1.1"

    # -- plumbing ---------------------------------------------------------
    @property
    def _config(self) -> Config:
        return self.server.config  # type: ignore[attr-defined]

    def log_message(self, format, *args):  # noqa: A002 - stdlib signature
        # Suppress the default access log (it can include query strings).
        # We log method/path/status ourselves in _send_json.
        pass

    def _path_only(self) -> str:
        return self.path.split("?", 1)[0]

    def _send_json(self, status: int, payload: dict) -> None:
        body = json.dumps(payload).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        origin = self.headers.get("Origin", "")
        allowed = self._config.allowed_origin
        if allowed and origin == allowed:
            self.send_header("Access-Control-Allow-Origin", allowed)
            self.send_header("Vary", "Origin")
        self.end_headers()
        self.wfile.write(body)
        # Method/path/status ONLY. Never bodies, secrets, or tokens.
        logger.info("%s %s %s", self.command, self._path_only(), status)

    def _send_error(self, status: int, message: str) -> None:
        self._send_json(status, {"ok": False, "error": message})

    def _rate_limited(self) -> bool:
        limiter = self.server.rate_limiter  # type: ignore[attr-defined]
        if limiter.allow(self.client_address[0]):
            return False
        self._send_error(429, "rate limit exceeded")
        return True

    def _read_json_body(self):
        """Return parsed JSON dict, or None after sending an error."""
        raw_length = self.headers.get("Content-Length")
        try:
            length = int(raw_length) if raw_length is not None else 0
        except ValueError:
            self._send_error(400, "invalid Content-Length")
            return None
        if length < 0:
            self._send_error(400, "invalid Content-Length")
            return None
        if length > MAX_REQUEST_BYTES:
            self._send_error(413, "request body too large")
            return None
        raw = self.rfile.read(length) if length else b""
        if not raw:
            return {}
        try:
            parsed = json.loads(raw.decode("utf-8"))
        except (ValueError, UnicodeDecodeError):
            self._send_error(400, "request body must be valid JSON")
            return None
        if not isinstance(parsed, dict):
            self._send_error(400, "request body must be a JSON object")
            return None
        return parsed

    def _proxy_qr(self, url: str, extra: dict) -> None:
        payload = {
            "client_key": self._config.client_key,
            "client_secret": self._config.client_secret,
        }
        payload.update(extra)
        try:
            upstream = post_upstream(url, payload)
        except (urllib.error.URLError, TimeoutError, OSError, ValueError):
            # Honest failure; never echo upstream bodies (may contain data
            # we must not log or forward blindly).
            self._send_error(502, "upstream TikTok endpoint unreachable")
            return
        if not isinstance(upstream, dict):
            self._send_error(502, "unexpected upstream response")
            return
        # Tokens pass through to the caller; secrets never do.
        self._send_json(200, _strip_secrets(upstream))

    # -- routes -----------------------------------------------------------
    def do_GET(self):
        if self._rate_limited():
            return
        if self._path_only() == "/health":
            self._send_json(200, {"ok": True})
        else:
            self._send_error(404, "not found")

    def do_POST(self):
        if self._rate_limited():
            return
        path = self._path_only()
        if path == "/qr/start":
            if self._read_json_body() is None:
                return
            self._proxy_qr(QR_START_URL, {})
        elif path == "/qr/check":
            body = self._read_json_body()
            if body is None:
                return
            ticket = body.get("ticket")
            if not isinstance(ticket, str) or not ticket:
                self._send_error(400, "ticket is required")
                return
            self._proxy_qr(QR_CHECK_URL, {"ticket": ticket})
        else:
            self._send_error(404, "not found")

    def do_OPTIONS(self):
        if self._rate_limited():
            return
        origin = self.headers.get("Origin", "")
        allowed = self._config.allowed_origin
        self.send_response(204)
        self.send_header("Content-Length", "0")
        if allowed and origin == allowed:
            self.send_header("Access-Control-Allow-Origin", allowed)
            self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
            self.send_header("Access-Control-Allow-Headers", "Content-Type")
            self.send_header("Vary", "Origin")
        self.end_headers()
        logger.info("%s %s %s", self.command, self._path_only(), 204)


def make_server(config: Config, host: str = "0.0.0.0", port: int | None = None):
    server = ThreadingHTTPServer((host, config.port if port is None else port), BrokerHandler)
    server.config = config  # type: ignore[attr-defined]
    server.rate_limiter = RateLimiter(config.rate_limit_per_minute)  # type: ignore[attr-defined]
    server.daemon_threads = True
    return server


def main() -> int:
    logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
    try:
        config = load_config()
    except ConfigError as exc:
        print(f"auth_broker: {exc}", file=sys.stderr)
        return 2
    server = make_server(config)
    logger.info("auth_broker listening on port %s", config.port)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
