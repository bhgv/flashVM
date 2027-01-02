# Copyright (c) 2027 bhgv
# EN: Actual debugger transport handles fragmented commands within one deadline.
# RU: Штатный транспорт отладчика принимает фрагменты в пределах одного срока.
import json
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time

from debugger.client import SocketDebugger

SOURCE = """implement DebugDeadline;
include "sys.m";
DebugDeadline: module {init: fn();};
init()
{
    sys := load Sys Sys->PATH;
    sys->print("DEADLINE-OK\\n");
}
"""


def require(condition, note):
    if not condition:
        raise RuntimeError(note)


# EN: Send more fragments than the old retry count; each is below the overall
# admission deadline. Then abandon a partial frame and verify the next client.
# RU: Передать больше фрагментов, чем прежний лимит попыток. Затем оставить
# неполную команду и проверить следующего клиента.
def check(runtime, image, mode, directory):
    path = directory / "debug.sock"
    process = subprocess.Popen(
        [str(runtime), "--debug", str(path), "--debug-at-entry", mode, image.name],
        cwd=directory, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    try:
        session = SocketDebugger(path, process)
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as peer:
            peer.settimeout(2)
            peer.connect(str(path))
            for part in (b"h", b"e", b"l", b"l", b"o", b" ", b"0", b"\n"):
                peer.sendall(part)
                time.sleep(0.006)
            response = bytearray()
            while not response.endswith(b"\n"):
                block = peer.recv(4096)
                require(block, "fragmented command was dropped")
                response.extend(block)
            require(json.loads(response)["session"] == session.session, "wrong hello response")
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as stalled:
            stalled.settimeout(2)
            stalled.connect(str(path))
            stalled.sendall(b"hello")
            started = time.monotonic()
            require(stalled.recv(1) == b"", "partial frame was executed")
            elapsed = time.monotonic() - started
            require(0.075 <= elapsed < 1.5, "invalid deadline: " + str(elapsed))
        require(SocketDebugger(path, process).session == session.session,
                "abandoned client displaced the debugger session")
        print("PASS " + mode + ": fragmented commands and one deadline", flush=True)
    finally:
        if process.poll() is None:
            process.kill()
        process.communicate(timeout=5)


def main():
    try:
        with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM):
            pass
    except PermissionError:
        print("SKIP: Unix stream socket creation not granted", flush=True)
        return 77
    runtime, compiler, include = (Path(arg).resolve() for arg in sys.argv[1:4])
    for mode in ("--no-jit", "--jit"):
        with tempfile.TemporaryDirectory(prefix="debug-io-") as directory:
            work = Path(directory)
            source, image = work / "deadline.b", work / "deadline.dis"
            source.write_text(SOURCE, encoding="utf-8")
            subprocess.run([compiler, "-g", "-I", include, "-o", image, source],
                           check=True, timeout=30)
            check(runtime, image, mode, work)


if __name__ == "__main__":
    sys.exit(main())
