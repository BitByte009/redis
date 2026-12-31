"""Exercise the copied server with the project's own CLI in a temporary directory."""
import os
import select
import signal
import socket
import subprocess
import tempfile
from contextlib import contextmanager
from pathlib import Path

BIN = Path(os.environ.get("BIN_DIR", "bin")).resolve()


@contextmanager
def server(directory):
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        port = str(probe.getsockname()[1])

    # The upstream server prints its port only after listen() succeeds.
    process = subprocess.Popen(
        ["stdbuf", "-oL", BIN / "my_redis_server", port],
        cwd=directory, stdout=subprocess.PIPE, bufsize=0
    )
    try:
        for _ in range(2):
            if not select.select([process.stdout], [], [], 5)[0]:
                raise RuntimeError("Server startup timed out")
            line = process.stdout.readline().decode()
            if line.strip() == "Redis Server Listening On Port " + port:
                break
        else:
            raise RuntimeError("Server failed to start")
        yield port
    finally:
        if process.poll() is None:
            process.send_signal(signal.SIGINT)
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
                raise
        process.stdout.close()


def check(port, expected, *args):
    reply = subprocess.check_output(
        [BIN / "my_redis_cli", "-p", port, *args], text=True, timeout=4
    )
    assert reply == expected + "\n", (args, expected, reply)


with tempfile.TemporaryDirectory() as directory:
    with server(directory) as port:
        check(port, "PONG", "PING")
        check(port, "hello world", "ECHO", "hello world")
        check(port, "OK", "SET", "name", "Sahal")
        check(port, "Sahal", "GET", "name")
        check(port, "(nil)", "GET", "missing")
        check(port, "2", "RPUSH", "fruit", "apple", "mango")
        check(port, "apple\nmango", "LGET", "fruit")
        check(port, "1", "HSET", "user", "city", "Delhi")
        check(port, "Delhi", "HGET", "user", "city")
        print("PASS client, strings, lists and hashes")

    with server(directory) as port:
        check(port, "Sahal", "GET", "name")
        check(port, "apple\nmango", "LGET", "fruit")
        check(port, "Delhi", "HGET", "user", "city")
        print("PASS snapshot after Ctrl+C and restart")
