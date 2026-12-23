# Copyright (c) 2026 bhgv
"""Open a saved crash report and copy its complete text in the paired AS3 desktop.
Открыть сохранённый отчёт о сбое и скопировать его в парном столе AS3.
"""
import argparse
import os
from pathlib import Path
import signal
import subprocess
from tempfile import TemporaryDirectory
import time

from check_paired_run_console import paired_exchange
from run import stream_pair


# EN: Stop the owned player after the editor presents, then check Dis shutdown.
# RU: Завершить тестовый плеер после показа редактора и проверить выход Dis.
def check_peer_loss(args, work, assets, mode):
    work.mkdir()
    reports = work / "reports"
    reports.mkdir()
    previous = reports / "disvm.txt"
    previous.write_text("An earlier independent Limbo report\n", encoding="utf-8")
    (work / "Probe.as2").write_text("var value = 2;\n", encoding="utf-8")
    env = dict(os.environ, FVM_IDE_CRASH_DIR=str(reports), FVM_PAIRED_FRAME_TIMING="1")
    transcript = work / "peer.log"
    client, server = stream_pair()
    with client, server, transcript.open("wb") as log:
        player = subprocess.Popen((args.player, "--fd", str(server.fileno()), mode, "--window"),
                                  env=env, cwd=work, pass_fds=(server.fileno(),),
                                  stdout=log, stderr=subprocess.STDOUT)
        try:
            server.close()
            desktop = subprocess.Popen(
                (args.disvm, "--styx-mount-fd", str(client.fileno()), "--at", "/rpc", "--assets", assets,
                 "--document", "/Probe.as2", "--", "--native-spawn", mode, assets / "desktop-paired.dis"),
                env=env, cwd=work, pass_fds=(client.fileno(),), stdout=log, stderr=subprocess.STDOUT)
            try:
                client.close()
                deadline = time.monotonic() + 30
                while transcript.read_text(errors="replace").count("FVM_PAIRED_FRAME ") < 4:
                    if time.monotonic() >= deadline or desktop.poll() is not None or player.poll() is not None:
                        raise RuntimeError(f"{mode}: desktop did not present its editor\n{transcript.read_text()}")
                    time.sleep(0.05)
                player.kill()
                if player.wait(timeout=5) != -signal.SIGKILL or desktop.wait(timeout=15) != 1:
                    raise RuntimeError(f"{mode}: unexpected peer exit\n{transcript.read_text()}")
            finally:
                if desktop.poll() is None:
                    desktop.kill()
                desktop.wait(timeout=5)
        finally:
            if player.poll() is None:
                player.kill()
            player.wait(timeout=5)
    output = transcript.read_text()
    if ("paired Unibus channel transport failed" not in output or "native input cancelled" in output or
            previous.read_text(encoding="utf-8") != "An earlier independent Limbo report\n"):
        raise RuntimeError(f"{mode}: expected the transport failure and undisturbed report storage\n{output}")
    print(f"PASS {mode}: stopped Dis IDE after player loss without replacing the earlier Limbo report", flush=True)


# EN: Open synthetic diagnostic text through the installed hosted report service.
# RU: Открыть синтетическую диагностику через установленную службу отчётов.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "assets", "native-events"):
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
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            work.mkdir()
            reports = work / "reports"
            reports.mkdir(mode=0o700)
            original = reports / "flashvm-worker.txt"
            original.write_text(report, encoding="utf-8")
            old = "Report time (Unix) 1796896846.787045833\nPrevious Limbo compilation report\n"
            previous = reports / "disvm.txt"
            previous.write_text(old, encoding="utf-8")
            # EN/RU: Import a receipt from an older installed player. / Перенести отметку старой версии.
            (reports / "dismissed.txt").write_text(old + "\n", encoding="utf-8")
            (work / "Probe.b").write_text(source, encoding="utf-8")
            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", args.assets, "--document", "/Probe.b",
                        "--", "--native-spawn", mode, args.assets / "desktop-paired.dis")

            def player(connection):
                return ("env", "LD_PRELOAD=" + str(args.native_events), f"FVM_IDE_CRASH_DIR={reports}",
                        args.player, *connection, mode, "--window")

            paired_exchange(work, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            ("PASS AS3 opened the selected crash source line in a separate window",
                             "PASS AS3 copied the full report from its second page"), timeout=30)
            viewed = (reports / "dismissed.txt").read_text(encoding="utf-8")
            if viewed != report + "\n" or original.read_text(encoding="utf-8") != report:
                raise RuntimeError(f"{mode}: dismissed report does not match the retained diagnostic text")
            if (previous.read_text(encoding="utf-8") != old or
                    (reports / "seen-disvm.txt").read_text(encoding="utf-8") != old):
                raise RuntimeError(f"{mode}: reopening the report lost the previous acknowledgment")
            print(f"PASS {mode}: copied and dismissed the new AS3 report without reopening the old one", flush=True)
            check_peer_loss(args, root / (mode[2:] + "-peer-loss"), args.assets, mode)


if __name__ == "__main__":
    main()
