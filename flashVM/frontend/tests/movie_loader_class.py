#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Exercise MovieClipLoader events through the desktop queue and real child frames.
RU: Проверка событий MovieClipLoader через очередь плеера и кадры дочернего SWF.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import struct
import sys
import tempfile
import threading
import time

from async_loading import equal, get, when
from child_loading import method_call, push, require, swf
from data_object_loading import make, play
from unload_loading import require_undefined

CHILD_URL = "child.swf?source=other%2Fclip.swf&label=first+clip"  # Query copied into the child's scope.


def handler(owner, method, parameters, body):
    """EN: Bind a script function to an event name. RU: Привязать скрипт к событию."""
    definition = b"\0" + struct.pack("<H", len(parameters))
    for name in parameters:
        definition += name.encode() + b"\0"
    definition += struct.pack("<H", len(body))
    # The action length covers the function header. CodeSize covers the body.
    # Длина действия охватывает заголовок функции. Длина тела задана в CodeSize.
    action = b"\x9b" + struct.pack("<H", len(definition)) + definition + body
    return get(owner) + push(method) + action + b"\x4f"


def store(name, result):
    """EN: Assign expression result to name. RU: Присвоить результат выражения переменной name."""
    return push(name) + result + b"\x1d"


def invoke(owner, method, *args):
    """EN: Call a method with bytecode expressions as inputs. RU: Вызвать метод с выражениями."""
    return b"".join(reversed(args)) + push(len(args)) + get(owner) + push(method) + b"\x52"


def fail(message):
    """EN: Raise a script failure. RU: Вызвать исключение сценария."""
    return push(message) + b"\x2a"


def child_movie():
    """EN: Verify URL variables on the first frame and leave a marker. RU: Проверить переменные и записать метку."""
    setup = require("this.source", "other/clip.swf") + require("this.label", "first clip")
    setup += require_undefined("_root.source") + require_undefined("_root.label")
    return swf([setup + get("this") + push("payload", "first frame executed") + b"\x4f\x07"])


def movie(network):
    """EN: Check sender identity, progress, event order, unload and error callbacks.
    RU: Проверить идентичность цели, прогресс, порядок событий, выгрузку и ошибки.
    """
    first = store("_root.order", push(0)) + store("_root.iter", push(0))
    for name in ("target", "missing", "cancelled"):
        first += method_call("_root", "createEmptyMovieClip", name, -1 if name == "target" else len(name))
    for name in ("loader", "missing_loader", "cancel_loader"):
        first += make("_root." + name, "MovieClipLoader")
    first += make("_root.listener", "Object") + make("_root.form", "LoadVars")
    first += invoke("_root.loader", "addListener", get("_root.listener")) + b"\x17"
    first += handler("_root.listener", "onLoadStart", ("target",),
        require("_root.order", 0) + store("_root.order", push(1)))
    first += handler("_root.listener", "onLoadProgress", ("target", "received", "total"),
        require("_root.order", 1) + store("_root.received", get("received")))
    on_complete = require("_root.order", 1) + require_undefined("_root.target.payload")
    on_complete += require("_root.received", len(child_movie()))
    on_complete += require("_root.target.source", "other/clip.swf")
    on_complete += store("_root.progress", invoke("_root.loader", "getProgress", get("target")))
    on_complete += require("_root.progress.bytesLoaded", len(child_movie()))
    on_complete += require("_root.progress.bytesTotal", len(child_movie()))
    first += handler("_root.listener", "onLoadComplete", ("target", "http_status"),
        on_complete + require("http_status", 200 if network else 0) + store("_root.order", push(2)))
    first += handler("_root.listener", "onLoadInit", ("target",),
        require("_root.order", 2) + require("_root.target.payload", "first frame executed")
        + store("_root.order", push(3)))
    first += handler("_root.missing_loader", "onLoadError", ("target", "code", "http_status"),
        require("http_status", 404 if network else 0) + store("_root.failed", get("code")))
    first += handler("_root.cancel_loader", "onLoadStart", ("target",),
        invoke("_root.cancel_loader", "unloadClip", get("target")) + b"\x17"
        + store("_root.cancel_seen", push(1)))
    first += handler("_root.cancel_loader", "onLoadError", ("target",), fail("cancelled load reached the provider"))
    first += handler("_root.cancel_loader", "onLoadComplete", ("target",), fail("cancelled load was installed"))
    first += invoke("_root.loader", "loadClip", push(CHILD_URL), push("_root.target")) + b"\x17"
    first += invoke("_root.missing_loader", "loadClip", push("missing.swf"), get("_root.missing")) + b"\x17"
    first += invoke("_root.cancel_loader", "loadClip", push("never.swf"), get("_root.cancelled")) + b"\x17"
    first += method_call("_root.form", "load", "vars.txt")

    second = store("_root.iter", get("_root.iter") + push(1) + b"\x47")
    second += when(get("_root.iter") + push(220) + b"\x67", fail("MovieClipLoader did not finish"))
    checks = require("_root.target.payload", "first frame executed")
    if network:
        checks += when(get("_root.iter") + push(2) + b"\x48", fail("download blocked the timeline"))
    second += when(
        equal("_root.order", 3) + equal("_root.failed", "URLNotFound") + b"\x10"
        + equal("_root.cancel_seen", 1) + b"\x10" + equal("_root.form.value", "ready") + b"\x10",
        checks + b"\x07",
    )
    return swf([first, second, b"\x81\x02\x00\x01\x00\x06"])


