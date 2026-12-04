#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Check FLV presentation before HTTP EOF and ordered completion events.
RU: Проверить вывод FLV до завершения HTTP и порядок событий окончания.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
import struct
import subprocess
import sys
import tempfile
import threading
import wave
import zlib
from pathlib import Path

from async_loading import equal, get, when
from child_loading import method_call, push, require
from data_object_loading import make
from movie_loader_class import handler, invoke, store
from smoke import rect, tag


def flv_tag(kind, payload, timestamp):
    """EN: Frame a counted FLV tag. RU: Оформить тег FLV с указанной длиной."""
    return (bytes([kind]) + len(payload).to_bytes(3, "big") + timestamp.to_bytes(3, "big")
            + b"\0" * 4 + payload + struct.pack(">I", 11 + len(payload)))


def picture(bgr, timestamp):
    """EN: Encode one ScreenVideo keyframe. RU: Закодировать ключевой кадр ScreenVideo."""
    pixels = zlib.compress(bgr)
    return flv_tag(9, b"\x13" + struct.pack(">HHH", 1, 1, len(pixels)) + pixels, timestamp)


def metadata():
    """EN: Encode a one-property AMF0 ECMA array. RU: Закодировать массив ECMA AMF0 с одним свойством."""
    data = b"\x02\0\x0aonMetaData\x08\0\0\0\x01\0\x08duration\0" + struct.pack(">d", 1) + b"\0\0\x09"
    return flv_tag(18, data, 0)


def movie(body_size, mixed=False):
    """EN: Expect held playback with body_size zero, otherwise verify successful EOF.
    RU: При нулевом body_size проверить частичный вывод, иначе успешное завершение.
    """
    header = rect(0, 640, 0, 640) + struct.pack("<HH", 24 * 256, 3)
    video = tag(60, struct.pack("<HHHHBB", 1, 0, 7, 9, 0, 0))
    placement = tag(26, b"\x22" + struct.pack("<HH", 1, 1) + b"display\0")
    setup = make("_root.connection", "NetConnection")
    setup += invoke("_root.connection", "connect", b"\x96\x01\0\x02") + b"\x17"
    setup += store("_root.stream", get("_root.connection") + push(1, "NetStream") + b"\x40")
    setup += invoke("_root.display", "attachVideo", get("_root.stream")) + b"\x17"
    setup += handler("_root.stream", "onMetaData", ("info",),
                     store("_root.duration", get("info") + push("duration") + b"\x4e"))
    if body_size:
        setup += store("_root.events", push(""))
        code = get("info") + push("code") + b"\x4e"
        level = get("info") + push("level") + b"\x4e"
        record = get("_root.events") + code + b"\x47" + push("/") + b"\x47" + level + b"\x47"
        setup += handler("_root.stream", "onStatus", ("info",), store("_root.events", record + push("\n") + b"\x47"))
    media = "mixed.flv" if mixed else "complete.flv" if body_size else "video.flv"
    setup += method_call("_root.stream", "play", media)
    setup += store("_root.iteration", push(0))
    wait = store("_root.iteration", get("_root.iteration") + push(1) + b"\x47")
    ready = equal("_root.display.width", 1) + equal("_root.stream.bytesTotal", body_size) + b"\x10"
    expected_metadata = push(1) if body_size or mixed else b"\x96\x01\0\x03"
    ready += get("_root.duration") + expected_metadata + b"\x66\x10"
    check = when(ready + b"\x12", push("FLV picture, metadata or transfer length is incorrect") + b"\x2a")
    if body_size:
        events = "".join("NetStream." + code + "/status\n" for code in (
            "Play.Start", "Play.Stop", "Buffer.Flush"))
        check += require("_root.events", events)
    if mixed:
        check += store("_root.scaledTime", get("_root.stream.time") + push(4) + b"\x0c")
        check += require("_root.scaledTime", 1)
    wait += when(equal("_root.iteration", 140), check)
    body = header + video + placement
    for actions in (setup, wait, b"\x81\x02\0\x01\0\x06"):
        body += tag(12, actions + b"\0") + tag(1)
    body += tag(0)
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


