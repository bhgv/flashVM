# Copyright (c) 2026 bhgv
# EN: Run deployable compiler tutorials and execute the artifact they export.
# RU: Запуск поставляемых примеров компиляции и исполнение экспортированного кода.

from pathlib import Path
import os
import subprocess
import sys
import tempfile


# EN: Execute borrowed runtime/module in mode with private cwd/temp files.
# Return captured output; timeout, nonzero exit or missing marker raises.
# RU: Исполнить заимствованные runtime/module в режиме mode с отдельным cwd/temp.
# Вернуть вывод; зависание, ненулевой код или отсутствие marker дают ошибку.
def execute(runtime, module, mode, work, marker, extra=()):
    result = subprocess.run(
        [str(runtime), mode, *extra, str(module)], cwd=work,
        env=dict(os.environ, TMPDIR=str(work)),
        text=True, capture_output=True, timeout=45,
    )
    if result.returncode or marker not in result.stdout:
        raise RuntimeError(result.stdout + result.stderr)
    return result.stdout


# EN: argv gives runtime, module directory and --jit/--no-jit. Tutorials get
# independent temporary directories so exclusive exports can be tested repeatedly.
# Validate exported debug/source and actual execution, then remove owned files.
# RU: argv задаёт runtime, каталог модулей и --jit/--no-jit. У примеров отдельные
# временные каталоги, поэтому эксклюзивное создание повторяемо. Проверить debug,
# исходник и реальное исполнение, затем удалить принадлежащие тесту файлы.
def main():
    runtime, modules = (Path(value).resolve() for value in sys.argv[1:3])
    mode = sys.argv[3]
    if mode not in ("--jit", "--no-jit"):
        raise ValueError("expected --jit or --no-jit")
    tutorials = (
        ("compiler-service", "PASS compiler tutorial:"),
        ("build-panel", "PASS build panel tutorial:"),
        ("artifact-export", "PASS artifact tutorial:"),
    )
    for name, marker in tutorials:
        with tempfile.TemporaryDirectory(prefix="compiler example ") as directory:
            work = Path(directory)
            if name == "artifact-export":
                # EN/RU: The editor snapshot replaces the disk text. A sibling header
                # is resolved before the SDK. Снимок заменяет текст на диске, include
                # сначала разрешается рядом с исходником.
                (work / "example.b").write_text("stale disk source\n", encoding="utf-8")
                (work / "sys.m").write_bytes((runtime.parent / "include/limbo/sys.m").read_bytes())
            execute(runtime, modules / (name + ".dis"), mode, work, marker)
            if name == "artifact-export":
                debug = (work / "example.sbl").read_text(encoding="utf-8").splitlines()
                if debug[:5] != ["limbo .sbl 2.1", "Example", "2",
                                 str(work / "example.b"), str(work / "sys.m")]:
                    raise RuntimeError("linked symbol map lost the workspace paths")
                execute(runtime, work / "example.dis", mode, work, "compiled snapshot: 42\n")
                if (work / "example.b").read_text(encoding="utf-8") != "stale disk source\n":
                    raise RuntimeError("build changed the editor source on disk")
            if list(work.glob("disvm-limbo.*")):
                raise RuntimeError("compiler staging directory survived completion")
        print("PASS compiler example and cleanup: " + name + " " + mode)


if __name__ == "__main__":
    main()
