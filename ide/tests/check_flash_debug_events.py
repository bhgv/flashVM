#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""EN: Exercise deferred FlashVM debugger reads over native DisVM mounts.
RU: Проверить отложенные чтения отладчика FlashVM через нативное монтирование DisVM."""
import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
from run import paired_exchange

SOURCE = """package {
    import flash.display.Sprite;
    public class EventMovie extends Sprite {
        public function EventMovie() {
            var marker:int = 37;
            trace(marker);
        }
    }
}
"""


# EN: Compile source fixtures and run both real runtime combinations.
# RU: Собрать исходники примеров и проверить обе комбинации runtime.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--player", type=Path, required=True)
    parser.add_argument("--runtime", type=Path, required=True)
    parser.add_argument("--compiler", type=Path, required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flash-debug-events-") as directory:
        work = Path(directory)
        source = work / "EventMovie.as"
        source.write_text(SOURCE, encoding="utf-8")
        subprocess.run([args.compiler, work / "event-movie.swf", source], check=True, timeout=30)
        subprocess.run([args.runtime / "own-limbo/limbo_dis", "-I", ROOT / "disVM/upstream/module",
                        "-I", ROOT / "disVM/module", "-g", "-o", work / "flash-events.dis",
                        ROOT / "ide/dis/tests/flash_debug_events.b"], check=True, timeout=30)
        for mode, tcp in (("--no-jit", False), ("--jit", True)):
            paired_exchange(work, lambda fd: [args.player, *fd, mode],
                            lambda fd: [args.runtime / "disvm", *fd, "--at", "/screen", "--",
                                        "--native-spawn", mode, "flash-events.dis"],
                            "PASS FlashVM deferred debugger events through native Dis VFS",
                            timeout=25, tcp=tcp)


if __name__ == "__main__":
    main()
