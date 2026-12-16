# Copyright (c) 2026 bhgv
# EN: Run FlashVM playback and debugger checks on the Dis IDE worker's exact exports.
# RU: Проверить воспроизведение и отладку FlashVM на точных результатах сборки Dis IDE.
import argparse
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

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
        (source.replace("value += 1;", "asinc { value += 1; }", 1),
         "asinc bodies require an AS3 class method or constructor outside another task body"),
    )
    for body, diagnostic in cases:
        with TemporaryDirectory(prefix="native-as3-asinc-", dir=directory) as work:
            folder = Path(work)
            for path in directory.iterdir():
                if path.suffix in (".as3", ".swlp"):
                    shutil.copyfile(path, folder / path.name)
            shutil.copyfile(fixtures / "Payload.as3", folder / "Payload.as3")
            shutil.copyfile(fixtures / "Transfer.as3", folder / "Transfer.as3")
            shutil.copyfile(fixtures / "Observe.as3", folder / "Observe.as3")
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


# EN: Compile project sources with runtime in the selected mode. Execute each
# borrowed FlashVM test with the files from that build before removing them.
# RU: Собрать исходники runtime в выбранном режиме. Запустить заимствованные
# тесты FlashVM на файлах этой сборки и затем удалить временные файлы.
def verify(runtime, sources, mode, scalar, document, debugger, button, worker):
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
        verify_throw(runtime, directory, mode, scalar, defaults)
        verify_asinc(runtime, directory, mode, worker, sources / "asinc")
        check_rejections(runtime, directory, mode)


# EN: Parse paths to the built executables and fixtures, and select the DisVM engine.
# RU: Принять пути к собранным программам и тестовым исходникам и выбрать режим DisVM.
def main():
    parser = argparse.ArgumentParser(description="Check Dis IDE AS3 exports in FlashVM")
    for name in ("runtime", "sources", "scalar", "document", "debugger", "button", "worker"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--mode", choices=("interpreter", "jit"), required=True)
    args = parser.parse_args()
    mode = "--jit" if args.mode == "jit" else "--no-jit"
    verify(args.runtime.resolve(), args.sources.resolve(), mode, args.scalar.resolve(),
           args.document.resolve(), args.debugger.resolve(), args.button.resolve(), args.worker.resolve())


if __name__ == "__main__":
    main()
