# Copyright (c) 2026 bhgv
"""Identify potentially executable help sources not covered by run contracts.
Выявить потенциально исполняемые исходники справки без контракта запуска."""
import argparse
from pathlib import Path
from zipfile import ZipFile


# EN: Report the complete catalog and validate that every packaged item is classified.
# RU: Вывести полный каталог и проверить классификацию каждого элемента поставки.
def audit(directory):
    with ZipFile(directory / "catalog.zip") as catalog:
        rows = [line.split("\t") for line in catalog.read("examples/review.tsv").decode().splitlines()]
        expected = set()
        for name in ("examples/edit.tsv", "examples/projects.tsv"):
            expected.update(row.split("\t")[0] for row in catalog.read(name).decode().splitlines())
        keys = {row[0] for row in rows}
        if len(keys) != len(rows) or keys != expected:
            raise ValueError("Missing or repeated source classifications")
        print("key\tfile\tlanguage\tstatus\torigin")
        for row in rows:
            print("\t".join(row))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("help", type=Path)
    audit(parser.parse_args().help)
