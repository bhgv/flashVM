#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Exercise legacy SWF movie and variable loads at level zero and above.
RU: Проверить прежнюю загрузку SWF и переменных на нулевой и другие уровни.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import subprocess
import struct
import sys
import tempfile
import threading
from child_loading import push, global_call, method_call, swf, require
from async_loading import get, when, equal
from movie_loader_class import fail, store
from unload_loading import require_undefined


def startup():
    first = method_call("_root", "createEmptyMovieClip", "child", 1)
    first += method_call("_root.child", "loadVariables", "never.txt")
    first += global_call("loadMovieNum", "never.swf", 0)
    first += push("_root.level", 0) + b"\x43\x1d"
    body = push("_root.coerced", 1) + b"\x1d" + push(0) + b"\x3e\0"
    definition = b"\0\0\0" + struct.pack("<H", len(body)) + body
    first += (
        push("_root.level")
        + b"\x1c"
        + push("valueOf")
        + b"\x9b"
        + struct.pack("<H", len(definition))
        + definition
        + b"\x4f"
    )
    first += push("_root.level") + b"\x1c" + push(1, "unloadMovieNum") + b"\x3d\x17"
    first += require("_root.coerced", 1)
    first += global_call("loadMovieNum", "nested/next.swf", "0")
    return swf([first, push("old root continued after replacement") + b"\x2a"])


def next_movie():
    first = push("_root.iter", 0) + b"\x1d" + method_call("_root", "loadVariables", "vars.txt")
    second = push("_root.iter") + get("_root.iter") + push(1) + b"\x47\x1d"
    second += when(get("_root.iter") + push(150) + b"\x67", require("_root.finished", 1))
    second += when(
        equal("_root.answer", "new root origin"), push("_root.finished", 1) + b"\x1d\x07"
    )
    return swf([first, second, b"\x81\x02\x00\x01\x00\x06"])


def url2(url, destination, flags):
    """EN: Encode a counted GetURL2 action. RU: Закодировать действие GetURL2."""
    return push(url, destination) + b"\x9a\x01\x00" + bytes([flags])


def url1(url, destination):
    """EN: Encode a literal GetURL action. RU: Закодировать буквальное действие GetURL."""
    payload = (url + "\0" + destination + "\0").encode()
    return b"\x83" + struct.pack("<H", len(payload)) + payload


def overlay():
    """EN: Expose loaded URL fields during the first level frame.
    RU: Выставить поля URL во время первого кадра данного уровня.
    """
    actions = get("this") + push("payload", "first level frame") + b"\x4f"
    actions += get("this") + push("query") + get("this") + push("label") + b"\x4e\x4f"
    return swf([actions + b"\x07"])


def positive_levels():
    """EN: Exercise legacy loads, variables, and unload over independent positive levels.
    RU: Проверить прежнюю загрузку, переменные и выгрузку независимых положительных уровней.
    """
    first = store("_root.remaining", push(0)) + store("_root.phase", push(0))
    first += global_call("loadMovieNum", "never.swf", 7) + global_call("unloadMovieNum", 7)
    first += global_call("loadMovieNum", "overlay.swf?label=from+number", "7")
    first += url2("overlay.swf?label=from+url2", "_level9", 0x00)
    first += url1("overlay.swf?label=from+literal", "_level11")
    first += url2("new-level.txt", "_level8", 0x80)
    first += require_undefined("_level7") + require_undefined("_level8")

    second = store("_root.remaining", get("_root.remaining") + push(1) + b"\x47")
    second += when(get("_root.remaining") + push(350) + b"\x67", fail("numbered request did not complete"))
    ready = equal("_level7.payload", "first level frame") + equal("_level9.payload", "first level frame") + b"\x10"
    ready += equal("_level11.payload", "first level frame") + b"\x10"
    ready += equal("_level8.answer", "empty level") + b"\x10"
    checks = require("_level7.query", "from number") + require("_level9.query", "from url2")
    checks += require("_level11.query", "from literal")
    checks += global_call("loadVariablesNum", "numbered.txt", 7)
    checks += url2("both.txt", "_level9", 0xC0)
    checks += store("_root.phase", push(1))
    second += when(equal("_root.phase", 0) + ready + b"\x10", checks)

    sent = equal("_level7.answer", "numbered variables") + equal("_level9.answer", "both flags") + b"\x10"
    unload = global_call("unloadMovieNum", 7) + url2("", "_level9", 0x00) + url1("", "_level11")
    unload += global_call("unloadMovieNum", 15) + store("_root.phase", push(2))
    second += when(equal("_root.phase", 1) + sent + b"\x10", unload)
    third = when(equal("_root.phase", 2),
                 require_undefined("_level7") + require_undefined("_level9") + require_undefined("_level11") +
                 require("_level8.answer", "empty level") + b"\x07")
    third += when(get("_root.phase") + push(2) + b"\x66\x12", b"\x81\x02\x00\x01\x00\x06")
    return swf([first, second, third])


