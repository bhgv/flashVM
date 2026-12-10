# Copyright (c) 2026 bhgv
"""Probe the two native IDE hosts over delegated sockets. / Проверить нативные отчёты обоих процессов IDE."""

import argparse
import os
from pathlib import Path
import re
import resource
import select
import signal
from shutil import copy2
import subprocess
import sys
import time
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lib/styxrpc/tests/flashvm"))
from run import stream_pair


# EN: Read the published report or fail within the given seconds.
# RU: Прочитать опубликованный отчёт в пределах заданного времени.
def wait_for(path, seconds=8):
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        if path.is_file():
            return path.read_text()
        time.sleep(0.02)
    raise RuntimeError(f"missing report {path.name}")


# EN: Disable OS core files before launching test-owned processes.
# RU: Отключить core-файлы для тестовых дочерних процессов.
def disable_core():
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))


# EN: Persist names/lines from the actual executable and reject another image.
# RU: Сохранить имена и строки данного бинарника и отвергнуть другой образ.
def check_symbolized(args, state, engine, pid, raw, env):
    image = args.player if engine == "flashvm" else args.disvm / "disvm"
    call = (args.player, "--symbolize-ide-crash", engine, str(pid))
    subprocess.run((*call, image), env=env, check=True, timeout=5)
    path = state / f"native-{engine}-symbolized.txt"
    symbols = path.read_text()
    if symbols.splitlines()[:3] != raw.splitlines()[:3] or not re.search(
            r"^  native #\d+ .+ at ", symbols, flags=re.MULTILINE):
        raise RuntimeError(f"missing named {engine} frame:\n{symbols}")
    copy = state / "other-build"
    copy2(image, copy)
    if subprocess.run((*call, copy), env=env, timeout=5).returncode == 0 or path.read_text() != symbols:
        raise RuntimeError("another executable replaced the symbolized crash")
    if (state / f"native-{engine}.txt").read_text() != raw:
        raise RuntimeError("symbolization changed the original native report")
    print(f"PASS {engine}: saved named native frames for the exact executable")


# EN: Request a live snapshot, then interrupt the same production host fatally.
# RU: Запросить снимок у работающего штатного процесса, затем завершить его аварийным сигналом.
def check_host(args, root, engine):
    state = root / engine
    state.mkdir()
    env = dict(os.environ, FVM_IDE_CRASH_DIR=str(state), FVM_IDE_SNAPSHOT_SESSION=str(state))
    client, server = stream_pair()
    with client, server:
        fd = str(server.fileno())
        if engine == "flashvm":
            command = (args.player, "--fd", fd, "--jit")
            fatal = signal.SIGABRT
        else:
            command = (args.disvm / "disvm", "--styx-mount-fd", fd, "--at", "/rpc", "--",
                       "--native-spawn", "--jit", args.disvm / "desktop-paired.dis")
            fatal = signal.SIGSEGV
        with subprocess.Popen(command, env=env, cwd=root, pass_fds=(server.fileno(),),
                              stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True,
                              preexec_fn=disable_core) as child:
            server.close()
            try:
                wait_for(state / f"snapshot.{child.pid}")
                child.send_signal(signal.SIGUSR2)
                threads = wait_for(state / f"threads-{engine}.txt")
                if len(re.findall(r"^Thread \d+", threads, flags=re.MULTILINE)) < 2 or not re.search(
                        r"^  #0 0x[0-9a-f]+ .+\+0x[0-9a-f]+(?: @[0-9a-f]+)?(?: \[stack candidate\])?$", threads, flags=re.MULTILINE):
                    raise RuntimeError(threads)
                if child.poll() is not None:
                    raise RuntimeError("snapshot stopped the host")
                child.send_signal(fatal)
                _, errors = child.communicate(timeout=10)
                stack = wait_for(state / f"native-{engine}.txt")
                numbers = re.findall(r"^  #\d+ 0x[0-9a-f]+", stack, flags=re.MULTILINE)
                if child.returncode != -fatal or len(numbers) < 2 or f"native crash, signal {fatal.value}" not in stack:
                    raise RuntimeError(f"{engine} exited {child.returncode}:\n{stack}\n{errors}")
                print(f"PASS {engine}: live thread snapshot and a native signal {fatal.value} stack")
                if Path("/usr/bin/addr2line").is_file():
                    check_symbolized(args, state, engine, child.pid, stack, env)
            finally:
                if child.poll() is None:
                    child.kill()


# EN: Snapshot real blocked threads, including one that cannot handle the sample signal.
# RU: Снять реальные заблокированные потоки, включая поток с замаскированным сигналом.
def check_blocked(root, cc):
    state = root / "blocked"
    state.mkdir()
    program = state / "probe"
    source = Path(__file__).with_name("native_report_threads.c")
    native = source.parents[2] / "common/debug/ide_native_report.c"
    subprocess.run((cc, "-O2", "-fno-omit-frame-pointer", "-pthread", source, native,
                    "-ldl", "-o", program), check=True, timeout=30)
    env = dict(os.environ, FVM_IDE_CRASH_DIR=str(state), FVM_IDE_SNAPSHOT_SESSION=str(state))
    with subprocess.Popen((program,), env=env, stdout=subprocess.PIPE, text=True) as child:
        try:
            if not select.select([child.stdout], [], [], 5)[0] or child.stdout.readline().strip() != "ready":
                raise RuntimeError("waiters did not reach their barrier")
            child.send_signal(signal.SIGUSR2)
            report = wait_for(state / "threads-test.txt")
            if "41 of 42 requested threads replied" not in report or "no reply before deadline" not in report:
                raise RuntimeError(report)
            if child.poll() is not None:
                raise RuntimeError("sampling terminated blocked owners")
            print("PASS 40 blocked owners, with one masked thread accounted for after the deadline")
        finally:
            if child.poll() is None:
                child.kill()


