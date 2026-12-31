import http.server
import sys
import tempfile
import threading
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import sync_server_catalog  # noqa: E402

GOOD_ID = "0123456789abcdef" * 4


class SyncServerCatalogTests(unittest.TestCase):
    def test_validate_tsv_filters_unsafe_rows(self):
        sample = "\n".join([
            "# header",
            f"nes\t{GOOD_ID}\tSample NES\temus://srv:8788/{GOOD_ID}/Sample%20NES.nes\thttp://srv:8788/api/v1/covers/{GOOD_ID}",
            f"nes\t{GOOD_ID}\tTraversal\temus://srv:8788/{GOOD_ID}/../secret.bin\t",
            f"nes\tbadid\tBad ID\temus://srv:8788/badid/a.nes\t",
            f"nes\t{GOOD_ID}\tBad Scheme\thttp://srv:8788/{GOOD_ID}/a.nes\t",
            f"nes\t{GOOD_ID}\tBad Cover\temus://srv:8788/{GOOD_ID}/a.nes\tfile:///etc/passwd",
        ])
        rows, rejected = sync_server_catalog.validate_tsv(sample)
        self.assertEqual(len(rows), 1)
        self.assertEqual(rejected, 4)
        self.assertTrue(rows[0].startswith(f"nes\t{GOOD_ID}\tSample NES\temus://"))

    def test_fetch_and_write_atomic(self):
        payload = (
            "# SERVER-EMUS-PS5 shelf export\n"
            f"snes\t{GOOD_ID}\tDemo SNES\temus://127.0.0.1:8788/{GOOD_ID}/Demo.sfc\t\n"
        ).encode("utf-8")

        class Handler(http.server.BaseHTTPRequestHandler):
            def do_GET(self):
                if self.path.startswith("/api/v1/shelf/library.tsv"):
                    self.send_response(200)
                    self.send_header("Content-Type", "text/tab-separated-values; charset=utf-8")
                    self.end_headers()
                    self.wfile.write(payload)
                else:
                    self.send_response(404)
                    self.end_headers()

            def log_message(self, *args):
                pass

        srv = http.server.HTTPServer(("127.0.0.1", 0), Handler)
        port = srv.server_address[1]
        t = threading.Thread(target=srv.serve_forever, daemon=True)
        t.start()
        try:
            raw = sync_server_catalog.fetch_catalog(f"http://127.0.0.1:{port}", system="snes")
            rows, rejected = sync_server_catalog.validate_tsv(raw)
            self.assertEqual(len(rows), 1)
            self.assertEqual(rejected, 0)
            with tempfile.TemporaryDirectory() as td:
                out = Path(td) / "library.tsv"
                sync_server_catalog.write_atomic(out, rows)
                self.assertIn("Demo SNES", out.read_text(encoding="utf-8"))
        finally:
            srv.shutdown()
            srv.server_close()


if __name__ == "__main__":
    unittest.main()
