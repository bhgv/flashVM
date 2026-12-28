# Copyright (c) 2026 bhgv
"""Edit nested MovieClip drafts, reopen the saved SVG and export SWF 9.
Редактировать черновики MovieClip, переоткрыть сохранённый SVG и экспортировать SWF 9.
"""
import argparse
import base64
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from xml.etree import ElementTree

from check_as3_scene_export import read_movie, records
from check_scene_authoring import picture
from check_paired_run_console import ROOT, paired_exchange
from paired_as3_svg_scenes import NESTED


# EN: Include shared placements, an unplaced timeline, and a static clip.
# RU: Включить размещения символов, неразмещённый таймлайн и статический клип.
def fixture():
    scene = NESTED.replace("L|PulseArt|1\nK|1\n", "M|12|4\nL|PulseArt|1\nK|1|2\n")
    scene = scene.replace("14697540|0|1|~|", "14697540|0|1|00000;10,10|")
    scene = scene.replace("K|2\n", "P|stamp|1|0|0|1|~|M 0 0 L 15 0 L 15 20 L 0 20 Z\nK|2\n", 1)
    return scene.replace("L|Back|1\n", (
        "T|4|Unused|3|unused_link|20|20\nL|Empty|1\nK|1\nE|4\n"
        "G|5|Still|1\nA|0|2267477|0|1|~|M 0 0 L 20 0 L 20 20 L 0 20 Z\n"
        "C|5|4|static_link|20|20|~\nL|Back|1\n"
    ))



# EN: Place a real embedded bitmap in front of one contour in the nested clip.
# RU: Поместить встроенный PNG перед контуром во вложенном клипе.
def mixed_fixture():
    encoded = base64.b64encode(picture()).decode("ascii")
    source = fixture()
    source = source.replace("T|2|Pulse", f"B|6|Pixels|png|96|64|{encoded}\nT|2|Pulse")
    image = "P|pixels|6|0|0|1|~|M 40 4 L 96 4 L 96 58 L 40 58 Z\n"
    return source.replace("P|stamp|", image + "P|stamp|").replace("K|3\n", image + "K|3\n", 1)

def run_paired(args, assets, work, mode, source, marker, replay=None):
    work.mkdir()
    original = work / "Scene.svg"
    original.write_text(source, encoding="utf-8")

    def desktop(connection):
        return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--document", "/Scene.svg",
                "--", "--native-spawn", mode, assets / "desktop-paired.dis")

    def player(connection):
        setting = (f"FVM_LIBRARY_{replay}=1",) if replay else ()
        if "B|6|Pixels|" in source and replay != "STATIC":
            setting += ("FVM_LIBRARY_BITMAP=1",)
        return ("env", "LD_PRELOAD=" + str(args.native_events), *setting, args.player, *connection, mode, "--window")

    paired_exchange(work, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                    (marker,), timeout=25)
    if original.read_bytes() != source.encode():
        raise RuntimeError(f"{mode}: the original SVG changed")


def metadata(source):
    return ElementTree.fromstring(source).find("{http://www.w3.org/2000/svg}metadata").text


# EN: Stage the exact supplied pane modules and compile the model with the matching SDK.
# RU: Скопировать заданные модули окон и собрать модель с соответствующим SDK.
def prepare_model(disvm, limbo, assets, source, modules, test="as3-library-model.b"):
    assets.mkdir()
    for module in modules.glob("*.dis"):
        shutil.copyfile(module, assets / module.name)
    if source:
        (assets / "library.svg").write_text(source, encoding="utf-8")
    model = assets / "library-model.dis"
    subprocess.run((limbo, "-I" + str(disvm.parent / "include/limbo"),
                    "-o", model, ROOT / "ide/tests" / test), check=True, timeout=20)
    return model


# EN: Exercise delayed playback and frame edits against installed AS3 owners on native builders.
# RU: Проверить отложенный просмотр и правки кадров в установленных модулях AS3 на нативной сборке.
def installed_model(out, build):
    disvm = Path(out).resolve() / "disvm-runtime/disvm"
    limbo = Path(build).resolve() / "disvm-runtime/own-limbo/limbo_dis"
    with TemporaryDirectory(prefix="installed-as3-library-") as directory:
        assets = Path(directory) / "assets"
        model = prepare_model(disvm, limbo, assets, mixed_fixture(), Path(out) / "desktop-ide-as3")
        for mode in ("--no-jit", "--jit"):
            subprocess.run((disvm, "--native-spawn", mode, model), cwd=assets, check=True, timeout=120)
            print(f"PASS {mode} installed AS3 first exposure, frame scripts and nested clip history", flush=True)
        assets = Path(directory) / "scope-assets"
        model = prepare_model(disvm, limbo, assets, "", Path(out) / "desktop-ide-as3", "as3-library-scope.b")
        for mode in ("--no-jit", "--jit"):
            subprocess.run((disvm, "--native-spawn", mode, model), cwd=assets, check=True, timeout=30)


# EN: Run the Update transaction on both execution backends, including RV64.
# RU: Выполнить операцию Update в обоих режимах, включая RV64.
def installed_update_model(out, build):
    disvm = Path(out).resolve() / "disvm-runtime/disvm"
    limbo = Path(build).resolve() / "disvm-runtime/own-limbo/limbo_dis"
    with TemporaryDirectory(prefix="installed-as3-update-") as directory:
        assets = Path(directory) / "assets"
        model = prepare_model(disvm, limbo, assets, "", Path(out) / "desktop-ide-as3", "as3-library-update.b")
        for mode in ("--no-jit", "--jit"):
            subprocess.run((disvm, "--native-spawn", mode, model), cwd=assets, check=True, timeout=180)
            print(f"PASS {mode} installed AS3 Update model", flush=True)


