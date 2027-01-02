# Copyright (c) 2026 bhgv
"""Verify the paired Watch with a separate DisVM process.
Проверить окно Watch парной IDE с отдельным процессом DisVM.
"""

import argparse
import os
from pathlib import Path
import select
from shutil import copy2, copytree
import subprocess
from tempfile import TemporaryDirectory

from check_paired_desktop import build_movie
from run import stream_pair


# EN: Hold a genuine target behind delegated stream descriptors and run the paired IDE.
# RU: Удержать реальную VM за переданными дескрипторами и запустить парную IDE.
def check(args, work, mode):
    work.mkdir()
    runtime = args.disvm / "disvm"
    assets = args.assets or args.disvm
    for image in assets.glob("*.dis"):
        copy2(image, work / image.name)
    copytree(assets / "fonts", work / "fonts")
    copy2(work.parent / "desktop-view.swf", work / "desktop-view.swf")
    copy2(work.parent / "watch-target.dis", work / "watch-target.dis")
    copy2(work.parent / "watch-target.sbl", work / "watch-target.sbl")
    copy2(Path(__file__).resolve().parents[1] / "dis/tests/watch_target.b", work / "watch_target.b")
    environment = dict(os.environ, STYXRPC_DIAGNOSTICS="1")
    environment.setdefault("SDL_VIDEODRIVER", "dummy")
    commands, command_writer = stream_pair(False)
    responses, reply_writer = stream_pair(False)
    events, event_writer = stream_pair(False)
    with events, event_writer, commands, command_writer, responses, reply_writer:
        target_args = [runtime, "--debug-fds", str(commands.fileno()), str(reply_writer.fileno()),
                       "--debug-events", str(event_writer.fileno()),
                       "--native-spawn", mode, "watch-target.dis"]
        with subprocess.Popen(target_args, cwd=work, stdout=subprocess.PIPE,
                              pass_fds=(commands.fileno(), reply_writer.fileno(), event_writer.fileno())) as target:
            commands.close()
            reply_writer.close()
            event_writer.close()
            try:
                available, _, _ = select.select([target.stdout], [], [], 5)
                if not available or target.stdout.readline() != b"watch ready\n":
                    raise RuntimeError("DisVM Watch fixture did not publish its roots")
                paired(args, work, mode, environment, command_writer.fileno(), responses.fileno(), events.fileno())
            finally:
                if target.poll() is None:
                    target.kill()


# EN: Exchange a real scene and debugger commands while the isolated target waits.
# RU: Обменяться сценой и командами отладки, пока отдельная VM ждёт.
def paired(args, work, mode, environment, commands, replies, events):
    client, server = stream_pair(False)
    report = work / "player.log"
    with client, server, report.open("w", encoding="utf-8") as log:
        with subprocess.Popen([args.player, "--fd", str(server.fileno()), mode, "--window"],
                              cwd=work, env=environment, pass_fds=(server.fileno(),),
                              stdout=log, stderr=subprocess.STDOUT) as player:
            server.close()
            try:
                result = subprocess.run(
                    [args.disvm / "disvm", "--styx-mount-fd", str(client.fileno()), "--at", "/rpc",
                     "--assets", work, "--fd", "8", str(commands), "--fd-wait", "9", str(replies),
                     "--fd-wait", "10", str(events),
                     "--", "--native-spawn", mode, "desktop-paired.dis"],
                    cwd=work, env=environment, pass_fds=(client.fileno(), commands, replies, events),
                    capture_output=True, text=True, timeout=40,
                )
                client.close()
                player.wait(timeout=5)
                if result.returncode or player.returncode or "acknowledged shutdown" not in result.stdout:
                    raise RuntimeError(result.stdout + result.stderr)
            except BaseException as error:
                trace = report.read_text(encoding="utf-8", errors="replace")
                raise RuntimeError(f"Paired Watch failed in {mode}\n{trace}") from error
            finally:
                if player.poll() is None:
                    player.kill()
    marker = "PASS paired Watch displayed named slots, opened source, navigated uses and cleared on resume"
    trace = report.read_text(encoding="utf-8", errors="replace")
    if marker not in trace or "PASS paired Limbo source gutter set and cleared a confirmed point" not in trace:
        raise RuntimeError("paired Watch did not verify the stopped graph and resume")
    if "PASS paired Dis opened source and saved a conditional point before pausing" not in trace:
        raise RuntimeError("the source catalog or conditional point was not confirmed on attach")
    if "PASS paired Dis Tasks and Stack selected the worker caller and formatted its 64-bit local" not in trace:
        raise RuntimeError("paired task, frame or 64-bit Watch formatting was not confirmed")
    if "PASS Dis Watch rebound a saved expression after its local offset moved" not in trace:
        raise RuntimeError("a saved Dis expression or its format was lost after an offset change")
    if "PASS paired Dis Watch refused invalid input and applied a nested scalar at the same stop" not in trace:
        raise RuntimeError("the typed Watch edit did not validate and refresh in place")
    if "PASS paired StyxRPC pane published both sets of counters" not in trace:
        raise RuntimeError("the diagnostic window did not publish both sets of transport counters")
    print(f"{marker} ({mode})", flush=True)


# EN: Build the observer and the Limbo fixture once, then run each dispatch mode.
# RU: Собрать наблюдатель и модуль Limbo один раз, затем прогнать оба режима.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "limbo"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--assets", type=Path, help="Installed AS2 modules and fonts (default: --disvm)")
    args = parser.parse_args()
    here = Path(__file__).resolve().parent
    with TemporaryDirectory(prefix="paired-watch-") as directory:
        work = Path(directory)
        build_movie(work / "desktop-view.swf", args.as2, args.fir, args.swl,
                    (here / "paired-watch.as", here / "paired-watch-residents.as"))
        subprocess.run(
            [args.limbo, "-g", "-I", here.parent.parent / "disVM/upstream/module",
             "-o", work / "watch-target.dis", here.parent / "dis/tests/watch_target.b"],
            check=True, timeout=15,
        )
        for mode in ("--no-jit", "--jit"):
            check(args, work / mode[2:], mode)


if __name__ == "__main__":
    main()
