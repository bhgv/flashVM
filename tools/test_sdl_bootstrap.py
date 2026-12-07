#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Test SDL source cache and scanner recovery offline / Проверить кэш и выбор сканера SDL."""

import hashlib
import importlib.util
import io
import os
from pathlib import Path
import shutil
import subprocess
import tarfile
import tempfile
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[1]  # Workspace owning the bootstrap implementation.
SPEC = importlib.util.spec_from_file_location(
    "sdl_bootstrap", ROOT / "tools/sdl2/ensure_sdk.py"
)  # Isolated helper import.
BOOTSTRAP = importlib.util.module_from_spec(SPEC)  # Import does not fetch or build anything.
SPEC.loader.exec_module(BOOTSTRAP)


class BootstrapTests(unittest.TestCase):
    """Exercise cache recovery and member selection using locally generated fixtures."""

    # EN: Reject a prerelease scanner that emits marshal flags calls with older SDL2 headers.
    # RU: Отклонить предварительный сканер с вызовами marshal flags при старых заголовках SDL2.
    def test_scanner_uses_generated_api_for_prerelease(self):
        cmake = shutil.which(os.environ.get("CMAKE", "cmake"))
        if os.name != "posix" or not cmake:
            self.skipTest("Requires POSIX and CMake")
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "wayland-protocols").mkdir()
            (root / "wayland-protocols/wayland.xml").write_text("<protocol name='wayland'/>\n")
            (root / "wayland-client-core.h").write_text(
                "#define WAYLAND_VERSION_MAJOR 1\n#define WAYLAND_VERSION_MINOR 19\n"
            )
            scanners = (
                ("prerelease", "1.19.91", "wl_proxy_marshal_flags(proxy, 0, NULL, 0, 0);"),
                ("legacy", "1.18.0", "wl_proxy_marshal(proxy, 0);"),
            )
            for name, version, call in scanners:
                scanner = root / name
                scanner.write_text(
                    '#!/bin/sh\nif [ "$1" = --version ]; then\n'
                    f"    printf '%s\\n' 'wayland-scanner {version}' >&2\n"
                    'elif [ "$1" = client-header ]; then\n'
                    f'    printf \'%s\\n\' \'{call}\' > "$3"\n'
                    "else\n    exit 1\nfi\n"
                )
                scanner.chmod(0o755)
            (root / "FindPkgConfig.cmake").write_text(
                "set(PKG_CONFIG_FOUND TRUE)\n"
                "macro(pkg_check_modules prefix)\n"
                '    set(${prefix}_FOUND TRUE)\n'
                '    set(${prefix}_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}")\n'
                "endmacro()\n"
                "macro(pkg_get_variable output)\n"
                '    set(${output} "${CMAKE_CURRENT_SOURCE_DIR}/legacy")\n'
                "endmacro()\n"
            )
            (root / "CMakeLists.txt").write_text(
                "cmake_minimum_required(VERSION 3.10)\nproject(WaylandProbe C)\n"
                'list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}")\n'
                'set(WAYLAND_SCANNER "${CMAKE_CURRENT_SOURCE_DIR}/prerelease")\n'
                f'include("{ROOT}/external/sdl2/Wayland.cmake")\n'
                'fvm_select_sdl2_wayland("${CMAKE_CURRENT_SOURCE_DIR}")\n'
                'file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/selected" "${WAYLAND_SCANNER}")\n'
            )
            out = root / "build"
            result = subprocess.run(
                [cmake, f"-H{root}", f"-B{out}"], capture_output=True, text=True, timeout=30
            )
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertEqual((out / "selected").read_text(), str(root / "legacy"))

    def test_header_only_archive(self):
        """Only regular bounded headers/licenses are copied; unsafe/unrelated members are ignored."""
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "headers.tar.xz"
            with tarfile.open(archive, "w:xz") as output:
                for name, data in (
                    ("bundle/include/X11/Xlib.h", b"header"),
                    ("bundle/include/X11/../../escape.h", b"bad"),
                    ("bundle/src/engine.c", b"not selected"),
                    ("bundle/COPYING", b"license"),
                ):
                    member = tarfile.TarInfo(name)
                    member.size = len(data)
                    output.addfile(member, io.BytesIO(data))
                member = tarfile.TarInfo("bundle/include/X11/linked.h")
                member.type = tarfile.SYMTYPE
                member.linkname = "/outside"
                output.addfile(member)
            record = {
                "url": "https://example.invalid/headers.tar.xz",
                "root": "bundle",
                "sha256": hashlib.sha256(archive.read_bytes()).hexdigest(),
            }
            BOOTSTRAP.x11_headers(record, root, root / "sdk")
            self.assertEqual((root / "sdk/include/X11/Xlib.h").read_bytes(), b"header")
            self.assertEqual((root / "sdk/licenses/bundle/COPYING").read_bytes(), b"license")
            self.assertFalse((root / "sdk/src").exists())
            self.assertFalse((root / "sdk/include/X11/linked.h").exists())
            self.assertFalse((root / "sdk/escape.h").exists())

    def test_corrupt_cache_download_recovers(self):
        """A corrupt old download is automatically replaced only after checksum verification."""
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "headers.tar.xz").write_bytes(b"interrupted")
            data = b"complete verified archive fixture"
            response = io.BytesIO(data)
            response.geturl = lambda: "https://example.invalid/headers.tar.xz"
            record = {"url": response.geturl(), "sha256": hashlib.sha256(data).hexdigest()}
            with patch.object(BOOTSTRAP.urllib.request, "urlopen", return_value=response):
                result = BOOTSTRAP.archive(record, root)
            self.assertEqual(result.read_bytes(), data)
            self.assertEqual(list(root.glob("*.part-*")), [])

    def test_partial_git_cache_recovers(self):
        """A Git directory left by an interrupted fetch is automatically completed on retry."""
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "upstream"
            subprocess.run(["git", "init", "-q", str(source)], check=True)
            (source / "README").write_text("public fixture\n")
            subprocess.run(["git", "-C", str(source), "add", "README"], check=True)
            subprocess.run(
                [
                    "git",
                    "-C",
                    str(source),
                    "-c",
                    "user.name=bhgv",
                    "-c",
                    "user.email=bhgv@bhgv.bhgv",
                    "commit",
                    "-qm",
                    "fixture",
                ],
                check=True,
            )
            revision = subprocess.check_output(
                ["git", "-C", str(source), "rev-parse", "HEAD"], text=True
            ).strip()
            cache = root / "partial"
            subprocess.run(["git", "init", "-q", str(cache)], check=True)
            result = BOOTSTRAP.git_source(str(source), revision, cache)
            self.assertEqual((result / "README").read_text(), "public fixture\n")
            (result / "README").write_text("local edit\n")
            with self.assertRaises(RuntimeError):
                BOOTSTRAP.git_source(str(source), revision, cache)
            self.assertEqual((result / "README").read_text(), "local edit\n")


if __name__ == "__main__":
    unittest.main()
