# Copyright (c) 2026 bhgv
"""Stage and compile every likely entry in the installed help, no execution.
Подготовить и скомпилировать вероятные точки входа справки без запуска."""
import argparse
from pathlib import Path
from shutil import copy2
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

LANGUAGE = {"as1": 1, "as2": 2, "as3": 3, "limbo": 4}


# EN: Stage exact packaged source bytes and a manifest of classified candidates.
# RU: Подготовить точные байты исходников и манифест классифицированных кандидатов.
def stage(helpdir, root):
    rows = []
    with (ZipFile(helpdir / "catalog.zip") as catalog,
          ZipFile(helpdir / "example-source.zip") as archive):
        projects = {row.split("\t")[0] for row in catalog.read("examples/projects.tsv").decode().splitlines()}
        for key, name, language, category, _ in (row.split("\t") for row in
                catalog.read("examples/review.tsv").decode().splitlines()):
            if category not in ("contract", "linked-entry-review", "inline-entry-review"):
                continue
            folder = root / key
            folder.mkdir()
            prefix = f"examples/edit/project/{key}"
            if key in projects:
                members = archive.read(prefix + ".tsv").decode().splitlines()
                for member in members:
                    target = folder / member
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_bytes(archive.read(prefix + "/" + member))
            else:
                record = archive.read(f"examples/edit/{key}.txt").split(b"\n", 1)
                (folder / name).write_bytes(record[1])
            rows.append((key, LANGUAGE[language], str(folder / name)))
    (root / "candidates.tsv").write_text("".join("\t".join(map(str, row)) + "\n" for row in rows), encoding="utf-8")
    return len(rows)


# EN: Run the real Dis compiler service in an isolated VFS, preserving all diagnostics.
# RU: Запустить сервис компиляции Dis в отдельной VFS и сохранить диагностики.
def check(out, limbo, report, timeout):
    runtime = out / "disvm-runtime"
    with TemporaryDirectory(prefix="help-preflight-") as directory:
        root = Path(directory)
        count = stage(out / "desktop-ide/help", root)
        for module in (out / "desktop-ide").glob("*.dis"):
            copy2(module, root / module.name)
        source = Path(__file__).with_name("help_preflight.b")
        subprocess.run((limbo, "-I" + str(runtime / "include/limbo"),
                        "-o", root / "preflight.dis", source), check=True)
        manifest = root / "candidates.tsv"
        candidates = manifest.read_text(encoding="utf-8").splitlines()
        failures = 0
        with report.open("w", encoding="utf-8") as output:
            for start in range(0, count, 32):
                manifest.write_text("\n".join(candidates[start:start+32]) + "\n", encoding="utf-8")
                result = subprocess.run((runtime / "disvm", "--native-spawn", "--no-jit", "preflight.dis"),
                                        cwd=root, stdout=output, stderr=subprocess.STDOUT, timeout=timeout)
                failures += result.returncode != 0
        rows = [line.split("\t") for line in report.read_text(encoding="utf-8").splitlines()
                if line.startswith("HELP-PREFLIGHT\t")]
        accepted = sum(row[2] == "0" for row in rows)
        print(f"Preflight: {accepted}/{len(rows)} compiled; {count} staged; failed batches {failures}")
        if len(rows) != count or failures:
            raise RuntimeError("Preflight did not process every candidate")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=lambda p: Path(p).resolve())
    parser.add_argument("limbo", type=lambda p: Path(p).resolve())
    parser.add_argument("report", type=Path)
    parser.add_argument("--timeout", type=int, default=600)
    args = parser.parse_args()
    check(args.out, args.limbo, args.report, args.timeout)
