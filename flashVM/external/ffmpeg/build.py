#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Build a native SDK from the same pinned CMake recipe as FlashVM.
Собрать нативный SDK по тому же закреплённому рецепту CMake, что и FlashVM.
"""
import argparse
from pathlib import Path
import shutil
import subprocess


# EN: Parse local build/prefix/jobs, compile the pinned target and copy the SDK.
# No source download or implicit system SDK selection; propagate command failures.
# RU: Прочитать пути сборки/установки и число задач, собрать SDK и скопировать.
# Без загрузки и автоматического выбора системного SDK; ошибки передаются вызывающему.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prefix", required=True, type=Path)
    parser.add_argument("--work", type=Path,
                        default=Path(__file__).resolve().parents[3] / "build" / "ffmpeg-sdk")
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--cmake", default="cmake")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    vm = Path(__file__).resolve().parents[2]
    work = args.work.resolve()
    prefix = args.prefix.resolve()
    work.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.cmake, str(vm),
                    "-DFVM_DEFS_FILE=" + str(vm / "cmake/profiles/media.defs"),
                    "-DFVM_FFMPEG_ROOT=", "-DFVM_BUILD_TESTS=OFF",
                    "-DFVM_BUILD_EXAMPLES=OFF", "-DFVM_BUILD_DESKTOP_FRONTEND=OFF",
                    "-DFVM_FFMPEG_JOBS=" + str(args.jobs)], cwd=str(work), check=True)
    subprocess.run([args.cmake, "--build", ".", "--target", "fvm_ffmpeg_sdk"],
                   cwd=str(work), check=True)
    sdk = work / "external" / "ffmpeg" / "sdk"
    # Python 3.7 has no copytree(dirs_exist_ok=True). Copy files individually.
    for source in sdk.rglob("*"):
        path = prefix / source.relative_to(sdk)
        if source.is_dir():
            path.mkdir(parents=True, exist_ok=True)
        elif source.is_file():
            path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(str(source), str(path))
    print("Static FFmpeg SDK:", prefix)


if __name__ == "__main__":
    main()
