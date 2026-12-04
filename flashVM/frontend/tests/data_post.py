#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Verify POST, HTTP status and header snapshots through desktop SWF execution.
RU: Проверка POST, HTTP-статуса и копирования заголовков при исполнении SWF.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import subprocess
import sys
import threading
import time

from async_loading import equal, get, when
from child_loading import method_call, push, require, swf
from data_object_loading import make, play
from movie_loader_class import fail, handler, invoke, store
from unload_loading import require_undefined

MAX_POLLS = 240  # The two-frame polling loop must time out before the runner's 600-frame limit.


def send(receiver, sender, url, method=None):
    """EN: Use sendAndLoad and require acceptance. RU: Вызвать sendAndLoad и проверить приём."""
    arguments = [push(url), get(receiver)]
    if method:
        arguments.append(push(method))
    return when(invoke(sender, "sendAndLoad", *arguments) + b"\x12", fail("request was declined"))


def events(receiver, code, loaded):
    """EN: Check the status before recording onLoad. RU: Проверить статус перед записью результата onLoad."""
    status = receiver + "_http"
    return (
        handler(receiver, "onHTTPStatus", ("status",), require_undefined(status) + store(status, get("status")))
        + handler(receiver, "onLoad", ("ok",),
            require(status, code) + store(loaded, get("ok") + b"\x4a"))
    )


def fixture(asynchronous):
    """EN: Check POST bodies, error dispatch, FIFO reentry and continued frames.
    RU: Проверить тела POST, доставку ошибки, повторный запрос из события и ход кадров.
    """
    first = (
        make("_root.form", "LoadVars")
        + make("_root.reply", "LoadVars")
        + make("_root.xml", "XML", '<request name="A&amp;B" />')
        + make("_root.xml_reply", "XML")
        + make("_root.denied", "LoadVars")
        + make("_root.redirect", "LoadVars")
        + make("_root.latest", "LoadVars")
        + store("_root.iter", push(0))
    )
    first += events("_root.reply", 201, "_root.form_done")
    first += events("_root.xml_reply", 202, "_root.xml_done")
    first += events("_root.denied", 422, "_root.denied_done")
    first += events("_root.redirect", 307, "_root.redirect_done")
    first += handler("_root.latest", "onHTTPStatus", ("status",),
        when(equal("status", 207), method_call("_root.latest", "load", "latest.txt")))
    first += handler("_root.latest", "onLoad", ("ok",),
        require("_root.latest.value", "new") + store("_root.latest_done", push(1)))
    first += method_call("_root.form", "decode", "word=snow+flake")
    first += method_call("_root.form", "addRequestHeader", "X-Mode", "discarded")
    header_pairs = ("x-mode", "first", "Content_Length", "999", "X-Invalid", "line\nvalue")
    first += invoke("_root.form", "addRequestHeader", push(*reversed(header_pairs), len(header_pairs)) + b"\x42")
    first += b"\x17"
    first += method_call("_root.xml", "addRequestHeader", "Content-Type", "application/xml")
    first += method_call("_root.xml", "addRequestHeader", "SOAPAction", "example")
    first += send("_root.reply", "_root.form", "form")
    first += method_call("_root.form", "addRequestHeader", "X-MODE", "updated")
    first += send("_root.xml_reply", "_root.xml", "xml")
    first += send("_root.denied", "_root.form", "denied", "pOsT")
    first += send("_root.redirect", "_root.form", "redirect")
    first += method_call("_root.latest", "load", "stale.txt")
    second = store("_root.iter", get("_root.iter") + push(1) + b"\x47")
    second += when(get("_root.iter") + push(MAX_POLLS) + b"\x67", fail("data POST timed out"))
    checks = require("_root.reply.result", "received") + require_undefined("_root.denied.result")
    checks += store("_root.received_xml", invoke("_root.xml_reply", "toString"))
    checks += require("_root.received_xml", "<accepted />")
    if asynchronous:
        checks += when(get("_root.iter") + push(2) + b"\x48", fail("POST blocked timeline ticks"))
    checks += b"\x07"
    second += when(
        equal("_root.form_done", 1) + equal("_root.xml_done", 1) + b"\x10"
        + equal("_root.denied_done", 0) + b"\x10" + equal("_root.redirect_done", 0) + b"\x10"
        + equal("_root.latest_done", 1) + b"\x10", checks
    )
    return swf([first, second, b"\x81\x02\x00\x01\x00\x06"])


