# Copyright (c) 2026 bhgv
"""Exercise SWF 9 Build, Test and Debug with live workspace source buffers.
Проверить Build, Test и Debug SWF 9 с живыми буферами проекта.
"""

import argparse
import os
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory

from check_paired_run_console import ROOT, build_movie, paired_exchange

ENTRY = """package {
    import flash.display.Sprite;
    import project.price;
    public class Project extends Sprite {
        public function Project() {
            var value:Number = price(2);
            trace(value);
            var pending:flashvm.Task = asinc {
                var sample:int = 17;
                return sample;
            };
        }
    }
}
"""  # Public SWF 9 document class / класс документа SWF 9.
LIBRARY = """package project {
    public function price(value:Number):Number {
        var total:Number = value + 8;
        return total;
    }
}
"""  # Named VFS dependency / именованная зависимость VFS.
PLAN = "invalid 24 1\n"  # SWL rejects the header at line one / SWL отклоняет заголовок на первой строке.
MARKERS = (
    "PASS AS3 Test used the unopened VFS dependency",
    "PASS AS3 Build marked the unsaved dependency's compiler error",
    "PASS AS3 Build compiled the corrected project",
    "PASS AS3 Run used the unsaved dependency",
    "PASS AS3 Debug stepped into the unsaved linked source",
    "PASS AS3 refused rebuild kept the paused guest",
    "PASS AS3 Apply rebuilt at the relocated point with Watch and source tabs",
    "PASS AS3 task kept its mapped source, local value and independent stop",
    "PASS AS3 Build marked the rejected SWL plan",
)


# EN: Run the real desktop package and verify the source files and directory contents.
# RU: Запустить штатную IDE и проверить байты исходников и содержимое рабочего каталога.
def scenario(args, root, assets, mode):
    work = root / mode[2:]
    (work / "project").mkdir(parents=True)
    inputs = {"Project.as3": ENTRY, "project/price.as3": LIBRARY, "Project.swlp": PLAN}
    for path, code in inputs.items():
        (work / path).write_text(code, encoding="utf-8")

    def desktop(connection):
        return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets,
                "--document", "/Project.as3", "--", "--native-spawn", mode,
                assets / "desktop-paired.dis")

    def player(connection):
        return (args.player, *connection, mode, "--window")

    paired_exchange(work, player, desktop,
                    "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                    MARKERS, timeout=60)
    remaining = {str(path.relative_to(work)): path.read_bytes()
                 for path in work.rglob("*") if path.is_file()}
    if remaining != {path: code.encode() for path, code in inputs.items()}:
        raise RuntimeError(f"{mode}: desktop compilation wrote to the workspace")
    print(f"PASS {mode}: local SWF 9 from VFS and exact unsaved snapshots", flush=True)


# EN: Build one observed desktop and exercise both execution modes.
# RU: Собрать один рабочий стол с наблюдателем и проверить оба режима исполнения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="as3-desktop-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.glob("*.dis"):
            copy2(module, assets / module.name)
        copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        observers = tuple(Path(__file__).with_name(f"paired-as3-{part}.as")
                          for part in ("apply", "desktop"))
        build_movie(assets / "desktop-view.swf", args.as2, args.fir, args.swl,
                    observers, fps=10)
        for mode in ("--no-jit", "--jit"):
            scenario(args, root, assets, mode)


if __name__ == "__main__":
    main()
