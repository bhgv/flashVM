#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Exercise the actual VFS file service under DisVM / Проверить службу VFS под DisVM."""
import argparse
from datetime import datetime, timezone
import os
import selectors
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


# EN: Create independent VFS pages from a shuffled directory with ties
# in all metadata columns. UTC leap day, Unicode and spaces are intentional.
# RU: Сформировать эталонные страницы из перемешанных записей с равными
# ключами. Проверить високосную дату UTC, Юникод и пробелы.
def ranked_pages(base):
    folder = base / "ranked"
    answers = base / "expected"
    folder.mkdir()
    answers.mkdir()
    records = []
    for i in range(134):
        index = (i * 13) % 134
        item = folder / ("entry %02d.%s" % (index, ("OBJ", "stl", "smd")[index % 3]))
        if index < 2:
            item = folder / ("folder %d" % index)
            item.mkdir()
        else:
            if index == 2:
                item = folder / "ёжик.OBJ"
            item.write_bytes(b"x" * ((index * 7) % 19))
        stamp = 1709210096 + (index % 16) * 67
        os.utime(item, (stamp, stamp))
        records.append((item.name + ("/" if index < 2 else ""), item.suffix[1:].lower(),
                        item.stat().st_size if index >= 2 else 0, stamp, index < 2))
    for order in range(9):
        selected = sorted(records)
        if order == 8:
            selected = [row for row in selected if row[4] or row[0] == "ёжик.OBJ" or
                        (len(row[0]) == 12 and row[0].startswith("entry 1") and row[1] in ("obj", "smd"))]
        else:
            selected.sort(key=lambda row: row[order // 2], reverse=bool(order % 2))
        selected.sort(key=lambda row: not row[4])
        for offset in (0, 30, 60, 90, 150, -1):
            page = [str(len(selected))]
            for name, kind, size, stamp, directory in (selected if offset < 0 else selected[offset:offset+60]):
                date = datetime.fromtimestamp(stamp, timezone.utc).strftime("%Y-%m-%d %H:%M")
                page.append("\t".join((name, "/" if directory else kind, "-" if directory else str(size), date)))
            (answers / ("%d-%d" % (order, offset))).write_bytes(("\n".join(page) + "\n").encode("utf-8"))


# EN: Arm a local Linux VFS watch, write from outside DisVM and observe a push.
# RU: Подписаться на локальный каталог Linux, записать файл извне и проверить событие.
def notifications(base, options, runtime, root):
    (base / "watched").mkdir()
    module = base / "directory-notify.dis"
    subprocess.run([options.limbo.resolve(), "-I", root / "disVM/upstream/module",
                    "-I", root / "disVM/module", "-o", module,
                    root / "ide/dis/tests/directory-notify.b"], check=True)
    for mode in ("--jit", "--no-jit"):
        with subprocess.Popen([runtime, "--native-spawn", mode, module], cwd=base,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT) as guest:
            try:
                with selectors.DefaultSelector() as ready:
                    ready.register(guest.stdout, selectors.EVENT_READ)
                    if not ready.select(15) or guest.stdout.readline() != b"ready directory watch\n":
                        raise RuntimeError(f"{mode}: Directory watch did not arm")
                (base / "watched" / mode).write_text("external change", encoding="utf-8")
                output, _ = guest.communicate(timeout=15)
                if guest.returncode or b"PASS external directory change notification" not in output:
                    raise RuntimeError(f"{mode}: {output.decode(errors='replace')}")
                print(mode, "PASS external directory change notification", flush=True)
            finally:
                if guest.poll() is None:
                    guest.kill()


# EN: Stage the shipped models and verify read-only access from both DisVM execution modes.
# RU: Подготовить штатные модели и проверить чтение в обоих режимах исполнения DisVM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disvm", type=Path, required=True)
    parser.add_argument("--limbo", type=Path, required=True)
    options = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    runtime = options.disvm.resolve()
    with TemporaryDirectory(prefix="viewer-files-") as tmp:
        base = Path(tmp)
        ranked_pages(base)
        literal = base / "literal"
        literal.mkdir()
        (literal / "ab[cd]*?.obj").touch()
        os.utime(literal / "ab[cd]*?.obj", (1709210096, 1709210096))
        (literal / ("a" * 200)).touch()
        overflow = base / "overflow"
        overflow.mkdir()
        for i in range(257):
            (overflow / f"part{i:03d}.SMD").touch()
            os.utime(overflow / f"part{i:03d}.SMD", (1709210096, 1709210096))
        overflow_rows = (f"part{i:03d}.SMD\tsmd\t0\t2024-02-29 12:34\n" for i in range(256, -1, -1))
        (base / "expected" / "overflow").write_text("257\n" + "".join(overflow_rows), encoding="utf-8")
        (base / "limit.glb").write_bytes(b"\x00\xff\x80" * 262144)
        (base / "over.glb").write_bytes(b"x" * 786433)
        (base / "short.glb").write_bytes(b"\x00\xff")
        for count in (4096, 4097):
            header = b"solid".ljust(80, b"\0") + count.to_bytes(4, "little")
            (base / (str(count) + ".StL")).write_bytes(header + bytes(50 * count))
        (base / "short.stl").write_bytes(header + bytes(49))
        (base / "bad.stl").write_bytes(b"solid\xff")
        (base / "marker.stl").write_bytes(b"!STL!AAAA")
        models = base / "models"
        models.mkdir()
        for filename in ("woman.smd", "brilliant.stl", "boat.obj"):
            folder = models / Path(filename).stem
            folder.mkdir()
            shutil.copyfile(root / "ide/as3/models" / Path(filename).stem / filename, folder / filename)
        (models / "space name.obj").write_text("v 0 0 0\n")
        (models / "bad.txt").write_bytes(b"\xff")
        (models / "large.txt").write_bytes(b"x" * 4194305 + "Я".encode())
        (base / "bad-tail.smd").write_bytes(b"x" * 524288 + b"\xf0\x9f")
        (models / "child/deeper").mkdir(parents=True)
        for relative in ("child/ship.obj", "child/deeper/ship.OBJ", "child/deeper/skip.txt"):
            file = models / relative
            file.write_bytes(b"v 1 2 3")
            os.utime(file, (1709210096, 1709210096))
        for i in range(8):
            (models / ("entry" + str(i))).touch()
        shutil.copyfile(runtime.with_name("idefileops.dis"), base / "idefileops.dis")
        source = base / "viewer-files.b"
        source.write_text((root / "ide/dis/tests/viewer-files.b").read_text().replace(
            "@MODEL_DIR@", models.as_posix()).replace("@BASE@", base.as_posix()))
        module = base / "viewer-files.dis"
        subprocess.run([options.limbo.resolve(), "-I", root / "disVM/upstream/module",
                        "-I", root / "disVM/module", "-I", root / "ide/dis/bridge",
                        "-I", root / "ide/dis/app",
                        "-o", module, source], check=True)
        for mode in ("--no-jit", "--jit"):
            subprocess.run([runtime, mode, module], cwd=base, check=True, timeout=620)
        if sys.platform.startswith("linux") and Path("/proc/self/fd").is_dir():
            notifications(base, options, runtime, root)

if __name__ == "__main__":
    main()
