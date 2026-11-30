# Copyright (c) 2026 bhgv
# EN: Run the independent C FIFO peer against hosted DisVM over real Styx.
# RU: Проверить самостоятельный клиент FIFO C с хостовым DisVM поверх Styx.
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory

from run import compile_image, exchange


# EN: Build the Limbo binding and fixture, then verify both connected processes.
# RU: Собрать привязку Limbo и пример, затем проверить оба связанных процесса.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("source", "runtime", "limbo", "driver"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    parser.add_argument("--jit", action="store_true")
    parser.add_argument("--tcp", action="store_true")
    args = parser.parse_args()
    mode = "--jit" if args.jit else "--no-jit"
    source = Path(__file__).resolve().parent
    with TemporaryDirectory(prefix="styx-fifo-sdk-") as scratch:
        directory = Path(scratch)
        for module in ("styxvalue", "styxnamed", "styxmodref", "styxnodes"):
            compile_image(args, directory, args.source / "limbo" / (module + ".b"), module + ".dis")
        guest = compile_image(args, directory, source / "named-buffer_sdk.b", "sdk.dis").name
        (directory / "mounted/fifo-dis.dis/.var").mkdir(parents=True)
        (directory / "sdk-ready").write_bytes(b"0")
        exchange(
            directory,
            lambda fd: [args.driver, fd],
            lambda fd: [args.runtime, "--styx-mount-fd", fd, "--at", "/peer", "--",
                        "--native-spawn", mode, guest],
            "PASS DisVM named FIFO lease transfer", ("PASS C SDK named FIFO lease transfer",),
            tcp=args.tcp,
        )


if __name__ == "__main__":
    main()
