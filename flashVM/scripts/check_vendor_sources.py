#!/usr/bin/env python3
"""Verify every bundled upstream file against the checked-in SHA-256 manifest."""
import hashlib
from pathlib import Path

root = Path(__file__).resolve().parents[1]
def verify_sources(external, directories=None):
    expected = set()
    for line in (external / "SOURCES.sha256").read_text().splitlines():
        digest, name = line.split("  ", 1)
        path = external / name
        if not path.is_file():
            raise AssertionError("Missing vendor source: " + name)
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise AssertionError("Changed vendor source: " + name)
        expected.add(name)
    roots = [external] if directories is None else [external / name for name in directories]
    actual = {
        str(path.relative_to(external))
        for directory in roots
        for path in directory.rglob("*")
        if path.is_file() and ("upstream" in path.parts or "mini_regex" in path.parts)
    }
    if actual != expected:
        raise AssertionError("Vendor manifest differs: " + str(actual ^ expected))
    return len(expected)


files = verify_sources(root / "external") + verify_sources(root.parent / "external", ["sqlite"])
if not (not (root / "extern").exists()):
    raise AssertionError("Obsolete extern directory remains")
print("PASS:", files, "vendored files")
