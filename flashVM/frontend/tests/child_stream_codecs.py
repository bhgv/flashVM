#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Observe ADPCM and MP3 from child timelines as PCM accepted by the SDL queue.
RU: Проверка PCM блоков ADPCM и MP3 дочерних шкал в очереди SDL.
"""
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import wave
import zlib

from child_loading import global_call, method_call
from child_stream_audio import actions, movie, timeline
from mp3_streams import fixture_data, reference
from smoke import tag
from stream_adpcm import block
from stream_adpcm_inferred import partial
from stream_segments import converted


def adpcm_fixture():
    """EN: Prepare inferred partial and whole ADPCM packets with independently known output.
    RU: Собрать неполный и полный пакеты ADPCM с независимо известным PCM.
    """
    encoded, first = partial(4, 2, 17, 2000)
    full, second = block(3, 2, 1, 5000)
    packets = [tag(18, b"\x0f\x1f\x01\x00") + tag(19, encoded), tag(19, full)]
    return packets, converted([first, second], 44100), 0


def mp3_fixture(root, align=None, latency=529):
    """EN: Use independent packets and PCM, a one-time trim and a counted empty block.
    RU: Использовать независимые пакеты и PCM, однократное смещение и явный пустой блок.
    """
    rate, channels, packets, samples = reference(root, fixture_data()[0])
    result = []
    offsets = {"back": -latency - 37, "within": 37, "forward": packets[1][1] + 23, "empty": -latency - 37}
    for i, (data, count) in enumerate(packets):
        seek = latency if i == 0 else offsets.get(align, 37) if i == 1 else 37
        result.append(tag(19, struct.pack("<Hh", count, seek) + data))
        if not i:
            result.append(tag(19, bytes(4)))
    result[0] = tag(18, b"\x0e\x2e\x01\x00" + struct.pack("<h", latency)) + result[0]
    skipped = (packets[0][1] + (0 if align == "empty" else offsets[align])) if align else 0
    pcm = [pair if channels == 2 else pair * 2 for pair in samples[max(latency, 0):]]
    if latency < 0:
        pcm = [(0, 0)] * -latency + pcm
    pcm = pcm[skipped:]
    return result, converted([pcm], rate), 3


def film(root, frames, loaded, mix_root, seek=None):
    """EN: Place a sprite or load identical authored tags from a compressed child SWF.
    RU: Разместить спрайт либо загрузить те же авторские теги из сжатого дочернего SWF.
    """
    frames = frames + [b"", b"", actions(b"\x07")]
    if loaded:
        if seek is not None:
            child, _ = film(root, frames[:-3], False, False, seek)
        else:
            child = movie(frames)
        (root / "stream.swf").write_bytes(b"CWS" + child[3:8] + zlib.compress(child[8:]))
        code = method_call("_root", "createEmptyMovieClip", "track", 1)
        code += global_call("loadMovie", "stream.swf", "track")
        first = actions(code)
    else:
        first = tag(39, struct.pack("<HH", 9, len(frames)) + timeline(frames))
        first += tag(26, b"\x26" + struct.pack("<HH", 1, 9) + b"\x00track\x00")
        if seek is not None:
            first += actions(method_call("track", "gotoAndPlay", seek))
    root_frames = [first] + [b""] * (len(frames) + 1)
    if mix_root:
        base = tag(19, struct.pack("<hh", 700, 0) * 4096)
        for i in range(4):
            root_frames[i] = base + root_frames[i]
        root_frames[0] = tag(45, b"\x0f\x3f\x00\x10") + root_frames[0]
    return movie(root_frames), len(root_frames)


def run(player, root, frames, expected, tolerance, mode, loaded, mix_root=False, seek=None):
    """EN: Compare all queued sample frames, including silence, to an independent oracle.
    RU: Сравнить все поставленные в очередь сэмплы, включая тишину, с независимым эталоном.
    """
    path = root / "root.swf"
    wire, count = film(root, frames, loaded, mix_root, seek)
    path.write_bytes(wire)
    trace = str(root / f"pcm-{mode}-{loaded}-{mix_root}")
    result = subprocess.run(
        [player, mode, "--frames", str(count), "--loads", "2", "--finite-audio-tails", "--stats", str(path)],
        env=dict(os.environ, SDL_AUDIODRIVER="dummy", SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                 FVM_AUDIO_TRACE=trace),
        capture_output=True, text=True, timeout=15,
    )
    if mode == "--jit" and "requested JIT backend unavailable" in result.stderr:
        return
    if result.returncode or "audio_device=1" not in result.stderr:
        raise AssertionError((mode, loaded, result.stderr))
    with wave.open(trace + ".wav") as audio:
        pcm = audio.readframes(audio.getnframes())
    if mix_root:
        paired = list(struct.iter_unpack("<hh", pcm))
        right = [r for _, r in paired if r]
        expected_right = [r for _, r in struct.iter_unpack("<hh", expected)]
        if right != expected_right or (2700, -2000) not in paired or (700, 0) not in paired:
            raise AssertionError((mode, "late mixed ADPCM", len(right), len(expected_right), result.stderr))
        return
    if len(pcm) != len(expected):
        raise AssertionError((mode, loaded, len(pcm), len(expected), result.stderr))
    error = max(abs(a - b) for (a,), (b,) in zip(struct.iter_unpack("<h", pcm), struct.iter_unpack("<h", expected)))
    if error > tolerance:
        raise AssertionError((mode, loaded, error, tolerance, result.stderr))


def main(player, codec):
    """EN: Check child playback through both AVM1 backends with the codec's full oracle.
    RU: Проверить воспроизведение в обоих режимах AVM1 по полному эталону кодека.
    """
    if codec == "mp3" and (not shutil.which("ffmpeg") or not shutil.which("ffprobe")):
        return 77
    with tempfile.TemporaryDirectory(prefix="flashvm-child-codecs-") as directory:
        root = Path(directory)
        frames, expected, tolerance = mp3_fixture(root) if codec == "mp3" else adpcm_fixture()
        for mode in ("--interpreter", "--jit"):
            for loaded in (False, True):
                run(player, root, frames, expected, tolerance, mode, loaded)
            if codec == "adpcm":
                run(player, root, frames, expected, tolerance, mode, loaded=True, mix_root=True)
        if codec == "mp3":
            frames, expected, tolerance = mp3_fixture(root, latency=-529)
            for mode in ("--interpreter", "--jit"):
                for loaded in (False, True):
                    run(player, root, frames, expected, tolerance, mode, loaded)
            frames, expected, tolerance = mp3_fixture(root, "empty", -1529)
            for mode in ("--interpreter", "--jit"):
                run(player, root, frames, expected, tolerance, mode, loaded=False, seek=2)
            for name in ("back", "within", "forward", "empty"):
                frames, expected, tolerance = mp3_fixture(root, name)
                for mode in ("--interpreter", "--jit"):
                    run(player, root, frames, expected, tolerance, mode, loaded=False, seek=2 if name == "empty" else 3)
                    if name in ("back", "forward"):
                        run(player, root, frames, expected, tolerance, mode, loaded=True, seek=3)
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
