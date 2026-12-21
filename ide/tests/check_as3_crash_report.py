# Copyright (c) 2026 bhgv
"""Open a saved crash report and copy its complete text in the paired AS3 desktop.
Открыть сохранённый отчёт о сбое и скопировать его в парном столе AS3.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_paired_run_console import ROOT, paired_exchange


# EN: Open synthetic diagnostic text through the installed hosted report service.
# RU: Открыть синтетическую диагностику через установленную службу отчётов.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    source = "implement Probe;\nProbe: module { init: fn(); };\ninit()\n{\n}\n"
    report = ("Synthetic FlashVM report\n  at /Probe.b:3:1 in Probe.init (pc 24)\n" +
              "Diagnostic text covering several hundred characters per viewport.\n" * 74 +
              "Crash source copy tail\n")
    with TemporaryDirectory(prefix="paired-as3-report-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            work.mkdir()
            reports = work / "reports"
            reports.mkdir(mode=0o700)
            original = reports / "flashvm-worker.txt"
            original.write_text(report, encoding="utf-8")
            (work / "Probe.b").write_text(source, encoding="utf-8")
            build = ("--no-jit",) if mode == "--no-jit" else ()
            subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                            "--disvm", args.disvm, *build), check=True, timeout=30)

            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--document", "/Probe.b",
                        "--", "--native-spawn", mode, assets / "desktop-paired.dis")

            def player(connection):
                return ("env", "LD_PRELOAD=" + str(args.native_events), f"FVM_IDE_CRASH_DIR={reports}",
                        args.player, *connection, mode, "--window")

            paired_exchange(work, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            ("PASS AS3 opened the selected crash source line in a separate window",
                             "PASS AS3 copied the full report from its second page"), timeout=30)
            viewed = (reports / "dismissed.txt").read_text(encoding="utf-8")
            if viewed != report + "\n" or original.read_text(encoding="utf-8") != report:
                raise RuntimeError(f"{mode}: dismissed report does not match the retained diagnostic text")
            print(f"PASS {mode}: opened, paged, copied and dismissed the AS3 crash report", flush=True)


if __name__ == "__main__":
    main()
