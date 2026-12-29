#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Execute actual SWL output (FWS/CWS/ZWS) in FlashVM.
Исполнить настоящий результат SWL в FlashVM, без подмены заголовков.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile


def main():
    """Generate an independent ABC initializer and exercise both engines."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner", type=Path)
    parser.add_argument("swl", type=Path)
    parser.add_argument("--no-zws", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="flashvm-swl-") as directory:
        path = Path(directory)
        abc = path / "initializer.abc"
        abc.write_bytes(bytes((16, 0, 46, 0, 0, 0, 0, 0, 0, 0, 0,
                               1, 0, 0, 0, 0, 0, 0, 1, 0, 0,
                               1, 0, 1, 1, 0, 1, 1, 0x47, 0, 0)))
        files = []
        for version in range(9, 28):
            encodings = [("FWS", ["--uncompressed"]), ("CWS", [])]
            if version >= 13 and not args.no_zws:
                encodings.append(("ZWS", ["--zws"]))
            for magic, options in encodings:
                output = path / ("%s-%d.swf" % (magic, version))
                subprocess.run([str(args.swl.resolve()), "abc", str(output), str(abc),
                                "--swf-version", str(version)] + options, check=True, timeout=30)
                if output.read_bytes()[:4] != magic.encode("ascii") + bytes((version,)):
                    raise ValueError("Unexpected linker header: " + str(output))
                files.append(str(output))
        subprocess.run([str(args.runner.resolve()), "--linked"] + files, check=True, timeout=120)


if __name__ == "__main__":
    main()
