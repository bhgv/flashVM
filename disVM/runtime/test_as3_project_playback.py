# Copyright (c) 2026 bhgv
# EN: Run FlashVM playback and debugger checks on the Dis IDE worker's exact exports.
# RU: Проверить воспроизведение и отладку FlashVM на точных результатах сборки Dis IDE.
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from test_as3_metadata import verify_metadata
from test_as3_project import check, check_rejections, run_worker


# EN: Execute the thrown branch of the same typed method through Build and Debug.
# RU: Выполнить ветку с исключением того же типизированного метода через Build и Debug.
def verify_throw(runtime, directory, mode, scalar, defaults):
    with TemporaryDirectory(prefix="native-as3-throw-", dir=directory) as work:
        folder = Path(work)
        for path in directory.iterdir():
            if path.suffix in (".as3", ".swlp"):
                shutil.copyfile(path, folder / path.name)
        source = folder / "OptionalBase.as3"
        body = source.read_text(encoding="utf-8")
        call = "this.checked(1);"
        if body.count(call) != 1:
            raise RuntimeError("expected one call to the typed method under test")
        source.write_text(body.replace(call, "this.checked(0);"), encoding="utf-8")
        compiled = run_worker(runtime, folder, mode)
        if compiled.returncode:
            raise RuntimeError(compiled.stdout + compiled.stderr)
        trace = folder / "throw-trace.txt"
        prefix, separator, _ = defaults.read_text(encoding="utf-8").partition("switch selector\n")
        if not separator:
            raise RuntimeError("missing trace marker after the throw branch")
        trace.write_text(prefix, encoding="utf-8")
        subprocess.run((scalar, "--throws", "checked failure", trace, "Defaults.swf",
                        trace, "Defaults-debug.swf"), cwd=folder, check=True, timeout=30)


# EN: Run source tasks with live locals and reject unsupported signatures and captures.
# RU: Запустить задачи с живыми переменными и отклонить неподдерживаемые сигнатуры и захваты.
def verify_asinc(runtime, directory, mode, worker, fixtures):
    source = (fixtures / "DefaultsDocument.as3").read_text(encoding="utf-8")
    cases = (
        (source, None),
        (source.replace("seed:int = 3, ...items",
                        "seed:int = 3, b:int = 0, c:int = 0, d:int = 0, e:int = 0, f:int = 0, ...items", 1)
               .replace("callable(9, 8, 7)", "callable(9, 0, 0, 0, 0, 0, 8, 7)", 1), None),
        (source.replace("public function DefaultsDocument", "public asinc function DefaultsDocument", 1),
         "asinc requires an ordinary AS3 method"),
        (source.replace("seventh:int):Number", "seventh:int, ...more):Number", 1),
         "asinc forwards up to seven parameters"),
        (source.replace("seventh:int):Number", "seventh:int, eighth:int):Number", 1),
         "asinc forwards up to seven parameters"),
        (source.replace("asinc observe(shared, 9.75);", "asinc observe(shared, 1, 2, 3, 4, 5, 6, 7);", 1),
         "asinc forwards up to seven arguments"),
        (source.replace("var count:int = 0;", "const count:int = 0;", 1),
         "ref requires a mutable local with a supported type"),
        (source.replace("var count:int = 0;", "var count:Object = {};", 1),
         "ref requires a mutable local with a supported type"),
        (source.replace("value += 1;", "asinc { trace(this); }", 1),
         "this requires an AS3 instance method"),
        (source.replace("int(-9.75)", "int()", 1), "int conversion requires exactly one argument"),
        (source.replace("int(-9.75)", "int(1, 2)", 1), "int conversion requires exactly one argument"),
        (source.replace("uint(-1.5)", "uint()", 1), "uint conversion requires exactly one argument"),
        (source.replace("uint(-1.5)", "uint(1, 2)", 1), "uint conversion requires exactly one argument"),
        (source.replace("String(null)", "String()", 1), "AS3 primitive conversion requires exactly one argument"),
        (source.replace('Number("8.5")', "Number(1, 2)", 1), "AS3 primitive conversion requires exactly one argument"),
        (source.replace("return value * recur(value - 1);", "trace(value);", 1),
         "closure may finish without returning its declared value"),
    )
    for body, diagnostic in cases:
        with TemporaryDirectory(prefix="native-as3-asinc-", dir=directory) as work:
            folder = Path(work)
            for path in directory.iterdir():
                if path.suffix in (".as3", ".swlp"):
                    shutil.copyfile(path, folder / path.name)
            for name in ("OptionalBase.as3", "Payload.as3", "Transfer.as3", "Observe.as3"):
                shutil.copyfile(fixtures / name, folder / name)
            (folder / "DefaultsDocument.as3").write_text(body, encoding="utf-8")
            compiled = run_worker(runtime, folder, mode)
            report = compiled.stdout + compiled.stderr
            films = (folder / "Defaults.swf", folder / "Defaults-debug.swf")
            if diagnostic is not None:
                if not compiled.returncode or diagnostic not in report or any(film.exists() for film in films):
                    raise RuntimeError(f"AS3 project did not reject the source with {diagnostic!r}\n{report}")
                continue
            if compiled.returncode:
                raise RuntimeError(report)
            for film in films:
                subprocess.run((worker, film, fixtures / "trace.txt"), check=True, timeout=30)


