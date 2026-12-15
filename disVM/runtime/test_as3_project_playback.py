# Copyright (c) 2026 bhgv
# EN: Run FlashVM playback and debugger checks on the Dis IDE worker's exact exports.
# RU: Проверить воспроизведение и отладку FlashVM на точных результатах сборки Dis IDE.
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from test_as3_project import check, check_rejections


# EN: Compile project sources with runtime in the selected mode. Execute each
# borrowed FlashVM test with the files from that build before removing them.
# RU: Собрать исходники runtime в выбранном режиме. Запустить заимствованные
# тесты FlashVM на файлах этой сборки и затем удалить временные файлы.
def verify(runtime, sources, mode, scalar, document, debugger, button):
    with TemporaryDirectory(prefix="native-as3-playback-") as work:
        directory = Path(work)
        check(runtime, sources, mode, directory)
        trace = sources / "trace.txt"
        defaults = sources / "defaults-trace.txt"
        checks = (
            (scalar, trace, "Project.swf", trace, "Project-debug.swf"),
            (scalar, defaults, "Defaults.swf", defaults, "Defaults-debug.swf"),
            (document, "Document.swf", "Document-debug.swf", "Document-labeled.swf", "DefaultSprite.swf"),
            (document, "--listener-scene", "StatefulDocument.swf", "StatefulDocument-debug.swf",
             "StatefulDocument-labeled.swf", "DefaultSprite.swf"),
            (debugger, "--project", "Project-debug.swf", "Project-debug.sources"),
            (debugger, "--document", "Document-debug.swf", "Document-debug.sources"),
            (debugger, "--members", "StatefulDocument-debug.swf", "StatefulDocument-debug.sources"),
            (debugger, "--static", "Defaults-debug.swf", "Defaults-debug.sources"),
            (debugger, "--static-initializer", "Defaults-debug.swf", "Defaults-debug.sources"),
            (debugger, "--instance-initializer", "Defaults-debug.swf", "Defaults-debug.sources"),
            (debugger, "--locals", "Defaults-debug.swf"),
            (button, "BoundButton.doabc"),
            (button, "BoundButton-debug.doabc"),
        )
        for command in checks:
            subprocess.run(command, cwd=directory, check=True, timeout=30)
        check_rejections(runtime, directory, mode)


# EN: Parse paths to the built executables and fixtures, and select the DisVM engine.
# RU: Принять пути к собранным программам и тестовым исходникам и выбрать режим DisVM.
def main():
    parser = argparse.ArgumentParser(description="Check Dis IDE AS3 exports in FlashVM")
    for name in ("runtime", "sources", "scalar", "document", "debugger", "button"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--mode", choices=("interpreter", "jit"), required=True)
    args = parser.parse_args()
    mode = "--jit" if args.mode == "jit" else "--no-jit"
    verify(args.runtime.resolve(), args.sources.resolve(), mode, args.scalar.resolve(),
           args.document.resolve(), args.debugger.resolve(), args.button.resolve())


if __name__ == "__main__":
    main()
