#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Generate the original synthetic tile and PCM test assets.
Сгенерировать исходную синтетическую плитку и PCM-ресурс теста.
"""
import argparse
import math
from pathlib import Path
import struct
import wave
from PIL import Image


def main():
    """Write a solid 8x8 JPEG and 100ms mono sine wave to output.
    Записать одноцветный JPEG 8x8 и монофоническую синусоиду 100 мс в output.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    Image.new("RGB", (8, 8), (32, 128, 224)).save(args.output / "tile.jpg", quality=85)
    with wave.open(str(args.output / "tone.wav"), "wb") as file:
        file.setparams((1, 2, 11025, 1102, "NONE", "not compressed"))
        file.writeframes(b"".join(struct.pack("<h", int(3000 * math.sin(2 * math.pi * 440 * i / 11025)))
                                  for i in range(1102)))


if __name__ == "__main__":
    main()
