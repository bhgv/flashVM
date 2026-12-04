#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Check NetConnection POST packets and responder results on a local HTTP server.
RU: Проверить пакеты POST и результаты NetConnection через локальный HTTP-сервер.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
import struct
import subprocess
import sys
import threading

from async_loading import UNDEFINED, equal, get, when
from child_loading import push, swf
from data_object_loading import make
from movie_loader_class import handler, invoke, store

NULL = b"\x96\x01\0\x02"  # ActionPush Null.
FALSE = b"\x96\x02\0\x05\0"  # ActionPush Boolean false.
TRUE = b"\x96\x02\0\x05\x01"  # ActionPush Boolean true.


def length_text(value):
    """EN: Encode short AMF text. RU: Записать короткий текст AMF."""
    data = value.encode("ascii")
    return struct.pack(">H", len(data)) + data


def wire(value):
    """EN: Encode fixture AMF0 values independently of FlashVM.
    RU: Записать значения AMF0 независимо от FlashVM.
    """
    if value is None:
        return b"\x05"
    if isinstance(value, bool):
        return bytes((1, value))
    if isinstance(value, str):
        return b"\x02" + length_text(value)
    if isinstance(value, int):
        return b"\x00" + struct.pack(">d", value)
    if isinstance(value, dict):
        return b"\x03" + b"".join(length_text(k) + wire(v) for k, v in value.items()) + b"\0\0\x09"
    return b"\x0a" + struct.pack(">I", len(value)) + b"".join(map(wire, value))


def packet(headers, calls, uncounted=False):
    """EN: Build a complete fixture envelope. RU: Собрать полный конверт теста."""
    data = struct.pack(">HH", 0, len(headers))
    for name, required, value in headers:
        encoded = wire(value)
        data += length_text(name) + bytes((required,)) + struct.pack(">I", len(encoded)) + encoded
    data += struct.pack(">H", len(calls))
    for target, response, value in calls:
        encoded = wire(value)
        data += length_text(target) + length_text(response)
        data += struct.pack(">I", 0xffffffff if uncounted else len(encoded)) + encoded
    return data


REQUESTS = [
    packet([], [("test.method", "/1", ["Argument 1", True, 123, {"key": "Hello World!"}])]),
    packet([], [("test.method", "/1", [])]),
    packet([("Required", True, "value"), ("Duplicate", True, None)],
           [("test.method", "/1", []), ("test.method", "/2", [])]),
    packet([], [("failure", "/1", [])]),
]
RESPONSES = [
    packet([], [("/1/onResult", "", "Success!")]),
    packet([], [("/1/onStatus", "", -123)], uncounted=True),
    packet([("Response Header", False, "ignored")],
           [("/1/onStatus", "", False), ("/2/onResult", "", True)]),
]


def fail(message):
    """EN: Make the desktop player report a fixture failure. RU: Сообщить плееру об ошибке теста."""
    return push(message) + b"\x2a"


def checked_reply(mark, expression):
    """EN: Check a reply and publish mark. RU: Проверить ответ и выставить mark."""
    return when(expression + b"\x12", fail(mark)) + store("_root." + mark, push(1))


def operation(path, method, *args):
    """EN: Connect to path and queue one call. RU: Подключиться к path и поставить вызов в очередь."""
    return (invoke("_root.conn", "connect", push(path)) + b"\x17"
            + invoke("_root.conn", "call", push(method), *args) + b"\x17")