class Handler(BaseHTTPRequestHandler):
    paths = []
    wrong = False

    def log_message(self, *_):
        pass

    def do_GET(self):
        self.paths.append(self.path)
        resources = {
            "/app/start.swf": startup(),
            "/app/positive.swf": positive_levels(),
            "/app/nested/next.swf": next_movie(),
            "/app/nested/vars.txt": b"answer=" + (b"wrong" if self.wrong else b"new+root+origin"),
            "/app/new-level.txt": b"answer=empty+level",
            "/app/numbered.txt": b"answer=numbered+variables",
            "/app/both.txt": b"answer=both+flags",
        }
        body = overlay() if self.path.startswith("/app/overlay.swf?") else resources.get(self.path)
        if body is None:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


def main():
    player, mode = sys.argv[1:]
    player = str(Path(player).resolve())
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software", NO_PROXY="127.0.0.1")
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        (folder / "nested").mkdir()
        (folder / "start.swf").write_bytes(startup())
        (folder / "nested/next.swf").write_bytes(next_movie())
        (folder / "nested/vars.txt").write_text("answer=new+root+origin")
        (folder / "positive.swf").write_bytes(positive_levels())
        (folder / "overlay.swf").write_bytes(overlay())
        (folder / "new-level.txt").write_bytes(b"answer=empty+level")
        (folder / "numbered.txt").write_bytes(b"answer=numbered+variables")
        (folder / "both.txt").write_bytes(b"answer=both+flags")
        command = [player, mode, "--loads", "4", "--frames", "400", "--fps", "1000", "--mute"]
        positive_command = [player, mode, "--loads", "8", "--frames", "600", "--fps", "1000", "--mute"]
        result = subprocess.run(
            command + [str(folder / "start.swf")], env=env, capture_output=True, timeout=10
        )
        if mode == "--jit" and b"requested JIT backend unavailable" in result.stderr:
            raise SystemExit(77)
        if not (result.returncode == 0):
            raise AssertionError(result.stderr)
        result = subprocess.run(
            positive_command + [str(folder / "positive.swf")], env=env, capture_output=True, timeout=10)
        if result.returncode:
            raise AssertionError(result.stderr)
        # Rejected inputs must never be mistaken for level zero or silently wrapped/truncated.
        for actions in [
            global_call("loadMovieNum", "never.swf", "1.5"),
            global_call("loadMovieNum", "never.swf", -1),
            global_call("loadMovieNum", "never.swf", "NaN"),
            global_call("loadMovieNum", "never.swf", 0, "POST"),
            global_call("unloadMovieNum", -1),
            global_call("unloadMovieNum"),
            global_call("loadMovieNum", "never.swf"),
        ]:
            (folder / "bad.swf").write_bytes(swf([actions]))
            result = subprocess.run(
                command + [str(folder / "bad.swf")], env=env, capture_output=True, timeout=10
            )
            if not (result.returncode == 1):
                raise AssertionError(result.stderr)
    if b"background_provider=no" in subprocess.check_output([player, "--version"]):
        print("PASS local numbered movie and variable lifecycle")
        return
    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    try:
        for wrong in (False, True):
            Handler.paths.clear()
            Handler.wrong = wrong
            result = subprocess.run(
                command
                + ["--async-loads", "http://127.0.0.1:%d/app/start.swf" % server.server_port],
                env=env,
                capture_output=True,
                timeout=10,
            )
            if not (result.returncode == (1 if wrong else 0)):
                raise AssertionError(result.stderr)
            if not (
                Handler.paths == ["/app/start.swf", "/app/nested/next.swf", "/app/nested/vars.txt"]
            ):
                raise AssertionError(Handler.paths)
        Handler.paths.clear()
        result = subprocess.run(
            positive_command + ["--async-loads", "http://127.0.0.1:%d/app/positive.swf" % server.server_port],
            env=env, capture_output=True, timeout=10)
        if result.returncode:
            raise AssertionError(result.stderr)
        expected = ["/app/positive.swf", "/app/overlay.swf?label=from+number", "/app/overlay.swf?label=from+url2",
                    "/app/overlay.swf?label=from+literal", "/app/new-level.txt", "/app/numbered.txt", "/app/both.txt"]
        if Handler.paths != expected:
            raise AssertionError(Handler.paths)
    finally:
        server.shutdown()
        server.server_close()
    print(
        "PASS root navigation, independent level loads, URL fields, variables and unload"
    )


if __name__ == "__main__":
    main()
