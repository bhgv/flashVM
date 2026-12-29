# Copyright (c) 2026 bhgv
# EN: Run the AVM2 live-cell test against the production FlashVM and DisVM hosts.
# RU: Проверить живые ячейки AVM2 на штатных хостах FlashVM и DisVM.
import argparse
from pathlib import Path
from shutil import copyfile
import subprocess
from tempfile import TemporaryDirectory

from run import compile_image, paired_exchange


# EN: Build the Limbo module and load the generated ABC movie via the paired VFS.
# RU: Собрать модуль Limbo и загрузить фильм с ABC через парную VFS.
def main():
    parser = argparse.ArgumentParser()
    for field in ("source", "runtime", "limbo", "player"):
        parser.add_argument("--" + field, type=lambda path: Path(path).resolve(), required=True)
    movie_source = parser.add_mutually_exclusive_group(required=True)
    for field in ("generator", "interface-movie", "text-movie"):
        movie_source.add_argument("--" + field, type=lambda path: Path(path).resolve())
    parser.add_argument("--swf-version", type=int, choices=range(9, 44),
                        help="Player header required from the live-cell generator")
    parser.add_argument("--jit", action="store_true")
    parser.add_argument("--tcp", action="store_true")
    parser.add_argument("--cancel", action="store_true", help="require the paired worker cancellation trace")
    parser.add_argument("--worker-classes", action="store_true",
                        help="require the class alias and owner isolation trace from the static cell fixture")
    parser.add_argument("--typed-cells", action="store_true",
                        help="require the typed Styx cell trace from the static cell fixture")
    parser.add_argument("--worker-arrays", action="store_true",
                        help="require the authored Object and Array graphs, bound workers and owner isolation traces")
    parser.add_argument("--source-asinc", action="store_true",
                        help="require the native AS3 lexical-cell round trip through an asinc task")
    args = parser.parse_args()
    if args.swf_version is not None and not args.generator:
        parser.error("--swf-version requires --generator")
    if args.worker_classes and not args.interface_movie:
        parser.error("--worker-classes requires --interface-movie")
    if args.typed_cells and not args.interface_movie:
        parser.error("--typed-cells requires --interface-movie")
    if args.worker_arrays and not args.interface_movie:
        parser.error("--worker-arrays requires --interface-movie")
    if args.source_asinc and not args.interface_movie:
        parser.error("--source-asinc requires --interface-movie")
    tests = Path(__file__).resolve().parent
    mode = "--jit" if args.jit else "--no-jit"

    with TemporaryDirectory(prefix="styxrpc-avm2-cells-") as scratch:
        directory = Path(scratch)
        movie = directory / "avm2-cells.swf"
        trace = ()
        if args.interface_movie:
            copyfile(args.interface_movie, movie)
            trace = ("PASS AVM2 interface called a native Ref",)
            if args.cancel:
                trace += ("PASS AVM2 table iterator", "PASS AVM2 paired receive cancelled", "PASS AVM2 channel reopened")
            if args.worker_classes:
                trace += ("PASS AVM2 public static slot lease", "PASS AVM2 built-in classes and owner isolation",
                          "PASS AVM2 local class cell in a Styx session")
            if args.typed_cells:
                trace += ("PASS AVM2 typed Styx slot lease", "PASS AVM2 authored Styx cell")
            if args.source_asinc:
                trace += ("PASS AVM2 source asinc Styx cell",)
            if args.worker_arrays:
                trace += ("PASS AVM2 authored Object snapshot", "PASS AVM2 authored Array snapshot",
                          "PASS AVM2 bound method graph",
                          "PASS AVM2 bound instance workers", "PASS AVM2 Class task result",
                          "PASS AVM2 Class graph identity", "PASS AVM2 Class capture aliases",
                          "PASS AVM2 owner-only capture isolation")
        elif args.text_movie:
            copyfile(args.text_movie, movie)
            trace = ("PASS AVM2 text updated a native Ref",)
        else:
            command = [args.generator, "--paired-swf", movie]
            if args.swf_version is not None:
                command.append(str(args.swf_version))
            subprocess.run(command, check=True, timeout=15)
            with movie.open("rb") as stream:
                if stream.read(4) != b"FWS" + bytes([args.swf_version or 9]):
                    raise RuntimeError("live-cell generator returned an unexpected SWF header")
        for module in ("styxvalue", "styxnamed"):
            compile_image(args, directory, args.source / "limbo" / (module + ".b"), module + ".dis")
        image = compile_image(args, directory, tests / "avm2_cells.b", "avm2-cells.dis")
        paired_exchange(
            directory,
            lambda connection: [args.player, *connection, mode],
            lambda connection: [args.runtime, *connection, "--at", "/peer", "--",
                                "--native-spawn", mode, image.name],
            "PASS AVM2 live cells with DisVM",
            trace,
            timeout=60 if args.typed_cells else 15,
            tcp=args.tcp,
        )


if __name__ == "__main__":
    main()
