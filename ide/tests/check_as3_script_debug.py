# Copyright (c) 2027 bhgv
"""Drive the ordinary AS3 editor with an installed lesson and an existing file.
Проверить обычный редактор AS3 с установленным уроком и файлом на диске.
"""
import argparse
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

from check_as3_desktop_camera import SOURCE

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
from run import paired_exchange


# EN: Require actual delivery of both copies and of all expected stop transitions.
# RU: Сверить обе копии и каждую ожидаемую остановку в настоящей связке VM.
def scenario(args, root, mode, saved):
    work = root / (mode[2:] + ("-disk" if saved else "-lesson"))
    work.mkdir()
    source = (ROOT / "ide/as3/course/Steps.as3").read_bytes()
    (work / ".flashvm-as3-language").write_text("1" if mode == "--jit" else "0")
    if saved:
        (work / "Steps.as3").write_bytes(source)
        expected = "PASS AS3 Steps prelaunch click and F9 stopped on 16 and 19"
    else:
        (work / "Outline.as3").write_text(SOURCE, encoding="utf-8")
        expected = "PASS AS3 Steps draft followed 12 13 14 15 and stopped on 16"

    def player(connection):
        flags = ("env", "FVM_TEST_SAVED_SCRIPT=1") if saved else ()
        return (*flags, args.player, *connection, mode, "--window")

    def desktop(connection):
        path = "/Steps.as3" if saved else "/Outline.as3"
        return (args.disvm, *connection, "--at", "/rpc", "--assets", args.assets,
                "--document", path, "--", "--native-spawn", mode, args.assets / "desktop-paired.dis")

    paired_exchange(work, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                    (expected,), timeout=150)
    if not saved and (work / "Steps.as3").exists():
        raise RuntimeError("The IDE saved the lesson draft without a Save command")
    for filename in (("Steps.as3",) if saved else ("CourseReader.txt", "CourseEditor.txt")):
        if (work / filename).read_bytes() != source:
            raise RuntimeError(f"{mode} changed the contents of {filename}")
    print(mode, expected, flush=True)


# EN: Link paired-sdl-as3-course-links.c with -DFVM_SDL_WRAP and
# -Wl,--wrap=SDL_RenderPresent into the test player. Use the actual installed assets.
# RU: Собрать тестовый плеер с paired-sdl-as3-course-links.c, -DFVM_SDL_WRAP
# и -Wl,--wrap=SDL_RenderPresent. Использовать установленные ресурсы IDE.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "assets"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    os.environ.pop("FVM_TEST_SAVED_SCRIPT", None)
    with TemporaryDirectory(prefix="paired-script-debug-") as directory:
        for mode in ("--jit", "--no-jit"):
            for saved in (True, False):
                scenario(args, Path(directory), mode, saved)


if __name__ == "__main__":
    main()
