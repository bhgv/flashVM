#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Play an external MP3 through SDL from a file and a split HTTP response.
RU: Воспроизвести внешний MP3 через SDL из файла и из частичного HTTP-ответа.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import threading
import wave

from async_loading import equal, get, when
from child_loading import push, require, swf
from data_object_loading import make
from movie_loader_class import fail, handler, invoke, store

MP3_FIXTURE = Path(__file__).resolve().parents[2] / "tests" / "swf_mp3_fixture.hpp"


def fixture():
    """EN: Use the repository's synthetic, independently encoded mono MP3.
    RU: Использовать независимо закодированный синтетический монофонический MP3.
    """
    source = MP3_FIXTURE.read_text(encoding="utf-8")
    frame_bytes = re.search(r"encoded0\[\] = \{([^}]+)\}", source).group(1)
    return bytes(int(value) for value in re.findall(r"\d+", frame_bytes))


def movie(autoplay, pending_bytes=0):
    """EN: Verify terminal callbacks or playback with pending_bytes available.
    RU: Проверить завершение или воспроизведение при наличии pending_bytes.
    """
    begin = make("_root.speaker", "Sound")
    begin += store("_root.loaded", push(0)) + store("_root.completed", push(0))
    begin += store("_root.iteration", push(0))
    loaded = when(get("ok") + b"\x12", fail("external MP3 failed"))
    loaded += store("_root.loaded", push(1))
    if not autoplay:
        loaded += invoke("_root.speaker", "start") + b"\x17"
    begin += handler("_root.speaker", "onLoad", ("ok",), loaded)
    begin += handler("_root.speaker", "onSoundComplete", (), store("_root.completed", push(1)))
    boolean = b"\x96\x02\0\x05" + bytes([autoplay])
    begin += invoke("_root.speaker", "loadSound", push("tone.mp3"), boolean) + b"\x17"

    wait = store("_root.iteration", get("_root.iteration") + push(1) + b"\x47")
    if pending_bytes:
        progress = invoke("_root.speaker", "getBytesLoaded") + push(pending_bytes) + b"\x66"
        playing = get("_root.speaker") + push("position") + b"\x4e" + push(0) + b"\x67"
        ready = equal("_root.loaded", 0) + equal("_root.completed", 0) + b"\x10"
        ready += progress + b"\x10" + playing + b"\x10"
        check = when(ready + b"\x12", fail("MP3 must play while HTTP is pending"))
    else:
        check = require("_root.loaded", 1) + require("_root.completed", 1)
    wait += when(equal("_root.iteration", 22), check)
    return swf([begin, wait, b"\x81\x02\0\x01\0\x06"])


def samples(player, mode, source, trace, remote):
    """EN: Capture device-bound PCM for comparison across transport and execution modes.
    RU: Снять PCM перед передачей устройству для сравнения транспорта и режимов исполнения.
    """
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
               SDL_AUDIODRIVER="dummy", FVM_AUDIO_TRACE=str(trace), NO_PROXY="127.0.0.1")
    worker = ["--async-loads"] if remote else []
    result = subprocess.run(
        [player, mode, *worker, "--frames", "48", "--fps", "35", "--loads", "2", "--stats", str(source)],
        env=env, capture_output=True, text=True, timeout=16,
    )
    if mode == "--jit" and "requested JIT backend unavailable" in result.stderr:
        return None
    if result.returncode or "audio_device=1" not in result.stderr:
        raise AssertionError(result.stdout + result.stderr)
    stats = re.search(r"frames=48 native=(\d+) interpreter=(\d+)", result.stderr)
    if not stats or (int(stats[1]) > 0) != (mode == "--jit"):
        raise AssertionError(result.stderr)
    with wave.open(str(trace) + ".wav") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 48000):
            raise AssertionError(wav.getparams())
        frames = [pair for pair in struct.iter_unpack("<hh", wav.readframes(wav.getnframes())) if pair != (0, 0)]
    if len(frames) < 100 or any(left != right for left, right in frames):
        raise AssertionError("expected non-silent mono converted to SDL stereo")
    return frames


def main():
    """EN: Compare local PCM to split HTTP PCM and verify startup before EOF.
    RU: Сравнить PCM из файла и HTTP и проверить запуск до конца передачи.
    """
    player = sys.argv[1]
    audio = fixture()
    prefix = audio * 2
    if b"background_provider=no" in subprocess.check_output([player, "--version"]):
        return 77
    paths = []
    finished = threading.Event()
    pending = False
    ready_resources = {"/loader.swf": movie(True), "/tone.mp3": audio}
    pending_resources = {"/loader.swf": movie(True, len(prefix)), "/tone.mp3": prefix}

    class Handler(BaseHTTPRequestHandler):
        """EN: Host a same-origin SWF and MP3. RU: Разместить SWF и MP3 на одном источнике."""

        def log_message(self, *_):
            """EN: Suppress access logging. RU: Отключить журнал запросов."""

        def do_GET(self):
            """EN: Serve a counted response. RU: Передать ответ с указанной длиной."""
            paths.append(self.path)
            resources = pending_resources if pending else ready_resources
            content = resources.get(self.path)
            if content is None:
                self.send_error(404)
                return
            held = pending and self.path == "/tone.mp3"
            self.send_response(200)
            self.send_header("Content-Length", str(len(content) + (len(audio) if held else 0)))
            self.end_headers()
            if held:
                # EN: Keep the last MPEG packets out of the response until the player exits.
                # RU: Удержать последние пакеты MPEG до завершения работы плеера.
                self.wfile.write(content)
                finished.wait(8)
            elif self.path == "/tone.mp3":
                # EN: Delay part of the MP3 so arrival boundaries differ from MPEG frame boundaries.
                # RU: Задержать часть MP3, чтобы границы порций отличались от границ кадров MPEG.
                split = len(content) * 3 // 4
                self.wfile.write(content[:split])
                finished.wait(0.18)
                self.wfile.write(content[split:])
            else:
                self.wfile.write(content)

    with tempfile.TemporaryDirectory(prefix="flashvm-external-mp3-") as directory:
        root = Path(directory)
        local = root / "loader.swf"
        local.write_bytes(movie(False))
        (root / "tone.mp3").write_bytes(audio)
        with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
            thread = threading.Thread(target=server.serve_forever, daemon=True)
            thread.start()
            baseline = None
            try:
                for mode in ("--interpreter", "--jit"):
                    local_pcm = samples(player, mode, local, root / (mode + "-local"), False)
                    if local_pcm is None:
                        continue
                    url = f"http://127.0.0.1:{server.server_port}/loader.swf"
                    paths.clear()
                    finished.clear()
                    remote_pcm = samples(player, mode, url, root / (mode + "-http"), True)
                    if paths != ["/loader.swf", "/tone.mp3"]:
                        raise AssertionError(paths)
                    if baseline is None:
                        baseline = local_pcm
                    if remote_pcm != local_pcm or baseline != local_pcm:
                        raise AssertionError("external MP3 PCM differs across transports or execution modes")
                    paths.clear()
                    finished.clear()
                    pending = True
                    try:
                        samples(player, mode, url, root / (mode + "-pending"), True)
                    finally:
                        finished.set()
                        pending = False
                    if paths != ["/loader.swf", "/tone.mp3"]:
                        raise AssertionError(paths)
            finally:
                server.shutdown()
                thread.join(timeout=3)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