def main():
    """EN: Hold the HTTP response past the SWF assertion.
    RU: Удержать ответ HTTP до выполнения проверки в SWF.
    """
    player, mode = sys.argv[1:]
    if b"background_provider=no" in subprocess.check_output([player, "--version"]):
        return 77
    finish_response = threading.Event()
    finish_mixed = threading.Event()
    requested = threading.Event()
    requested_mixed = threading.Event()
    first = b"FLV\x01\x01\0\0\0\x09\0\0\0\0" + metadata() + picture(b"\0\0\xff", 0)
    last = picture(b"\0\xff\0", 40)
    body_length = len(first) + len(last)
    audio = flv_tag(8, b"\x3e" + struct.pack("<h", 4096) * 11025, 0)
    mixed = (b"FLV\x01\x05\0\0\0\x09\0\0\0\0" + metadata() + picture(b"\0\0\xff", 0)
             + audio + picture(b"\0\xff\0", 600))
    mixed_tail = picture(b"\xff\0\0", 700)
    resources = {
        "/start.swf": movie(0),
        "/complete.swf": movie(body_length),
        "/video.flv": first,
        "/complete.flv": first + last,
        "/mixed.swf": movie(0, mixed=True),
        "/mixed.flv": mixed,
    }

    class Handler(BaseHTTPRequestHandler):
        """EN: Serve a delayed FLV. RU: Выдать FLV с задержкой между кадрами."""

        def log_message(self, *_):
            """EN: Suppress request logging. RU: Подавить журнал запросов."""

        def do_GET(self):
            """EN: Keep the FLV response pending while the SWF checks the first frame.
            RU: Удержать ответ FLV, пока SWF проверяет первый кадр.
            """
            held = self.path == "/video.flv"
            held_mixed = self.path == "/mixed.flv"
            part = resources.get(self.path)
            if part is None:
                self.send_error(404)
                return
            self.send_response(200)
            extra = last if held else mixed_tail if held_mixed else b""
            self.send_header("Content-Length", str(len(part) + len(extra)))
            self.end_headers()
            self.wfile.write(part)
            if held or held_mixed:
                delivered, finished = (requested, finish_response) if held else (requested_mixed, finish_mixed)
                delivered.set()
                if finished.wait(8):
                    try:
                        self.wfile.write(extra)
                    except (BrokenPipeError, ConnectionResetError):
                        pass  # The player can close this connection after its final frame.

    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        url = f"http://127.0.0.1:{server.server_port}"
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software", NO_PROXY="127.0.0.1")
        command = [player, mode, "--frames", "200", "--fps", "100", "--mute", "--loads", "2"]
        try:
            process = subprocess.run(command + ["--async-loads", url + "/start.swf"],
                                     env=env, capture_output=True, text=True, timeout=12)
            output = process.stdout + process.stderr
            if mode == "--jit" and "requested JIT backend unavailable" in output:
                return 77
            if process.returncode or not requested.is_set():
                raise AssertionError(output)
            finish_response.set()
            complete = subprocess.run(command + ["--background-loads", url + "/complete.swf"],
                                      env=env, capture_output=True, text=True, timeout=12)
            if complete.returncode:
                raise AssertionError(complete.stdout + complete.stderr)
            with tempfile.TemporaryDirectory() as output:
                trace = Path(output) / "mixed"
                env.update(SDL_AUDIODRIVER="dummy", FVM_AUDIO_TRACE=str(trace))
                audio_command = [argument for argument in command if argument != "--mute"]
                result = subprocess.run(audio_command + ["--async-loads", url + "/mixed.swf"],
                                        env=env, capture_output=True, text=True, timeout=12)
                if result.returncode or not requested_mixed.is_set():
                    raise AssertionError(result.stdout + result.stderr)
                with wave.open(str(trace) + ".wav") as wav:
                    accepted = list(struct.iter_unpack("<hh", wav.readframes(wav.getnframes())))
                    expected = wav.getframerate() // 4
                audible = [sample for sample in accepted if sample != (0, 0)]
                if not (expected - 1024 <= len(audible) <= expected + 2 and
                        all(left == right and left == 4096 for left, right in audible)):
                    raise AssertionError(("held mixed FLV output", len(audible), expected, set(audible)))
        finally:
            finish_response.set()
            finish_mixed.set()
            server.shutdown()
            worker.join(timeout=3)
    print("PASS early FLV picture, short-file events and buffered A/V lead on actual SDL output")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
