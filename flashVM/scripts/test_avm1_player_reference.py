#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Build and verify Flash 7/8 literal decoding and MovieClip property probes.
RU: Собрать и сверить пробы строк и свойств MovieClip для Flash 7/8.
"""

import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import threading
from urllib.parse import parse_qs

PROBE_VERSION = "$version"  # Identifies the projector in a posted trace.
SCALAR = "\U00010002"  # One scalar written as four bytes of UTF-8.
PAIR = "\ud800\udc02"  # The same number written as two three-byte surrogate units.
BMP = "\uff61"  # A UTF-16 unit ordered between the high surrogate and replacement marker.
VERSION_MIN = 7  # First SWF version with case-sensitive ordinary property names.
VERSION_MAX = 8  # Last SWF version included in these projector measurements.
REFERENCE = """scalarLength=1
scalarFirst=65533
pairLength=2
pairFirst=55296
pairSecond=56322
poolFirst=65533
bmpBeforeScalar=true
pairBeforeBmp=true
mixedX=0
mixedRotation=0
mixedRoot=undefined
mixedParent=undefined
mixedWidth=0
mixedTarget=/clip
mixedName=clip
mixedXPath=0
canonicalX=12
mixedXAfterWrite=12
canonicalXAfterPathWrite=18
plainMixedX=undefined
"""  # Trace shared by the tested SWF 7 and 8 projectors.


def action(code, data):
    """EN: Encode a long AVM1 action with data. RU: Записать длинное действие AVM1 с data."""
    return struct.pack("<BH", code, len(data)) + data


def text(value):
    """EN: Encode a literal or surrogate pair for the SWF reader. RU: Закодировать литерал или пару."""
    return value.encode("utf-8", errors="surrogatepass") + b"\0"


def push(*items):
    """EN: Push string or integer operands in order. RU: Положить строки или числа в указанном порядке."""
    return action(0x96, b"".join(
        b"\0" + text(value) if isinstance(value, str) else struct.pack("<Bi", 7, value)
        for value in items
    ))


def get(key):
    """EN: Emit GetVariable for key. RU: Выдать GetVariable для key."""
    return push(key) + b"\x1c"


def assign(key, value):
    """EN: Emit assignment to key using value bytecode. RU: Присвоить результат value переменной key."""
    return push(key) + value + b"\x1d"


def member(owner, key):
    """EN: Read key on the object produced by owner bytecode. RU: Прочитать key у объекта owner."""
    return owner + push(key) + b"\x4e"


def character(source, index):
    """EN: Read charCodeAt(index) from source bytecode. RU: Прочитать charCodeAt(index) из source."""
    return push(index, 1) + source + push("charCodeAt") + b"\x52"


def report(key, value):
    """EN: Append value with its key to the movie trace. RU: Добавить value и ключ в трассу фильма."""
    return assign("record", get("record") + push(key + "=") + b"\x47" + value + b"\x47" + push("\n") + b"\x47")


def tag(code, body=b""):
    """EN: Encode a counted SWF tag with body bytes. RU: Закодировать тег SWF с телом body."""
    if len(body) < 63:
        return struct.pack("<H", code << 6 | len(body)) + body
    return struct.pack("<HI", code << 6 | 63, len(body)) + body


def movie(version, origin=None):
    """EN: Generate a one-frame SWF. POST to origin when supplied, otherwise Trace.
    RU: Собрать SWF с одним кадром. Выполнить POST на origin или записать Trace.
    """
    header = b"\x78\x00\x00\x05\x00\x00\x00\x28\x00" + struct.pack("<HH", 12 * 256, 1)
    attributes = tag(69, b"\x01\0\0\0") if version == VERSION_MAX else b""
    code = assign("record", push(""))
    if origin is not None:
        code += report("version", get(PROBE_VERSION))
    code += action(0x88, struct.pack("<H", 1) + text(SCALAR))
    code += report("scalarLength", member(push(SCALAR), "length"))
    code += report("scalarFirst", character(push(SCALAR), 0))
    code += report("pairLength", member(push(PAIR), "length"))
    code += report("pairFirst", character(push(PAIR), 0))
    code += report("pairSecond", character(push(PAIR), 1))
    code += report("poolFirst", character(action(0x96, b"\x08\x00"), 0))
    code += report("bmpBeforeScalar", push(BMP, SCALAR) + b"\x48")
    code += report("pairBeforeBmp", push(PAIR, BMP) + b"\x29")

    code += push(9, "clip", 2) + get("_root") + push("createEmptyMovieClip") + b"\x52\x17"
    for label, name in (("X", "_X"), ("Rotation", "_rOtaTION"), ("Root", "_RoOt"), ("Parent", "_PaReNt"),
                        ("Width", "_WiDtH"), ("Target", "_TaRgEt"), ("Name", "_nAmE")):
        code += report("mixed" + label, member(get("clip"), name))
    code += report("mixedXPath", get("clip._X"))
    code += get("clip") + push("_X", 12) + b"\x4f"
    code += report("canonicalX", member(get("clip"), "_x"))
    code += report("mixedXAfterWrite", member(get("clip"), "_X"))
    code += assign("clip._X", push(18))
    code += report("canonicalXAfterPathWrite", member(get("clip"), "_x"))
    code += push("plain", 0, "Object") + b"\x40\x1d"
    code += get("plain") + push("_x", 7) + b"\x4f"
    code += report("plainMixedX", member(get("plain"), "_X"))

    if origin is None:
        code += get("record") + b"\x26"
    else:
        code += push("answer", 0, "LoadVars") + b"\x40\x1d"
        code += get("answer") + push("log") + get("record") + b"\x4f"
        code += push("POST") + get("answer") + push(origin + "/trace", 3) + get("answer")
        code += push("sendAndLoad") + b"\x52\x17"
    body = header + attributes + tag(12, code + b"\x07\0") + tag(1) + tag(0)
    return b"FWS" + bytes((version,)) + struct.pack("<I", len(body) + 8) + body


def capture(version, command):
    """EN: Run command against the SWF on loopback and return its posted trace.
    RU: Запустить command с SWF на loopback и вернуть присланную трассу.
    """
    posted = threading.Event()
    results = []

    class Handler(BaseHTTPRequestHandler):
        """EN: Expose one movie and receive its trace. RU: Выдать фильм и принять трассу."""

        def log_message(self, fmt, *args):
            """EN: Silence request logs. RU: Не печатать журналы запросов."""

        def do_GET(self):
            """EN: Serve a counted SWF body. RU: Передать тело SWF известного размера."""
            if self.path != "/test.swf":
                self.send_error(404)
                return
            self.send_response(200)
            self.send_header("Content-Type", "application/x-shockwave-flash")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        def do_POST(self):
            """EN: Read the bounded form trace. RU: Прочитать ограниченное поле формы."""
            size = int(self.headers.get("Content-Length", "0"))
            if self.path != "/trace" or not 0 < size <= 16384:
                self.send_error(400)
                return
            results.extend(parse_qs(self.rfile.read(size).decode()).get("log", []))
            self.send_response(200)
            self.send_header("Content-Length", "0")
            self.end_headers()
            posted.set()

    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        origin = f"http://127.0.0.1:{server.server_port}"
        data = movie(version, origin)
        thread = threading.Thread(target=server.serve_forever)
        thread.start()
        player = None
        try:
            env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software", NO_PROXY="127.0.0.1")
            player = subprocess.Popen([*command, origin + "/test.swf"], env=env)
            if not posted.wait(22) or len(results) != 1:
                raise RuntimeError(f"No unambiguous trace from SWF {version}, result {player.poll()}")
            return results[0]
        finally:
            if player is not None and player.poll() is None:
                player.terminate()
                try:
                    player.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    player.kill()
                    player.wait()
            server.shutdown()
            thread.join()


def check_runner(runner):
    """EN: Verify both SWF versions through runner with exact trace bytes.
    RU: Проверить обе версии SWF через runner с точным сравнением трассы.
    """
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "avm1-properties.swf"
        for version in range(VERSION_MIN, VERSION_MAX + 1):
            path.write_bytes(movie(version))
            trace = subprocess.check_output([runner, "--timeline", "1", path], timeout=15)
            if trace != (REFERENCE + "\n").encode():
                raise RuntimeError(f"Unexpected SWF {version} output\n{trace.decode(errors='replace')}")


def main():
    """EN: Run the local trace tool or an HTTP projector. RU: Запустить трассировку или проектор через HTTP."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", type=int, choices=range(VERSION_MIN, VERSION_MAX + 1), default=VERSION_MAX)
    runner = parser.add_mutually_exclusive_group(required=True)
    runner.add_argument("--runner")
    runner.add_argument("--command", nargs=argparse.REMAINDER)
    options = parser.parse_args()
    if options.runner:
        check_runner(options.runner)
        return
    if not options.command:
        parser.error("--command requires a projector or player")
    trace = capture(options.version, options.command)
    identity, separator, body = trace.partition("\n")
    if not identity.startswith("version=") or not separator or body != REFERENCE:
        raise RuntimeError(f"Unexpected SWF {options.version} output\n{trace}")
    print(trace, end="")


if __name__ == "__main__":
    main()
