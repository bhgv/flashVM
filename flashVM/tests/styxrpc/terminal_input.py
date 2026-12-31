# Copyright (c) 2026 bhgv
# EN: Real paired DisVM VFS round trip from source-authored SDL events to AVM1.
# RU: Настоящий парный маршрут VFS DisVM от событий SDL до AVM1.
import argparse
import os
from pathlib import Path
import socket
import struct
import subprocess
import tempfile


# EN: Encode one AVM1 action and its optional payload.
# RU: Кодировать действие AVM1 и необязательные данные.
def action(code, data=b""):
    return bytes([code]) + (struct.pack("<H", len(data)) + data if code >= 128 else b"")


# EN: Push one string or integer on the AVM1 stack.
# RU: Поместить строку или целое число в стек AVM1.
def push(value):
    return action(0x96, b"\x00" + value.encode() + b"\x00" if isinstance(value, str)
                  else b"\x07" + struct.pack("<i", value))


# EN: Define a named root callback that traces a marker; optionally pointer X.
# RU: Определить callback корня с trace-маркером, при необходимости X мыши.
def handler(name, marker, pointer=False):
    body = push(marker) + action(0x26)
    if pointer:
        body += push("_root") + action(0x1c) + push("_xmouse") + action(0x4e) + action(0x26)
    body += b"\x00"
    # DefineFunction's action length covers its header, not its function body.
    return action(0x9b, name.encode() + b"\x00" + struct.pack("<HH", 0, len(body))) + body


# EN: Encode the Key/Mouse.addListener(_root) calls.
# RU: Кодировать вызовы Key/Mouse.addListener(_root).
def listener(name):
    return (push("_root") + action(0x1c) + push(1) + push(name) + action(0x1c) +
            push("addListener") + action(0x52) + action(0x17))


# EN: Source-generate a static AVM1 stage of 160x100 pixels with chosen X origin.
# RU: Из исходника собрать статическую сцену AVM1 160x100 с заданным X начала.
def movie(origin):
    left = origin * 20
    bits = f"{13:05b}" + "".join(f"{n:013b}" for n in (left, left + 3200, 0, 2000))
    bits += "0" * (-len(bits) % 8)
    rect = int(bits, 2).to_bytes(len(bits) // 8, "big")
    code = (handler("onKeyDown", "DVI1-KEY-DOWN") + handler("onKeyUp", "DVI1-KEY-UP") +
            handler("onMouseMove", "DVI1-MOVE", True) + listener("Key") + listener("Mouse") +
            push("DVI1-READY") + action(0x26) + b"\x00")
    tags = struct.pack("<HI", (12 << 6) | 63, len(code)) + code + b"\x40\x00\x00\x00"
    body = rect + struct.pack("<HH", 24 * 256, 1) + tags
    return b"FWS\x06" + struct.pack("<I", len(body) + 8) + body


# EN: Reject reuse of one transport, including an independently numbered dup.
# RU: Отклонить повторное использование одного потока, в том числе dup.
def reject_alias(player):
    primary, peer = socket.socketpair()
    with primary, peer:
        duplicate = os.dup(primary.fileno())
        try:
            result = subprocess.run([player, "--fd", str(primary.fileno()), "--window",
                                     "--input", "terminal-input/input", "terminal-input/inputctl",
                                     "2", "--terminal-input-fd", str(duplicate)],
                                    pass_fds=(primary.fileno(), duplicate), timeout=5,
                                    capture_output=True, text=True)
            if result.returncode != 2 or "distinct terminal input transport" not in result.stderr:
                raise RuntimeError("duplicate transport not rejected: " + result.stderr)
        finally:
            os.close(duplicate)


# EN: Compile controller, delegate two streams, require actual VM callbacks.
# RU: Собрать контроллер, выдать два потока, проверить настоящие callback VM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("player", "runtime", "limbo", "module"):
        parser.add_argument("--" + name, required=True, type=Path)
    parser.add_argument("--jit", action="store_true")
    parser.add_argument("--deny", action="store_true")
    parser.add_argument("--offset", action="store_true")
    args = parser.parse_args()
    mode = "--jit" if args.jit else "--no-jit"
    if args.deny:
        reject_alias(args.player.resolve())
    with tempfile.TemporaryDirectory(prefix="fvm-terminal-input-") as directory:
        root = Path(directory)
        image = root / "probe.dis"
        origin = 10 if args.offset else 0
        swf = movie(origin)
        (root / "probe.frame").write_bytes(struct.pack(">I", len(swf)) + swf)
        subprocess.run([args.limbo.resolve(), "-I", args.module.resolve(), "-o", image,
                        Path(__file__).resolve().with_name("terminal-input.b")], check=True, timeout=20)
        player_fd, dis_fd = socket.socketpair()
        input_fd, lib_fd = socket.socketpair()
        with player_fd, dis_fd, input_fd, lib_fd:
            env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
            if args.deny:
                env["FVM_PROBE_DENIED"] = "1"
            data = "terminal-input/not-granted" if args.deny else "terminal-input/input"
            player = subprocess.Popen([args.player.resolve(), "--fd", str(player_fd.fileno()),
                                       mode, "--window", "--input", data,
                                       "terminal-input/inputctl", "2", "--terminal-input-fd",
                                       str(input_fd.fileno())],
                                      env=env, pass_fds=(player_fd.fileno(), input_fd.fileno()),
                                      stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            player_fd.close()
            input_fd.close()
            try:
                dis = subprocess.Popen([args.runtime.resolve(), "--styx-mount-fd", str(dis_fd.fileno()),
                                        "--at", "/flash", "--library-fd", str(lib_fd.fileno()),
                                        "--library-at", "/terminal-input", "--", "--native-spawn",
                                        mode, image], cwd=root,
                                       pass_fds=(dis_fd.fileno(), lib_fd.fileno()),
                                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
                dis_fd.close()
                lib_fd.close()
                try:
                    output = dis.communicate(timeout=18)[0]
                    player_output = player.communicate(timeout=6)[0]
                    print(output + player_output)
                    if dis.returncode or player.returncode or "PASS terminal namespace" not in output:
                        raise RuntimeError("paired process failed")
                    for marker in ("PROBE SDL injected", "DVI1-READY"):
                        if marker not in player_output:
                            raise RuntimeError("missing " + marker)
                    markers = ("DVI1-MOVE", "DVI1-KEY-DOWN", "DVI1-KEY-UP")
                    if args.deny:
                        if any(marker in player_output for marker in markers):
                            raise RuntimeError("guest input bypassed the denied VFS grant")
                    else:
                        observed = [line for line in player_output.splitlines() if line in markers]
                        if observed != list(markers):
                            raise RuntimeError("missing, duplicate or reordered callbacks: " + str(observed))
                        if f"\n{41 + origin}\n" not in player_output:
                            raise RuntimeError("incorrect authored stage X")
                finally:
                    if dis.poll() is None:
                        dis.kill()
                        dis.wait()
            finally:
                if player.poll() is None:
                    player.kill()
                    player.wait()


if __name__ == "__main__":
    main()
