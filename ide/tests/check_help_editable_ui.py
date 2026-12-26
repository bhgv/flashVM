# Copyright (c) 2026 bhgv
"""Native editable help workflow / Проверка редактируемых примеров в IDE."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory
from zipfile import ZipFile
from check_paired_desktop import build_movie, paired_exchange


# EN: Read the installed executable catalog and generate the observer's exact identities.
# RU: Прочитать исполняемый каталог и передать наблюдателю точные идентификаторы.
def observer(package, work):
    with ZipFile(package / "help/catalog.zip") as archive:
        rows = [line.split("\t") for line in archive.read("examples/run.tsv").decode().splitlines()]
    names = ("helpEditIDs", "helpEditMarkers", "helpEditLanguages", "helpEditSourceChecks",
             "helpEditResults", "helpEditProject")
    probe = Path(__file__).with_name("paired-help-editable.as").read_text(encoding="utf-8")
    data = ["// Copyright (c) 2026 bhgv", "// Generated installed help cases / Сгенерированные примеры."]
    for pos, name in enumerate(names):
        values = [int(row[pos]) if pos == 5 else row[pos] for row in rows]
        data.append(name + " = [];")
        data.extend(f"{name}[{i}] = {json.dumps(value)};" for i, value in enumerate(values))
        probe = probe.replace(name + " = [];", "")
    target = work / "paired-help-editable.as"
    target.write_text(probe, encoding="utf-8")
    datafile = work / "help-editable-cases.as"
    datafile.write_text("\n".join(data) + "\n", encoding="utf-8")
    return (datafile, target), rows


# EN: Compare every imported project member against the original packaged bytes.
# RU: Сверить каждый скопированный файл проекта с исходными байтами поставки.
def verify_project(package, folder, key):
    with ZipFile(package / "help/example-source.zip") as archive:
        prefix = f"examples/edit/project/{key}"
        names = archive.read(prefix + ".tsv").decode().splitlines()
        existing = folder / f"HelpExample-{key}-1"
        if (existing / "sentinel.txt").read_text(encoding="ascii") != "existing project":
            raise RuntimeError("Existing workspace was overwritten")
        imported = [path for path in folder.glob(f"HelpExample-{key}-*") if path != existing]
        if len(imported) != 1:
            raise RuntimeError(f"Expected one independent project directory: {imported}")
        for name in names:
            if (imported[0] / name).read_bytes() != archive.read(prefix + "/" + name):
                raise RuntimeError(f"Project member changed: {name}")


# EN/RU: Run real desktop and compiler/debugger sessions for each catalog entry.
# Запустить реальные сеансы IDE, компилятора и отладчика для каждой записи.
def check(out, build, only=None, jobs=4):
    with TemporaryDirectory(prefix="help-editable-") as directory:
        work = Path(directory)
        package = work / "package"
        package.mkdir()
        assets = out / "desktop-ide"
        for module in assets.glob("*.dis"):
            copy2(module, package / module.name)
        for folder in ("fonts", "help"):
            copytree(assets / folder, package / folder)
        probe, rows = observer(package, work)
        build_movie(package / "desktop-view.swf", build / "as2/view/as2_viewc",
                    build / "fir", build / "linker/swl", probe)

        # EN/RU: Each example runs in a fresh writable namespace / отдельная рабочая область.
        def exercise(case):
            mode, index, intent = case
            key, filename, language, _, _, project = rows[index]
            folder = work / f"{mode[2:]}-{index}-{intent}"
            folder.mkdir()
            name = f"sample{index:02d}-{intent}.as2"
            (folder / name).write_text("trace(42);\n", encoding="ascii")
            if project == "1":
                existing = folder / f"HelpExample-{key}-1"
                existing.mkdir()
                (existing / "sentinel.txt").write_text("existing project", encoding="ascii")

            # EN/RU: Real player with isolated video/audio drivers / штатный плеер.
            def player(connection):
                return ("env", "SDL_VIDEODRIVER=dummy", "SDL_AUDIODRIVER=dummy",
                        "FVM_IDE_LANGUAGE=ru", out / "flashvm/flashvm_styx_player",
                        *connection, mode, "--window")

            # EN/RU: Stock paired Dis application and mounted help / штатная IDE.
            def desktop(connection):
                return (out / "disvm-runtime/disvm", *connection, "--at", "/rpc",
                        "--document", "/" + name, "--", "--native-spawn",
                        mode, package / "desktop-paired.dis")

            expected = (f"PASS help editor {filename}",
                        f"PASS help compile {filename}",
                        f"PASS help {intent} {filename}")
            try:
                paired_exchange(folder, player, desktop, "PASS MovieClip desktop", expected, timeout=120)
                if project == "1":
                    verify_project(package, folder, key)
            except Exception as error:
                print(mode, filename, intent, "FAIL", error, flush=True)
                return False
            print(mode, filename, intent, "PASS", flush=True)
            return True

        cases = [(mode, index, intent)
                 for mode in ("--no-jit", "--jit")
                 for index, row in enumerate(rows)
                 if only is None or only.lower() in (row[1].lower(), row[2])
                 for intent in ("run", "debug")]
        if not cases:
            raise ValueError(f"No matching installed example: {only}")
        with ThreadPoolExecutor(max_workers=jobs) as executor:
            outcomes = list(executor.map(exercise, cases))
        print(f"Help scenarios: {sum(outcomes)}/{len(outcomes)} PASS", flush=True)
        if not all(outcomes):
            raise SystemExit(1)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=lambda p: Path(p).resolve())
    parser.add_argument("build", type=lambda p: Path(p).resolve())
    parser.add_argument("--only", help="Language or exact entry filename")
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    check(args.out, args.build, args.only, args.jobs)
