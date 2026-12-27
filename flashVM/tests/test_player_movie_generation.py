#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Verify source-only player tutorial generation without an encoder.
RU: Проверить генерацию учебных SWF из исходников без кодировщика.
"""
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

COMPONENT = Path(__file__).resolve().parents[1]  # EN: Component root; RU: корень компонента.
GENERATOR = COMPONENT / "scripts/build_player_movies.py"  # EN: Build entry; RU: вход сборки.
PACKETS = 8  # EN: Authored complete blocks; RU: число целых пакетов.
BYTES_PER_PACKET = 2051  # EN: 4096 mono frames; RU: 4096 моноотсчётов.


def swf_tags(wire):
    """EN: Yield bounded SWF tag code/payload pairs from an uncompressed movie.
    RU: Выдать ограниченные пары код/данные тегов несжатого SWF.
    """
    if wire[:4] != b"FWS\x08" or struct.unpack_from("<I", wire, 4)[0] != len(wire):
        raise ValueError("invalid generated SWF8 header")
    cursor = 8 + (5 + (wire[8] >> 3) * 4 + 7) // 8 + 4
    while cursor < len(wire):
        (head,) = struct.unpack_from("<H", wire, cursor)
        cursor += 2
        size = head & 63
        if size == 63:
            (size,) = struct.unpack_from("<I", wire, cursor)
            cursor += 4
        if cursor + size > len(wire):
            raise ValueError("truncated generated SWF tag")
        yield head >> 6, wire[cursor:cursor + size]
        cursor += size
    if cursor != len(wire):
        raise ValueError("invalid generated SWF tag boundary")


class SourceMovies(unittest.TestCase):
    """EN: Check a normal build and an old cached --ffmpeg argument.
    RU: Проверить обычную сборку и старый кэшированный аргумент --ffmpeg.
    """

    def test_adpcm_without_external_encoder(self):
        """EN: Both invocations must generate identical valid complete packets.
        RU: Оба варианта должны создать одинаковые целые пакеты.
        """
        with tempfile.TemporaryDirectory(prefix="fvm-source-movies-") as directory:
            root = Path(directory)
            first = root / "plain"
            second = root / "legacy"
            subprocess.run([sys.executable, str(GENERATOR), "--output", str(first)], check=True)
            subprocess.run(
                [sys.executable, str(GENERATOR), "--output", str(second),
                 "--ffmpeg", str(root / "no-such-executable")],
                check=True,
            )
            # EN: All generated movies must be byte reproducible; RU: все SWF воспроизводимы.
            a = {p.relative_to(first): hashlib.sha256(p.read_bytes()).digest()
                 for p in first.rglob("*.swf")}
            b = {p.relative_to(second): hashlib.sha256(p.read_bytes()).digest()
                 for p in second.rglob("*.swf")}
            self.assertEqual(a, b)
            self.assertIn(Path("pcm_stream/pcm-stream.swf"), a)
            self.assertIn(Path("pcm_stream/pcm-segments.swf"), a)
            movie = first / "pcm_stream/adpcm-stream.swf"
            records = list(swf_tags(movie.read_bytes()))
            self.assertEqual([payload for code, payload in records if code == 18], [b"\x0a\x1a\x3a\x11"])
            blocks = [payload for code, payload in records if code == 19]
            self.assertEqual(len([code for code, _ in records if code == 1]), PACKETS)
            self.assertEqual(len(blocks), PACKETS)
            self.assertEqual(records[-1], (0, b""))
            for frame, block in enumerate(blocks):
                self.assertEqual(len(block), BYTES_PER_PACKET)
                self.assertEqual(block[0] >> 6, 2)
                self.assertEqual(block[-1] & 15, 0)
                # EN: Validate literal first sample independently of the encoder.
                # RU: Проверить первый исходный отсчёт независимо от кодировщика.
                first_sample = (int.from_bytes(block[:3], "big") >> 6) & 65535
                phase = (frame * 4096) % 50
                expected = 1800 - 7200 * abs(phase - 25) // 50
                self.assertEqual(first_sample, expected & 65535)
                self.assertGreater(len(set(block[3:])), 8)  # EN: Nonconstant codes; RU: разные коды.


if __name__ == "__main__":
    unittest.main()
