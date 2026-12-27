#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Prepare the pinned OFL font in build output without vendoring it.
Подготовить закреплённый шрифт OFL в каталоге сборки, не сохраняя его в Git.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import tempfile
import urllib.request


def prepare(output, local=None):
    """Check the exact upstream font and reuse a verified cache.
    Проверить точный оригинал шрифта и повторно использовать проверенный кэш.
    output: destination TTF; local: optional pre-downloaded TTF (offline).
    output: выходной TTF; local: необязательный локальный TTF (без сети).
    """
    provenance = json.loads(Path(__file__).with_name("SOURCE.json").read_text())
    digest = provenance["font_sha256"]
    cache = Path(os.environ.get("XDG_CACHE_HOME", Path.home() / ".cache")) / "flashvm/fonts" / digest
    def verified(path):
        return path.is_file() and hashlib.sha256(path.read_bytes()).hexdigest() == digest
    if verified(output):
        return
    if local:
        source = Path(local)
        if not verified(source):
            raise ValueError(f"Incorrect Noto font SHA-256: {source}")
        data = source.read_bytes()
    elif verified(cache):
        data = cache.read_bytes()
    else:
        url = ("https://raw.githubusercontent.com/notofonts/noto-fonts/" +
               provenance["revision"] + "/" + provenance["source_path"])
        with urllib.request.urlopen(url, timeout=60) as response:
            data = response.read(2 * 1024 * 1024)
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError("Incorrect downloaded Noto font SHA-256")
        cache.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(dir=cache.parent, delete=False) as handle:
            handle.write(data)
            temporary = Path(handle.name)
        temporary.replace(cache)
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=output.parent, delete=False) as handle:
        handle.write(data)
        temporary = Path(handle.name)
    temporary.replace(output)


def main():
    """Prepare a destination specified by the caller. / Подготовить выходной файл."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--local", default=os.environ.get("FVM_NOTO_FONT"))
    args = parser.parse_args()
    prepare(args.output, args.local)


if __name__ == "__main__":
    main()