def redirect_fixture():
    """EN: Run one logical AVM1 load per redirect scenario, with exact final status and data checks.
    RU: Выполнить один запрос AVM1 на сценарий, проверив итоговые статус и данные.
    """
    first = (
        make("_root.form", "LoadVars")
        + method_call("_root.form", "decode", "word=snow+flake")
        + method_call("_root.form", "addRequestHeader", "X-Mode", "snapshot")
        + store("_root.iter", push(0))
    )
    ready = push(True)
    checks = b""
    cases = (
        ("moved", 203, "reloaded"),
        ("found", 423, None),
        ("see", 203, "reloaded"),
        ("temporary", 201, "replayed"),
        ("otherOrigin", 307, None),
        ("noStatus", 0, None),
        ("limit1", 308, None),
    )
    for path, code, result in cases:
        receiver = "_root." + path
        loaded = receiver + "_done"
        first += make(receiver, "LoadVars") + events(receiver, code, loaded) + send(receiver, "_root.form", path)
        ready += equal(loaded, int(result is not None)) + b"\x10"
        field = receiver + ".result"
        checks += require(field, result) if result is not None else require_undefined(field)
    second = store("_root.iter", get("_root.iter") + push(1) + b"\x47")
    second += when(get("_root.iter") + push(MAX_POLLS) + b"\x67", fail("data POST redirects timed out"))
    second += when(ready, checks + b"\x07")
    return swf([first, second, b"\x81\x02\x00\x01\x00\x06"])


class Handler(BaseHTTPRequestHandler):
    """EN: Test fixture server on a local socket. RU: Сервер тестовых данных на локальном сокете."""

    def log_message(self, *_):
        """EN: Suppress fixture server logging. RU: Отключить журнал тестового сервера."""

    def reply(self, status, body, extra=()):
        """EN: Respond with a counted body and optional headers. RU: Отправить тело и заголовки."""
        self.send_response(status)
        self.send_header("Content-Length", str(len(body)))
        for name, value in extra:
            self.send_header(name, value)
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        """EN: Serve a fixture or the result of a GET rewrite. RU: Вернуть фильм или результат перехода на GET."""
        if self.path in ("/app/read", "/app/failed", "/app/see"):
            self.server.calls.append(("GET", self.path, self.headers["X-Mode"], self.headers["Content-Type"],
                self.headers["Content-Length"]))
            if self.path == "/app/failed":
                self.reply(423, b"result=unexpected")
            else:
                self.reply(203, b"result=reloaded")
            return
        self.server.calls.append(("GET", self.path))
        if self.path == "/crossdomain.xml":
            self.reply(200, b'<cross-domain-policy><allow-access-from domain="127.0.0.1"/></cross-domain-policy>')
        elif self.path == "/app/movie.swf":
            self.reply(200, self.server.movie)
        elif self.path == "/app/stale.txt":
            self.reply(207, b"value=old")
        elif self.path == "/app/latest.txt":
            self.reply(200, b"value=new")
        else:
            self.reply(404, b"")

    def do_POST(self):
        """EN: Record exact payload and header values, then return the selected status.
        RU: Записать тело и заголовки, затем вернуть нужный статус.
        """
        size = int(self.headers["Content-Length"])
        if not 0 <= size <= 4096:
            self.reply(400, b"")
            return
        body = self.rfile.read(size)
        self.server.calls.append(("POST", self.path, body, self.headers["X-Mode"], self.headers["Content-Type"],
            self.headers["SOAPAction"], self.headers["Content_Length"], self.headers["X-Invalid"]))
        if self.path == "/app/form":
            time.sleep(0.055)
            self.reply(201, b"result=received")
        elif self.path == "/app/xml":
            self.reply(202, b"<accepted />")
        elif self.path == "/app/redirect":
            self.reply(307, b"", (("Location", "denied"),))
        elif self.path == "/app/moved":
            self.reply(301, b"result=intermediate", (("Location", f"http://localhost:{self.server.server_port}/app/read"),))
        elif self.path == "/app/found":
            self.reply(302, b"result=intermediate", (("Location", "failed"),))
        elif self.path == "/app/see":
            self.reply(303, b"result=intermediate", (("Location", "see"),))
        elif self.path == "/app/temporary":
            self.reply(307, b"result=intermediate", (("Location", "./permanent"),))
        elif self.path == "/app/permanent":
            self.reply(308, b"result=intermediate", (("Location", "./accepted"),))
        elif self.path == "/app/accepted":
            self.reply(201, b"result=replayed")
        elif self.path == "/app/otherOrigin":
            self.reply(307, b"", (("Location", f"http://localhost:{self.server.server_port}/app/accepted"),))
        elif self.path == "/app/noStatus":
            self.reply(307, b"", (("Location", "informational"),))
        elif self.path == "/app/informational":
            self.send_response_only(100)
            self.end_headers()
        elif self.path in ("/app/limit1", "/app/limit2", "/app/limit3"):
            hop = int(self.path[-1])
            self.reply(308, b"", (("Location", f"limit{hop + 1}"),))
        else:
            self.reply(422, b"result=unexpected")


