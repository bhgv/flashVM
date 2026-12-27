#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compile independent ASC fixtures and verify actual bytes on loopback.
Собрать независимые тесты ASC и проверить реальные байты на loopback.
"""
import argparse
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "swf10"))
from run_asc_trace import asc_timeout, build_imports, movie


def compile_film(jar, imports, directory, source, optimized, port):
    """Compile source with selected loopback port; emit SWF12/13.
    Собрать исходник с выбранным портом loopback; выпустить SWF12/13.
    """
    local = directory / source.name
    local.write_text(source.read_text().replace("32123", str(port)))
    cmd = ["java", "-cp", jar, "macromedia.asc.embedding.Main", "-AS3", "-md", "-import", imports]
    if optimized:
        cmd.append("-optimize")
    subprocess.run(cmd + [local.name], cwd=directory, check=True, timeout=asc_timeout(45))
    abc = local.with_suffix(".abc").read_bytes()
    paths = []
    for version in (12, 13):
        path = local.with_suffix(".%d.swf" % version)
        path.write_bytes(movie(abc, local.stem, version))
        paths.append(str(path))
    return paths


def receive(listener, runner, films, sessions):
    """Serve two fresh connections per eligible profile and engine.
    Обслужить два новых соединения на каждый допустимый профиль и движок.
    """
    with subprocess.Popen([str(runner)] + films) as process:
        try:
            for _ in range(sessions * 4):
                deadline = time.monotonic() + 8
                while True:
                    try:
                        peer, _ = listener.accept()
                        break
                    except socket.timeout:
                        if process.poll() is not None:
                            raise RuntimeError("VM stopped early: %s" % process.returncode)
                        if time.monotonic() > deadline:
                            raise TimeoutError("VM did not open the next connection")
                with peer:
                    peer.settimeout(4)
                    data = bytearray()
                    while len(data) < 7:
                        chunk = peer.recv(7 - len(data))
                        if not chunk:
                            raise ValueError("Premature EOF")
                        data.extend(chunk)
                    if data != b"abc\x12\x34\x56\x78" or peer.recv(1):
                        raise ValueError("Wrong binary output or unexpected extra bytes")
            if process.wait(timeout=10):
                raise RuntimeError("VM test failed")
        finally:
            if process.poll() is None:
                process.terminate()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    sessions = int(subprocess.check_output([str(args.runner), "--modes"], text=True, timeout=5))
    with tempfile.TemporaryDirectory(prefix="flashvm-output-progress-") as work:
        directory = Path(work)
        jar, imports = build_imports(args.ruffle, directory)
        for optimized in (False, True):
            with socket.socket() as listener:
                listener.bind(("127.0.0.1", 0))
                listener.listen(8)
                listener.settimeout(0.1)
                port = listener.getsockname()[1]
                reflection = compile_film(jar, imports, directory, Path(__file__).with_name("OutputProfileMovie.as"), optimized, port)
                authored = compile_film(jar, imports, directory, args.source, optimized, port)
                receive(listener, args.runner, reflection + authored, sessions)
                print("PASS output progress ASC optimize=%s" % optimized, flush=True)


if __name__ == "__main__":
    main()
