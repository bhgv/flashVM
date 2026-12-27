#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Resolve the existing pinned ASC toolchain, never add it to FlashVM Git.
Найти закреплённый ASC toolchain, не добавляя его в Git FlashVM.
"""
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

from run_asc_trace import ASC_SHA256

REVISION = "02ba23c03a2c777d05ccc74af0cd5d733a23aebd"  # Pinned tool source / ревизия SDK.


def check(root):
    """Check compiler identity and declarations. / Проверить компилятор и объявления."""
    jar = root / "tools/asc/asc.jar"
    declarations = root / "core/src/avm2/globals/Toplevel.as"
    return (jar.is_file() and declarations.is_file() and
            hashlib.sha256(jar.read_bytes()).hexdigest() == ASC_SHA256)


def prepare(explicit=None):
    """Use a supplied checkout or a sparse checkout in the external cache.
    Использовать заданное дерево или разрежённую копию во внешнем кэше.
    explicit: optional absolute or relative tool directory / необязательный каталог SDK.
    """
    if explicit or os.environ.get("FVM_RUFFLE_ASC_ROOT"):
        root = Path(explicit or os.environ["FVM_RUFFLE_ASC_ROOT"]).resolve()
        if not check(root):
            raise ValueError(f"ASC SDK does not match pinned revision at {root}")
        return root
    cache = Path(os.environ.get("XDG_CACHE_HOME", Path.home() / ".cache")) / "flashvm/asc"
    cache.mkdir(parents=True, exist_ok=True)
    root = cache / REVISION
    if check(root):
        return root
    # EN: Publish only a complete checkout; two builders may race harmlessly.
    # RU: Публиковать только полную копию; две сборки могут завершиться одновременно.
    with tempfile.TemporaryDirectory(dir=cache) as work:
        candidate = Path(work) / "sdk"
        candidate.mkdir()
        def git(*args):
            subprocess.run(["git", "-C", str(candidate), *args], check=True)
        git("init", "--quiet")
        git("remote", "add", "origin", "https://github.com/ruffle-rs/ruffle.git")
        git("sparse-checkout", "init", "--cone")
        git("sparse-checkout", "set", "tools/asc", "core/src/avm2/globals")
        git("fetch", "--depth=1", "--filter=blob:none", "origin", REVISION)
        git("checkout", "--detach", "FETCH_HEAD")
        if not check(candidate):
            raise ValueError("Pinned ASC checkout did not pass verification")
        try:
            candidate.rename(root)
        except OSError:
            if not check(root):
                raise
    return root
