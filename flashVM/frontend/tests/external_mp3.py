#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Play one external MP3 through SDL from a file and an HTTP worker.
RU: Воспроизвести внешний MP3 через SDL из файла и через фоновый HTTP.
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


def movie(autoplay):
    """EN: Issue loadSound and verify both callbacks on the advancing timeline.
    RU: Вызвать loadSound и проверить оба обработчика при продвижении фильма.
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
    wait += when(equal("_root.iteration", 22),
                 require("_root.loaded", 1) + require("_root.completed", 1))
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
    """EN: Compare local event mode with automatic playback after an HTTP response.
    RU: Сравнить запуск локального звука с автоматическим воспроизведением после ответа HTTP.
    """
    player = sys.argv[1]
    audio = fixture()
    if b"background_provider=no" in subprocess.check_output([player, "--version"]):
        return 77
    paths = []

    class Handler(BaseHTTPRequestHandler):
        """EN: Host a same-origin SWF and MP3. RU: Разместить SWF и MP3 на одном источнике."""

        def log_message(self, *_):
            """EN: Suppress access logging. RU: Отключить журнал запросов."""

        def do_GET(self):
            """EN: Serve a counted response. RU: Передать ответ с указанной длиной."""
            paths.append(self.path)
            content = {"/loader.swf": movie(True), "/tone.mp3": audio}.get(self.path)
            if content is None:
                self.send_error(404)
                return
            self.send_response(200)
            self.send_header("Content-Length", str(len(content)))
            self.end_headers()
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
                    remote_pcm = samples(player, mode, url, root / (mode + "-http"), True)
                    if paths != ["/loader.swf", "/tone.mp3"]:
                        raise AssertionError(paths)
                    if baseline is None:
                        baseline = local_pcm
                    if remote_pcm != local_pcm or baseline != local_pcm:
                        raise AssertionError("external MP3 PCM differs across transports or execution modes")
            finally:
                server.shutdown()
                thread.join(timeout=3)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