# EN: Build the real AS3 desktop and run its constructor in both FlashVM engines.
# RU: Собрать реальный экран IDE на AS3 и выполнить его конструктор в обоих движках FlashVM.
def verify_desktop(runtime, directory, mode, player):
    ide = Path(__file__).resolve().parents[2] / "ide"
    builder = ide / "build_as3_view.py"
    movie = directory / "desktop-view.swf"
    command = [sys.executable, builder, movie, "--disvm", runtime]
    if mode == "--no-jit":
        command.append(mode)
    subprocess.run(command, check=True, timeout=30)
    if player is not None:
        font = directory / "fonts/default.ttf"
        subprocess.run([sys.executable, ide / "assets/fonts/prepare.py", font], check=True)
        subprocess.run((player, movie, font), check=True, timeout=30)


# EN: Compile project sources with runtime in the selected mode. Execute each
# borrowed FlashVM test with the files from that build before removing them.
# RU: Собрать исходники runtime в выбранном режиме. Запустить заимствованные
# тесты FlashVM на файлах этой сборки и затем удалить временные файлы.
def verify(runtime, sources, mode, scalar, document, debugger, button, worker, desktop):
    with TemporaryDirectory(prefix="native-as3-playback-") as work:
        directory = Path(work)
        check(runtime, sources, mode, directory)
        verify_desktop(runtime, directory, mode, desktop)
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
        verify_throw(runtime, directory, mode, scalar, defaults)
        verify_asinc(runtime, directory, mode, worker, sources / "asinc")
        verify_metadata(runtime, directory, mode, scalar, sources)
        check_rejections(runtime, directory, mode)


# EN: Parse paths to the built executables and fixtures, and select the DisVM engine.
# RU: Принять пути к собранным программам и тестовым исходникам и выбрать режим DisVM.
def main():
    parser = argparse.ArgumentParser(description="Check Dis IDE AS3 exports in FlashVM")
    for name in ("runtime", "sources", "scalar", "document", "debugger", "button", "worker"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--desktop", type=lambda path: Path(path).resolve())
    parser.add_argument("--mode", choices=("interpreter", "jit"), required=True)
    args = parser.parse_args()
    mode = "--jit" if args.mode == "jit" else "--no-jit"
    verify(args.runtime.resolve(), args.sources.resolve(), mode, args.scalar.resolve(),
           args.document.resolve(), args.debugger.resolve(), args.button.resolve(), args.worker.resolve(), args.desktop)


if __name__ == "__main__":
    main()
