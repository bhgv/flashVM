# Copyright (c) 2026 bhgv
"""Replay wheel, map jumps and background drag against both installed engines.
Проверить колесо, прыжки по карте и перетаскивание фона в обоих режимах.
"""
import argparse
import os
from pathlib import Path
import shlex
import signal
import subprocess
import time
from tempfile import TemporaryDirectory

from check_installed_svg_startup import SCENE


# EN: Stop only our Dis process. FlashVM must shift the SVG before Dis can answer.
# RU: Остановить только запущенный нами Dis. FlashVM должен сдвинуть SVG до ответа Dis.
def paused_scroll(process, work):
    deadline = time.monotonic() + 15
    while not (work / "table-ready").exists():
        if process.poll() is not None or time.monotonic() >= deadline:
            return False
        time.sleep(0.01)
    process.send_signal(signal.SIGSTOP)
    try:
        while time.monotonic() < deadline:
            child, status = os.waitpid(process.pid, os.WUNTRACED | os.WNOHANG)
            if child:
                if not os.WIFSTOPPED(status):
                    return False
                (work / "dis-paused").touch()
                break
            time.sleep(0.01)
        while time.monotonic() < deadline:
            if (work / "table-shifted").exists():
                return True
            time.sleep(0.01)
        return False
    finally:
        process.send_signal(signal.SIGCONT)


# EN: Require visible transitions and native adoption, not just receipt of SDL events.
# RU: Проверить видимые переходы и принятие растера помимо доставки событий SDL.
def replay(out, work, mode):
    assets = out / "desktop-ide-as3"
    command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
               mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", "/Scene.svg",
               "--", "--native-spawn", mode, assets / "desktop-paired.dis")
    env = dict(os.environ, LD_PRELOAD=str(work / "camera.so"), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
               FVM_PAIRED_FRAME_TIMING="1", FVM_IDE_CRASH_DIR=str(work / "reports"))
    for marker in ("table-ready", "dis-paused", "table-shifted"):
        (work / marker).unlink(missing_ok=True)
    with subprocess.Popen(command, cwd=work, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          start_new_session=True, text=True) as process:
        shifted = paused_scroll(process, work)
        try:
            report, _ = process.communicate(timeout=20)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            report, _ = process.communicate()
            raise RuntimeError(f"{mode} camera replay timed out\n{report}") from None
    lines = report.splitlines()
    expected = ["AS3 table phase 5", "FVM_PAIRED_CAMERA move 0 -120", "FVM_PAIRED_CAMERA settle 0 -120",
                "FVM_PAIRED_CAMERA settle 0 -40", "FVM_PAIRED_CAMERA settle 0 -80",
                "PASS MovieClip desktop: independent panes and acknowledged shutdown"]
    if (not shifted or process.returncode or not all(item in lines for item in expected) or
            lines.count("FVM_PAIRED_CAMERA settle 0 -80") < 2):
        raise RuntimeError(f"{mode} camera replay failed\n{report}")
    print(f"PASS {mode} AS3 scroll with Dis paused, reversal, tile adoption, minimap jumps, fixed shelves and drag", flush=True)


# EN: Use the installed package and the same SVG as the launcher test.
# RU: Использовать установленный пакет и тот же SVG, что в проверке запуска.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="desktop-camera-") as directory:
        work = Path(directory)
        (work / "Scene.svg").write_text(SCENE, encoding="utf-8")
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        source = Path(__file__).with_name("paired-sdl-as3-camera.c")
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, source, "-o", work / "camera.so", "-ldl"],
                       check=True)
        for mode in ("--no-jit", "--jit"):
            replay(args.out.resolve(), work, mode)


if __name__ == "__main__":
    main()
