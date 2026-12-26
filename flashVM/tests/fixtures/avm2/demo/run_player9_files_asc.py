#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Run the existing Player 9 chooser/transfer document against the host oracle.
Проверить существующий документ выбора и передачи Player 9 через тестовый хост."""

import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "swf10"))
from run_asc_trace import build_imports, movie


# EN: Compile both ASC variants and invoke the existing --files host oracle.
# RU: Собрать оба варианта ASC и вызвать существующую проверку хоста --files.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    args = parser.parse_args()
    source = Path(__file__).with_name("Player9FilesMovie.as").resolve()
    with TemporaryDirectory(prefix="flashvm-player9-files-") as temporary:
        folder = Path(temporary)
        jar, imports = build_imports(args.ruffle.resolve(), folder)
        for optimized in (False, True):
            local = folder / source.name
            shutil.copyfile(source, local)
            command = ["java", "-cp", jar, "macromedia.asc.embedding.Main", "-AS3", "-md", "-import", imports]
            if optimized:
                command.append("-optimize")
            subprocess.run(command + [local.name], cwd=folder, check=True, timeout=45)
            swf = local.with_suffix(".swf")
            swf.write_bytes(movie(local.with_suffix(".abc").read_bytes(), "demo.Player9FilesMovie", 9, 800, 600))
            subprocess.run([args.runner.resolve(), "--files", swf], check=True, timeout=45)


if __name__ == "__main__":
    main()
