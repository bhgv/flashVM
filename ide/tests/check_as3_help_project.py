# Copyright (c) 2026 bhgv
"""Import the complete project via the real AS3 help reader and compare every imported file.
Импортировать проект через справку AS3 и сверить импортированные файлы."""
import argparse
import os
from pathlib import Path
import shlex
import signal
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile
from check_help_editable_ui import verify_project


# EN: Replay actual input with isolated workspace, then compare every imported byte.
# RU: Воспроизвести реальный ввод в отдельной области и сверить каждый импортированный байт.
def verify(out, timeout, modes):
    assets = out / "desktop-ide-as3"
    with ZipFile(assets / "help/catalog.zip") as catalog:
        key = next(row.split("\t")[0] for row in catalog.read("examples/run.tsv").decode().splitlines()
                   if row.split("\t")[1] == "ProgressDemo.as3")
    with TemporaryDirectory(prefix="as3-help-project-") as directory:
        root = Path(directory)
        probe = root / "probe.so"
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        source = Path(__file__).with_name("paired-sdl-as3-help-project.c")
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, source, "-o", probe, "-ldl"], check=True)
        for mode in modes:
            work = root / (mode + "-import")
            work.mkdir()
            (work / "Outline.as3").write_text("trace(1);\n", encoding="ascii")
            (work / ".flashvm-as3-language").write_text("0", encoding="ascii")
            existing = work / f"HelpExample-{key}-1"
            existing.mkdir()
            (existing / "sentinel.txt").write_text("existing project", encoding="ascii")
            command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
                       mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", "/Outline.as3",
                       "--", "--native-spawn", mode, assets / "desktop-paired.dis")
            env = dict(os.environ, LD_PRELOAD=str(probe), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
            env["FVM_HELP_ENTRY"] = str(work / f"HelpExample-{key}-2/ProgressDemo.as3")
            with subprocess.Popen(command, cwd=work, env=env, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, start_new_session=True, text=True) as process:
                try:
                    report, _ = process.communicate(timeout=timeout)
                except subprocess.TimeoutExpired:
                    os.killpg(process.pid, signal.SIGKILL)
                    report, _ = process.communicate()
                    raise RuntimeError(f"{mode}/import: timeout\n{report}") from None
            expected = "PASS AS3 help project import"
            if process.returncode or expected not in report:
                raise RuntimeError(f"{mode}/import: replay failed\n{report}")
            verify_project(assets, work, key)
            print(f"{mode}: {expected}; exact project files preserved", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--timeout", type=int, default=120)
    parser.add_argument("--mode", choices=("jit", "no-jit", "both"), default="no-jit")
    args = parser.parse_args()
    verify(args.out.resolve(), args.timeout,
           ("--no-jit", "--jit") if args.mode == "both" else ("--" + args.mode,))