def level_movie():
    """EN: Mark an independently advanced level and record its native root.
    RU: Отметить продвижение отдельного уровня и сохранить его нативный корень.
    """
    actions = get("this") + push("payload", "first level frame") + b"\x4f"
    actions += get("this") + push("rootName") + get("_root") + push("") + b"\x47\x4f"
    actions += get("this") + push("parentType") + get("this") + push("_parent") + b"\x4e\x44\x4f"
    return swf([actions + b"\x07"])


def numbered_movie(network):
    """EN: Exercise numeric observed loads, name-based levels, and independent unload.
    RU: Проверить наблюдаемую загрузку по номеру, строковый уровень и независимую выгрузку.
    """
    first = store("_root.order", push(0)) + store("_root.iter", push(0)) + make("_root.loader", "MovieClipLoader")
    started = require("_root.order", 0) + store("_root.levelTarget", get("target"))
    started += when(get("target") + get("_level7") + b"\x66\x12", fail("level callback target differs"))
    first += handler("_root.loader", "onLoadStart", ("target",), started + store("_root.order", push(1)))
    complete = require("_root.order", 1) + require_undefined("_level7.payload")
    complete += require("http_status", 200 if network else 0)
    complete += store("_root.progress", invoke("_root.loader", "getProgress", push(7)))
    complete += require("_root.progress.bytesLoaded", len(level_movie()))
    first += handler("_root.loader", "onLoadComplete", ("target", "http_status"),
                     complete + store("_root.order", push(2)))
    init = require("_root.order", 2) + require("_level7.payload", "first level frame")
    init += when(get("target") + get("_root.levelTarget") + b"\x66\x12", fail("level identity changed"))
    first += handler("_root.loader", "onLoadInit", ("target",), init + store("_root.order", push(3)))
    first += handler("_root.loader", "onLoadError", ("target", "code"), fail("level load failed"))
    for location, destination in (("upper.swf", 7), ("lower.swf", "_level3")):
        first += when(invoke("_root.loader", "loadClip", push(location), push(destination)) + b"\x12",
                      fail("level request was rejected"))
    first += require_undefined("_level7") + require_undefined("_level3")
    first += when(invoke("_root.loader", "loadClip", push("never.swf"), push(-1)), fail("negative level accepted"))

    second = store("_root.iter", get("_root.iter") + push(1) + b"\x47")
    second += when(get("_root.iter") + push(220) + b"\x67", fail("level load did not finish"))
    verified = require("_level7.rootName", "_level7") + require("_level7.parentType", "undefined")
    verified += require("_level3.rootName", "_level3") + require("_level3.parentType", "undefined")
    verified += when(invoke("_root.loader", "unloadClip", push(7)) + b"\x12", fail("level unload rejected"))
    verified += store("_root.order", push(4))
    second += when(equal("_root.order", 3) + equal("_level3.payload", "first level frame") + b"\x10", verified)
    third = when(equal("_root.order", 4),
                 require_undefined("_level7") + require("_level3.payload", "first level frame") + b"\x07")
    third += when(get("_root.order") + push(4) + b"\x66\x12", b"\x81\x02\x00\x01\x00\x06")
    return swf([first, second, third])


class Handler(BaseHTTPRequestHandler):
    """EN: Serve a delayed child SWF and a separate form. RU: Выдать SWF с задержкой и форму."""

    paths = []  # Observed relocatable URLs in request order.

    def log_message(self, *_):
        """EN: Suppress test server logging. RU: Отключить журнал тестового сервера."""

    def do_GET(self):
        """EN: Return deterministic child or form bytes. RU: Вернуть содержимое SWF или формы."""
        self.paths.append(self.path)
        if self.path == "/app/root.swf":
            body = movie(True)
        elif self.path == "/app/" + CHILD_URL:
            time.sleep(0.045)
            body = child_movie()
        elif self.path == "/app/vars.txt":
            body = b"value=ready"
        elif self.path == "/app/levels.swf":
            body = numbered_movie(True)
        elif self.path in ("/app/upper.swf", "/app/lower.swf"):
            body = level_movie()
        else:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


def main():
    """EN: Run local and asynchronous HTTP movies in the requested VM mode.
    RU: Запустить локальный и сетевой SWF в выбранном режиме VM.
    """
    import subprocess

    player, mode = sys.argv[1:]
    player = str(Path(player).resolve())
    with tempfile.TemporaryDirectory() as path:
        folder = Path(path)
        root = folder / "root.swf"
        root.write_bytes(movie(False))
        (folder / "child.swf").write_bytes(child_movie())
        (folder / "vars.txt").write_bytes(b"value=ready")
        play(player, mode, root)
        (folder / "levels.swf").write_bytes(numbered_movie(False))
        (folder / "upper.swf").write_bytes(level_movie())
        (folder / "lower.swf").write_bytes(level_movie())
        play(player, mode, folder / "levels.swf")
    if b"background_provider=no" in subprocess.check_output([player, "--version"]):
        return
    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        try:
            play(player, mode, f"http://127.0.0.1:{server.server_port}/app/root.swf", ("--async-loads",))
            play(player, mode, f"http://127.0.0.1:{server.server_port}/app/levels.swf", ("--async-loads",))
        finally:
            server.shutdown()
            thread.join()
    if Handler.paths != ["/app/root.swf", "/app/" + CHILD_URL, "/app/missing.swf", "/app/vars.txt",
                         "/app/levels.swf", "/app/upper.swf", "/app/lower.swf"]:
        raise AssertionError(Handler.paths)


if __name__ == "__main__":
    main()
