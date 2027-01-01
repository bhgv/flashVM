# Copyright (c) 2026 bhgv
# EN: Two real paired route round trips, including held input and a paused owner.
# RU: Две смены парного ввода туда-обратно, включая удержание и паузу.
import argparse
import os
from pathlib import Path
import select
import socket
import struct
import subprocess
import tempfile
import time


# EN: Wait for the Nth exact trace (not merely the first occurrence).
# RU: Ждать N-й точный trace, а не только первое появление.
def await_count(process, output, marker, count=1):
    deadline = time.monotonic() + 8
    while output.splitlines().count(marker) < count:
        remaining = deadline - time.monotonic()
        if remaining <= 0 or not select.select([process.stdout], [], [], remaining)[0]:
            raise RuntimeError("trace timeout: " + repr(output))
        data = os.read(process.stdout.fileno(), 4096)
        if not data:
            raise RuntimeError("player exited: " + repr(output))
        output += data
    return output


# EN: Build source fixtures and run all three peers over inherited sockets.
# RU: Собрать исходные тесты и запустить три процесса через сокеты.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("player", "runtime", "limbo", "module", "compiler", "provider"):
        parser.add_argument("--" + name, required=True, type=Path)
    parser.add_argument("--jit", action="store_true")
    parser.add_argument("--window", action="store_true")
    parser.add_argument("--refilter", action="store_true")
    args = parser.parse_args()
    mode = "--jit" if args.jit else "--no-jit"
    source = Path(__file__).resolve().parent
    player_path = args.player.resolve()
    # DisVM without an explicit resource grant must not silently use local input.
    for flags in (["--input-route", "disvm"], ["--input-route", "invalid"]):
        check_fd, check_peer = socket.socketpair()
        with check_fd, check_peer:
            result = subprocess.run([player_path, "--fd", str(check_fd.fileno()), *flags],
                                    pass_fds=(check_fd.fileno(),), capture_output=True, timeout=5)
            if result.returncode != 2:
                raise RuntimeError("accepted invalid launch arguments: " + repr(result))
    with tempfile.TemporaryDirectory(prefix="fvm-input-route-") as directory:
        root = Path(directory)
        swf, image = root / "probe.swf", root / "probe.dis"
        subprocess.run([args.compiler.resolve(), "--swf-version", "11", swf,
                        source / "InputRouteMovie.as"], check=True, timeout=15)
        subprocess.run([args.limbo.resolve(), "-I", args.module.resolve(), "-o", image,
                        source / "paired-input-route.b"], check=True, timeout=20)
        payload = swf.read_bytes()
        (root / "probe.frame").write_bytes(struct.pack(">I", len(payload)) + payload)
        player_fd, dis_fd = socket.socketpair()
        input_fd, lib_fd = socket.socketpair()
        processes = []
        try:
            terminal = subprocess.Popen([args.provider.resolve(), str(input_fd.fileno())],
                                        pass_fds=(input_fd.fileno(),), stdout=subprocess.PIPE,
                                        stderr=subprocess.STDOUT)
            processes.append(terminal)
            input_fd.close()
            grant = ["--input", "terminal-input/input", "terminal-input/inputctl", "0"]
            if args.refilter:
                grant.extend(["--disvm-input-kinds", "mouse,keyboard"])
            route = ["--input-route", "flashvm"]
            player = subprocess.Popen([player_path, "--fd", str(player_fd.fileno()), mode,
                                       *(route + grant if args.jit else grant + route),
                                       *(["--window"] if args.window else [])],
                                      env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
                                               FVM_ROUTE_PROBE_DIR=str(root)),
                                      pass_fds=(player_fd.fileno(),), stdout=subprocess.PIPE,
                                      stderr=subprocess.STDOUT)
            processes.append(player)
            player_fd.close()
            dis = subprocess.Popen([args.runtime.resolve(), "--styx-mount-fd", str(dis_fd.fileno()),
                                   "--at", "/flash", "--library-fd", str(lib_fd.fileno()),
                                   "--library-at", "/terminal-input", "--", "--native-spawn", mode, image],
                                   cwd=root, pass_fds=(dis_fd.fileno(), lib_fd.fileno()),
                                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            processes.append(dis)
            dis_fd.close()
            lib_fd.close()
            output = await_count(player, b"", b"ROUTE-READY")
            if args.window:
                (root / "inject-local1").touch()
                output = await_count(player, output, b"ROUTE-keyDown-76")
                output = await_count(player, output, b"ROUTE-middleMouseDown")
                output = await_count(player, output, b"ROUTE-mouseDown")
            (root / "ready").touch()
            output = await_count(player, output, b"ROUTE-keyDown-66")
            if args.window:
                (root / "inject-blocked").touch()
                output = await_count(player, output, b"PROBE SDL blocked input queued")
            (root / "first").touch()
            output = await_count(player, output, b"ROUTE-CANCEL", 2)
            if args.window and not args.refilter:
                (root / "inject-local2").touch()
                output = await_count(player, output, b"ROUTE-keyUp-78")
                output = await_count(player, output, b"ROUTE-middleMouseUp")
                output = await_count(player, output, b"ROUTE-click")
            (root / "localagain").touch()
            output = await_count(player, output, b"ROUTE-keyDown-68")
            (root / "second").touch()
            if not args.refilter:
                output = await_count(player, output, b"ROUTE-CANCEL", 4)
            (root / "done").touch()
            dis_output = dis.communicate(timeout=6)[0]
            output += player.communicate(timeout=6)[0]
            terminal_output = terminal.communicate(timeout=6)[0]
            print((dis_output + output + terminal_output).decode("utf-8"))
            if any(p.returncode for p in processes) or b"PASS input route round trip" not in dis_output or \
                    b"PASS two exclusive DVI1 captures retired" not in terminal_output:
                raise RuntimeError("peer failed")
            expected = ["READY", "CANCEL", "keyDown-65", "keyUp-65", "middleMouseDown",
                        "keyDown-66", "CANCEL", "CANCEL", "keyDown-67", "keyUp-67",
                        "mouseDown", "keyDown-68", "CANCEL"]
            if args.refilter:
                if b"with live keyboard filter" not in dis_output:
                    raise RuntimeError("missing live input filter handover")
                expected = expected[:7] + ["keyDown-67", "keyUp-67", "keyDown-68"]
            if args.window:
                expected[1:1] = ["keyDown-76", "middleMouseDown", "mouseDown"]
            if args.window and not args.refilter:
                expected[10:10] = ["keyDown-78", "keyUp-78", "middleMouseDown", "middleMouseUp",
                                   "mouseDown", "mouseUp", "click"]
            observed = [line[6:] for line in output.decode().splitlines() if line.startswith("ROUTE-")]
            if expected != observed:
                raise RuntimeError("ordered events differ: " + repr(observed))
        finally:
            for sock in (player_fd, dis_fd, input_fd, lib_fd):
                sock.close()
            for process in processes:
                if process.poll() is None:
                    process.kill()
                # EN: Retain peer diagnostics even when readiness fails before communicate.
                # RU: Сохранять диагностику процесса и при отказе до communicate.
                if not process.stdout.closed:
                    try:
                        remainder, _ = process.communicate(timeout=2)
                        if remainder:
                            print("peer %s exit %s: %r" %
                                  (process.args[0], process.returncode, remainder))
                    except subprocess.TimeoutExpired:
                        print("peer %s: diagnostic pipe did not close" % process.args[0])
                process.wait(timeout=2)


if __name__ == "__main__":
    main()
