# Copyright (c) 2026 bhgv
"""Replay global help in the installed native IDE, interpreter and JIT.
Проверить глобальную справку в установленной IDE, интерпретаторе и JIT."""

import argparse
import os
from pathlib import Path
import shlex
import signal
import subprocess
from tempfile import TemporaryDirectory


# EN: Run the real Dis/AS3 desktop with native SDL events, collecting ordered evidence.
# RU: Запустить настоящий рабочий стол Dis/AS3 с событиями SDL и проверить результат.
def verify(out, timeout, modes):
    with TemporaryDirectory(prefix="global-help-ui-") as directory:
        work = Path(directory)
        probe = work / "global-help.so"
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        source = Path(__file__).with_name("paired-sdl-as3-global-help.c")
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, source, "-o", probe, "-ldl"], check=True)
        (work / "Outline.as3").write_text("trace(1);\n", encoding="ascii")
        assets = out / "desktop-ide-as3"
        for mode in modes:
            (work / ".flashvm-as3-language").write_text("0", encoding="ascii")
            command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
                       mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", "/Outline.as3",
                       "--", "--native-spawn", mode, assets / "desktop-paired.dis")
            env = dict(os.environ, LD_PRELOAD=str(probe), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
            with subprocess.Popen(command, cwd=work, env=env, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, start_new_session=True, text=True) as process:
                try:
                    report, _ = process.communicate(timeout=timeout)
                except subprocess.TimeoutExpired:
                    os.killpg(process.pid, signal.SIGKILL)
                    report, _ = process.communicate()
                    raise RuntimeError(f"{mode}: replay timeout\n{report}") from None
            expected = "PASS AS3 global help: contents, local links, Russian/English and FIR search"
            if process.returncode or expected not in report:
                raise RuntimeError(f"{mode}: native global help replay failed\n{report}")
            print(f"{mode}: {expected}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--timeout", type=int, default=120)
    parser.add_argument("--mode", choices=("jit", "no-jit", "both"), default="both")
    args = parser.parse_args()
    verify(args.out.resolve(), args.timeout, ("--no-jit", "--jit") if args.mode == "both" else ("--" + args.mode,))
