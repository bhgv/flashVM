# Copyright (c) 2026 bhgv
# EN: Gate the worker receipts and verify the SVG of the native brush history replay.
# RU: Управлять ответами потоков и проверять SVG в оконном сценарии истории мазков.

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


# EN: Gate the first and last fits in sources while the middle fit runs independently.
# Save releases the first fit. With redo, release the cancelled fit's gate only
# after Redo starts a new task, then release the new task on the second Save.
# RU: Задержать в sources первый и последний расчёты, пока средний выполняется отдельно.
# Save открывает канал первого мазка. При redo открыть канал отменённого мазка
# после запуска нового расчёта, а канал нового расчёта открыть при втором Save.
def gate_brush_history(sources, redo):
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
    queue = [
        ("package desktop {\n", "package desktop {\n    import flashvm.Channel;\n\n"),
        (launch, launch + "\n            job.replayGate = surface.sourceId == 2 ? null : new Channel(\"local\", 1);"),
        ("surface.protection(), surface.mode);", "surface.protection(), surface.mode, job.replayGate);"),
        (undo, "            if (jobs.length != 3 || jobs[0].task.poll().done ||\n"
               "                !jobs[1].task.poll().done || jobs[2].task.poll().done) {\n"
               '                throw new Error("The middle brush did not finish in parallel");\n'
               "            }\n" + undo),
    ]
    ready = "jobs.length == 2"
    if redo:
        decl = "    public final class BrushFitQueue {"
        history = "        public function history(forward:Boolean, revision:Number, paths:*):* {"
        restore = "                this.launch(job);\n                return surface;"
        queue.extend((
            (decl, decl + "\n        private var cancelledGate:* = null;"),
            (history, history + "\n            var oldGate:* = this.cancelledGate;"),
            (cancel, cancel + "\n            this.cancelledGate = job.replayGate;"),
            (restore, "                this.launch(job);\n"
                      "                job.replayed = true;\n"
                      "                oldGate.send(1, 1);\n"
                      "                this.cancelledGate = null;\n"
                      "                return surface;"),
        ))
        ready = "(jobs.length == 2 || (jobs.length == 1 && first.replayed))"
    else:
        queue.append((cancel, cancel + "\n            job.replayGate.send(1, 1);"))
    replace_once(sources / "BrushFitQueue.as3", queue)
    save = "        public function inkForSave():* {\n            var brush:* = this.brush;"
    release = ("\n            var jobs:* = brush.fits.jobs;\n"
               "            var first:* = jobs[0];\n"
               f"            if (first != null && first.replayGate != null && {ready}) {{\n"
               "                first.replayGate.send(1, 1);\n"
               "                first.replayGate = null;\n"
               "            }")
    replace_once(sources / "WorkspaceVector.as3", ((save, save + release),))


# EN: Build a private movie in work for the history operation using out's installed compiler.
# RU: Собрать в work отдельный фильм для операции history установленным компилятором из out.
def brush_history_movie(out, work, history):
    ide = Path(__file__).resolve().parents[1]
    fixture = work / "brush-history"
    fixture.mkdir()
    for name in ("build_as3_view.py", "build_tutorials.py"):
        shutil.copyfile(ide / name, fixture / name)
    for name in ("as2", "assets"):
        (fixture / name).symlink_to(ide / name, target_is_directory=True)
    sources = fixture / "as3"
    shutil.copytree(ide / "as3", sources)
    gate_brush_history(sources, history == "redo")
    assets = fixture / "installed"
    shutil.copytree(out / "desktop-ide-as3", assets)
    subprocess.run([sys.executable, fixture / "build_as3_view.py", assets / "desktop-view.swf",
                    "--disvm", out / "disvm-runtime" / "disvm"], check=True)
    return assets


# EN: Verify a path or placement row is in the recorded horizontal stroke's page band.
# RU: Проверить, что контур или экземпляр row попадает в полосу записанного мазка по Y.
def stroke_in_band(row, expected_y):
    points = re.findall(r"-?\d+", row.split("|", 7)[7])
    return len(points) >= 4 and len(points) % 2 == 0 and all(abs(int(y) - expected_y) <= 20 for y in points[1::2])


# EN: Verify one restored definition, one placement on Actor's first key and one exact script.
# RU: Проверить одно определение, один экземпляр на первом ключе Actor и точный скрипт.
def check_restored_brush(rows, key_rows, brush, code, mode):
    definitions = [row.split("|") for row in rows if row.startswith("C|") and row.endswith("|" + code)]
    if len(definitions) != 1 or sum(code in row for row in rows) != 1:
        raise RuntimeError(f"{mode} expected exactly one restored MovieClip with the original AS2 script")
    _, slot, _, name, _, _, _ = definitions[0]
    group = rows.index(f"G|{slot}|{name}|1")
    artwork = [row for row in rows if row.startswith("A|0|2382532|0|1|")]
    if len(artwork) != 1 or artwork[0] != rows[group + 1]:
        raise RuntimeError(f"{mode} the restored script does not belong to the single brush outline")
    placements = [row for row in rows if row.startswith("P|") and row.split("|", 3)[2] == slot]
    if len(placements) != 1 or any(row.startswith(f"A|{slot}|") for row in rows):
        raise RuntimeError(f"{mode} the restored brush does not have exactly one placement")
    restored = placements[0]
    if restored not in key_rows or key_rows.index(restored) <= key_rows.index(brush[-1]) or not stroke_in_band(restored, 500):
        raise RuntimeError(f"{mode} the restored brush is out of place in the saved timeline")


# EN: Verify the two earlier strokes and the expected Undo or Redo result in the saved SVG.
# RU: Сверить два ранних мазка и результат отмены или повтора в сохранённом SVG.
def check_brush_history_save(work, filename, mode, history):
    root = ElementTree.parse(work / filename).getroot()
    rows = next(node.text for node in root if node.get("id") == "flashvm-scene-v1").splitlines()
    layer = rows.index("L|Actor|1")
    start = layer + 2
    end = next((i for i in range(start, len(rows)) if rows[i].startswith(("K|", "L|"))), len(rows))
    key_rows = rows[start:end]
    brush = [row for row in rows if row.startswith("P|~|0|2382532|0|1|")]
    if rows[layer + 1] != "K|1" or len(brush) != 2 or any(row not in key_rows for row in brush):
        raise RuntimeError(f"{mode} expected the two earlier brush strokes on Actor's first key")
    for row, expected_y in zip(brush, (380, 300)):
        if not stroke_in_band(row, expected_y):
            raise RuntimeError(f"{mode} the saved SVG misplaced or reordered the surviving strokes")
    code = 'trace("fresh brush");'.encode().hex()
    if history == "redo":
        check_restored_brush(rows, key_rows, brush, code, mode)
    elif any(code in row for row in rows) or any(row.startswith("A|0|2382532|0|1|") for row in rows):
        raise RuntimeError(f"{mode} wrote the cancelled brush or its AS2 script")
    if list(work.glob("*.as2")):
        raise RuntimeError(f"{mode} wrote a separate AS2 file for the brush script")
