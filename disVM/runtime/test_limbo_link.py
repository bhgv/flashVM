# Copyright (c) 2026 bhgv
# EN: Verify Coco/R, FIR/NC64 link, debugger map and retained builtin ABI.
# RU: Проверка Coco/R, линковки FIR/NC64, карты отладчика и ABI встроенных модулей.
import subprocess
import sys
import tempfile
from pathlib import Path


# EN: Run one explicit tool on a private working directory and return captured bytes.
# RU: Запустить инструмент в частном каталоге и вернуть полученные байты.
def run(command, directory):
    return subprocess.run(command, cwd=directory, check=True, stdout=subprocess.PIPE, timeout=30).stdout


# EN: Compare the generated builtin ABI and execute a checked source in both native modes.
# RU: Сравнить ABI встроенных модулей и выполнить исходник в двух нативных режимах.
def main():
    compiler, reference, vm, headers, build = (Path(arg).resolve() for arg in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="limbo-link-", dir=build) as temporary:
        directory = Path(temporary)
        source = directory / "linked.b"
        source.write_text('''implement Linked;
include "sys.m";
include "payload.m";
Linked: module { init: fn(); };
init()
{
    sys := load Sys Sys->PATH;
    text := `кора
"ветвь;{=>`;
    queue := chan[1] of string;
    queue <-= text;
    won := 0;
    alt {
    value := <-queue =>
        case value {
        `кора
"ветвь;{=>` =>
            { raise "test"; } exception {
            "test" => won = Payload->Answer;
            }
        }
    }
    if (won != 42 || .5 + 2r0.1 != 1.0) {
        raise "FIR relocation or literal decoding failed";
    }
    sys->print("Coco/R FIR link OK\\n");
}
''', encoding="utf-8")
        fragment = directory / "payload.m"
        fragment.write_text("Payload: module { Answer: con 42; };\n", encoding="utf-8")
        headers_args = ["-I", headers]
        table = [*headers_args, "-a", "-t", "Sys", headers / "sys.m"]
        if run([compiler, *table], directory) != run([reference, *table], directory):
            raise RuntimeError("native Sys ABI changed")
        image = directory / "linked.dis"
        run([compiler, *headers_args, "-g", "-o", image, source], directory)
        if not image.with_suffix(".sbl").read_bytes().startswith(b"limbo .sbl 2.1\n"):
            raise RuntimeError("missing source symbols in the linked program")
        for mode in ("--no-jit", "--jit"):
            if b"Coco/R FIR link OK" not in run([vm, "--native-spawn", mode, image], directory):
                raise RuntimeError(f"linked program failed in {mode}")
        fragment.write_bytes(b"# invalid included source \xff\nPayload: module { Answer: con 42; };\n")
        before = image.read_bytes(), image.with_suffix(".sbl").read_bytes()
        rejected = subprocess.run([compiler, *headers_args, "-g", "-o", image, source],
                                  capture_output=True, cwd=directory, timeout=30)
        if rejected.returncode == 0 or b"invalid UTF-8/NUL" not in rejected.stderr:
            raise RuntimeError(f"Coco/R accepted malformed include: {rejected.stderr!r}")
        if before != (image.read_bytes(), image.with_suffix(".sbl").read_bytes()):
            raise RuntimeError("a failed compile changed the published Dis or symbol file")
        if list(directory.glob("*.tmp.*")):
            raise RuntimeError("a failed compile left an output stage behind")


if __name__ == "__main__":
    main()
