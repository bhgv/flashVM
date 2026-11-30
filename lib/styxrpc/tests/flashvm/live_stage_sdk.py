# Copyright (c) 2026 bhgv
# EN: Run both roles of the standalone C SDK against a real native DisVM.
# RU: Запустить обе роли самостоятельного SDK C с настоящей нативной DisVM.
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory
import zlib

from run import compile_image, exchange


# EN: Run C SDK reentry against a live DisVM owner in the chosen mode and transport.
# RU: Проверить повторный вход SDK C у владельца DisVM в выбранном режиме и транспорте.
def reenter(args, fixtures, directory, mode):
    compile_image(args, directory, fixtures / "reenter_library.b", "reenter-library.dis")
    guest = compile_image(args, directory, fixtures / "reenter_sdk.b", "sdk.dis").name
    (directory / "sdk-done").write_bytes(b"0")
    exchange(directory, lambda fd: [args.driver, fd],
        lambda fd: [args.runtime, "--styx-mount-fd", fd, "--at", "/peer", "--live-dis-load", "--",
                    "--native-spawn", mode, guest],
        "PASS DisVM observed the C SDK cleanup", ("PASS C SDK reentered the same live scalar exports",),
        tcp=args.tcp)


# EN: Compile the same exports as the AS test, run calls, then check live VFS from C.
# RU: Собрать те же экспорты, что в тесте AS, вызвать их и проверить живую VFS из C.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("source", "runtime", "limbo", "driver"):
        parser.add_argument("--" + key, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--reenter", action="store_true")
    parser.add_argument("--jit", action="store_true")
    parser.add_argument("--tcp", action="store_true")
    args = parser.parse_args()
    mode = "--jit" if args.jit else "--no-jit"
    fixtures = Path(__file__).resolve().parent
    with TemporaryDirectory(prefix="styx-live-sdk-") as scratch:
        directory = Path(scratch)
        if args.reenter:
            reenter(args, fixtures, directory, mode)
            return
        module = compile_image(args, directory, fixtures / "live-stage_library.b", "stage-library.dis").name
        dispatcher = compile_image(args, directory, args.source / "limbo/scalarowner.b", "dispatcher.dis").name
        options = [part for name in ("words", "update", "octets", "fields", "owned") for part in ("--export", module, module, name)]
        exchange(directory,
            lambda fd: [args.runtime, "--styx-library-serve-fd", fd, *options, "--", "--native-spawn", mode, dispatcher],
            lambda fd: [args.driver, fd, "methods"], "PASS independent C SDK and native DisVM", tcp=args.tcp)
        named = compile_image(args, directory, fixtures / "live-stage_library.b", "named-adt-library.dis")
        compiled = named.read_bytes()
        end = len(compiled) - 12
        start = end - int.from_bytes(compiled[-12:-8], "big")
        lengths = compiled[start:start + 8]
        expanded = zlib.decompress(compiled[start + 8:end])
        fields = int.from_bytes(lengths[:4], "big")
        if compiled[-8:] != b"DISMETA1" or not expanded.startswith(b"RN1\n") or expanded[fields:fields + 4] != b"DIM1":
            raise RuntimeError("compiled declaration and field names are absent")
        for name, offset in (("bad-field-names.dis", 4), ("bad-module-info.dis", fields)):
            corrupt = bytearray(expanded)
            corrupt[offset] ^= 1
            packed = lengths + zlib.compress(corrupt)
            (directory / name).write_bytes(compiled[:start] + packed + len(packed).to_bytes(4, "big") + compiled[-8:])
        replacement = directory / "replacement.b"
        original = (fixtures / "live-stage_library.b").read_text(encoding="utf-8")
        replacement.write_text(original.replace('WideMin: con big "-9223372036854775808"',
                                                'WideMin: con big "9223372036854775807"'),
                               encoding="utf-8")
        compile_image(args, directory, replacement, "replacement.dis")
        (directory / "live/.var").mkdir(parents=True)
        (directory / "sdk-done").write_bytes(b"0")
        guest = compile_image(args, directory, fixtures / "live-stage_sdk.b", "sdk.dis").name
        exchange(directory, lambda fd: [args.driver, fd, "variables"],
            lambda fd: [args.runtime, "--styx-mount-fd", fd, "--at", "/peer", "--live-dis-load", "--",
                        "--native-spawn", mode, guest],
            "PASS DisVM observed C SDK writes", ("PASS independent C SDK and native DisVM",), tcp=args.tcp)


if __name__ == "__main__":
    main()
