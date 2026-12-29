# Copyright (c) 2026 bhgv
# EN: Check the paired live-cell movie generator before invoking either VM.
# RU: Проверить генератор фильма с общими ячейками до запуска обеих VM.
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


def verify(generator):
    """Run the supplied executable in an isolated output directory. Fail on any changed payload.
    Запустить указанный генератор с отдельным каталогом вывода. Проверить неизменность содержимого.
    """
    with TemporaryDirectory(prefix="styxrpc-cell-generator-") as work:
        movie = Path(work) / "probe.swf"
        command = [generator, "--paired-swf", movie]
        subprocess.run(command, check=True, timeout=5)
        default = movie.read_bytes()
        if default[:4] != b"FWS\x09" or int.from_bytes(default[4:8], "little") != len(default):
            raise RuntimeError("expected a complete uncompressed SWF9 movie")
        for version in range(9, 44):
            movie.unlink()
            subprocess.run([*command, str(version)], check=True, timeout=5)
            if movie.read_bytes() != b"FWS" + bytes([version]) + default[4:]:
                raise RuntimeError(f"unexpected header or changed live-cell payload for SWF{version}")
        movie.write_bytes(b"untouched")
        for invalid in ("", "0", "09", "8", "44", "51", "-1", "9x", " 9", "9 ", "+9", "127", "9" * 50):
            result = subprocess.run([*command, invalid], check=False, timeout=5)
            if result.returncode <= 0 or movie.read_bytes() != b"untouched":
                raise RuntimeError(f"expected rejection before touching the destination for {invalid!r}")


if __name__ == "__main__":
    verify(Path(sys.argv[1]).resolve())
