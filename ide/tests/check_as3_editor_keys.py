# Copyright (c) 2026 bhgv
"""Replay editing keys in code and text sessions. / Проверить клавиши в коде и тексте."""

import argparse
import os
from pathlib import Path
import shlex
import signal
import subprocess
from tempfile import TemporaryDirectory


# EN: Run isolated installed sessions with one identical UTF-8 draft in each profile.
# RU: Запустить независимые сеансы поставки с одинаковым черновиком UTF-8 каждого типа.
def verify(out, timeout):
    assets = out / "desktop-ide-as3"
    with TemporaryDirectory(prefix="desktop-editor-keys-") as temporary:
        work = Path(temporary)
        probe = work / "keys.so"
        driver = Path(__file__).with_name("paired-sdl-as3-editor-keys.c")
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, driver, "-o", probe, "-ldl"], check=True)
        for mode in ("--no-jit", "--jit"):
            for suffix in ("as3", "b", "txt"):
                session = work / f"{mode[2:]}-{suffix}"
                session.mkdir()
                filename = f"Editing.{suffix}"
                (session / filename).write_text("    ab🚀cd\n  x\n    12345678", encoding="utf-8")
                env = dict(os.environ, LD_PRELOAD=str(probe), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
                           EDITOR_KEYS_FILE=filename)
                command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
                           mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", f"/{filename}",
                           "--", "--native-spawn", mode, assets / "desktop-paired.dis")
                with subprocess.Popen(command, cwd=session, env=env, stdout=subprocess.PIPE,
                                      stderr=subprocess.STDOUT, start_new_session=True, text=True) as process:
                    try:
                        report, _ = process.communicate(timeout=timeout)
                    except subprocess.TimeoutExpired:
                        os.killpg(process.pid, signal.SIGKILL)
                        report, _ = process.communicate()
                        raise RuntimeError(f"{mode} {filename}: replay timed out\n{report}") from None
                if (process.returncode or "PASS AS3 editor caret, spaces, clipboard and save" not in report
                        or "acknowledged shutdown" not in report):
                    raise RuntimeError(f"{mode} {filename}: editor key replay failed\n{report}")
                print(f"PASS {mode} {filename}: caret, spaces, clipboard and save", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--timeout", type=int, default=45)
    args = parser.parse_args()
    verify(args.out.resolve(), args.timeout)
