#!/usr/bin/env python3
"""Play an exported SWF Sound through the desktop producer and inspect its PCM."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import wave

from smoke import rect, tag


def push(*values):
    payload = b"".join(
        b"\x00" + value.encode("ascii") + b"\x00"
        if isinstance(value, str) else b"\x07" + struct.pack("<i", value)
        for value in values
    )
    return b"\x96" + struct.pack("<H", len(payload)) + payload


def method(name, *args):
    return push(*reversed(args), len(args), "speaker") + b"\x1c" + push(name) + b"\x52\x17"


def movie():
    frames = 4410
    samples = struct.pack("<hh", 10000, -3000) * frames
    contents = tag(14, struct.pack("<HBI", 7, 0x3F, frames) + samples)
    contents += tag(56, struct.pack("<HH", 1, 7) + b"bell\x00")
    actions = push("speaker", 0, "Sound") + b"\x40\x1d"
    actions += method("attachSound", "bell") + method("setVolume", 50)
    actions += method("setPan", -100) + method("start", 0, 2) + b"\x00"
    contents += tag(12, actions) + tag(1) * 4 + tag(0)
    body = rect(0, 640, 0, 640) + struct.pack("<HH", 12 * 256, 4) + contents
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


def main(executable):
    with tempfile.TemporaryDirectory(prefix="flashvm-linked-sound-") as directory:
        root = Path(directory)
        path = root / "linked.swf"
        path.write_bytes(movie())
        for mode in ("interpreter", "jit"):
            trace = str(root / mode)
            run = subprocess.run(
                [executable, "--" + mode, "--frames", "4", "--stats", str(path)],
                env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                         SDL_AUDIODRIVER="dummy", FVM_AUDIO_TRACE=trace),
                capture_output=True, text=True, timeout=10,
            )
            if mode == "jit" and "requested JIT backend unavailable" in run.stderr:
                continue
            if run.returncode or "audio_device=1" not in run.stderr or "sound_events=1" not in run.stderr:
                raise AssertionError(run.stderr)
            engine_stats = "native=1 interpreter=0" if mode == "jit" else "native=0 interpreter=1"
            if engine_stats not in run.stderr:
                raise AssertionError(run.stderr)
            with wave.open(trace + ".wav") as source:
                if (source.getnchannels(), source.getsampwidth(), source.getframerate()) != (2, 2, 48000):
                    raise AssertionError(source.getparams())
                samples = source.readframes(source.getnframes())
            audio = [pair for pair in struct.iter_unpack("<hh", samples) if pair != (0, 0)]
            if len(audio) != 9600 or any(pair != (5000, 0) for pair in audio):
                raise AssertionError((mode, len(audio), audio[:5], run.stderr))
        muted = subprocess.run(
            [executable, "--interpreter", "--mute", "--frames", "4", "--stats", str(path)],
            env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                     SDL_AUDIODRIVER="nonexistent"),
            capture_output=True, text=True, timeout=10,
        )
        if muted.returncode or "audio_device=0" not in muted.stderr:
            raise AssertionError(muted.stderr)


if __name__ == "__main__":
    main(sys.argv[1])
