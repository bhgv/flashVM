#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compare public declarations of local FP13–30 SDKs without running SDK code.
Сравнить открытые объявления локальных SDK FP13–30 без запуска кода SDK.
"""
import argparse
import csv
import hashlib
from io import StringIO
from pathlib import Path
import re
from tempfile import TemporaryDirectory
from types import SimpleNamespace

from check_swf9_definitions import definitions, read_members

# EN: Skip only the compiler-generated RSL Sprite, whose hash changes each build.
# RU: Удалить только порождённый компилятором RSL Sprite с меняющимся хешем.
RSL = re.compile(r"_[0-9a-f]{64}_flash_display_Sprite")
FIRST = 13  # Base SDK / Базовый SDK.
LAST = 20  # G5 endpoint / Граница G5.


def inspect(swc, members):
    """Read the SWF10 library inside the SDK, independently of target SWF.
    Прочитать SWF10 библиотеки SDK независимо от целевой версии SWF.
    """
    names = {name for name in definitions(swc) if not RSL.fullmatch(name)}
    args = SimpleNamespace(playerglobal=swc, members=members)
    with TemporaryDirectory(prefix="flashvm-catalogue-") as directory:
        rows, literals = read_members(Path(directory), args, dict.fromkeys(names), expected_version=10)
    declarations = {(name, "", "definition", "", ""): "" for name in names}
    for key in rows:
        kind, value = literals.get(key, ("", ""))
        if kind == "string":
            value = bytes.fromhex(value).decode("utf-8")
        declarations[key] = kind + ":" + value if kind else ""
    return declarations


def audit(root, members, first=FIRST, last=LAST):
    """Return stable CSV with SDK identities, counts and member changes.
    Вернуть стабильный CSV с идентификаторами SDK, числами и изменениями.
    """
    output = StringIO()
    writer = csv.writer(output, lineterminator="\n")
    writer.writerow(("fp", "change", "owner", "side", "kind", "member", "namespace", "value"))
    previous = None
    for version in range(first, last + 1):
        swc = root / f"{version}.0" / "playerglobal.swc"
        entries = inspect(swc, members)
        classes = sum(row[2] == "definition" for row in entries)
        identity = hashlib.sha256(swc.read_bytes()).hexdigest()
        writer.writerow((version, "sdk", "", "", "", "", "", identity))
        writer.writerow((version, "definitions", "", "", "", "", "", classes))
        writer.writerow((version, "members", "", "", "", "", "", len(entries) - classes))
        if previous is not None:
            for key in sorted(previous.keys() | entries.keys()):
                if previous.get(key) != entries.get(key):
                    if key in previous:
                        writer.writerow((version, "remove", *key, previous[key]))
                    if key in entries:
                        writer.writerow((version, "add", *key, entries[key]))
        previous = entries
    return output.getvalue()


def main():
    """Compare by default. Write a new report only on explicit request.
    По умолчанию сверить, новый отчёт записывать по явному запросу.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, required=True, help="Local SDK root with a subdirectory per Player version")
    parser.add_argument("--members", type=Path, required=True, help="Built flashvm_player9_members")
    parser.add_argument("--series", choices=("13-20", "20-30"), default="13-20",
                        help="Contiguous SDK series to compare (default 13-20)")
    parser.add_argument("--write", type=Path, help="Write candidate CSV instead of checking")
    options = parser.parse_args()
    first, last = map(int, options.series.split("-"))
    report = audit(options.root.resolve(), options.members.resolve(), first, last)
    if options.write:
        options.write.write_bytes(report.encode("utf-8"))
        return
    reference = Path(__file__).resolve().parents[1] / "doc" / f"PLAYERGLOBAL_FP{first}_{last}.csv"
    if report != reference.read_text(encoding="utf-8"):
        raise SystemExit("SDK identity or declarations differ. Use --write FILE and review the diff.")
    print(f"PASS FP{first}–{last} SDK identities, definitions, public members and decoded scalar deltas")


if __name__ == "__main__":
    main()
