# Copyright (c) 2026 bhgv
# EN: Real DisVM-connected AVM2 terminal, no host device or synthetic VM events.
# RU: Терминал AVM2 через реальный DisVM, без устройства хоста или подмены событий VM.
import argparse
import os
from pathlib import Path
import select
import socket
import struct
import sys
import subprocess
import tempfile
import time


# EN: Drain binary stdout until the exact marker, with a bounded deadline.
# RU: Читать stdout до точного маркера с ограниченным сроком ожидания.
def await_line(process, output, marker):
    deadline = time.monotonic() + 8
    while marker not in output.splitlines():
        remaining = deadline - time.monotonic()
        if remaining <= 0 or not select.select([process.stdout], [], [], remaining)[0]:
            raise RuntimeError("trace timeout: " + repr(output))
        data = os.read(process.stdout.fileno(), 4096)
        if not data:
            raise RuntimeError("player exited: " + repr(output))
        output += data
    return output


# EN: Exact ordered AS3 observations, including absence of orphan callbacks.
# RU: Точный порядок наблюдений AS3, включая отсутствие сиротских callback.
def expected_events(kinds):
    expected = ["DVI1-AS3-READY"]
    keyboard = [
        "DVI1-AS3-CAP|" + ("2" if "touch" in kinds else "0"),
        "DVI1-AS3-KEY|keyDown|16|0|true", "DVI1-AS3-KEY|keyDown|65|65|true",
        "DVI1-AS3-KEY|keyUp|65|65|true", "DVI1-AS3-KEY|keyDown|66|98|false",
        "DVI1-AS3-KEY|keyUp|66|98|false", "DVI1-AS3-TEXT|Жé", "DVI1-AS3-CHANGE|Жé",
        "DVI1-AS3-TEXT|skip",
    ]
    mouse = [
        "DVI1-AS3-MOUSE|middleMouseDown|150|80|false|0",
        "DVI1-AS3-CANCEL", "DVI1-AS3-MOUSE|middleMouseDown|150|80|false|0",
        "DVI1-AS3-MOUSE|middleMouseUp|150|80|false|0",
        "DVI1-AS3-MOUSE|mouseDown|150|80|true|0", "DVI1-AS3-CANCEL",
        "DVI1-AS3-MOUSE|mouseDown|150|80|true|0", "DVI1-AS3-MOUSE|mouseUp|150|80|false|0",
        "DVI1-AS3-MOUSE|click|150|80|false|0", "DVI1-AS3-MOUSE|mouseWheel|150|80|false|-1",
    ]
    touch = [
        "DVI1-AS3-TOUCH|touchBegin|11|true|150|80|4|6|0.5",
        "DVI1-AS3-TOUCH|touchBegin|22|false|150|80|4|6|0.5",
        "DVI1-AS3-TOUCH|touchMove|11|true|150|80|4|6|0.5",
        "DVI1-AS3-TOUCH|touchEnd|22|false|150|80|4|6|0.5",
        "DVI1-AS3-TOUCH|touchEnd|11|true|150|80|4|6|0.5",
        "DVI1-AS3-TOUCH|touchBegin|11|true|150|80|4|6|0.5",
        "DVI1-AS3-CANCEL", "DVI1-AS3-TOUCH|touchBegin|11|true|150|80|4|6|NaN",
        "DVI1-AS3-TOUCH|touchEnd|11|true|150|80|4|6|NaN",
        "DVI1-AS3-TOUCH|touchTap|11|true|150|80|4|6|NaN", "DVI1-AS3-DONE|" + ("Жé" if "keyboard" in kinds else ""),
    ]
    if "keyboard" in kinds:
        expected.extend(keyboard)
    if "mouse" in kinds:
        expected.extend(mouse)
    if "touch" in kinds:
        expected.extend(touch)
        return expected, []
    if "keyboard" in kinds:
        expected.append("DVI1-AS3-KEY|keyDown|67|99|false")
        return expected, ["keyboard"]
    expected.append("DVI1-AS3-MOUSE|mouseWheel|150|80|false|2")
    return expected, ["mouse"]


