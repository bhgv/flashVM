# Copyright (c) 2026 bhgv
# EN: Run the PCM provider mounted into a real DisVM, interpreter or JIT.
# RU: Запустить PCM-провайдер в маунте настоящего DisVM, интерпретатор или JIT.
from pathlib import Path
import argparse
import socket
import subprocess
import tempfile


# EN: Compile source, delegate connected descriptors, require both exit statuses.
# RU: Собрать исходник, выдать соединённые fd, проверить оба кода завершения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--provider", required=True, type=Path)
    parser.add_argument("--runtime", required=True, type=Path)
    parser.add_argument("--limbo", required=True, type=Path)
    parser.add_argument("--module", required=True, type=Path)
    parser.add_argument("--jit", action="store_true")
    parser.add_argument("--provider-arg", action="append", default=[])
    parser.add_argument("--source", type=Path, default=Path(__file__).with_suffix(".b"))
    parser.add_argument("--marker", default="PASS mounted PCM")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="disvm-pcm-") as directory:
        image = Path(directory) / "mounted.dis"
        subprocess.run([args.limbo.resolve(), "-I", args.module.resolve(),
                        "-o", image, args.source.resolve()], check=True, timeout=15)
        client, server = socket.socketpair()
        with client, server:
            with subprocess.Popen([args.provider.resolve(), str(server.fileno())] + args.provider_arg,
                                  pass_fds=(server.fileno(),)) as provider:
                server.close()
                try:
                    result = subprocess.run([args.runtime.resolve(), "--styx-mount-fd", str(client.fileno()),
                                             "--raw", "--at", "/media", "--",
                                             "--jit" if args.jit else "--no-jit", image],
                                            pass_fds=(client.fileno(),), cwd=directory,
                                            capture_output=True, text=True, timeout=15)
                    client.close()
                    code = provider.wait(timeout=5)
                    if result.returncode or code or args.marker not in result.stdout:
                        raise RuntimeError(result.stdout + result.stderr + " provider status=" + str(code))
                    print(result.stdout, end="")
                finally:
                    if provider.poll() is None:
                        provider.kill()


if __name__ == "__main__":
    main()
