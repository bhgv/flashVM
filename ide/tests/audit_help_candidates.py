# Copyright (c) 2026 bhgv
"""Identify potentially executable help sources not covered by run contracts.
Выявить потенциально исполняемые исходники справки без контракта запуска."""
import argparse
from pathlib import Path
import re
from zipfile import ZipFile


# EN: Conservatively flag document classes, Limbo modules, and AVM1 trace examples.
# RU: Выделить возможные классы документа, модули Limbo и примеры AVM1 с trace.
# A match is a review candidate, not proof of standalone execution.
def candidate(source, filename):
    suffix = Path(filename).suffix.lower()
    if suffix in (".as3", ".as"):
        return bool(re.search(r"\bclass\s+\w+\s+extends\s+(?:[\w.]+\.)?(?:Sprite|MovieClip)\b", source))
    if suffix == ".b":
        return bool(re.search(r"\bimplement\s+\w+\s*;", source) and re.search(r"\binit\s*\(", source))
    if suffix in (".as1", ".as2"):
        return bool(re.search(r"\btrace\s*\(", source))
    return False


# EN: Report candidate keys and their actual contract status from installed archives.
# RU: Вывести ключи кандидатов и реальный статус контракта из установленных архивов.
def audit(directory):
    with (ZipFile(directory / "catalog.zip") as catalog,
          ZipFile(directory / "example-source.zip") as source):
        contracts = {line.split("\t")[0] for line in catalog.read("examples/run.tsv").decode().splitlines()}
        print("key\tfile\tstatus")
        for key, name, *_ in (line.split("\t") for line in catalog.read("examples/edit.tsv").decode().splitlines()):
            body = source.read(f"examples/edit/{key}.txt").decode().split("\n", 1)[1]
            if key in contracts or candidate(body, name):
                print(f"{key}\t{name}\t{'contract' if key in contracts else 'review'}")
        for key, entry, _ in (line.split("\t") for line in catalog.read("examples/projects.tsv").decode().splitlines()):
            body = source.read(f"examples/edit/project/{key}/{entry}").decode("utf-8", errors="replace")
            if key in contracts or candidate(body, entry):
                print(f"{key}\t{entry}\t{'contract' if key in contracts else 'review'}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("help", type=Path)
    audit(parser.parse_args().help)
