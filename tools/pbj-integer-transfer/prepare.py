#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Reproduce the exact source-only integer PBJ candidate from text transfers.
Восстановить кандидат целочисленного PBJ из текстовых исходников.
"""
import json
from pathlib import Path
import shutil
import sys


def checked_path(value):
    """Return a relative repository path, rejecting escape and absolute paths.
    Вернуть относительный путь репозитория, отклоняя выход из него.
    """
    path = Path(value)
    if path.is_absolute() or ".." in path.parts or not path.parts:
        raise ValueError("Invalid transfer path: " + value)
    return path


def main():
    """Copy declared source files and exact checked documentation edits.
    Скопировать объявленные исходники и точные проверенные правки документации.
    """
    transfer = Path(sys.argv[1])
    manifest = json.loads((transfer / "manifest.json").read_text(encoding="utf-8"))
    for name in manifest["files"]:
        path = checked_path(name)
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(transfer / "files" / path, path)
    for edit in manifest["edits"]:
        path = checked_path(edit["path"])
        original = path.read_text(encoding="utf-8")
        if original.count(edit["old"]) != edit["count"]:
            raise ValueError("Unexpected documentation source: " + str(path))
        path.write_text(original.replace(edit["old"], edit["new"]), encoding="utf-8")


if __name__ == "__main__":
    main()
