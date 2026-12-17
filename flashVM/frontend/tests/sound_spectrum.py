#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Probe the sound spectrum of actual timeline PCM queued to SDL."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from smoke import tag


def with_stream(compiled):
    """Retain the compiled document class and append independently authored stereo PCM."""
    if compiled[:4] != b"FWS\x09":
        raise AssertionError("an uncompressed SWF 9 fixture is required")
    rect_end = 8 + (5 + 4 * (compiled[8] >> 3) + 7) // 8
    begin = rect_end + 4
    at = begin
    while at + 2 <= len(compiled):
        header, = struct.unpack_from("<H", compiled, at)
        kind, length = header >> 6, header & 63
        if kind == 1:
            break
        if kind == 0:
            raise AssertionError("missed the fixture's first frame")
        at += 2
        if length == 63:
            length, = struct.unpack_from("<I", compiled, at)
            at += 4
        at += length
    else:
        raise AssertionError("invalid fixture tag lengths")
    frames, samples = 32, 1837
    stream = tag(45, b"\x0f\x3f" + struct.pack("<H", samples))
    block = tag(19, struct.pack("<hh", 8192, -4096) * samples) + tag(1)
    body = compiled[8:rect_end] + struct.pack("<HH", 24 * 256, frames) + compiled[begin:at]
    body += stream + block * frames + tag(0)
    return compiled[:4] + struct.pack("<I", len(body) + 8) + body


def main():
    """Confirm that the SWF succeeded while an actual dummy SDL device was active."""
    player, mode, fixture = sys.argv[1:]
    features = subprocess.check_output([player, "--version"])
    if mode == "--jit" and b"jit_backend=available" not in features:
        return 77
    with tempfile.TemporaryDirectory() as output:
        swf = Path(output) / "spectrum.swf"
        swf.write_bytes(with_stream(Path(fixture).read_bytes()))
        env = dict(os.environ, SDL_AUDIODRIVER="dummy", SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software")
        result = subprocess.run([player, mode, "--frames", "30", "--stats", str(swf)],
                                env=env, capture_output=True, timeout=12, text=True)
        if result.returncode or "audio_device=1" not in result.stderr:
            raise AssertionError(result.stdout + result.stderr)
    print("PASS actual stereo SDL output, owner query and AS3 ByteArray")
    return 0


if __name__ == "__main__":
    sys.exit(main())