# EN: Compile sources, run three independent peers and check every exit.
# RU: Собрать исходники, запустить три независимых процесса и проверить завершение.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("player", "runtime", "limbo", "module", "compiler", "provider"):
        parser.add_argument("--" + name, required=True, type=Path)
    parser.add_argument("--jit", action="store_true")
    parser.add_argument("--kinds")
    args = parser.parse_args()
    classes = ("keyboard", "mouse", "touch")
    kinds = args.kinds.split(",") if args.kinds else classes
    expected, marker = expected_events(kinds)
    filters = ["--disvm-input-kinds", args.kinds] if args.kinds else []
    grant = ["--input", "terminal-input/input", "terminal-input/inputctl", "2"]
    options = filters + grant if "keyboard" in marker else grant + filters
    mode = "--jit" if args.jit else "--no-jit"
    source = Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory(prefix="fvm-paired-avm2-") as directory:
        root = Path(directory)
        fonts = root / "fonts"
        subprocess.run([sys.executable, source.parents[1] / "scripts/generate_test_font.py",
                        "--output", fonts], check=True, timeout=20)
        (fonts / "geometry.ttf").rename(fonts / "default.ttf")
        swf = root / "probe.swf"
        image = root / "probe.dis"
        subprocess.run([args.compiler.resolve(), "--swf-version", "11", swf,
                        source / "PairedInputMovie.as"], check=True, timeout=15)
        subprocess.run([args.limbo.resolve(), "-I", args.module.resolve(), "-o", image,
                        source / "paired-avm2-input.b"], check=True, timeout=20)
        payload = swf.read_bytes()
        (root / "probe.frame").write_bytes(struct.pack(">I", len(payload)) + payload)
        player_fd, dis_fd = socket.socketpair()
        input_fd, lib_fd = socket.socketpair()
        gate_read, gate_write = os.pipe()
        processes = []
        try:
            terminal = subprocess.Popen([args.provider.resolve(), str(input_fd.fileno()), str(gate_read), *marker],
                                        pass_fds=(input_fd.fileno(), gate_read),
                                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            processes.append(terminal)
            input_fd.close()
            player = subprocess.Popen([args.player.resolve(), "--fd", str(player_fd.fileno()), mode, *options],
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
            output = await_line(player, b"", b"DVI1-AS3-READY")
            os.write(gate_write, b"\x01")
            output = await_line(player, output, expected[-1].encode())
            (root / "complete").touch()
            dis_output = dis.communicate(timeout=6)[0]
            output += player.communicate(timeout=6)[0]
            terminal_output = terminal.communicate(timeout=6)[0]
            print((dis_output + output + terminal_output).decode("utf-8"))
            if any(p.returncode for p in processes) or b"PASS paired AVM2 namespace" not in dis_output or \
                    b"PASS DVI1 terminal retired" not in terminal_output:
                raise RuntimeError("peer failed")
            stats = dict(line.split("=", 1) for line in dis_output.decode().splitlines() if "=" in line)
            if stats["input.disvm.kinds"] != ",".join(k for k in classes if k in kinds):
                raise RuntimeError("incorrect input filter in the DisVM snapshot")
            native = int(stats["native_entries"])
            interpreted = int(stats["interpreter_entries"])
            if not (native > 0 and interpreted == 0 if args.jit else interpreted > 0 and native == 0):
                raise RuntimeError("unexpected execution counters: " + repr(stats))
            observed = [line for line in output.decode("utf-8").splitlines() if line.startswith("DVI1-AS3-")]
            if observed != expected:
                raise RuntimeError("ordered events differ:\n" + "\n".join(observed))
        finally:
            os.close(gate_read)
            os.close(gate_write)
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
