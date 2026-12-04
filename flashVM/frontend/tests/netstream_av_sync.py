#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Measure timestamped A/V playback in FlashVM or a Flash 8 projector.
RU: Измерять воспроизведение меток звука и видео в FlashVM или Flash Player 8.
"""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import socket
import struct
import subprocess
import tempfile
import threading
from urllib.parse import parse_qs
import wave
import zlib

from async_loading import get, when
from child_loading import method_call, push
from data_object_loading import make
from movie_loader_class import invoke, store
from progressive_flv import flv_tag
from smoke import rect, tag

RATE = 44100
FRAME_MS = 40
END_MS = 1800
MARKERS = (
    (200, 0xF01008, 7000),
    (600, 0x18E00C, 10000),
    (1000, 0x2414D0, 13000),
    (1400, 0xA87860, 16000),
)


def video_packet(rgb, timestamp):
    """Encode a flat 16-by-16 ScreenVideo picture with independently identifiable ink."""
    compressed = zlib.compress(rgb.to_bytes(3, "little") * 256)
    return flv_tag(9, b"\x13" + struct.pack(">HHH", 16, 16, len(compressed)) + compressed, timestamp)


def media():
    """Produce audible pulses and new video colors at the same FLV source timestamps."""
    body = b"FLV\x01\x05\0\0\0\x09\0\0\0\0"
    color = 0x181818
    for timestamp in range(0, END_MS, FRAME_MS):
        value = 0
        for at, rgb, amplitude in MARKERS:
            if timestamp == at:
                color = rgb
            if at <= timestamp < at + 2 * FRAME_MS:
                value = amplitude
        frames = RATE * FRAME_MS // 1000
        # A square wave avoids a DC-only measurement on audio backends with filtering.
        pcm = struct.pack("<" + "h" * frames, *(
            value if i % 20 < 10 else -value for i in range(frames)))
        body += video_packet(color, timestamp)
        body += flv_tag(8, b"\x3e" + pcm, timestamp)
    return body


def collect(label, value):
    """Append the observed ink, AVM1 playhead and wall clock to one URL form field."""
    record = (push(label + "|") + value + b"\x47" + push("|") + b"\x47" +
              get("_root.stream") + push("time") + b"\x4e\x47" + push("|") + b"\x47\x34\x47" +
              push("\n") + b"\x47")
    return store("_root.log", get("_root.log") + record + b"\x47")


def movie(base, reference):
    """Sample visible pixels and the NetStream clock on each SWF frame."""
    setup = store("_root.log", push(""))
    setup += collect("Version", get("$version"))
    setup += make("_root.connection", "NetConnection")
    setup += invoke("_root.connection", "connect", b"\x96\x01\0\x02") + b"\x17"
    setup += store("_root.stream", get("_root.connection") + push(1, "NetStream") + b"\x40")
    setup += invoke("_root.display", "attachVideo", get("_root.stream")) + b"\x17"
    setup += store("_root.previous", push(0))
    setup += invoke("_root.stream", "setBufferTime", push(0)) + b"\x17"
    setup += method_call("_root.stream", "play", base + "/movie.flv")
    display = get("_global") + push("flash") + b"\x4e" + push("display") + b"\x4e"
    bitmap = push(0, 1, 16, 16, 4) + display + push("BitmapData") + b"\x53"
    setup += store("_root.bitmap", bitmap)
    sample = invoke("_root.bitmap", "draw", get("_root")) + b"\x17"
    sample += store("_root.current", invoke("_root.bitmap", "getPixel", push(3), push(3)))
    changed = collect("Video", get("_root.current")) + store("_root.previous", get("_root.current"))
    sample += when(get("_root.current") + get("_root.previous") + b"\x66\x12", changed)
    finish = make("_root.report", "LoadVars")
    finish += get("_root.report") + push("log") + get("_root.log") + b"\x4f"
    finish += invoke("_root.report", "sendAndLoad", push(base + "/trace"), get("_root.report"), push("POST")) + b"\x17\x07"
    rate, samples = (24, 109) if reference else (60, 178)
    frames = [setup] + [sample] * samples + [finish]
    data = rect(0, 640, 0, 640) + struct.pack("<HH", rate * 256, len(frames))
    data += tag(69, b"\x01\0\0\0") + tag(60, struct.pack("<HHHHBB", 1, 0, 16, 16, 0, 0))
    data += tag(26, b"\x26" + struct.pack("<HH", 1, 1) + b"\0display\0")
    data += b"".join(tag(12, actions + b"\0") + tag(1) for actions in frames) + tag(0)
    return b"FWS\x08" + struct.pack("<I", len(data) + 8) + data


def observe(trace, reference):
    """Check that the right frame is visible at each authored time on a progressing playhead."""
    print(trace, end="", flush=True)
    colors = {}
    for row in trace.splitlines():
        event, value, position, clock = row.split("|", 3)
        if event == "Video":
            colors.setdefault(int(float(value)), (1000 * float(position), float(clock)))
    picked = [colors.get(rgb) for _, rgb, _ in MARKERS]
    if not all(picked):
        raise AssertionError(("missing timestamped pictures", picked))
    errors = [round(actual[0] - control) for actual, (control, _, _) in zip(picked, MARKERS)]
    if not all(-20 <= value <= (250 if reference else 110) for value in errors):
        raise AssertionError(("video source timestamp errors in milliseconds", errors))
    print("video_timestamp_errors_ms", errors)
    return [step[1] for step in picked]


def audio_markers(raw, rate, channels):
    """Recover the first full-amplitude sample in each independently authored pulse."""
    values = struct.iter_unpack("<" + "h" * channels, raw)
    first = {}
    for i, sample in enumerate(values):
        for _, _, amplitude in MARKERS:
            # Windows and SDL can resample one transition. Require the pulse's interior amplitude.
            if abs(abs(sample[0]) - amplitude) <= 100:
                first.setdefault(amplitude, i * 1000 / rate)
    return [first.get(amplitude) for _, _, amplitude in MARKERS]


def run(player, mode, reference, capture, directory):
    """Serve the clip once and collect Video and audio results from the selected player."""
    media_bytes = media()
    received = threading.Event()
    traces = []

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *_):
            pass

        def do_GET(self):
            payload = swf if self.path == "/movie.swf" else media_bytes if self.path == "/movie.flv" else None
            if payload is None:
                self.send_error(404)
                return
            self.connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            self.send_response(200)
            self.send_header("Content-Length", str(len(payload)))
            self.send_header("Content-Type",
                             "video/x-flv" if self.path.endswith(".flv") else "application/x-shockwave-flash")
            self.end_headers()
            self.wfile.write(payload)

        def do_POST(self):
            payload = self.rfile.read(int(self.headers["Content-Length"]))
            traces.extend(parse_qs(payload.decode("utf-8")).get("log", []))
            self.send_response(200)
            self.send_header("Content-Length", "0")
            self.end_headers()
            received.set()

    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        base = f"http://127.0.0.1:{server.server_port}"
        swf = movie(base, reference)
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        env = dict(os.environ, NO_PROXY="127.0.0.1", SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                   SDL_AUDIODRIVER="dummy", FVM_AUDIO_TRACE=str(directory / "mixed"))
        command = [*reference] if reference else [player, mode, "--async-loads", "--loads", "4", "--frames", "240"]
        log = directory / "player.log"
        with log.open("wb") as stream:
            process = subprocess.Popen([*command, base + "/movie.swf"], env=env, stdout=stream, stderr=stream)
            try:
                if not received.wait(40 if reference else 14) or len(traces) != 1:
                    raise AssertionError(("missing A/V trace", process.poll(), log.read_text(errors="replace")))
                if not reference and process.wait(timeout=8):
                    raise AssertionError(log.read_text(errors="replace"))
            finally:
                if process.poll() is None:
                    process.terminate()
                    try:
                        process.wait(timeout=4)
                    except subprocess.TimeoutExpired:
                        process.kill()
                        process.wait()
                server.shutdown()
    video = observe(traces[0], reference)
    if reference and not capture:
        return
    if reference:
        points = audio_markers(capture.read_bytes(), 48000, 2)
    else:
        with wave.open(str(directory / "mixed.wav")) as audio:
            points = audio_markers(audio.readframes(audio.getnframes()), audio.getframerate(), audio.getnchannels())
    if None in points:
        raise AssertionError(("missing timestamped PCM pulses", points))
    audio_errors = [round((sound_time - points[0]) - (authored - MARKERS[0][0]))
                    for sound_time, (authored, _, _) in zip(points, MARKERS)]
    if any(abs(value) > 12 for value in audio_errors):
        raise AssertionError(("PCM marker spacing differs from FLV timestamps", audio_errors))
    # Origins of the script clock and output buffer differ. The changing A/V offset
    # relative to the first marker establishes drift without equating those origins.
    drift = [round((picture_time - video[0]) - (sound_time - points[0]))
             for picture_time, sound_time in zip(video, points)]
    if any(abs(value) > 140 for value in drift):
        raise AssertionError(("A/V drift in milliseconds", drift))
    print("pcm_markers_ms", [round(value) for value in points])
    print("pcm_relative_errors_ms", audio_errors)
    print("av_relative_drift_ms", drift)


def main():
    """Select the native or an independently supplied projector host."""
    parser = argparse.ArgumentParser()
    parser.add_argument("--player")
    parser.add_argument("--mode", choices=("interpreter", "jit"), default="interpreter")
    parser.add_argument("--capture", type=Path)
    parser.add_argument("--reference", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    if not args.player and not args.reference:
        parser.error("select the native player or a reference command")
    if args.player and args.mode == "jit" and b"jit_backend=available" not in subprocess.check_output(
            [args.player, "--version"]):
        return 77
    with tempfile.TemporaryDirectory() as output:
        run(args.player, "--" + args.mode, args.reference, args.capture, Path(output))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
