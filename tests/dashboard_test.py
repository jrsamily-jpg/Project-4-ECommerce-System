"""Exercise the local C++ API across restarts using an isolated SQLite database."""
import json
import socket
import subprocess
import tempfile
import time
import uuid
from pathlib import Path
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parents[1]

def check(db):
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    base = f"http://127.0.0.1:{port}"
    def api(path, cmd=None, key=None):
        req = Request(base + path, data=cmd.encode() if cmd else None)
        if cmd:
            req.add_header("X-Request-ID", key or str(uuid.uuid4()))
        try:
            with urlopen(req, timeout=5) as result:
                return result.status, json.load(result)
        except HTTPError as error:
            return error.code, json.load(error)
    def start():
        proc = subprocess.Popen([str(ROOT / "dashboard"), str(port), db], cwd=ROOT)
        for _ in range(100):
            if proc.poll() is not None:
                raise RuntimeError("Server exited during startup")
            try:
                if api("/api/health")[0] == 200:
                    return proc
            except URLError:
                time.sleep(.05)
        proc.terminate()
        proc.wait()
        raise RuntimeError("Server failed to start")
    state = lambda: api("/api/state?sort=name")[1]
    write = lambda command, key=None: api("/api/actions", command, key)[0]
    proc = start()
    try:
        assert len(state()["products"]) == 30
        assert write("update 1 450 5 Notebook") == 200
        assert write("order 1 1 1 2 2") == 200
        proc.terminate()
        proc.wait()
        proc = start()
        assert len(state()["queue"]) == 1
        key = str(uuid.uuid4())
        assert write("process", key) == write("process", key) == 200
        assert write("threshold 8", key) == 400
        assert write("order 1 1 99") == 200
        assert write("process") == 409
        proc.terminate()
        proc.wait()
        proc = start()
        saved = state()
        assert not saved["queue"]
        assert next(p for p in saved["products"] if p["id"] == 1)["stock"] == 4
        assert len(saved["customers"][0]["history"]) == 2
        assert api("/api/related?id=1")[1]["ranked"][0] == {"id": 2, "score": 11}
    finally:
        proc.terminate()
        proc.wait()

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as folder:
        check(str(Path(folder) / "test.sqlite3"))
    print("PASS: seed, FIFO queue, restart, idempotency, rejection, stock, history and recommendations")
