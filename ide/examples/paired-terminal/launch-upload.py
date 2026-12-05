# Copyright (c) 2026 bhgv
"""Route a RAM-launched terminal to one VFS device. / Направить терминал из RAM в выбранную VFS."""

import argparse
from contextlib import ExitStack
from pathlib import Path
import shutil
import socket
import subprocess
from tempfile import TemporaryDirectory

from launch import check_capture

SCREENS = ("sender", "receiver", "peer")  # Each role runs its own player and export process.


# EN: Return two connected TCP descriptors owned by stack until delegated.
# RU: Вернуть два связанных TCP-дескриптора под владением stack до передачи.
def carriers(stack):
    with socket.socket() as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen()
        caller = stack.enter_context(socket.create_connection(listener.getsockname()))
        owner, _ = listener.accept()
        stack.enter_context(owner)
    for carrier in (caller, owner):
        carrier.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    return caller, owner


# EN: Reap a child still alive during an exceptional unwind.
# RU: Завершить ещё работающий процесс при выходе по ошибке.
def stop(process):
    if process.poll() is None:
        process.kill()
    process.communicate(timeout=5)


# EN: Delegate exactly the borrowed sockets to one child and close the parent's copies.
# RU: Выдать потомку указанные сокеты и закрыть копии родителя.
def start(stack, command, folder, *sockets):
    process = subprocess.Popen(command, cwd=folder, pass_fds=tuple(s.fileno() for s in sockets),
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    stack.callback(stop, process)
    for carrier in sockets:
        carrier.close()
    return process


# EN: Start a player and its gateway for folder. Return the receiver's mount socket and both children.
# RU: Запустить плеер и его устройство для folder. Вернуть сокет маунта и оба процесса.
def publish(args, stack, mode, role, folder):
    mount, export = carriers(stack)
    gateway, player = carriers(stack)
    capture = folder / "frame.ppm"
    window = ["--window"] if args.window and role == args.screen else []
    display = start(stack, [args.flashvm, "--fd", str(player.fileno()), mode, "--capture", capture, *window],
                    folder, player)
    assets = ["--assets", args.assets] if args.assets and role == args.screen else []
    device = start(stack, [args.disvm, "--styx-flashvm-serve-fd", str(export.fileno()),
                           "--player-fd", str(gateway.fileno()), *assets], folder, export, gateway)
    return mount, device, display, capture


# EN: Wait for one child and return its text, checking the expected native exit code.
# RU: Дождаться одного процесса, проверить код завершения и вернуть его вывод.
def completed(process, role, expected=0):
    output, _ = process.communicate(timeout=20)
    if process.returncode != expected:
        raise RuntimeError(f"{role} exit {process.returncode}, expected {expected}\n{output}")
    return output


# EN: Prepare distinct host directories and run through the regular upload, VFS and player entry points.
# RU: Подготовить отдельные каталоги хостов и использовать обычные входы загрузки, VFS и плеера.
def verify(args, work):
    mode = "--jit" if args.jit else "--no-jit"
    homes = {role: work / role for role in SCREENS}
    for home in homes.values():
        home.mkdir()
    sender, receiver = homes["sender"], homes["receiver"]
    example = Path(__file__).resolve().parent
    modules = example.parents[2] / "disVM"
    caller_image = sender / "caller.dis"
    subprocess.run([args.limbo, "-I", modules / "upstream/module", "-I", modules / "module",
                    "-o", caller_image, example / "uploaded-caller.b"], check=True)
    # EN: The persistent listener needs a primary image. These requests use named slots.
    # RU: Постоянному приёмнику нужен основной образ. Здесь запросы идут в именованные слоты.
    shutil.copyfile(caller_image, receiver / "owner.dis")
    shutil.copyfile(args.directory / "terminal.swf", receiver / "terminal.swf")
    with ExitStack() as stack:
        caller, owner = carriers(stack)
        offered = {role: publish(args, stack, mode, role, home) for role, home in homes.items()}
        receiver_mounts, source_mounts = [], []
        receiver_sockets, source_sockets = [owner], [caller]
        device_path = f"/screens/{args.screen}"
        for role, (mount, _, _, _) in offered.items():
            if role == args.screen == "sender":
                (sender / ".vfs").mkdir()
                source_mounts.extend(("--library-fd", str(mount.fileno()), "--library-at", "/offered-screen"))
                source_sockets.append(mount)
                device_path = "/.vfs"
            else:
                receiver_mounts.extend(("--library-fd", str(mount.fileno()), "--library-at", f"/screens/{role}"))
                receiver_sockets.append(mount)
        server = start(stack, [args.disvm, "--styx-serve-fd", str(owner.fileno()), "--persistent",
                               "--receive-as", "job.dis", "--flashvm", device_path,
                               "--execute-as", "unavailable.dis", "owner.dis", "--flashvm", "/screens/missing",
                               *receiver_mounts, "--", "--native-spawn", mode, "owner.dis"],
                       receiver, *receiver_sockets)
        source = start(stack, [args.disvm, "--styx-mount-fd", str(caller.fileno()), "--upload",
                               args.directory / "terminal.dis", "job.dis", *source_mounts,
                               "--", "--native-spawn", mode, "caller.dis"], sender, *source_sockets)
        output = completed(source, "uploader")
        server_output = completed(server, "receiving DisVM")
        if ("PASS two RAM launches on the same FlashVM session" not in output or
                "cannot acquire FlashVM device /screens/missing" not in server_output or
                (receiver / "job.dis").exists()):
            raise RuntimeError(output + server_output)
        for role, (_, device, display, capture) in offered.items():
            completed(device, f"{role} gateway")
            if role == args.screen:
                completed(display, f"{role} player")
                check_capture(capture)
                if args.capture:
                    shutil.copyfile(capture, args.capture)
            else:
                inactive = completed(display, f"{role} idle player", 1)
                if capture.exists() or "could not capture the final movie frame" not in inactive:
                    raise RuntimeError(f"unexpected playback on {role}\n{inactive}")
    print(f"PASS {mode}: two RAM launches on {args.screen}'s FlashVM, other players idle")


# EN: Resolve executable/asset paths before entering the role directories; surface failures to the shell.
# RU: Разрешить пути инструментов и ресурсов до смены каталогов, сообщить об ошибках оболочке.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disvm", type=Path)
    parser.add_argument("flashvm", type=Path)
    parser.add_argument("limbo", type=Path)
    parser.add_argument("--directory", type=Path, required=True, help="terminal.dis and terminal.swf from build.sh")
    parser.add_argument("--screen", choices=SCREENS, default="peer")
    parser.add_argument("--assets", type=Path, help="player's read-only asset package")
    parser.add_argument("--capture", type=Path, help="copy the selected player's final PPM to this path")
    parser.add_argument("--window", action="store_true", help="show the selected player's SDL2 window")
    parser.add_argument("--jit", action="store_true", help="use JIT in both VMs")
    args = parser.parse_args()
    for name in ("disvm", "flashvm", "limbo", "directory", "assets", "capture"):
        path = getattr(args, name)
        if path:
            setattr(args, name, path.resolve())
    try:
        with TemporaryDirectory(prefix="disvm-flashvm-device-") as temporary:
            verify(args, Path(temporary))
    except (OSError, RuntimeError, subprocess.SubprocessError) as error:
        parser.exit(1, f"FlashVM device example: {error}\n")


if __name__ == "__main__":
    main()
