# Copyright (c) 2026 bhgv
"""Verify the shipped AS3 example movies and rebuild them in both Dis modes.
Проверить фильмы справки AS3 и пересобрать их в обоих режимах Dis.
"""

import argparse
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from build_help_examples import EXAMPLES, SOURCES, compile_examples


# EN: Check both localized articles and rebuild the exact movies stored in the installed ZIP.
# RU: Проверить статьи на обоих языках и заново собрать фильмы из установленного ZIP.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("help", type=Path, help="directory with the installed help ZIPs")
    parser.add_argument("--disvm", required=True, type=Path)
    parser.add_argument("--builder", required=True, type=Path)
    args = parser.parse_args()
    with ZipFile(args.help / "catalog.zip") as catalog, ZipFile(args.help / "as3.zip") as volume:
        # EN: A populated movie path identifies a compiled example.
        # RU: Путь к фильму указывает на скомпилированный пример.
        rows = (line.split("\t") for line in catalog.read("examples/as3.tsv").decode().splitlines())
        lookup = {symbol: (movie, draft) for symbol, movie, draft in rows if movie}
        if set(lookup) != set(EXAMPLES):
            raise RuntimeError("The installed runnable example list differs from the checked source list")
        packaged = {}
        for symbol, (name, trace) in EXAMPLES.items():
            movie, draft = lookup[symbol]
            if draft != name:
                raise RuntimeError(f"The draft name differs from the document class: {symbol}")
            packaged[name] = bytes.fromhex(volume.read(movie).decode("ascii"))
            path = f"examples/as3/{draft}.as3"
            source = volume.read(path).decode()
            if source != (SOURCES / f"{name}.as3").read_text(encoding="utf-8"):
                raise RuntimeError(f"The editable source differs from the compiled source: {path}")
            for locale in ("en", "ru"):
                path = f"reference/as3/{locale}/{symbol}.md"
                article = volume.read(path).decode()
                if f"```actionscript\n{source.rstrip()}\n```" not in article or trace not in article:
                    raise RuntimeError(f"The article and runnable source differ: {path}")
                index = catalog.read(f"search/as3-{locale}.tsv").decode()
                if f"\t{path}\t" not in index:
                    raise RuntimeError(f"The search index is missing {path}")
    with TemporaryDirectory(prefix="as3-help-compile-") as work:
        for mode in ("--no-jit", "--jit"):
            rebuilt = compile_examples((args.disvm.resolve(),), args.builder.resolve(), mode, Path(work))
            if rebuilt != packaged:
                raise RuntimeError(f"{mode}: installed examples differ from the rebuild")
            print(f"PASS {mode}: {len(rebuilt)} installed AS3 examples rebuilt byte for byte")


if __name__ == "__main__":
    main()
