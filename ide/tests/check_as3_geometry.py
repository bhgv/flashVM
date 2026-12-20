# Copyright (c) 2026 bhgv
"""Exercise the AS3 geometry worker via real paired VMs and saved paths.
Проверить поток геометрии AS3 через парные VM и записанные контуры.
"""
import argparse
import os
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory
from xml.etree import ElementTree

from check_paired_run_console import ROOT, paired_exchange

SVG = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600">
  <path id="base" fill="#e18437" stroke="none" d="M 150 150 L 650 150 L 650 450 L 150 450 Z"/>
  <path id="top" fill="#19bd85" stroke="none" d="M 410 230 L 790 230 L 790 520 L 410 520 Z"/>
</svg>"""  # EN/RU: Overlapping fills / перекрывающиеся заливки.


# EN: Compute the signed area of a single closed axis-aligned result from the saved SVG.
# RU: Вычислить ориентированную площадь замкнутого прямолинейного результата из SVG.
def area(path):
    tokens = path.split()
    if tokens[0] != "M" or tokens[-1] != "Z" or any(item != "L" for item in tokens[3:-1:3]):
        raise ValueError(path)
    points = [(int(tokens[i]), int(tokens[i+1])) for i in range(1, len(tokens)-1, 3)]
    return sum(x*v - y*u for (x, y), (u, v) in zip(points, points[1:] + points[:1])) // 2


# EN: Compare independent areas, identity and stacking after each visible shelf action.
# RU: Сверить площади, имя и порядок фигур после каждой команды видимой полки.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="as3-geometry-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        shutil.copyfile(args.disvm.parent / "desktop-view-as3.swf", assets / "desktop-view.swf")
        for mode in ("--no-jit", "--jit"):
            for row, expected in enumerate((410*220, 500*300+380*290-240*220, 500*300-240*220, 240*220, 410*220, 207400)):
                work = root / (mode[2:] + str(row))
                work.mkdir()
                path = work / "Paths.svg"
                source = SVG
                if row >= 4:
                    edge = " ".join(f"L {x} 150" for x in range(151, 651, 2 if row == 4 else 5))
                    source = SVG.replace("L 650 150", edge + " L 650 150")
                path.write_text(source, encoding="utf-8")
                paired_exchange(work,
                    lambda fd: ("env", "LD_PRELOAD=" + str(args.native_events), "FVM_PAIRED_TEST_AS3_NODES=1",
                                "FVM_AS3_GEOMETRY=" + str(row), args.player, *fd, mode, "--window"),
                    lambda fd: (args.disvm, *fd, "--at", "/rpc", "--assets", assets, "--document", "/Paths.svg",
                                "--", "--native-spawn", mode, assets / "desktop-paired.dis"),
                    "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                    ("geometry stage 5", "geometry stage 8"), timeout=25)
                paths = ElementTree.parse(path).getroot().findall("{*}path")
                if len(paths) != (2 if row % 4 == 0 else 1) or paths[0].get("id") != "base" or area(paths[0].get("d")) != expected:
                    raise RuntimeError(path.read_text())
                if row % 4 == 0 and not paths[0].get("d").startswith("M 80 70 "):
                    raise RuntimeError(path.read_text())
                if row == 4 and len(paths[0].get("d")) <= 1920:
                    raise RuntimeError("expected at least three geometry packets")
                guide, apply, preview = (work / "geometry-ms.txt").read_text().split()
                if row == 4 and not 0 < int(preview) < int(apply):
                    raise RuntimeError(f"Missing local preview before commit: {preview}/{apply}")
                print(f"PASS {mode} geometry row {row} saved area {expected}, guide {guide} ms, preview {preview} ms, submit {apply} ms", flush=True)


if __name__ == "__main__":
    main()
