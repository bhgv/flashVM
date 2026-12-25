# Copyright (c) 2026 bhgv
# EN: Gate the worker receipts of the native brush Undo and Save replay.
# RU: Управлять ответами потоков в оконном сценарии отмены и сохранения мазков.

from pathlib import Path
import re
import shutil
import subprocess
import sys
from xml.etree import ElementTree


# EN: Replace one expected source fragment in the private fixture, or fail with its path.
# RU: Заменить один ожидаемый фрагмент тестового исходника либо сообщить путь при ошибке.
def replace_once(path, replacements):
    source = path.read_text(encoding="utf-8")
    for before, after in replacements:
        if source.count(before) != 1:
            raise RuntimeError(f"Cannot locate {before!r} in {path.name}")
        source = source.replace(before, after)
    path.write_text(source, encoding="utf-8")


# EN: Build a private movie using out's installed compiler and work's staging directory.
# Block the first and last fits on local channels while the middle worker runs.
# Undo must observe all three receipts. Save releases the first to publish in order.
# RU: Собрать отдельный фильм компилятором из out в каталоге work.
# Первый и последний потоки ожидают локальные каналы, средний продолжает работу.
# Undo проверяет три ответа. Save пропускает первый для публикации по порядку.
def brush_undo_movie(out, work):
    ide = Path(__file__).resolve().parents[1]
    fixture = work / "brush-undo"
    fixture.mkdir()
    for name in ("build_as3_view.py", "build_tutorials.py"):
        shutil.copyfile(ide / name, fixture / name)
    for name in ("as2", "assets"):
        (fixture / name).symlink_to(ide / name, target_is_directory=True)
    sources = fixture / "as3"
    shutil.copytree(ide / "as3", sources)

    outline = "            var path:String = BrushOutline.outline(samples, diameter, square, released);"
    replace_once(sources / "BrushOutline.as3", (
        ("geometry:*, mode:Number):String {", "geometry:*, mode:Number, replayGate:*):String {"),
        (outline, "            if (replayGate != null) {\n"
                  "                replayGate.recv();\n"
                  "            }\n" + outline),
    ))
    launch = "            job.cut = false;"
    undo = "            job = jobs.pop();"
    cancel = "            job.task.cancel();"
    replace_once(sources / "BrushFitQueue.as3", (
        ("package desktop {\n", "package desktop {\n    import flashvm.Channel;\n\n"),
        (launch, launch + "\n            job.replayGate = surface.sourceId == 2 ? null : new Channel(\"local\", 1);"),
        ("surface.protection(), surface.mode);", "surface.protection(), surface.mode, job.replayGate);"),
        (undo, "            if (jobs.length != 3 || jobs[0].task.poll().done ||\n"
               "                !jobs[1].task.poll().done || jobs[2].task.poll().done) {\n"
               '                throw new Error("The middle brush did not finish in parallel");\n'
               "            }\n" + undo),
        (cancel, cancel + "\n            job.replayGate.send(1, 1);"),
    ))
    save = "        public function inkForSave():* {\n            var brush:* = this.brush;"
    replace_once(sources / "WorkspaceVector.as3", (
        (save, save + "\n            var jobs:* = brush.fits.jobs;\n"
                      "            var first:* = jobs.length == 2 ? jobs[0] : null;\n"
                      "            if (first != null && first.replayGate != null) {\n"
                      "                first.replayGate.send(1, 1);\n"
                      "                first.replayGate = null;\n"
                      "            }"),
    ))
    assets = fixture / "installed"
    shutil.copytree(out / "desktop-ide-as3", assets)
    subprocess.run([sys.executable, fixture / "build_as3_view.py", assets / "desktop-view.swf",
                    "--disvm", out / "disvm-runtime" / "disvm"], check=True)
    return assets


# EN: Verify only the surviving paths are saved on Actor and the cancelled draft leaves no file or script.
# RU: Проверить, что на Actor записаны уцелевшие контуры, а отменённый код отсутствует в SVG и на диске.
def check_brush_undo_save(work, filename, mode):
    root = ElementTree.parse(work / filename).getroot()
    rows = next(node.text for node in root if node.get("id") == "flashvm-scene-v1").splitlines()
    layer = rows.index("L|Actor|1")
    end = next((i for i in range(layer + 1, len(rows)) if rows[i].startswith("L|")), len(rows))
    brush = [row for row in rows if row.startswith("P|~|0|2382532|0|1|")]
    if len(brush) != 2 or any(row not in rows[layer:end] for row in brush):
        raise RuntimeError(f"{mode} expected only the two surviving brush strokes on Actor")
    for row, expected_y in zip(brush, (380, 300)):
        points = re.findall(r"-?\d+", row.split("|", 7)[7])
        if not points or any(abs(int(y) - expected_y) > 20 for y in points[1::2]):
            raise RuntimeError(f"{mode} the saved SVG misplaced or reordered the surviving strokes")
    code = 'trace("fresh brush");'.encode().hex()
    if any(code in row for row in rows) or list(work.glob("*.as2")):
        raise RuntimeError(f"{mode} wrote the cancelled AS2 script")
