# Copyright (c) 2026 bhgv
"""Build both course variants and check the Android asset.
Собрать курс в обоих режимах и проверить ресурс Android.
"""
import argparse
import importlib.util
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
import zlib

ROOT = Path(__file__).resolve().parents[2]


# EN: Compile a fresh stage and require complete, reproducible SWF 9 movies.
# RU: Собрать отдельный каталог и проверить полноту и воспроизводимость SWF 9.
def build_course(runtime, limbo, stage, mode):
    stage.mkdir()
    source = ROOT / "ide/as3/course"
    shutil.copytree(source / "model", stage / "model")
    for path in (*runtime.glob("*.dis"), *source.glob("*.as3")):
        shutil.copyfile(path, stage / path.name)
    subprocess.run((limbo, "-I" + str(runtime / "include/limbo"),
                    "-o", stage / "course.dis", source / "build.b"), check=True, timeout=30)
    subprocess.run((runtime / "disvm", "--native-spawn", mode, "course.dis"),
                   cwd=stage, check=True, timeout=60)
    movies = {}
    for example in sorted(source.glob("*.as3")):
        data = (stage / example.with_suffix(".swf").name).read_bytes()
        if data[:4] != b"CWS\x09" or len(zlib.decompress(data[8:])) + 8 != int.from_bytes(data[4:8], "little"):
            raise RuntimeError(f"{mode} incomplete SWF 9 for {example.name}")
        movies[example.stem] = data
    print(f"PASS {mode} built all AS3 course examples as SWF 9", flush=True)
    return movies


# EN: Check optional asset staging independently of the Android SDK and signing.
# RU: Проверить подготовку дополнительного ресурса отдельно от SDK и подписи.
def check_android_asset(stage):
    module = importlib.util.spec_from_file_location("course_apk", ROOT / "flashVM/frontend/android/build_apk.py")
    packager = importlib.util.module_from_spec(module)
    module.loader.exec_module(packager)
    assets = stage / "android-assets"
    assets.mkdir()
    packager.add_course_movie(None, assets)
    asset = assets / "as3-course.swf"
    if asset.exists():
        raise RuntimeError("The default APK gained a course asset")
    movie = stage / "ProgressDemo.swf"
    packager.add_course_movie(movie, assets)
    if movie.read_bytes() != asset.read_bytes():
        raise RuntimeError("The APK asset differs from the built SWF")
    try:
        packager.add_course_movie(stage / "ProgressDemo.as3", assets)
    except ValueError:
        pass
    else:
        raise RuntimeError("The packager admitted AS3 source as a SWF")
    print("PASS Android course asset copy and validation", flush=True)


# EN: Exercise the same project compiler the IDE uses in both DisVM modes.
# RU: Проверить используемый IDE компилятор проектов в обоих режимах DisVM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runtime", type=Path)
    parser.add_argument("limbo", type=Path)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flashvm-as3-course-") as directory:
        root = Path(directory)
        outputs = [build_course(args.runtime.resolve(), args.limbo.resolve(), root / mode[2:], mode)
                   for mode in ("--no-jit", "--jit")]
        if outputs[0] != outputs[1]:
            raise RuntimeError("DisVM execution mode changed the course artifacts")
        check_android_asset(root / "jit")


if __name__ == "__main__":
    main()
