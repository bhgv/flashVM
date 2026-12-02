# Copyright (c) 2026 bhgv
"""Exercise source commands in Inferno sh. / Проверить команды-исходники в Inferno sh."""
from pathlib import Path
from shutil import copy2, copytree
import os
import subprocess
import sys
from tempfile import TemporaryDirectory

DRIVER = r'''
implement Driver;
include "sys.m";
include "draw.m";
include "sh.m";
Driver: module { init: fn(); };
init()
{
    sys := load Sys Sys->PATH;
    sh := load Sh Sh->PATH;
    status := sh->system(nil, "echo from-stdin | ./copy.bs 'two words' Мир >out >[2]err");
    if (status != "") {
        raise "fail: script I/O: " + status;
    }
    status = sh->system(nil, "sh ./caught.bs");
    if (status != "") {
        raise "fail: caught exception: " + status;
    }
    status = sh->system(nil, "./failure.bs >[2]stack");
    if (status == "") {
        raise "fail: missing shell failure";
    }
    status = sh->system(nil, "./syntax.bs >[2]compiler");
    if (status == "") {
        raise "fail: invalid source executed";
    }
    status = sh->system(nil, "./wrong-type.bs >[2]type-error");
    if (status == "") {
        raise "fail: incorrect initializer type accepted";
    }
    status = sh->system(nil, "echo shell-still-alive");
    if (status != "") {
        raise "fail: shell did not survive";
    }
    sys->print("PASS Limbo source commands\n");
}
'''  # EN/RU: Exercise the ordinary sh entry / Проверить штатный вход sh.

COPY = r'''
include "sys.m";
include "local.m";
if (calls != 0) {
    raise "initializer ran before entry reached the declaration";
}
sys: Sys = load Sys Sys->PATH;
if (len ARGS != 3 || ARGS[0] != "./copy.bs" || ARGS[1] != "two words" || ARGS[2] != "Мир") {
    raise "unexpected ARGS";
}
argc := len ARGS;
calls: int = 1;
shared := "abc";
shared: int = len shared;
first, # This comma, unlike the separator, is part of a comment.
second: int # Позиция выражения остаётся исходной.
    = count(argc);
buffer := array[16] of byte;
n := sys->read(sys->fildes(0), buffer, len buffer);
sys->print("%s%s:%s\n", string buffer[:n], greeting(), ARGS[2]);
count(n: int): int {
    calls++;
    return n + calls;
}
greeting(): string {
    if (first != 5 || second != 5 || calls != 2 || shared != 3) {
        raise "initializer order or shared globals";
    }
    return Prefix;
}
sys->fprint(sys->fildes(2), "stderr:%s\n", ARGS[1]);
'''  # EN/RU: Interleaved declaration and statements / Определение между инструкциями.

FAILURE = """result: int # Preserve the authored call position in a moved initializer.
    = outer(0);
Fault: adt {
    crash: fn(fault: self ref Fault, n: int): (int, int);
    pick { First or Second => value: int; Third => text: string; }
};
Fault.crash(fault: self ref Fault, n: int): (int, int) {
    return (40 / n, 0);
}
outer(n: int): int {
    fault: ref Fault = ref Fault.First(7);
    (x, y) := fault.crash(n);
    return x + y;
}
"""  # EN/RU: Three mapped frames / Три кадра с привязкой к исходнику.


# EN: Build a test launcher alongside the shell modules in a private directory.
# Run the installed services with each VM mode and validate all three streams.
# RU: Собрать проверочный запускатель рядом с модулями shell во временном каталоге.
# Запустить штатные службы в обоих режимах VM, проверить все три потока.
def main():
    runtime, compiler = (Path(arg).resolve() for arg in sys.argv[1:3])
    modules = runtime.parent
    with TemporaryDirectory(prefix="limbo-script-") as directory:
        root = Path(directory)
        copytree(modules / "shell", root / "shell")
        for module in (modules / "shell/lib").glob("*.dis"):
            copy2(module, root / module.name)
        for path, code in {
            "driver.b": DRIVER, "copy.bs": COPY, "failure.bs": FAILURE,
            "local.m": 'Prefix: con "include";\n',
            "caught.bs": '{ raise "handled-in-script"; } exception e { "handled-in-script" => ; }\n',
            "syntax.bs": "x := ;\n",
            "wrong-type.bs": 'argc: int = len ARGS;\nvalue: int\n    = "wrong";\n',
        }.items():
            (root / path).write_text(code.lstrip('\n'), encoding="utf-8")
        env = dict(os.environ, TMPDIR=str(root))
        subprocess.run(
            (compiler, "-g", "-I", modules / "include/limbo", "-o", root / "driver.dis", root / "driver.b"),
            env=env, check=True, timeout=15,
        )
        for mode in ("--jit", "--no-jit"):
            result = subprocess.run(
                (runtime, "--native-spawn", mode, root / "driver.dis"),
                env=env, cwd=root, capture_output=True, text=True, timeout=20,
            )
            errors = result.stderr.replace("PASS Dis application completed\n", "")
            if (result.returncode or "PASS Limbo source commands" not in result.stdout
                    or "shell-still-alive" not in result.stdout or errors):
                raise RuntimeError(f"{mode}: {result.stdout}\n{result.stderr}")
            if (root / "out").read_bytes() != "from-stdin\ninclude:Мир\n".encode():
                raise RuntimeError("incorrect stdin, stdout, ARGS or include result")
            if (root / "err").read_text() != "stderr:two words\n":
                raise RuntimeError("script stderr bypassed redirection")
            trace = (root / "stack").read_text()
            frames = [(8, "Fault.crash"), (12, "outer"), (2, "<script>")]
            locations = [row for row in trace.splitlines() if row.startswith("  at ")]
            if "Backtrace:" not in trace or len(locations) < len(frames) or not all(
                f"/failure.bs:{line}:" in row and f" in {name} (pc " in row
                for (line, name), row in zip(frames, locations)
            ):
                raise RuntimeError(f"{mode}: incorrect stack:\n{trace}")
            if "syntax.bs" not in (root / "compiler").read_text():
                raise RuntimeError("shell omitted the source compiler error")
            type_error = (root / "type-error").read_text()
            if "/wrong-type.bs:3:" not in type_error or "type clash" not in type_error:
                raise RuntimeError(f"{mode}: wrong position for initializer error:\n{type_error}")
            if list(root.glob("*.bs.dis")) or list(root.glob("*.bs.sbl")) or list(root.glob("disvm-limbo.*")):
                raise RuntimeError("script left a compiled artifact in the workspace")
            print(f"PASS {mode}: script argv, stdio, scoped exception, traced error and shell continuation")


if __name__ == "__main__":
    main()
