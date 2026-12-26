# Copyright (c) 2026 bhgv
"""Verify installed bilingual editable sources / Проверить двуязычные исходники справки."""
import argparse
from pathlib import Path
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "ide"))
from build_global_help import reader_path

DEMOS = {"HelpAS1.as1", "HelpAS2.as2", "HelpAS3.as3", "HelpLimbo.b"}


# EN: Check both preview locales and the exact immutable input of each example.
# RU: Проверить обе локали и точные байты неизменяемого исходника каждого примера.
def check(directory):
    with (ZipFile(directory / "catalog.zip") as catalog,
          ZipFile(directory / "example-source.zip") as sources,
          ZipFile(directory / "global-ide.zip") as documents):
        rows = [line.split("\t") for line in catalog.read("examples/edit.tsv").decode().splitlines()]
        demo_keys = set()
        for key, name, language in rows:
            payload = sources.read(f"examples/edit/{key}.txt")
            if not payload.startswith((name + "\n").encode()):
                raise ValueError(f"{key}: wrong draft name")
            for locale in ("en", "ru"):
                preview = sources.read(f"examples/edit/{locale}/{key}.md").decode()
                if f"open-example/{key}" not in preview:
                    raise ValueError(f"{key}: missing editor link for {locale}")
                if name in DEMOS:
                    article = documents.read(reader_path("ide/examples/help-workflow/README.md", locale)).decode()
                    if f"examples/edit/{locale}/{key}.md" not in article:
                        raise ValueError(f"{key}: missing source from {locale} workflow article")
            if name in DEMOS:
                original = ROOT / "ide/examples/help-workflow" / name
                if payload.split(b"\n", 1)[1] != original.read_bytes():
                    raise ValueError(f"{name}: source bytes changed")
                demo_keys.add(name)
        if demo_keys != DEMOS:
            raise ValueError(f"Missing demos: {DEMOS - demo_keys}")
        print(f"PASS {len(rows)} editable sources, both locale previews, all four exact demo sources")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("help", type=Path)
    check(parser.parse_args().help)
