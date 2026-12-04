#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Exercise HTTP master policy and confirm a forbidden request never reaches the target.
RU: Проверка основной политики HTTP и отсутствия запрещённого запроса на сервере.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import subprocess
import sys
import threading

from async_loading import equal, get, when
from child_loading import method_call, push, require, swf
from data_object_loading import make, play
from data_post import send
from movie_loader_class import fail, handler, store
from unload_loading import require_undefined

ALLOW = b"<allow-access-from domain='127.0.0.1'/>"
HEADER = b"<allow-http-request-headers-from domain='127.0.0.1' headers='X-Mode, Content-Type'/>"


def movie(destination, allowed, redirect):
    """EN: Run one custom POST or redirect GET and observe its completion.
    RU: Выполнить один POST с заголовками или GET с перенаправлением и проверить результат.
    """
    first = (
        make("_root.form", "LoadVars")
        + make("_root.reply", "LoadVars")
        + store("_root.iter", push(0))
        + handler("_root.reply", "onLoad", ("ok",), store("_root.done", get("ok") + b"\x4a"))
    )
    if redirect:
        first += method_call("_root.reply", "load", "redirect")
    else:
        first += (
            method_call("_root.form", "decode", "value=red")
            + method_call("_root.form", "addRequestHeader", "X-Mode", "custom")
            + method_call("_root.form", "addRequestHeader", "Content-Type", "application/xml")
            + send("_root.reply", "_root.form", destination)
        )
    verified = require("_root.reply.result", "received") if allowed else require_undefined("_root.reply.result")
    second = store("_root.iter", get("_root.iter") + push(1) + b"\x47")
    second += when(get("_root.iter") + push(200) + b"\x67", fail("cross-domain result did not arrive"))
    second += when(equal("_root.done", 1 if allowed else 0), verified + b"\x07")
    return swf([first, second, b"\x81\x02\x00\x01\x00\x06"])


class Handler(BaseHTTPRequestHandler):
    """EN: Record each request including the policy probe. RU: Записать запросы и обращения к политике."""

    def log_message(self, *_):
        """EN: Skip fixture server access logging. RU: Отключить журнал доступа."""

    def reply(self, status, body, extra=()):
        """EN: Respond with a counted body. RU: Вернуть тело известной длины."""
        self.send_response(status)
        self.send_header("Content-Length", str(len(body)))
        for name, value in extra:
            self.send_header(name, value)
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        """EN: Emit movie, redirect, policy or data. RU: Вернуть фильм, перенаправление, политику или данные."""
        self.server.calls.append(("GET", self.path))
        if self.path == "/movie.swf":
            self.reply(200, self.server.movie)
        elif self.path == "/redirect":
            self.reply(302, b"", (("Location", self.server.destination),))
        elif self.path == "/crossdomain.xml":
            self.reply(*self.server.policy)
        else:
            self.reply(200, b"result=received")

    def do_POST(self):
        """EN: Preserve the posted body and both custom headers for inspection.
        RU: Сохранить отправленное тело и оба заголовка для проверки.
        """
        body = self.rfile.read(int(self.headers["Content-Length"]))
        self.server.calls.append(("POST", self.path, body, self.headers["X-Mode"], self.headers["Content-Type"]))
        self.reply(200, b"result=received")


def main():
    """EN: Test source and destination on distinct loopback ports. RU: Проверить два адреса на разных портах."""
    player, mode = sys.argv[1:]
    if b"background_provider=no" in subprocess.check_output([player, "--version"]):
        return 77
    with (
        ThreadingHTTPServer(("127.0.0.1", 0), Handler) as source,
        ThreadingHTTPServer(("127.0.0.1", 0), Handler) as target,
    ):
        threads = [threading.Thread(target=server.serve_forever, daemon=True) for server in (source, target)]
        for thread in threads:
            thread.start()
        source_url = f"http://127.0.0.1:{source.server_port}/movie.swf"
        destination = f"http://127.0.0.1:{target.server_port}/submit"
        source.destination = destination
        try:
            for rules, status, headers, allowed, redirect in (
                (ALLOW + HEADER, 200, (), True, False),
                (ALLOW + b"<allow-http-request-headers-from domain='127.0.0.1' headers='X-Mode'/>",
                 200, (), False, False),
                (ALLOW, 200, (), False, False),
                (ALLOW + HEADER, 200, (("X-Permitted-Cross-Domain-Policies", "none"),), False, False),
                (ALLOW + HEADER, 302, (("Location", "/other-policy.xml"),), False, False),
                (ALLOW + b"<unknown/>", 200, (), False, False),
                (b"", 404, (), False, True),
                (ALLOW, 200, (), True, True),
            ):
                source.calls, target.calls = [], []
                target.policy = (status, b"<cross-domain-policy>" + rules + b"</cross-domain-policy>", headers)
                source.movie = movie(destination, allowed, redirect)
                play(player, mode, source_url, ("--async-loads", "--redirects", "2"))
                expected = [("GET", "/crossdomain.xml")]
                if allowed:
                    expected += [("GET", "/submit") if redirect else
                                 ("POST", "/submit", b"value=red", "custom", "application/xml")]
                if target.calls != expected:
                    raise AssertionError((rules, status, redirect, target.calls))
        finally:
            source.shutdown()
            target.shutdown()
            for thread in threads:
                thread.join()
    print("PASS HTTP master policy authorization and no forbidden POST transmission")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
