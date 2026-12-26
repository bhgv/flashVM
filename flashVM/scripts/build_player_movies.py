#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Generate player tutorial movies in the build tree, never in the checkout.
Создать фильмы учебных примеров в каталоге сборки, не в исходном дереве.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys

# EN/RU: Film generators and their arguments / генераторы фильмов и аргументы.
MOVIES = {
    "animation_audio": [("make_movies.py",)],
    "async_loading": [("make_movies.py",)],
    "frame_capture": [("make_movie.py",)],
    "image_loading": [("make_movies.py",)],
    "loading": [("make_movies.py",)],
    "muted_stream": [("make_movie.py",)],
    "pcm_stream": [("make_movie.py",), ("make_movie.py", "--segments")],
    "playback_control": [("make_movie.py",)],
    "playback_mailbox": [("make_movie.py",)],
    "unload_loading": [("make_movies.py",)],
    "wheel_cursor": [("make_movie.py",)],
}


def build(source, output, ffmpeg):
    """Compile each tutorial from its source and copy local runtime text.
    Собрать каждый пример из исходника и скопировать локальные текстовые ресурсы.
    source: player examples; output: generated directory; ffmpeg: optional encoder.
    source: примеры плеера; output: каталог сборки; ffmpeg: необязательный кодировщик.
    """
    for name, commands in MOVIES.items():
        target = output / name
        target.mkdir(parents=True, exist_ok=True)
        for file in (source / name).rglob("*"):
            if file.is_file() and file.suffix in (".py", ".txt", ".as", ".md"):
                destination = target / file.relative_to(source / name)
                destination.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(file, destination)
        for command in commands:
            subprocess.run([sys.executable, str(target / command[0]), *command[1:]], check=True)
    if ffmpeg:
        subprocess.run([sys.executable, str(output / "pcm_stream/make_adpcm.py"),
                        "--ffmpeg", ffmpeg], check=True)


def main():
    """Require a separate output directory. / Требовать отдельный каталог сборки."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--ffmpeg", help="optional ADPCM encoder")
    args = parser.parse_args()
    source = Path(__file__).resolve().parents[1] / "examples/player"
    output = args.output.resolve()
    if output == source or source in output.parents:
        parser.error("output must be outside the player source tree")
    build(source, output, args.ffmpeg)


if __name__ == "__main__":
    main()
