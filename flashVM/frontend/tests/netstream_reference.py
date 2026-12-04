#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Record NetStream callbacks from a SWF served with a controlled HTTP FLV.
RU: Записать события NetStream из SWF при управляемой передаче FLV по HTTP.
"""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
import random
import socket
import struct
import subprocess
import tempfile
import threading
import time
from urllib.parse import parse_qs
import zlib

from async_loading import get
from child_loading import method_call, push
from data_object_loading import make
from movie_loader_class import handler, invoke, store
from progressive_flv import flv_tag
from smoke import rect, tag

SCENARIOS = (
    "complete", "short", "seek", "early-seek", "rewind", "rewind-ready", "play-seek", "stall",
)  # HTTP and timeline cases.


def member(owner, name):
    """EN: Read name from the object produced by owner bytecode.
    RU: Прочитать свойство name объекта, полученного из байткода owner.
    """
    return owner + push(name) + b"\x4e"


def record(event, argument=b"", clock=True):
    """EN: Append an event expression, optional argument and playback sample to the SWF log.
    RU: Добавить выражение event, необязательный argument и замер воспроизведения при clock.
    """
    line = event
    if argument:
        line += push("|") + b"\x47" + argument + b"\x47"
    if clock:
        stream = get("_root.stream")
        for value in (b"\x34", member(stream, "time"), member(stream, "bufferLength"),
                      member(stream, "bytesLoaded")):
            line += push("|") + b"\x47" + value + b"\x47"
    return store("_root.log", get("_root.log") + line + b"\x47" + push("\n") + b"\x47")


def number(value):
    """EN: Push a fractional AVM1 number. RU: Положить дробное число value на стек AVM1."""
    return b"\x96\x05\0\x01" + struct.pack("<f", value)


def timeline(version, origin, scenario):
    """EN: Generate a SWF of version 7 or 8 that reports scenario callbacks to origin.
    RU: Создать SWF версии 7 или 8, отправляющий события сценария scenario на origin.
    """
    setup = store("_root.log", push("")) + record(push("Version"), get("$version"), clock=False)
    setup += make("_root.connection", "NetConnection")
    setup += invoke("_root.connection", "connect", b"\x96\x01\0\x02") + b"\x17"
    setup += store("_root.stream", get("_root.connection") + push(1, "NetStream") + b"\x40")
    setup += invoke("_root.display", "attachVideo", get("_root.stream")) + b"\x17"
    info = get("info")
    setup += handler("_root.stream", "onMetaData", ("info",),
                     record(push("onMetaData"), member(info, "duration")))
    setup += handler("_root.stream", "onStatus", ("info",),
                     record(member(info, "code"), member(info, "level")))
    setup += invoke("_root.stream", "setBufferTime", number(0.35)) + b"\x17"
    setup += record(push("Play")) + method_call("_root.stream", "play", origin + "/movie.flv")

    frames = {0: setup}
    if scenario in ("seek", "early-seek", "rewind", "rewind-ready"):
        if scenario in ("seek", "rewind-ready"):
            pause, seek, paused, resume = 29, 40, 52, 64
            position = 0.0 if scenario == "rewind-ready" else 0.5
        else:
            pause, seek, paused, resume = 10, 13, 27, 35
            position = 0.0 if scenario == "rewind" else 0.08
        frames[pause] = record(push("Pause")) + method_call("_root.stream", "pause", 1)
        frames[seek] = record(push("Seek")) + invoke("_root.stream", "seek", number(position)) + b"\x17"
        frames[paused] = record(push("Paused"))
        frames[resume] = record(push("Resume")) + method_call("_root.stream", "pause", 0)
    if scenario == "play-seek":
        frames[40] = record(push("Seek")) + invoke("_root.stream", "seek", number(0.5)) + b"\x17"

    report = record(push("Done")) + make("_root.report", "LoadVars")
    receiver = get("_root.report")
    report += receiver + push("log") + get("_root.log") + b"\x4f"
    report += invoke("_root.report", "sendAndLoad", push(origin + "/trace"), receiver, push("POST")) + b"\x17\x07"
    frames[165] = report

    body = rect(0, 9600, 0, 7200) + struct.pack("<HH", 24 * 256, 166)
    if version == 8:
        body += tag(69, b"\x01\0\0\0")  # UseNetwork / доступ к сети.
    body += tag(60, struct.pack("<HHHHBB", 1, 0, 16, 16, 0, 0))
    body += tag(26, b"\x22" + struct.pack("<HH", 1, 1) + b"display\0")
    for frame in range(166):
        if frame in frames:
            body += tag(12, frames[frame] + b"\0")
        body += tag(1)
    body += tag(0)
    return b"FWS" + bytes([version]) + struct.pack("<I", len(body) + 8) + body


def stream_parts(short):
    """EN: Return a 200 ms clip if short, or four batches ending at 0.20, 1.08, 2.16 and 3.20 s.
    RU: При short вернуть клип на 200 мс, иначе четыре порции до 0,20, 1,08, 2,16 и 3,20 с.
    """
    duration = 0.2 if short else 3.2
    values = {"duration": duration, "width": 16, "height": 16, "framerate": 25, "videocodecid": 3}
    metadata = b"\x02\0\x0aonMetaData\x08" + struct.pack(">I", len(values))
    for key, value in values.items():
        metadata += struct.pack(">H", len(key)) + key.encode() + b"\0" + struct.pack(">d", value)
    head = (b"FLV\x01\x01\0\0\0\x09\0\0\0\0" +
            flv_tag(18, metadata + b"\0\0\x09", 0))
    generator = random.Random(7)
    frames = []
    for index in range(6 if short else 81):
        # Keep each batch large enough for the original HTTP reader to deliver it promptly.
        # Порция должна быть достаточно большой для немедленной доставки исходным HTTP-клиентом.
        pixels = zlib.compress(bytes(generator.randrange(256) for _ in range(16 * 16 * 3)))
        picture = b"\x13" + struct.pack(">HHH", 16, 16, len(pixels)) + pixels
        frames.append(flv_tag(9, picture, index * 40))
    if short:
        return (head + b"".join(frames),)
    return (head + b"".join(frames[:6]), b"".join(frames[6:28]),
            b"".join(frames[28:55]), b"".join(frames[55:]))


def capture(version, scenario, command):
    """EN: Launch command with a loopback SWF URL and return its posted trace.
    RU: Запустить command с адресом SWF на loopback и вернуть присланную трассу scenario.
    """
    result = []
    reported = threading.Event()
    chunks = stream_parts(scenario == "short")

    class Handler(BaseHTTPRequestHandler):
        """EN: Serve a single playback case. RU: Обслужить один сценарий воспроизведения."""

        def log_message(self, *_):
            """EN: Suppress access logs. RU: Не печатать журнал запросов."""

        def do_GET(self):
            """EN: Send the test SWF or the FLV with optional gaps.
            RU: Передать тестовый SWF или FLV с возможными задержками.
            """
            if self.path == "/movie.swf":
                parts = (swf,)
                content_type = "application/x-shockwave-flash"
            elif self.path == "/movie.flv":
                parts = chunks if scenario in ("stall", "early-seek", "rewind") else (b"".join(chunks),)
                content_type = "video/x-flv"
            else:
                self.send_error(404)
                return
            self.connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            self.send_response(200)
            self.send_header("Content-Length", str(sum(map(len, parts))))
            self.send_header("Content-Type", content_type)
            self.end_headers()
            for index, part in enumerate(parts):
                if index:
                    time.sleep((0.9, 1.9, 1.9)[index - 1])
                try:
                    self.wfile.write(part)
                    self.wfile.flush()
                except (BrokenPipeError, ConnectionResetError):
                    return

        def do_POST(self):
            """EN: Save the form field posted by the final frame.
            RU: Сохранить поле формы, отправленное последним кадром.
            """
            if self.path != "/trace":
                self.send_error(404)
                return
            data = self.rfile.read(int(self.headers["Content-Length"])).decode()
            result.extend(parse_qs(data).get("log", []))
            self.send_response(200)
            self.send_header("Content-Length", "0")
            self.end_headers()
            reported.set()

    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software", NO_PROXY="127.0.0.1")
    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server, tempfile.TemporaryFile() as output:
        origin = f"http://127.0.0.1:{server.server_port}"
        swf = timeline(version, origin, scenario)
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        player = subprocess.Popen([*command, origin + "/movie.swf"], env=env, stdout=output, stderr=output)
        try:
            deadline = time.monotonic() + 19
            while not reported.wait(0.05) and player.poll() is None and time.monotonic() < deadline:
                pass
        finally:
            if player.poll() is None:
                player.terminate()
                try:
                    player.wait(timeout=4)
                except subprocess.TimeoutExpired:
                    player.kill()
                    player.wait()
            server.shutdown()
        if len(result) != 1:
            output.seek(0)
            diagnostic = output.read().decode(errors="replace")
            if "--jit" in command and "requested JIT backend unavailable" in diagnostic:
                raise SystemExit(77)
            raise RuntimeError(f"No unique callback trace for SWF {version} {scenario}\n{diagnostic}")
        return result[0]


def compare(version, scenario, trace):
    """EN: Check the trace against the matching Macromedia 7.0.19 or 8.0.22 playback case.
    RU: Сверить трассу с соответствующим сценарием Macromedia 7.0.19 или 8.0.22.
    """
    rows = [line.split("|") for line in trace.splitlines()]
    samples = {}
    events = []
    for row in rows:
        name = row[0]
        is_status = name.startswith("NetStream.")
        event = name[len("NetStream."):] if is_status else name
        if event == "Version":
            continue
        if is_status and row[1] != "status":
            raise RuntimeError(f"Unexpected status level in {row}")
        samples[event] = row
        if event != "Buffer.Flush" or events[-1:] != ["Buffer.Flush"]:
            events.append(event)

    before_play = ["Play", "Play.Start"]
    if scenario not in ("early-seek", "rewind"):
        before_play.append("onMetaData")
    if scenario not in ("short", "early-seek", "rewind"):
        before_play.append("Buffer.Full")
    if "onMetaData" in samples:
        duration = 0.2 if scenario == "short" else 3.2
        if float(samples["onMetaData"][1]) != duration:
            raise RuntimeError("Unexpected FLV metadata\n" + trace)
    seek = ["Seek", "Seek.Notify"] if version == 8 else ["Seek"]
    gap = ["Buffer.Empty", "Buffer.Full"]
    rewind_metadata = ["onMetaData"] if version == 8 else []
    phases = {
        "complete": [],
        "short": [],
        "seek": ["Pause", *seek, "Paused", "Resume", "Buffer.Full", *gap],
        "early-seek": ["Pause", *seek, "Paused", "Resume", "Buffer.Full", *gap, *gap],
        "rewind": ["Pause", *seek, *rewind_metadata, "Paused", "Resume", "Buffer.Full", *gap, *gap],
        "rewind-ready": ["Pause", *seek, *rewind_metadata, "Paused", "Resume", "Buffer.Full"],
        "play-seek": [*seek, "Buffer.Full"],
        "stall": [*gap, *gap],
    }
    ending = ["Play.Stop", "Buffer.Empty"]
    if version == 8:
        if scenario == "short":
            ending = ["Play.Stop", "Buffer.Flush"]
        else:
            ending.insert(0, "Buffer.Flush")
            # The last sample may report EOF again after an empty buffer.
            # Последний опрос может повторить событие EOF после опустошения буфера.
            if events[-3:] == ["Buffer.Empty", "Buffer.Flush", "Done"]:
                del events[-2]
    expected = before_play + phases[scenario] + ending + ["Done"]
    if events != expected:
        raise RuntimeError(f"Expected {expected}, received {events}\n{trace}")

    if "Seek.Notify" in samples:
        notify = samples["Seek.Notify"]
        if abs(float(notify[3]) - float(samples["Seek"][2])) > 0.08 or float(notify[4]) != 0:
            raise RuntimeError("Seek.Notify must precede the new position and refill\n" + trace)
    if "Paused" in samples:
        keyframe = {"early-seek": 0.04, "rewind": 0, "rewind-ready": 0, "seek": 0.48}[scenario]
        if any(abs(float(samples[event][2]) - keyframe) > 0.001 for event in ("Paused", "Resume")):
            raise RuntimeError("The playhead did not stay at the preceding keyframe\n" + trace)


def main():
    """EN: Record and optionally compare a player trace. RU: Записать и при необходимости сверить трассу."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("version", type=int, choices=(7, 8))
    parser.add_argument("scenario", choices=SCENARIOS)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--flashvm", action="store_true")
    parser.add_argument("--command", nargs=argparse.REMAINDER, required=True)
    args = parser.parse_args()
    if not args.command:
        parser.error("--command requires a player")
    if args.flashvm and b"background_provider=no" in subprocess.check_output([args.command[0], "--version"]):
        raise SystemExit(77)
    trace = capture(args.version, args.scenario, args.command)
    if args.check:
        compare(args.version, args.scenario, trace)
    print(trace, end="")


if __name__ == "__main__":
    main()
