# Copyright (c) 2026 bhgv
"""Verify packaged project closure, previews and executable contracts.
Проверить файлы проекта, предпросмотры и исполняемые контракты."""
import argparse
from pathlib import Path
from zipfile import ZipFile
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from help_example_projects import SAFE


# EN: Read all installed projects and verify every declared archive member.
# RU: Проверить все проекты и каждый объявленный файл архива.
def check(directory):
    with (ZipFile(directory / "catalog.zip") as catalog,
          ZipFile(directory / "example-source.zip") as source):
        projects = {}
        for row in catalog.read("examples/projects.tsv").decode().splitlines():
            key, entry, count = row.split("\t")
            prefix = f"examples/edit/project/{key}"
            names = source.read(prefix + ".tsv").decode().splitlines()
            if len(names) != int(count) or names[0] != entry or len(set(names)) != len(names):
                raise ValueError(f"{key}: manifest mismatch")
            for name in names:
                if not all(SAFE.fullmatch(part) for part in name.split("/")):
                    raise ValueError(f"{key}: unsafe member: {name}")
                source.read(prefix + "/" + name)
            for locale in ("en", "ru"):
                if not f"open-example/{key}" in source.read(f"examples/edit/{locale}/{key}.md").decode():
                    raise ValueError(f"{key}: missing editor link")
            projects[key] = names
        runs = [row.split("\t") for row in catalog.read("examples/run.tsv").decode().splitlines()]
        for key, entry, language, code, output, project in runs:
            if project == "1":
                if key not in projects:
                    raise ValueError(f"{entry}: missing project")
            else:
                record = source.read(f"examples/edit/{key}.txt")
                if entry == "LongHelp.as2" and len(record) < 16384:
                    raise ValueError("Size-regression example is too small")
            if not code or not output:
                raise ValueError(f"{entry}: missing test contract")
        print(f"PASS {len(projects)} projects, {sum(map(len, projects.values()))} member records, "
              f"{len(runs)} executable contracts")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("help", type=Path)
    check(parser.parse_args().help)
