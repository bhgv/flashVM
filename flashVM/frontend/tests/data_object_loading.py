#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Execute XML and LoadVars SWFs through local and asynchronous player fetches.
RU: Выполнить SWF с XML и LoadVars при локальной и фоновой загрузке плеера.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import threading
import time

from async_loading import equal, get, when
from child_loading import method_call, push, require, swf


def make(name, klass, *args):
    """EN: Construct klass and assign it to name. RU: Создать klass и присвоить name."""
    return push(name, *reversed(args), len(args), klass) + b"\x40\x1d"


def observe(owner, destination):
    """EN: Store Boolean onLoad as 0 or 1. RU: Сохранить логический onLoad как 0 или 1."""
    body = push(destination) + get("success") + b"\x4a\x1d\0"
    definition = b"\0\1\0success\0" + struct.pack("<H", len(body)) + body
    return (
        get(owner)
        + push("onLoad")
        + b"\x9b"
        + struct.pack("<H", len(definition))
        + definition
        + b"\x4f"
    )


def movie(network):
    """EN: Build the SWF that checks body decoding and continued frame execution.
    RU: Построить SWF для проверки разбора тела и продолжения кадров.
    """
    first = make("_root.doc", "XML") + make("_root.form", "LoadVars") + make("_root.bad", "LoadVars")
    first += observe("_root.doc", "_root.xml_status")
    first += observe("_root.form", "_root.form_status")
    first += observe("_root.bad", "_root.bad_status")
    first += push("_root.iter", 0) + b"\x1d"
    first += method_call("_root.doc", "load", "document.xml")
    if network:
        first += make("_root.send", "LoadVars")
        first += method_call("_root.send", "decode", "word=snow+flake")
        first += push("GET") + get("_root.form") + push("vars.txt?mode=1", 3)
        first += get("_root.send") + push("sendAndLoad") + b"\x52\x17"
    else:
        first += method_call("_root.form", "load", "vars.txt")
    first += method_call("_root.bad", "load", "missing.txt")
    second = push("_root.iter") + get("_root.iter") + push(1) + b"\x47\x1d"
    failure = push("data object loading timed out") + b"\x2a"
    second += when(get("_root.iter") + push(250) + b"\x67", failure)
    checks = push("_root.document") + push(0) + get("_root.doc") + push("toString") + b"\x52\x1d"
    checks += require("_root.document", "<received>A&amp;B</received>")
    checks += require("_root.form.message", "hello world")
    if network:
        checks += when(get("_root.iter") + push(2) + b"\x48", push("network fetch blocked frames") + b"\x2a")
    checks += b"\x07"
    second += when(
        equal("_root.xml_status", 1) + equal("_root.form_status", 1) + b"\x10"
        + equal("_root.bad_status", 0) + b"\x10",
        checks,
    )
    return swf([first, second, b"\x81\x02\x00\x01\x00\x06"])


class Handler(BaseHTTPRequestHandler):
    """EN: Serve deterministic form and XML responses. RU: Сервер форм и XML для теста."""

    paths = []  # Observed URLs in request order.

    def log_message(self, *_):
        """EN: Mute protocol logs. RU: Отключить журнал HTTP."""

    def do_GET(self):
        """EN: Serve one fixture after a delay for data URLs. RU: Выдать данные с задержкой."""
        self.paths.append(self.path)
        resources = {
            "/app/movie.swf": movie(True),
            "/app/document.xml": b"<received>A&amp;B</received>",
            "/app/vars.txt?mode=1&word=snow%20flake": b"message=hello+world",
        }
        if self.path != "/app/movie.swf":
            time.sleep(0.035)
        body = resources.get(self.path)
        if body is None:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


def play(player, mode, source, extra=()):
    """EN: Run one finite fixture with the SDL dummy driver. RU: Запустить SWF в SDL dummy."""
    result = subprocess.run(
        [player, mode, *extra, "--loads", "8", "--frames", "600", "--fps", "1000", "--mute", str(source)],
        env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software", NO_PROXY="127.0.0.1"),
        capture_output=True,
        timeout=15,
    )
    if mode == "--jit" and b"requested JIT backend unavailable" in result.stderr:
        raise SystemExit(77)
    if result.returncode != 0:
        raise AssertionError(result.stdout + result.stderr)


def main():
    """EN: Test local loads and, when built, the background HTTP provider. RU: Локальная и фоновая загрузка."""
    player, mode = sys.argv[1:]
    player = str(Path(player).resolve())
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        start = folder / "movie.swf"
        start.write_bytes(movie(False))
        (folder / "document.xml").write_text("<received>A&amp;B</received>", encoding="utf-8")
        (folder / "vars.txt").write_text("message=hello+world", encoding="utf-8")
        play(player, mode, start)
    if b"background_provider=no" in subprocess.check_output([player, "--version"]):
        return
    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            play(player, mode, f"http://127.0.0.1:{server.server_port}/app/movie.swf", ("--async-loads",))
        finally:
            server.shutdown()
            thread.join()
    if Handler.paths != [
        "/app/movie.swf", "/app/document.xml", "/app/vars.txt?mode=1&word=snow%20flake", "/app/missing.txt"
    ]:
        raise AssertionError(Handler.paths)


if __name__ == "__main__":
    main()