def main():
    """EN: Check direct, background and asynchronous policies on a built-in HTTP provider.
    RU: Проверить прямой, фоновый и асинхронный режимы встроенного HTTP-поставщика.
    """
    player, mode = sys.argv[1:]
    player = str(Path(player).resolve())
    if b"background_provider=no" in subprocess.check_output([player, "--version"]):
        raise SystemExit(77)
    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            player_url = f"http://127.0.0.1:{server.server_port}/app/movie.swf"
            for arguments in ((), ("--background-loads",), ("--async-loads",)):
                server.calls = []
                server.movie = fixture("--async-loads" in arguments)
                play(player, mode, player_url, arguments)
                expected = [
                    ("GET", "/app/movie.swf"),
                    ("POST", "/app/form", b"word=snow%20flake", "first", "application/x-www-form-urlencoded",
                        None, None, None),
                    ("POST", "/app/xml", b'<request name="A&amp;B" />', None, "application/xml", "example", None, None),
                    ("POST", "/app/denied", b"word=snow%20flake", "updated", "application/x-www-form-urlencoded",
                        None, None, None),
                    ("POST", "/app/redirect", b"word=snow%20flake", "updated", "application/x-www-form-urlencoded",
                        None, None, None),
                    ("GET", "/app/stale.txt"),
                    ("GET", "/app/latest.txt"),
                ]
                if server.calls != expected:
                    raise AssertionError((arguments, server.calls))
            for option in ("--background-loads", "--async-loads"):
                server.calls = []
                server.movie = redirect_fixture()
                play(player, mode, player_url, (option, "--redirects", "2"))
                expected_tail = (b"word=snow%20flake", "snapshot", "application/x-www-form-urlencoded", None, None, None)
                expected = [("GET", "/app/movie.swf")]
                for method, path in (
                    ("POST", "moved"), ("GET", "read"),
                    ("POST", "found"), ("GET", "failed"),
                    ("POST", "see"), ("GET", "see"),
                    ("POST", "temporary"), ("POST", "permanent"), ("POST", "accepted"),
                    ("POST", "otherOrigin"),
                    ("POST", "noStatus"), ("POST", "informational"),
                    ("POST", "limit1"), ("POST", "limit2"), ("POST", "limit3"),
                ):
                    if path == "read":
                        expected.append(("GET", "/crossdomain.xml"))
                    tail = expected_tail if method == "POST" else (None, None, None)
                    expected.append((method, "/app/" + path, *tail))
                if server.calls != expected:
                    raise AssertionError((option, server.calls))
        finally:
            server.shutdown()
            thread.join()


if __name__ == "__main__":
    main()
