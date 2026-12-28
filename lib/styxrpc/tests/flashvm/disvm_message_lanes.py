# Copyright (c) 2026 bhgv
"""Run the hosted adaptive exchange through DisVM. / Проверка адаптивного обмена DisVM."""
import argparse
import os
from pathlib import Path
import socket
import subprocess
from tempfile import NamedTemporaryFile, TemporaryDirectory


# EN: Compile a fresh image, then delegate one paired socket and one fresh key file.
# RU: Собрать свежий образ и выдать парный сокет и новый файл ключа.
def main():
    parser = argparse.ArgumentParser()
    for flag in ("runtime", "limbo", "source", "provider"):
        parser.add_argument("--" + flag, type=lambda value: Path(value).resolve(), required=True)
    parser.add_argument("--jit", action="store_true")
    parser.add_argument("--fallback", action="store_true")
    args = parser.parse_args()
    guest = Path(__file__).with_suffix(".b").resolve()
    with TemporaryDirectory(prefix="disvm-adaptive-") as directory, NamedTemporaryFile() as key:
        root = Path(directory)
        image = root / "guest.dis"
        subprocess.run(
            [args.limbo, "-I", args.source / "upstream/module", "-I", args.source / "module",
             "-o", image, guest], check=True, timeout=30,
        )
        key.write(os.urandom(32))
        key.flush()
        env = dict(os.environ, DVM_UNIBUS_LANES_KEY_FD=str(key.fileno()),
                   DVM_UNIBUS_LANES_LOCAL="127.0.0.1", DVM_UNIBUS_LANES_PEER="127.0.0.1",
                   DVM_UNIBUS_LANES_TAGS="65536,65537", DVM_UNIBUS_LANES_MAX="2")
        client, server = socket.socketpair()
        with client, server, subprocess.Popen(
            [args.provider, str(server.fileno()), str(key.fileno()), "fallback" if args.fallback else "normal"],
            pass_fds=(server.fileno(), key.fileno()), stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True,
        ) as peer:
            server.close()
            try:
                result = subprocess.run(
                    [args.runtime, "--styx-mount-fd", str(client.fileno()), "--at", "/rpc",
                     "--", "--native-spawn", "--jit" if args.jit else "--no-jit", image.name],
                    cwd=root, env=env, pass_fds=(client.fileno(), key.fileno()),
                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=30,
                )
                client.close()
                output, _ = peer.communicate(timeout=10)
                if (result.returncode or peer.returncode
                        or "PASS DisVM mounted adaptive UniBus exchange" not in result.stdout
                        or "PASS mounted lanes:" not in output):
                    raise RuntimeError(f"DisVM ({result.returncode}):\n{result.stdout}\nSDK ({peer.returncode}):\n{output}")
                print(result.stdout, end="")
                print(output, end="")
            finally:
                if peer.poll() is None:
                    peer.kill()


if __name__ == "__main__":
    main()
