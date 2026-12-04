#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Exercise genuine RTMP receive and local-root network admission.
RU: Проверить настоящую загрузку RTMP и сетевой допуск локального корня.
"""
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys
import tempfile
import time

from async_loading import equal, get, when
from child_loading import method_call, push, require
from data_object_loading import make
from movie_loader_class import handler, invoke, store
from progressive_flv import metadata, picture
from smoke import rect, tag


def require_flag(path, expected):
    """EN: Compare a Boolean as 0 or 1. RU: Сравнить логическое значение как 0 или 1."""
    return store("_root.checked", get(path) + b"\x4a") + require("_root.checked", expected)


def movie(address, allow, ready, network=None):
    """EN: Build a SWF8 that checks accepted, connected and playback states.
    RU: Собрать SWF8 для проверки допуска, подключения и воспроизведения.
    """
    header = rect(0, 640, 0, 640) + struct.pack("<HH", 24 * 256, 3)
    attributes = tag(69, struct.pack("<I", int(allow if network is None else network)))
    video = tag(60, struct.pack("<HHHHBB", 1, 0, 7, 9, 0, 0))
    placement = tag(26, b"\x22" + struct.pack("<HH", 1, 1) + b"display\0")
    setup = make("_root.connection", "NetConnection")
    events = get("info") + push("code") + b"\x4e"
    notify = store("_root.status", events)
    notify += when(equal("_root.status", "NetConnection.Connect.Success"),
                   require_flag("_root.connection.isConnected", 1) + store("_root.success", push(1)))
    notify += when(equal("_root.status", "NetConnection.Connect.Failed"),
                   require_flag("_root.connection.isConnected", 0) + store("_root.failed", push(1)))
    notify += when(equal("_root.status", "NetConnection.Connect.Closed"),
                   require_flag("_root.connection.isConnected", 0) + store("_root.closed", push(1)))
    setup += handler("_root.connection", "onStatus", ("info",), notify)
    setup += store("_root.accepted", invoke("_root.connection", "connect", push(address)))
    setup += require_flag("_root.accepted", int(allow))
    setup += require_flag("_root.connection.isConnected", 0)
    setup += store("_root.iteration", push(0))
    if allow:
        setup += store("_root.stream", get("_root.connection") + push(1, "NetStream") + b"\x40")
        setup += invoke("_root.display", "attachVideo", get("_root.stream")) + b"\x17"
        stream_status = store("_root.stream_status", events)
        stream_status += when(equal("_root.stream_status", "NetStream.Play.Stop"),
                              store("_root.stopped", push(1)))
        setup += handler("_root.stream", "onStatus", ("info",), stream_status)
        setup += method_call("_root.stream", "play", "demo")
    observe = store("_root.iteration", get("_root.iteration") + push(1) + b"\x47")
    if ready:
        checked = require("_root.success", 1) + require("_root.display.width", 1)
        observe += when(equal("_root.iteration", 190), require("_root.closed", 1) + require("_root.stopped", 1))
    else:
        checked = require("_root.failed", 1)
    observe += when(equal("_root.iteration", 35), checked)
    payload = header + attributes + video + placement
    for actions in (setup, observe, b"\x81\x02\0\x01\0\x06"):
        payload += tag(12, actions + b"\0") + tag(1)
    payload += tag(0)
    return b"FWS\x08" + struct.pack("<I", len(payload) + 8) + payload


def wait_server(process, port):
    """EN: Observe the local listener without consuming its single RTMP connection.
    RU: Дождаться локального сервера, не занимая единственное подключение RTMP.
    """
    expiry = time.monotonic() + 4
    while time.monotonic() < expiry and process.poll() is None:
        for record in Path("/proc/net/tcp").read_text().splitlines()[1:]:
            fields = record.split()
            if fields[1] == f"0100007F:{port:04X}" and fields[3] == "0A":
                return
        time.sleep(0.02)
    raise RuntimeError("FFmpeg did not open its loopback RTMP listener")


def player_run(player, mode, root, port, allow, ready, host="127.0.0.1", endpoint=None, network=None):
    """EN: Run one local movie against an explicit numeric port.
    RU: Запустить локальный фильм с явно заданным числовым портом.
    """
    swf = root / "player.swf"
    swf.write_bytes(movie(f"rtmp://{host}:{port}/live", allow, ready, network))
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
               ALL_PROXY="http://127.0.0.1:1", NO_PROXY="")
    options = ["--rtmp-endpoint", endpoint] if endpoint else []
    result = subprocess.run(
        [player, mode, "--async-loads", "--frames", "430" if ready else "100", "--fps", "100",
         "--load-progress", "--loads", "2", "--mute", *options, str(swf)],
        text=True, capture_output=True, timeout=15, env=env)
    output = result.stdout + result.stderr
    if mode == "--jit" and "requested JIT backend unavailable" in output:
        return 77
    if result.returncode:
        raise AssertionError(output)
    return 0


def main():
    """EN: Serve a ScreenVideo clip and verify the denied and refused paths.
    RU: Выдать ScreenVideo и проверить запрет и отказ подключения.
    """
    player, encoder, mode = sys.argv[1:]
    metadata_output = subprocess.check_output([player, "--version"])
    if b"rtmp_loopback=yes" not in metadata_output:
        return 77
    with tempfile.TemporaryDirectory() as output:
        root = Path(output)
        with socket.socket() as reserved:
            reserved.bind(("127.0.0.1", 0))
            port = reserved.getsockname()[1]
            status = player_run(player, mode, root, port, False, False)
            if status:
                return status
            status = player_run(player, mode, root, port, True, False)
            if status:
                return status
            for endpoint in (None, f"rtmp://localhost:{port}/live2", f"rtmp://127.0.0.1:{port}/live"):
                status = player_run(player, mode, root, port, False, False, "localhost", endpoint, network=True)
                if status:
                    return status
        path = root / "clip.flv"
        flv = b"FLV\x01\x01\0\0\0\x09\0\0\0\0" + metadata()
        for index in range(24):
            flv += picture(b"\0\0\xff" if index % 2 == 0 else b"\xff\0\0", index * 125)
        path.write_bytes(flv)
        command = [encoder, "-v", "error", "-nostdin", "-re", "-i", str(path), "-c", "copy", "-f", "flv",
                   "-listen", "1", f"rtmp://127.0.0.1:{port}/live/demo"]
        for host, endpoint in (("127.0.0.1", None), ("localhost", f"rtmp://localhost:{port}/live")):
            with subprocess.Popen(command, stderr=subprocess.PIPE, text=True) as server:
                try:
                    wait_server(server, port)
                    status = player_run(player, mode, root, port, True, True, host, endpoint)
                    if status:
                        return status
                finally:
                    if server.poll() is None:
                        server.terminate()
                    server.communicate(timeout=6)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
