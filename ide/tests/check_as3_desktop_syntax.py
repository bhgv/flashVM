# Copyright (c) 2026 bhgv
"""Verify syntax highlighting and lexical completion in the paired AS3 editor.
Проверить подсветку синтаксиса и лексическое дополнение в парном редакторе AS3.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_as3_desktop_open import ROOT, paired_exchange

# EN/RU: The first keyword follows two full batches of numbers / ключевое слово после двух порций чисел.
INITIAL = 'probe(' + '1,' * 65 + '2);\nvar seed:int = 3;\ntrace("initial");\n'
EXPECTED = '// 🚀 var alpine draft\nvar alpha:int = 17;\nvar alpine:int = 5;\nfoundUse\ninclude "./parts/../other.as3";'


# EN: Rebuild the native presentation, then check saved UTF-8 bytes in both VM modes.
# RU: Собрать штатное представление и проверить сохранённые байты UTF-8 в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-syntax-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                        "--disvm", args.disvm), check=True, timeout=30)
        for mode in ("--no-jit", "--jit"):
            workspace = root / mode[2:]
            workspace.mkdir()
            source = workspace / "lexical.as3"
            source.write_bytes(INITIAL.encode())
            (workspace / "middle.as3").write_text('include "other.as3";\ninclude "last.as3";', encoding="utf-8")
            last = workspace / "last.as3"
            last.write_bytes("// 🚀 position\nremoteMark".encode())
            folder = workspace / "src"
            nested = folder / "nested"
            nested.mkdir(parents=True)
            for index in range(70):
                (folder / f"part{index}.as").write_text("var x:int;", encoding="ascii")
            unlinked = nested / "isolated.as3"
            unlinked.write_bytes("// 🚀 folder\nfoundAcross".encode())
            linked = workspace / "other.as3"
            linked.write_bytes(b"var included:int = 1;")

            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--",
                        "--native-spawn", mode, assets / "desktop-paired.dis")

            def player(connection):
                return ("env", "LD_PRELOAD=" + str(args.native_events),
                        args.player, *connection, mode, "--window")

            paired_exchange(workspace, player, desktop,
                            "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            ("PASS AS3 colored keyword and number ranges from the generated scanner",
                             "PASS AS3 dropped suggestions after an edit to the source draft",
                             "PASS AS3 inserted the second lexical suggestion in the draft",
                             "PASS AS3 selected the previous declaration and restored the original one",
                             "PASS AS3 opened the included source in a separate editor",
                             "PASS AS3 found a transitive match through a cyclic include graph",
                             "PASS AS3 cancelled the tree walk and found an unlinked nested file"),
                            timeout=60)
            if unlinked.read_bytes() != "// 🚀 folder\nmatched".encode():
                raise RuntimeError(f"{mode}: wrong folder search selection")
            if last.read_bytes() != "// 🚀 position\nfoundAcross".encode():
                raise RuntimeError(f"{mode}: wrong cross-file selection")
            if linked.read_bytes() != b'include "middle.as3";\nremoteMark':
                raise RuntimeError(f"{mode}: linked source did not receive its own edit")
            actual = source.read_bytes()
            if actual != EXPECTED.encode():
                raise RuntimeError(f"{mode}: wrong completion bytes: {actual!r}")
            print(f"PASS {mode}: AS3 completion, declaration navigation and editing the selected use", flush=True)


if __name__ == "__main__":
    main()
