# Copyright (c) 2026 bhgv
"""Probe the two native IDE hosts over delegated sockets. / Проверить нативные отчёты обоих процессов IDE."""

import argparse
import os
from pathlib import Path
import re
import resource
import select
import signal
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


if __name__ == "__main__":
    main()