# EN: Check the real launcher's signal forwarding without opening a listening socket.
# RU: Проверить переадресацию сигнала штатным запуском без слушающего сокета.
def check_launcher(root):
    state = root / "launcher"
    state.mkdir()
    player = state / "player"
    dis = state / "dis"
    for path in (player, dis):
        path.write_text("""#!/bin/sh
name=${0##*/}
trap 'printf "%s" "$name" > "$FVM_IDE_CRASH_DIR/$name.received"' USR2
trap 'exit 0' TERM
: > "$FVM_IDE_SNAPSHOT_SESSION/snapshot.$$"
if [ "$name" = player ]; then
    printf 'styx listening %s\n' "$2"
fi
: > "$FVM_IDE_CRASH_DIR/$name.ready"
while [ ! -f "$FVM_IDE_CRASH_DIR/stop" ]; do
    sleep 0.02
done
""")
        path.chmod(0o700)
    env = dict(os.environ, XDG_RUNTIME_DIR=str(state), FVM_IDE_CRASH_DIR=str(state),
               FLASHVM_STYX_PLAYER=str(player), DISVM_EXECUTABLE=str(dis))
    launch = Path(__file__).resolve().parents[2] / "disVM/runtime/run-desktop-ide.sh"
    with subprocess.Popen((launch, "--headless"), env=env, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, text=True) as child:
        try:
            wait_for(state / "player.ready")
            wait_for(state / "dis.ready")
            child.send_signal(signal.SIGUSR2)
            for engine in ("player", "dis"):
                if wait_for(state / f"{engine}.received") != engine:
                    raise RuntimeError(f"snapshot request did not reach {engine}")
            (state / "stop").touch()
            output, errors = child.communicate(timeout=5)
            if child.returncode:
                raise RuntimeError(output + errors)
            print("PASS launcher forwards the snapshot and continues supervising both children")
        finally:
            (state / "stop").touch()
            if child.poll() is None:
                child.terminate()


# EN: Run the real launcher with two stubborn children. Exercise an OS crash
# and terminal interrupt without making a listening socket or leaving cores.
# RU: Запустить лаунчер с двумя непослушными потомками. Проверить аварийное
# завершение и Ctrl+C без слушающего сокета и файлов core.
def check_launcher_exit(root, crash):
    state = root / ("launcher-crash" if crash else "launcher-interrupt")
    state.mkdir()
    player = state / "player"
    dis = state / "dis"
    for path in (player, dis):
        path.write_text("""#!/bin/sh
name=${0##*/}
if [ "$1" = --symbolize-ide-crash ]; then
    printf '%s\\n' "$2 $3 $4" > "$FVM_IDE_CRASH_DIR/symbolized"
    exit 0
fi
trap '' INT TERM
if [ "$name" = player ]; then
    printf 'styx listening %s\\n' "$2"
fi
printf '%s\\n' "$$" > "$FVM_IDE_CRASH_DIR/$name.pid.tmp"
mv "$FVM_IDE_CRASH_DIR/$name.pid.tmp" "$FVM_IDE_CRASH_DIR/$name.pid"
if [ "$name" = dis ] && [ "$DESKTOP_LAUNCHER_TEST_CRASH" = 1 ]; then
    kill -SEGV "$$"
fi
while [ ! -f "$FVM_IDE_CRASH_DIR/stop" ]; do
    sleep 0.02
done
""")
        path.chmod(0o700)
    env = dict(os.environ, XDG_RUNTIME_DIR=str(state), FVM_IDE_CRASH_DIR=str(state),
               FLASHVM_STYX_PLAYER=str(player), DISVM_EXECUTABLE=str(dis),
               DESKTOP_LAUNCHER_TEST_CRASH=str(int(crash)))
    launch = Path(__file__).resolve().parents[2] / "disVM/runtime/run-desktop-ide.sh"
    with subprocess.Popen((launch, "--headless"), env=env, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, text=True, preexec_fn=disable_core) as child:
        try:
            pids = [int(wait_for(state / f"{name}.pid")) for name in ("player", "dis")]
            if not crash:
                child.send_signal(signal.SIGINT)
            output, errors = child.communicate(timeout=6)
            if child.returncode != (139 if crash else 130) or any(Path(f"/proc/{pid}").exists() for pid in pids):
                raise RuntimeError(f"launcher exit {child.returncode}, expected both VM children reaped:\n{output}{errors}")
            report = state / "exit.txt"
            if crash and ("DisVM: terminated by signal 11" not in report.read_text() or
                          (state / "symbolized").read_text().strip() != f"disvm {pids[1]} {dis}"):
                raise RuntimeError("launcher lost the initiating crash or did not symbolize it")
            if not crash and report.exists():
                raise RuntimeError("interrupt produced a crash report")
            print(f"PASS launcher stopped both VMs after {'DisVM SIGSEGV' if crash else 'Ctrl+C'}")
        finally:
            (state / "stop").touch()
            if child.poll() is None:
                child.terminate()


# EN: Run against the binaries from the supplied two build directories.
# RU: Проверить бинарники из двух переданных каталогов сборки.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--cc", default=os.environ.get("CC", "cc"))
    args = parser.parse_args()
    with TemporaryDirectory(prefix="ide-native-report-") as directory:
        for engine in ("flashvm", "disvm"):
            check_host(args, Path(directory), engine)
        check_blocked(Path(directory), args.cc)
        check_launcher(Path(directory))
        for crash in (True, False):
            check_launcher_exit(Path(directory), crash)


if __name__ == "__main__":
    main()
