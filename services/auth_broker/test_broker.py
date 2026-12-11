"""Unit tests for broker.py. Upstream TikTok calls are mocked."""

import io
import json
import logging
import threading
import unittest
import urllib.error
import urllib.request

import broker

SECRET = "test-secret-do-not-leak"
KEY = "test-client-key"


class FakeUpstreamResponse:
    def __init__(self, payload):
        self._body = json.dumps(payload).encode("utf-8")

    def read(self):
        return self._body

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        return False


class BrokerTestCase(unittest.TestCase):
    def setUp(self):
        self.config = broker.Config(
            client_key=KEY,
            client_secret=SECRET,
            allowed_origin="https://example.test",
            port=0,
        )
        self.server = broker.make_server(self.config, host="127.0.0.1", port=0)
        self.port = self.server.server_address[1]
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()
        self._real_urlopen = broker.urlopen
        self.upstream_calls = []

    def tearDown(self):
        broker.urlopen = self._real_urlopen
        self.server.shutdown()
        self.server.server_close()

    def request(self, method, path, body=None, headers=None):
        data = json.dumps(body).encode("utf-8") if body is not None else None
        req = urllib.request.Request(
            f"http://127.0.0.1:{self.port}{path}",
            data=data,
            method=method,
            headers={"Content-Type": "application/json", **(headers or {})},
        )
        try:
            with urllib.request.urlopen(req, timeout=5) as resp:
                return resp.status, json.loads(resp.read().decode("utf-8")), resp.headers
        except urllib.error.HTTPError as err:
            return err.code, json.loads(err.read().decode("utf-8")), err.headers

    def mock_upstream(self, payload):
        def fake_urlopen(request, timeout=None):
            self.upstream_calls.append(
                {
                    "url": request.full_url,
                    "timeout": timeout,
                    "payload": json.loads(request.data.decode("utf-8")),
                }
            )
            return FakeUpstreamResponse(payload)

        broker.urlopen = fake_urlopen


class TestConfig(unittest.TestCase):
    def test_missing_secret_refused(self):
        with self.assertRaises(broker.ConfigError):
            broker.load_config({"TIKTOK_CLIENT_KEY": KEY})
        with self.assertRaises(broker.ConfigError):
            broker.load_config({"TIKTOK_CLIENT_KEY": KEY, "TIKTOK_CLIENT_SECRET": "  "})

    def test_missing_key_refused(self):
        with self.assertRaises(broker.ConfigError):
            broker.load_config({"TIKTOK_CLIENT_SECRET": SECRET})

    def test_config_from_env_only(self):
        cfg = broker.load_config(
            {
                "TIKTOK_CLIENT_KEY": KEY,
                "TIKTOK_CLIENT_SECRET": SECRET,
                "BROKER_ALLOWED_ORIGIN": "https://example.test",
                "PORT": "9999",
            }
        )
        self.assertEqual(cfg.port, 9999)
        self.assertEqual(cfg.allowed_origin, "https://example.test")


class TestEndpoints(BrokerTestCase):
    def test_health(self):
        status, body, _ = self.request("GET", "/health")
        self.assertEqual(status, 200)
        self.assertEqual(body, {"ok": True})

    def test_qr_start_proxy_shape_and_secret_stripped(self):
        self.mock_upstream(
            {
                "data": {"qr_code": "https://example.test/qr", "ticket": "t-123"},
                "client_secret": SECRET,
                "error": {"code": "ok"},
            }
        )
        status, body, _ = self.request("POST", "/qr/start", {})
        self.assertEqual(status, 200)
        self.assertEqual(body["data"]["ticket"], "t-123")
        self.assertNotIn(SECRET, json.dumps(body))
        self.assertNotIn("client_secret", json.dumps(body))
        # Upstream received the credentials from the environment config.
        self.assertEqual(len(self.upstream_calls), 1)
        call = self.upstream_calls[0]
        self.assertEqual(call["url"], broker.QR_START_URL)
        self.assertEqual(call["payload"]["client_key"], KEY)
        self.assertEqual(call["payload"]["client_secret"], SECRET)
        self.assertIsNotNone(call["timeout"])

    def test_qr_check_passes_ticket_and_token_through(self):
        self.mock_upstream({"data": {"access_token": "tok-abc", "status": "confirmed"}})
        status, body, _ = self.request("POST", "/qr/check", {"ticket": "t-123"})
        self.assertEqual(status, 200)
        self.assertEqual(body["data"]["access_token"], "tok-abc")
        self.assertEqual(self.upstream_calls[0]["url"], broker.QR_CHECK_URL)
        self.assertEqual(self.upstream_calls[0]["payload"]["ticket"], "t-123")

    def test_qr_check_requires_ticket(self):
        status, body, _ = self.request("POST", "/qr/check", {})
        self.assertEqual(status, 400)
        self.assertFalse(body["ok"])

    def test_upstream_unreachable_is_502(self):
        def failing_urlopen(request, timeout=None):
            raise urllib.error.URLError("no route")

        broker.urlopen = failing_urlopen
        status, body, _ = self.request("POST", "/qr/start", {})
        self.assertEqual(status, 502)
        self.assertFalse(body["ok"])

    def test_secret_and_token_never_logged(self):
        self.mock_upstream({"data": {"access_token": "tok-abc", "ticket": "t-123"}})
        stream = io.StringIO()
        handler = logging.StreamHandler(stream)
        broker.logger.addHandler(handler)
        broker.logger.setLevel(logging.INFO)
        try:
            self.request("POST", "/qr/check", {"ticket": "t-123"})
            self.request("GET", "/health")
        finally:
            broker.logger.removeHandler(handler)
        logs = stream.getvalue()
        self.assertNotIn(SECRET, logs)
        self.assertNotIn("tok-abc", logs)
        self.assertIn("/qr/check", logs)

    def test_cors_only_for_configured_origin(self):
        _, _, headers = self.request(
            "GET", "/health", headers={"Origin": "https://example.test"}
        )
        self.assertEqual(headers.get("Access-Control-Allow-Origin"), "https://example.test")
        _, _, headers = self.request(
            "GET", "/health", headers={"Origin": "https://evil.test"}
        )
        self.assertIsNone(headers.get("Access-Control-Allow-Origin"))


class TestRateLimit(BrokerTestCase):
    def setUp(self):
        super().setUp()
        self.server.rate_limiter = broker.RateLimiter(3)

    def test_rate_limit_returns_429(self):
        statuses = [self.request("GET", "/health")[0] for _ in range(5)]
        self.assertEqual(statuses[:3], [200, 200, 200])
        self.assertIn(429, statuses[3:])


if __name__ == "__main__":
    unittest.main()