def script(base):
    """EN: Generate a self-checking movie that keeps running until all four POSTs finish.
    RU: Построить фильм, проверяющий ответы до завершения четырёх запросов POST.
    """
    setup = make("_root.conn", "NetConnection")
    for name in ("first", "second", "third", "fourth", "arg"):
        setup += make("_root." + name, "Object")
    setup += get("_root.arg") + push("key", "Hello World!") + b"\x4f"
    setup += handler("_root.first", "onResult", ("info",),
                     checked_reply("received1", equal("info", "Success!")))
    setup += handler("_root.second", "onStatus", ("info",),
                     checked_reply("received2", equal("info", -123)))
    setup += handler("_root.third", "onStatus", ("info",),
                     checked_reply("received3", get("info") + FALSE + b"\x66"))
    setup += handler("_root.fourth", "onResult", ("info",),
                     checked_reply("received4", get("info") + TRUE + b"\x66"))
    setup += handler("_root.conn", "onStatus", ("info",),
                     when(get("info") + UNDEFINED + b"\x66", store("_root.failure", push(1))))
    setup += store("_root.step", push(1)) + store("_root.iteration", push(0))
    setup += operation(base + "/test1", "test.method", get("_root.first"),
                       push("Argument 1"), TRUE, push(123), get("_root.arg"))

    start_second = store("_root.step", push(2))
    start_second += operation(base + "/test2", "test.method", get("_root.second"))

    start_third = store("_root.step", push(3))
    start_third += invoke("_root.conn", "connect", push(base + "/test3")) + b"\x17"
    start_third += invoke("_root.conn", "addHeader", push("duplicate"), FALSE, push(7)) + b"\x17"
    start_third += invoke("_root.conn", "addHeader", push("Required"), TRUE, push("value")) + b"\x17"
    start_third += invoke("_root.conn", "addHeader", push("Duplicate")) + b"\x17"
    start_third += invoke("_root.conn", "call", push("test.method"), get("_root.third")) + b"\x17"
    start_third += invoke("_root.conn", "call", push("test.method"), get("_root.fourth")) + b"\x17"

    start_last = store("_root.step", push(4))
    start_last += operation(base + "/test4", "failure", NULL)

    wait = store("_root.iteration", get("_root.iteration") + push(1) + b"\x47")
    wait += when(equal("_root.iteration", 80) + equal("_root.failure", 1) + b"\x12\x10",
                 fail("the fourth AMF request did not report HTTP failure"))
    wait += when(equal("_root.step", 1) + equal("_root.received1", 1) + b"\x10", start_second)
    wait += when(equal("_root.step", 2) + equal("_root.received2", 1) + b"\x10", start_third)
    wait += when(equal("_root.step", 3) + equal("_root.received3", 1) + b"\x10"
                 + equal("_root.received4", 1) + b"\x10", start_last)
    return swf([setup, wait, b"\x81\x02\0\x01\0\x06"])


def main():
    """EN: Compare all HTTP requests and movie assertions. RU: Сверить HTTP-запросы и проверки фильма."""
    player, mode = sys.argv[1:]
    if b"background_provider=no" in subprocess.check_output([player, "--version"]):
        return 77
    observed = []

    class Handler(BaseHTTPRequestHandler):
        """EN: Serve a fixture SWF and ordered AMF replies. RU: Выдать SWF и ответы AMF."""

        def log_message(self, *_):
            """EN: Suppress test logging. RU: Не выводить журнал запросов."""

        def do_GET(self):
            """EN: Return the authored movie at the server origin. RU: Выдать тестовый фильм."""
            data = script(base)
            self.send_response(200)
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        def do_POST(self):
            """EN: Record exact bytes and return this call's payload. RU: Записать точные байты POST."""
            body = self.rfile.read(int(self.headers["Content-Length"]))
            observed.append((self.path, self.headers["Content-Type"], body))
            index = int(self.path[-1]) - 1
            if index < len(RESPONSES):
                response = RESPONSES[index]
                self.send_response(200)
                self.send_header("Content-Type", "application/x-amf")
                self.send_header("Content-Length", str(len(response)))
                self.end_headers()
                self.wfile.write(response)
            else:
                self.send_error(404)

    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        base = f"http://127.0.0.1:{server.server_port}"
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software", NO_PROXY="127.0.0.1")
        command = [player, mode, "--async-loads", "--frames", "200", "--fps", "100", "--mute",
                   "--loads", "6", base + "/movie.swf"]
        try:
            run = subprocess.run(command, env=env, capture_output=True, text=True, timeout=12)
        finally:
            server.shutdown()
            thread.join(timeout=3)
    output = run.stdout + run.stderr
    if mode == "--jit" and "requested JIT backend unavailable" in output:
        return 77
    expected = [(f"/test{i}", "application/x-amf", body) for i, body in enumerate(REQUESTS, 1)]
    if run.returncode or observed != expected:
        raise AssertionError((output, observed, expected))
    print("PASS 4 AMF POST bodies, batched callback response, and HTTP 404")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
