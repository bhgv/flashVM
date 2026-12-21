# Copyright (c) 2026 bhgv
"""Reject failed generation and discard leftover output.
Отклонить ошибки генерации и удалить оставшийся вывод.
"""

from pathlib import Path
import subprocess
import sys
import tempfile


# EN: Exercise the real generator through CMake with stale files already present.
# RU: Запустить настоящий генератор через CMake при наличии старых файлов.
def check(cmake, wrapper, coco, root, grammar, diagnostic):
    with tempfile.TemporaryDirectory() as folder:
        work = Path(folder)
        (work / "broken.atg").write_text(grammar, encoding="ascii")
        outputs = [work / ("broken" + suffix) for suffix in ("p.c", "s.c", "p.h", "s.h", "c.h", "e.h")]
        for path in outputs:
            path.write_text("stale generated data", encoding="ascii")
        run = subprocess.run(
            [cmake, "-DCOCOR_EXECUTABLE=" + coco, "-DCOCOR_ROOT=" + root,
             "-DGRAMMAR=broken", "-P", wrapper],
            cwd=work, capture_output=True, timeout=10,
        )
        if not run.returncode or diagnostic not in run.stderr:
            raise RuntimeError(f"Expected Coco/R failure containing {diagnostic!r}: {run.stdout!r} {run.stderr!r}")
        leftovers = [path.name for path in outputs if path.exists()]
        if leftovers:
            raise RuntimeError(f"Failed generation left source files: {leftovers}")


# EN: Check both a syntax failure and an LL(1) conflict that Coco/R reports with status zero.
# RU: Проверить ошибку синтаксиса и конфликт LL(1), при котором Coco/R возвращает ноль.
def main():
    cmake, wrapper, coco, root = sys.argv[1:]
    check(cmake, wrapper, coco, root,
          'COMPILER Broken\nCHARACTERS\nletter="a".\nTOKENS\nx=CHR(10).\nPRODUCTIONS\nBroken=EOF.\nEND Broken.\n',
          b"Coco/R failed")
    check(cmake, wrapper, coco, root,
          'COMPILER Broken\nTOKENS\nx="a".\nPRODUCTIONS\nBroken=[x] x EOF.\nEND Broken.\n',
          b"LL(1) Error")
    print("Coco/R syntax errors and LL(1) conflicts leave no generated files")


if __name__ == "__main__":
    main()