# EN: Verify the installed mask projector and SVG round trip in both VM modes.
# RU: Проверить установленные маски слоя и переоткрытие SVG в обоих режимах VM.
def installed_mask_model(out, build):
    disvm = Path(out).resolve() / "disvm-runtime/disvm"
    limbo = Path(build).resolve() / "disvm-runtime/own-limbo/limbo_dis"
    with TemporaryDirectory(prefix="installed-as3-mask-") as directory:
        assets = Path(directory) / "assets"
        model = prepare_model(disvm, limbo, assets, "", Path(out) / "desktop-ide-as3", "as3-layer-masks.b")
        for mode in ("--no-jit", "--jit"):
            subprocess.run((disvm, "--native-spawn", mode, model), cwd=assets, check=True, timeout=60)
            print(f"PASS {mode} installed AS3 layer mask model", flush=True)


# EN: Replay the selected fixture against the paired desktop and check the exported scene.
# RU: Проиграть выбранный пример в парной IDE и проверить экспорт сцены.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events", "limbo"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--bitmap", action="store_true", help="exercise the nested bitmap and its paint order")
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    source = mixed_fixture() if args.bitmap else fixture()
    with TemporaryDirectory(prefix="paired-as3-library-") as directory:
        root = Path(directory)
        assets = root / "assets"
        model = prepare_model(args.disvm, args.limbo, assets, source, args.disvm.parent)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        prior = None
        export_source = None
        for mode in ("--no-jit", "--jit"):
            subprocess.run((args.disvm, "--native-spawn", mode, model), cwd=assets, check=True, timeout=45)
            build = ("--no-jit",) if mode == "--no-jit" else ()
            subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                            "--disvm", args.disvm, *build), check=True, timeout=30)
            work = root / (mode[2:] + "-edit")
            run_paired(args, assets, work, mode, source, "PASS native library retained edited child artwork and keys")
            saved = (work / "Saved.svg").read_text(encoding="utf-8")
            rows = metadata(saved)
            new_paths = [line for line in rows.splitlines() if line.startswith("P|~|0|")]
            if len(new_paths) != 1:
                raise RuntimeError(f"{mode}: unexpected paths in the edited key")
            expected = metadata(source)
            first, next_key = expected.index("K|2\n"), expected.index("K|3\n")
            expected = (expected[:first] + new_paths[0] + "\nK|3\nK|4\n" +
                        expected[first + len("K|2\n"):next_key] + expected[next_key + len("K|3\n"):])
            if rows != expected:
                raise RuntimeError(f"{mode}: unrelated scene records changed:\n{rows}")
            if args.bitmap:
                image = ElementTree.fromstring(saved).find("{http://www.w3.org/2000/svg}image")
                if image is None or base64.b64decode(image.attrib["href"].partition(",")[2]) != picture():
                    raise RuntimeError(f"{mode}: the saved first-frame SVG cover lost its bitmap")
            # EN/RU: Compare exports of identical authored bytes, independent of SDL stroke timing.
            # Сравнивать экспорт одних и тех же байтов независимо от времени событий штриха SDL.
            if export_source is None:
                export_source = saved
            work = root / (mode[2:] + "-reopen")
            run_paired(args, assets, work, mode, export_source,
                       "PASS reopened library timeline and exported its original scene to SWF 9", replay="REOPEN")
            swf, body, offset = read_movie(work / "Library.swf", 4, 9)
            tags = list(records(body, offset))
            classes = [data for tag, data in tags if tag == 76]
            expected_classes = [b"\x01\0\0\0VectorScene\0", b"\x01\0\x02\0VectorClip2\0"]
            if (classes != expected_classes or sum(tag == 82 for tag, _ in tags) != len(expected_classes)
                    or sum(tag == 39 for tag, _ in tags) != 4):
                raise RuntimeError(f"{mode}: exported film lost a definition or generated an unauthored stop")
            if args.bitmap and not any(tag == 21 and data[2:] == picture() for tag, data in tags):
                raise RuntimeError(f"{mode}: export did not retain the embedded PNG bytes")
            if prior is not None and swf != prior:
                raise RuntimeError("SWF 9 bytes differ between the interpreter and JIT")
            static_work = root / (mode[2:] + "-static")
            run_paired(args, assets, static_work, mode, source,
                       "PASS native library retained edited static clip artwork", replay="STATIC")
            revised = metadata((static_work / "Saved.svg").read_text(encoding="utf-8"))
            before_group, _, after_group = metadata(source).partition("G|5|Still|1\n")
            before_linkage = after_group[:after_group.index("C|5|")]
            expected_start = before_group + "G|5|Still|2\n" + before_linkage
            expected_end = after_group[len(before_linkage):]
            extra = revised[len(expected_start):-len(expected_end)]
            if (not revised.startswith(expected_start) or not revised.endswith(expected_end)
                    or not extra.startswith("A|0|") or extra.count("\n") != 1):
                raise RuntimeError(f"{mode}: editing the static clip altered its identity or siblings")
            prior = swf
            print(f"PASS {mode}: nested and static clip artwork, exact SVG merge and SWF 9 export", flush=True)


if __name__ == "__main__":
    main()
