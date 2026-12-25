# Copyright (c) 2026 bhgv
"""Replay a brush save captured before a layout change through the installed IDE.
Проверить в установленной IDE сохранение мазка, захваченного до смены раскладки.
"""

import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# EN: Split a saved outline carrying a preceding ticket and interleave a visual clock event.
# The fixture keeps the stroke's actual pane, document revision and binding.
# RU: Разбить контур с предыдущим билетом и добавить событие визуальных часов между пакетами.
# Поколение окна, ревизия документа и привязка мазка сохраняются.
def interrupt_brush_transfer(source):
    append = "                parts.push(head + SourceExchange.word(start) + count + marker + data.substr(start, "
    replacements = (
        (" + ticket + entry[2] +", ' + SourceExchange.word(Number("0x" + ticket) - 1) + entry[2] +'),
        ("start = start + 950", "start = start + 37"),
        (append + "950));",
         "                if (start == 37) {\n"
         '                    parts.push("fvd1:000000010000000100010026000000000000000000000000");\n'
         "                }\n" + append + "37));"),
    )
    for before, after in replacements:
        if source.count(before) != 1:
            raise RuntimeError(f"Cannot locate the brush transfer field {before!r}")
        source = source.replace(before, after)
    return source


# EN: Use the installed DisVM and FlashVM with a private AS3 replay movie.
# Run the ordinary native input and SVG verification in both VM modes.
# RU: Взять установленные DisVM и FlashVM и собрать отдельный фильм AS3.
# Проверить штатный ввод и запись SVG в обоих режимах VM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=lambda path: Path(path).resolve())
    parser.add_argument("--timeout", type=int, default=90)
    args = parser.parse_args()
    ide = Path(__file__).resolve().parents[1]
    with TemporaryDirectory(prefix="stale-brush-snapshot-") as directory:
        work = Path(directory)
        sources = work / "as3"
        sources.mkdir()
        for path in (ide / "as3").iterdir():
            if path.name == "VectorInk.as3":
                source = interrupt_brush_transfer(path.read_text(encoding="utf-8"))
                (sources / path.name).write_text(source, encoding="utf-8")
            else:
                (sources / path.name).symlink_to(path, target_is_directory=path.is_dir())
        for name in ("as2", "assets"):
            (work / name).symlink_to(ide / name, target_is_directory=True)
        for name in ("build_as3_view.py", "build_tutorials.py"):
            shutil.copyfile(ide / name, work / name)

        installed = work / "out"
        installed.mkdir()
        for name in ("disvm-runtime", "flashvm"):
            (installed / name).symlink_to(args.out / name, target_is_directory=True)
        assets = installed / "desktop-ide-as3"
        shutil.copytree(args.out / assets.name, assets)
        subprocess.run(
            (sys.executable, work / "build_as3_view.py", assets / "desktop-view.swf",
             "--disvm", installed / "disvm-runtime" / "disvm"), check=True,
        )
        print("Saving the bound brush with a preceding ticket and an interleaved event", flush=True)
        subprocess.run(
            (sys.executable, Path(__file__).with_name("check_as3_desktop_camera.py"),
             installed, "--scenario", "object-editor", "--object-canvas",
             "--timeout", str(args.timeout)), check=True,
        )


if __name__ == "__main__":
    main()
