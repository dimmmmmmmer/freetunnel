"""Check concurrent TCP transfers through the test client's local HTTP/2 tunnel."""
from concurrent.futures import ThreadPoolExecutor
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import subprocess
import sys
import threading

fixture, socks_port = sys.argv[1:]
bulk = bytes(range(256)) * (6 * 4096)
small = b"parallel request\n"
started = threading.Event()
finish = threading.Event()


class Fixture(BaseHTTPRequestHandler):
    def do_GET(self):
        large = self.path == "/long"
        if not large and not self.path.startswith("/short/"):
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Length", str(len(bulk) if large else len(small)))
        self.end_headers()
        if large:
            self.wfile.write(bulk[:65536])
            started.set()
            if finish.wait(30):
                self.wfile.write(bulk[65536:])
        else:
            self.wfile.write(small)


def fetch(path):
    return subprocess.check_output(["curl", "--fail", "--silent", "--show-error", "--max-time", "25",
                                    "--noproxy", "", "--proxy", f"socks5h://127.0.0.1:{socks_port}",
                                    f"http://{fixture}:{port}/{path}"])


with ThreadingHTTPServer((fixture, 0), Fixture) as server:
    port = server.server_port
    thread = threading.Thread(target=server.serve_forever)
    thread.start()
    try:
        with ThreadPoolExecutor(max_workers=13) as workers:
            transfer = workers.submit(fetch, "long")
            try:
                if not started.wait(10):
                    raise RuntimeError("The long transfer did not reach the fixture")
                results = workers.map(fetch, [f"short/{i}" for i in range(16)])
                if not all(body == small for body in results):
                    raise RuntimeError("Incorrect short response")
            finally:
                finish.set()
            if transfer.result() != bulk:
                raise RuntimeError("Incorrect long response")
    finally:
        server.shutdown()
        thread.join()

# Confirm that all 17 transfers reached the fixture through the authenticated tunnel.
prefix = "Successfully connected to TcpConnectionMeta { client_address: 127.0.0.1, destination: Address("
if Path("endpoint.log").read_text().count(f"{prefix}{fixture}:{port})") < 17:
    raise RuntimeError("The endpoint did not report all fixture connections")
print("PASS HTTP/2 tunnel: 16 short responses completed during a verified 6 MiB transfer")
