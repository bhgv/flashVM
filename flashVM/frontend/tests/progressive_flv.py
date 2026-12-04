#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Verify that the desktop player presents FLV while the HTTP body is pending.
RU: Проверить вывод FLV настольным плеером до окончания ответа HTTP.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
import struct
import subprocess
import sys
import threading
import zlib

from async_loading import equal, get, when
from child_loading import method_call, push
from data_object_loading import make
from movie_loader_class import invoke, store
from smoke import rect, tag


def picture(bgr, timestamp):
    """EN: Encode one ScreenVideo keyframe. RU: Закодировать ключевой кадр ScreenVideo."""
    pixels = zlib.compress(bgr)
    payload = b"\x13" + struct.pack(">HHH", 1, 1, len(pixels)) + pixels
    return (b"\x09" + len(payload).to_bytes(3, "big") + timestamp.to_bytes(3, "big")
            + b"\0" * 4 + payload + struct.pack(">I", 11 + len(payload)))


def movie():
    """EN: Check the authored Video receives pixels before EOF.
    RU: Проверить, что экземпляр Video получает пиксели до конца ответа.
    """
    header = rect(0, 640, 0, 640) + struct.pack("<HH", 24 * 256, 3)
    video = tag(60, struct.pack("<HHHHBB", 1, 0, 7, 9, 0, 0))
    placement = tag(26, b"\x22" + struct.pack("<HH", 1, 1) + b"display\0")
    setup = make("_root.connection", "NetConnection")
    setup += invoke("_root.connection", "connect", b"\x96\x01\0\x02") + b"\x17"
    setup += store("_root.stream", get("_root.connection") + push(1, "NetStream") + b"\x40")
    setup += invoke("_root.display", "attachVideo", get("_root.stream")) + b"\x17"
    setup += method_call("_root.stream", "play", "video.flv")
    setup += store("_root.iteration", push(0))
    wait = store("_root.iteration", get("_root.iteration") + push(1) + b"\x47")
    wait += when(equal("_root.iteration", 70),
                 when(equal("_root.display.width", 1) + equal("_root.stream.bytesTotal", 0) + b"\x10\x12",
                      push("FLV must display a frame while HTTP is pending") + b"\x2a"))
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
    requested = threading.Event()
    first = b"FLV\x01\x01\0\0\0\x09\0\0\0\0" + picture(b"\0\0\xff", 0)
    last = picture(b"\0\xff\0", 40)

    class Handler(BaseHTTPRequestHandler):
        """EN: Serve a delayed FLV. RU: Выдать FLV с задержкой между кадрами."""

        def log_message(self, *_):
            """EN: Suppress request logging. RU: Подавить журнал запросов."""

        def do_GET(self):
            """EN: Keep the FLV response pending while the SWF checks the first frame.
            RU: Удержать ответ FLV, пока SWF проверяет первый кадр.
            """
            is_flv = self.path == "/video.flv"
            part = first if is_flv else movie()
            self.send_response(200)
            self.send_header("Content-Length", str(len(part) + (len(last) if is_flv else 0)))
            self.end_headers()
            self.wfile.write(part)
            if is_flv:
                requested.set()
                if finish_response.wait(8):
                    try:
                        self.wfile.write(last)
                    except (BrokenPipeError, ConnectionResetError):
                        pass  # The player can close this connection after its final frame.

    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        url = f"http://127.0.0.1:{server.server_port}/start.swf"
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software", NO_PROXY="127.0.0.1")
        command = [player, mode, "--async-loads", "--frames", "200", "--fps", "100", "--mute", "--loads", "2", url]
        try:
            process = subprocess.run(command, env=env, capture_output=True, text=True, timeout=12)
        finally:
            finish_response.set()
            server.shutdown()
            worker.join(timeout=3)
    output = process.stdout + process.stderr
    if mode == "--jit" and "requested JIT backend unavailable" in output:
        return 77
    if process.returncode or not requested.is_set():
        raise AssertionError(output)
    print("PASS first decoded ScreenVideo picture before HTTP EOF")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
