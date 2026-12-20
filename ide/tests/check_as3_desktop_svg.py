# Copyright (c) 2026 bhgv
"""Open SVG through the stock Dis file service in both FlashVM engines.
Открыть SVG через штатную службу файлов Dis в обоих режимах FlashVM.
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

from check_paired_run_console import ROOT, paired_exchange
from check_as3_scene_export import verify_mixed_movie, verify_nested_movie, verify_tween_movie
from check_scene_authoring import picture
from paired_as3_svg_scenes import NESTED, SCENE, TWEEN, TWEEN_RESAMPLED, mixed_scene, scripted_scene

FIRST = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600">
  <rect x="140" y="100" width="530" height="320" fill="#e18437"/>
  <path d="M 75 250 C 75 80 350 80 350 250 Q 200 440 75 250 Z" fill="#741ee9"/>
</svg>
"""  # EN/RU: Distinct straight and curved paths / различимые прямые и кривые контуры.
SECOND = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600">
  <rect x="175" y="120" width="390" height="360" fill="#19bd85"/>
</svg>
"""  # EN/RU: Different document identity and color / другой документ и заливка.

PAINT = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600">
  <path fill="#e02020" stroke="#20e020" stroke-width="24" data-flashvm-painted="1"
        fill-opacity="0.5" stroke-opacity="0.5" d="M 150 150 L 650 150 L 650 450 L 150 450 Z"/>
  <defs><linearGradient id="flashvm:fill1"><stop offset="0" stop-color="#2030e0"/>
  <stop offset="1" stop-color="#e030d0"/></linearGradient></defs>
  <path fill="url(#flashvm:fill1)" stroke="none" data-flashvm-painted="1"
        d="M 710 180 L 930 180 L 930 380 L 710 380 Z"/>
</svg>
"""  # EN/RU: Independent SVG fill and stroke paint / раздельное оформление заливки и штриха.


NODES = """<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600">
  <path fill="#e18437" stroke="none" d="M 150 150 L 650 150 L 650 450 L 150 450 Z"/>
</svg>
"""  # EN/RU: Adjacent anchors on a visible edge / соседние вершины на видимом ребре.


# EN: Build the AS3 desktop with DisVM and exercise the real player and file service.
# RU: Собрать рабочий стол AS3 с помощью DisVM и проверить штатные плеер и файловую службу.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    scenarios = parser.add_mutually_exclusive_group()
    scenarios.add_argument("--figures", action="store_true", help="author and verify rectangles, ellipses and lines")
    scenarios.add_argument("--paint", action="store_true", help="verify independent SVG colors and opacity")
    scenarios.add_argument("--export-scripts", action="store_true", help="compile root and clip frame code and linked buttons")
    scenarios.add_argument("--mixed-assets", action="store_true", help="test and export a bitmap and vector group")
    scenarios.add_argument("--test-object-as3", action="store_true", help="run the AS3 variant on a placed SVG MovieClip")
    scenarios.add_argument("--workspace-shelf", action="store_true", help="fit, normalize, dock and restore through the shelf")
    scenarios.add_argument("--export-resampled", action="store_true", help="export a tween with unequal contour spans")
    scenarios.add_argument("--export-tweens", action="store_true", help="export and check interpolated vector frames")
    scenarios.add_argument("--export", action="store_true", help="export and check a nested vector movie")
    scenarios.add_argument("--tweens", action="store_true", help="scrub motion and shape interpolation")
    scenarios.add_argument("--nested", action="store_true", help="scrub and play nested vector symbols")
    scenarios.add_argument("--timeline", action="store_true", help="scrub a layered vector scene")
    scenarios.add_argument("--structure", action="store_true", help="reorder and lock SVG scene layers")
    scenarios.add_argument("--key-drag", action="store_true", help="drag SVG keys across the timeline grid")
    scenarios.add_argument("--keys", action="store_true", help="author and reopen SVG scene keys")
    scenarios.add_argument("--layers", action="store_true", help="author and reopen SVG layer visibility")
    scenarios.add_argument("--appearance", action="store_true", help="enter all exact selected SVG paint values")
    scenarios.add_argument("--colors", action="store_true", help="edit selected SVG colors and the gradient endpoint")
    scenarios.add_argument("--opacity", action="store_true", help="edit fill and stroke opacity and verify history")
    scenarios.add_argument("--nodes", action="store_true", help="convert the span between two selected anchors")
    parser.add_argument("--movie-check", type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    args.export_tweens = args.export_tweens or args.export_resampled
    args.tweens = args.tweens or args.export_tweens
    args.mixed_assets = args.mixed_assets or args.test_object_as3
    args.timeline = args.timeline or args.workspace_shelf
    tween = TWEEN_RESAMPLED if args.export_resampled else TWEEN
    args.export = args.export or args.export_scripts
    nested = scripted_scene() if args.export_scripts else NESTED
    keys_scene = SCENE.replace("L|Back|1\n", "L|Back|1|1\n")
    mixed = mixed_scene(base64.b64encode(picture()).decode("ascii"), args.test_object_as3) if args.mixed_assets else ""
    drag_scene = keys_scene.replace("M|4|4", "M|4|26")
    structure_scene = SCENE.replace("M 520 150 L 830 150 L 830 450 L 520 450 Z",
                                    "M 190 190 L 390 190 L 390 410 L 190 410 Z")
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-svg-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            work.mkdir()
            (work / "Контур.svg").write_text(FIRST, encoding="utf-8")
            (work / "other.svg").write_text(SECOND, encoding="utf-8")
            if args.paint or args.opacity or args.colors or args.appearance:
                (work / "Styled.svg").write_text(PAINT, encoding="utf-8")
            if args.timeline or args.layers or args.keys or args.structure or args.key_drag or args.nested or args.export or args.tweens or args.mixed_assets:
                scene = structure_scene if args.structure else drag_scene if args.key_drag else keys_scene if args.keys else SCENE
                if args.nested or args.export:
                    scene = nested
                if args.tweens:
                    scene = tween
                if args.mixed_assets:
                    scene = mixed
                if args.export or args.export_tweens or args.mixed_assets:
                    (work / "Taken.swf").write_bytes(b"keep existing contents")
                (work / "Scene.svg").write_text(scene, encoding="utf-8")
            if args.nodes:
                (work / "Nodes.svg").write_text(NODES, encoding="utf-8")
            blank = work / "Фигуры.svg"
            build = ("--no-jit",) if mode == "--no-jit" else ()
            subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                            "--disvm", args.disvm, *build), check=True, timeout=30)

            def desktop(connection, document_path=None):
                document = ("--document", document_path or "/Styled.svg") if args.paint or args.opacity or args.colors or args.appearance else ()
                if args.timeline or args.layers or args.keys or args.structure or args.key_drag or args.nested or args.export or args.tweens or args.mixed_assets:
                    document = ("--document", document_path or "/Scene.svg")
                if args.nodes:
                    document = ("--document", "/Nodes.svg")
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, *document, "--",
                        "--native-spawn", mode, assets / "desktop-paired.dis")

            def player(connection, reopen=False):
                scenario = ("FVM_PAIRED_TEST_AS3_FIGURES=1",) if args.figures else ()
                if args.paint or args.opacity:
                    scenario = ("FVM_PAIRED_TEST_AS3_PAINT=1",)
                    if args.opacity and not reopen:
                        scenario = ("FVM_PAIRED_TEST_AS3_OPACITY=1",)
                    if reopen:
                        scenario += ("FVM_PAIRED_TEST_AS3_REOPEN_PAINT=" + ("edited" if args.opacity else "initial"),)
                if args.colors:
                    scenario = ("FVM_PAIRED_TEST_AS3_COLORS=1",)
                if args.appearance:
                    scenario = ("FVM_PAIRED_TEST_AS3_APPEARANCE=1",)
                if args.timeline or args.nested or args.export or args.tweens or args.mixed_assets:
                    scenario = ("FVM_PAIRED_TEST_AS3_TIMELINE=1",)
                    if args.workspace_shelf:
                        scenario += ("FVM_PAIRED_TEST_WORKSPACE_SHELF=1",)
                    if args.nested or args.export:
                        scenario += ("FVM_PAIRED_TEST_NESTED=1",)
                    if args.export or args.export_tweens:
                        scenario += ("FVM_PAIRED_TEST_SCENE_EXPORT=1",)
                    if args.tweens:
                        scenario += ("FVM_PAIRED_TEST_TWEENS=1",)
                    if args.mixed_assets:
                        scenario += ("FVM_PAIRED_TEST_MIXED_ASSETS=1",)
                    if args.test_object_as3:
                        scenario += ("FVM_PAIRED_TEST_OBJECT_AS3=1",)
                if args.layers:
                    scenario = ("FVM_PAIRED_TEST_AS3_LAYERS=1",)
                    if reopen:
                        scenario += ("FVM_PAIRED_TEST_REOPEN_LAYERS=1",)
                if args.structure:
                    scenario = ("FVM_PAIRED_TEST_AS3_STRUCTURE=1",)
                    if reopen:
                        scenario += ("FVM_PAIRED_TEST_REOPEN_STRUCTURE=1",)
                if args.keys or args.key_drag:
                    scenario = ("FVM_PAIRED_TEST_AS3_KEYS=1",)
                    if args.key_drag:
                        scenario += ("FVM_PAIRED_TEST_KEY_DRAG=1",)
                        if reopen:
                            scenario += ("FVM_PAIRED_TEST_REOPEN_KEY_DRAG=1",)
                    elif reopen:
                        scenario += ("FVM_PAIRED_TEST_REOPEN_KEYS=1",)
                if args.nodes:
                    scenario = ("FVM_PAIRED_TEST_AS3_NODES=1",)
                return ("env", "LD_PRELOAD=" + str(args.native_events), *scenario, args.player, *connection,
                        mode, "--window")

            if args.workspace_shelf:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS workspace shelf displayed two zoom controls in one row and a live readout",
                                 "PASS workspace shelf fitted a frame and reset scale and position",
                                 "PASS workspace shelf minimized and restored the open scene"), timeout=25)
                if (work / "Scene.svg").read_bytes() != SCENE.encode():
                    raise RuntimeError(f"{mode}: workspace controls changed the SVG")
                print(f"PASS {mode}: right shelf camera and window controls", flush=True)
                continue

            if args.tweens and not args.export_tweens:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 rendered the motion and shape tween midpoints",), timeout=25)
                if (work / "Краска.svg").read_bytes() != tween.encode():
                    raise RuntimeError(f"{mode}: sampling a tween changed the SVG")
                print(f"PASS {mode}: motion and shape sampling preserved the scene", flush=True)
                continue

            if args.export or args.export_tweens or args.mixed_assets:
                markers = ("PASS AS3 exported a new SWF after refusing to overwrite the previous file",)
                if args.export_tweens:
                    markers += ("PASS AS3 rendered the motion and shape tween midpoints",)
                if args.test_object_as3:
                    markers += ("PASS right shelf switched from desktop XML back to the selected scene",
                                "PASS Test AS3 rendered the placed MovieClip script")
                elif args.mixed_assets:
                    markers += ("PASS AS3 played the linked bitmap and vector group in Test SWF",)
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                markers, timeout=25)
                if (work / "Taken.swf").read_bytes() != b"keep existing contents":
                    raise RuntimeError(f"{mode}: Export replaced an existing file")
                fixture = mixed if args.mixed_assets else tween if args.export_tweens else nested
                if (work / "Scene.svg").read_bytes() != fixture.encode():
                    raise RuntimeError(f"{mode}: exporting changed the editable SVG")
                movie = work / "Экспорт.swf"
                validator = verify_mixed_movie if args.mixed_assets else verify_tween_movie if args.export_tweens else verify_nested_movie
                packed = validator(movie, 9) if args.test_object_as3 else validator(movie)
                if args.movie_check:
                    kind = "nested-vector"
                    if args.mixed_assets:
                        kind = "mixed-vector"
                    elif args.export_tweens:
                        kind = "tween-vector"
                    elif args.export_scripts:
                        kind = "scripted-vector"
                    subprocess.run((args.movie_check, movie, mode, kind), check=True, timeout=30)
                if mode == "--no-jit":
                    interpreted_movie = packed
                elif packed != interpreted_movie:
                    raise RuntimeError("interpreter and JIT exported different movies")
                print(f"PASS {mode}: validated exported SWF and exclusive creation", flush=True)
                continue

            if args.nested:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 scrubbed red, shared green, blank and looped frames of a nested MovieClip",
                                 "PASS AS3 playback used the nested MovieClip clock"), timeout=25)
                if (work / "Краска.svg").read_bytes() != NESTED.encode():
                    raise RuntimeError(f"{mode}: nested playback changed the saved scene")
                print(f"PASS {mode}: nested MovieClip playback, vector definition and byte-exact Save As", flush=True)
                continue

            if args.timeline:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 scrubbed held SVG exposures across two visible layers and a hidden layer",
                                 "PASS AS3 showed and removed the adjacent key overlays",
                                 "PASS AS3 played the held SVG exposures and stopped at the last frame",
                                 "PASS AS3 restarted and paused the held SVG exposures"),
                                timeout=25)
                if (work / "Сцена.svg").read_bytes() != SCENE.encode():
                    raise RuntimeError(f"{mode}: stepping the scene changed its saved metadata or cover")
                print(f"PASS {mode}: scene exposure, hidden layers and byte-exact Save As", flush=True)
                continue

            if args.structure:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 reordered, inserted and locked layers with history",
                                 "PASS AS3 rejected a duplicate layer name, renamed the layer and checked deletion history"),
                                timeout=25)
                root_svg = ElementTree.parse(work / "Краска.svg").getroot()
                metadata = root_svg.find("{*}metadata")
                original = ElementTree.fromstring(structure_scene).find("{*}metadata").text
                back = original.index("L|Back|1")
                front = original.index("L|Front|1")
                hidden = original.index("L|Hidden|0")
                expected = (original[:back] + original[front:hidden] + "L|Middle|1\nK|1\n" + original[hidden:])
                if metadata is None or metadata.text != expected:
                    raise RuntimeError(f"{mode}: the saved scene has unexpected layer rows")
                if [path.get("id") for path in root_svg.findall("{*}path")] != ["mark"]:
                    raise RuntimeError(f"{mode}: the first-frame cover has the wrong layer order")
                paired_exchange(work, lambda connection: player(connection, True),
                                lambda connection: desktop(connection, "/Краска.svg"),
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 reopened the reordered scene",), timeout=25)
                print(f"PASS {mode}: layer order, lock, rename, delete, history and reopened cover", flush=True)
                continue

            if args.key_drag:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 key preview refused an occupied frame and cancelled with Escape",
                                 "PASS AS3 moved and copied the key by drag with Undo and Redo",
                                 "PASS AS3 copied frame one across pages and moved the copy back"), timeout=40)
                root_svg = ElementTree.parse(work / "Краска.svg").getroot()
                metadata = root_svg.find("{*}metadata")
                green = next(row for row in drag_scene.splitlines() if row.startswith("P|mark|0|2267477|"))
                expected = drag_scene.replace("K|3\n", f"K|2\n{green}\nK|6\n")
                red = next(row for row in drag_scene.splitlines() if row.startswith("P|mark|0|14697540|"))
                expected = expected.replace("L|Hidden|0", f"K|8\n{red}\nL|Hidden|0")
                if metadata is None or metadata.text != ElementTree.fromstring(expected).find("{*}metadata").text:
                    raise RuntimeError(f"{mode}: the saved scene has unexpected dragged keys or labels")
                paired_exchange(work, lambda connection: player(connection, True),
                                lambda connection: desktop(connection, "/Краска.svg"),
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 reopened the dragged key exposures",), timeout=25)
                print(f"PASS {mode}: timeline drag preview, refusal, cancellation, move, copy and reopening", flush=True)
                continue

            if args.keys:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 inserted, cleared, removed and restored a scene key",
                                 "PASS AS3 moved and duplicated a key while its frame label stayed at frame three"),
                                timeout=25)
                root_svg = ElementTree.parse(work / "Краска.svg").getroot()
                metadata = root_svg.find("{*}metadata")
                green = next(row for row in keys_scene.splitlines() if row.startswith("P|mark|0|2267477|"))
                expected_svg = keys_scene.replace("K|3\n", f"K|2\n{green}\nK|3\n")
                expected_svg = expected_svg.replace("L|Hidden|0", "K|4\nL|Hidden|0")
                expected_metadata = ElementTree.fromstring(expected_svg).find("{*}metadata")
                if metadata is None or metadata.text != expected_metadata.text:
                    raise RuntimeError(f"{mode}: the saved scene has unexpected key rows")
                paths = root_svg.findall("{*}path")
                if {path.get("id") for path in paths} != {"base", "mark"}:
                    raise RuntimeError(f"{mode}: a last-frame key changed the first-frame cover")
                paired_exchange(work, lambda connection: player(connection, True),
                                lambda connection: desktop(connection, "/Краска.svg"),
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 reopened the saved blank exposure",), timeout=25)
                print(f"PASS {mode}: timeline key editing, history, saved cover and reopening", flush=True)
                continue

            if args.layers:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 toggled layer visibility and verified Undo and Redo",), timeout=25)
                root_svg = ElementTree.parse(work / "Краска.svg").getroot()
                metadata = root_svg.find("{*}metadata")
                expected_svg = SCENE.replace("L|Front|1", "L|Front|0").replace("L|Hidden|0", "L|Hidden|1")
                expected_metadata = ElementTree.fromstring(expected_svg).find("{*}metadata")
                if metadata is None or metadata.text != expected_metadata.text:
                    raise RuntimeError(f"{mode}: the saved scene changed rows other than visibility flags")
                paths = root_svg.findall("{*}path")
                if {path.get("id") for path in paths} != {"base", "hidden"}:
                    raise RuntimeError(f"{mode}: Save As kept the wrong scene cover")
                paired_exchange(work, lambda connection: player(connection, True),
                                lambda connection: desktop(connection, "/Краска.svg"),
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 reopened the saved layer visibility",), timeout=25)
                print(f"PASS {mode}: layer visibility, history, saved cover and reopening", flush=True)
                continue

            if args.appearance:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 refused inconsistent exact paint and kept the prompt open",
                                 "PASS AS3 applied all exact paint fields as one undoable edit"), timeout=25)
                root_svg = ElementTree.parse(work / "Краска.svg").getroot()
                paths = root_svg.findall("{*}path")
                if len(paths) != 2:
                    raise RuntimeError(f"{mode}: expected both paths in the saved document")
                shape = paths[0]
                fields = tuple(shape.get(name) for name in
                               ("stroke", "stroke-width", "fill-opacity", "stroke-opacity"))
                if fields != ("#aabbcc", "17", "0.75", "0.25"):
                    raise RuntimeError(f"{mode}: incorrect exact appearance fields {fields}")
                gradients = root_svg.findall(".//{*}linearGradient")
                colors = {g.get("id"): [stop.get("stop-color") for stop in g] for g in gradients}
                if (colors.get(shape.get("fill", "")[5:-1]) != ["#123456", "#89abcd"] or
                    colors.get(paths[1].get("fill", "")[5:-1]) != ["#2030e0", "#e030d0"]):
                    raise RuntimeError(f"{mode}: SVG did not retain both independent gradients")
                print(f"PASS {mode}: exact paint, refusal, history and Save As", flush=True)
                continue

            if args.colors:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 edited fill, stroke and gradient swatches on the selected shape",), timeout=25)
                root_svg = ElementTree.parse(work / "Краска.svg").getroot()
                paths = root_svg.findall("{*}path")
                if len(paths) != 2 or paths[0].get("stroke") != "#f0b323":
                    raise RuntimeError(f"{mode}: selected SVG stroke color did not survive Save As")
                gradients = root_svg.findall(".//{*}linearGradient")
                colors = {g.get("id"): [stop.get("stop-color") for stop in g] for g in gradients}
                if (colors.get(paths[0].get("fill", "")[5:-1]) != ["#245ac4", "#9933bb"] or
                    colors.get(paths[1].get("fill", "")[5:-1]) != ["#2030e0", "#e030d0"]):
                    raise RuntimeError(f"{mode}: SVG did not retain both independent gradients")
                print(f"PASS {mode}: separate fill, stroke and gradient colors survived Save As", flush=True)
                continue

            if args.paint or args.opacity:
                painted = ("PASS AS3 changed fill and stroke opacity independently and verified Undo and Redo"
                           if args.opacity else "PASS AS3 rendered independent SVG alpha and a linear gradient")
                painted_markers = (painted,)
                if args.opacity:
                    painted_markers += ("PASS AS3 cut and pasted the styled SVG path through the session clipboard",)
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                painted_markers, timeout=25)
                root_svg = ElementTree.parse(work / "Краска.svg").getroot()
                paths = root_svg.findall("{*}path")
                if len(paths) != 2:
                    raise RuntimeError(f"{mode}: the saved native SVG lost a styled path")
                shape = next((path for path in paths if path.get("fill") == "#e02020"), None)
                if shape is None or shape.get("d", "").split() != "M 150 150 L 650 150 L 650 450 L 150 450 Z".split():
                    raise RuntimeError(f"{mode}: the saved native SVG lost the solid shape's geometry")
                paint = (shape.get("fill"), shape.get("stroke"), shape.get("stroke-width"),
                         float(shape.get("fill-opacity", "1")), float(shape.get("stroke-opacity", "1")))
                alphas = (0.4, 0.6) if args.opacity else (0.5, 0.5)
                if paint != ("#e02020", "#20e020", "24", *alphas):
                    raise RuntimeError(f"{mode}: the saved native SVG lost its independent paint")
                stops = [stop.get("stop-color") for stop in root_svg.findall(".//{*}linearGradient/{*}stop")]
                if stops != ["#2030e0", "#e030d0"] or not any(path.get("fill", "").startswith("url(#") for path in paths):
                    raise RuntimeError(f"{mode}: the saved native SVG lost its linear gradient")
                paired_exchange(work, lambda connection: player(connection, True),
                                lambda connection: desktop(connection, "/Краска.svg"),
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 reopened the saved translucent and gradient paths",), timeout=25)
                summary = ("styled SVG survived history, Cut/Paste, Save As and reopening"
                           if args.opacity else "stroke and fill paint rendered, saved and reopened")
                print(f"PASS {mode}: {summary}", flush=True)
                continue

            if args.nodes:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 converted the span between two selected anchors",), timeout=25)
                node_svg = ElementTree.parse(work / "Nodes.svg").getroot()
                path = node_svg.find("{*}path")
                if path is None or path.get("d", "").split() != (
                    "M 150 150 C 316 150 483 150 650 150 L 650 450 L 150 450 Z".split()
                ):
                    raise RuntimeError(f"{mode}: the saved path lost the cubic span: {(work / 'Nodes.svg').read_text()}")
                print(f"PASS {mode}: native SVG saved the converted span between both selected anchors", flush=True)
                continue

            if args.figures:
                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 created a new SVG with the Files menu",
                                 "PASS AS3 authored a rectangle through the SVG pane",
                                 "PASS AS3 authored an ellipse through the SVG pane",
                                 "PASS AS3 undid and restored the ellipse independently of the rectangle",
                                 "PASS AS3 confirmed and cleared the native closed-figure fill",
                                 "PASS AS3 continued the line from its previous endpoint",
                                 "PASS AS3 finished the polyline and drew a separate line",
                                 "PASS AS3 previewed and cancelled the outline while the drag was held",
                                 "PASS AS3 previewed resizing about the opposite selection corner",
                                 "PASS AS3 previewed rotation around the selected outline center",
                                 "PASS AS3 cancelled both provisional transforms before the SVG save",
                                 "PASS AS3 selected and moved the rectangle",
                                 "PASS AS3 previewed the anchor while the node drag was held",
                                 "PASS AS3 moved the selected rectangle node",
                                 "PASS AS3 deleted one selected anchor from the vector contour",
                                 "PASS AS3 restored the deleted anchor with Undo"), timeout=25)
                verify_figures(blank, mode)
                continue

            paired_exchange(work, player, desktop,
                            "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            ("PASS AS3 rendered straight and curved SVG paths",
                             "PASS AS3 committed a native SVG brush stroke",
                             "PASS AS3 undid and restored the SVG brush stroke",
                             "PASS AS3 refreshed the live shelf thumbnail after drawing, Undo and Redo",
                             "PASS AS3 reopened the saved SVG with the stroke",
                             "PASS AS3 replaced the closed SVG window geometry and copied its shelf thumbnail",
                             "PASS AS3 restored the SVG using its thumbnail",
                             "PASS AS3 zoomed the SVG window with Ctrl-wheel and restored its fill area",
                             "PASS AS3 zoomed the desktop with Ctrl-wheel while the rail stayed fixed",
                             "PASS AS3 pinched the table in both directions and cancelled the provisional single-finger drag",
                             "PASS AS3 selected Pen via the committed SVG tools",
                             "PASS AS3 switched the same document back to Brush"), timeout=25)
            saved = ElementTree.parse(work / "Копия.svg").getroot()
            colors = {value.lower() for shape in saved.iter() for value in shape.attrib.values()}
            if not {"#e18437", "#741ee9", "#245ac4"} <= colors:
                raise RuntimeError(f"{mode}: saved SVG lost an authored fill")
            pen = ElementTree.parse(work / "Перо.svg").getroot()
            if not any(shape.get("stroke") == "#e04444" and shape.get("stroke-width") == "9" and
                       "Q " in shape.get("d", "") for shape in pen.iter()):
                raise RuntimeError(f"{mode}: saved Pen stroke lacks the selected color, width or quadratic centerline")
            print(f"PASS {mode}: separate native SVG owners rendered by the AS3 desktop", flush=True)


# EN: Check the elementary figures and line chains written by the ordinary Save command.
# RU: Проверить простые фигуры и ломаные, записанные штатной командой Save.
def verify_figures(path, mode):
    shapes = list(ElementTree.parse(path).getroot().findall("{http://www.w3.org/2000/svg}path"))
    if len(shapes) != 4 or shapes[1].get("fill") != "#245ac4":
        raise RuntimeError(f"{mode}: expected four paths including a filled blue ellipse")
    if any(shapes[index].get("fill") != "none" or shapes[index].get("stroke") != "#245ac4"
           or shapes[index].get("stroke-width") != "1" for index in (0, 2, 3)):
        raise RuntimeError(f"{mode}: expected the rectangle and the two lines to retain the selected outline")
    paths = [shape.get("d", "") for shape in shapes]
    if (paths[0].count("L ") != 4 or paths[1].count("C ") != 4 or
            paths[2].count("L ") != 2 or paths[3].count("L ") != 1):
        raise RuntimeError(f"{mode}: expected a rectangle, an ellipse, a connected polyline and a separate segment")
    vertices = paths[0].split()
    if int(vertices[2]) >= int(vertices[8]) or int(vertices[1]) >= int(vertices[13]):
        raise RuntimeError(f"{mode}: moved node did not change both coordinates of the saved outline")
    if any(int(vertices[4 + axis]) != (int(vertices[1 + axis]) + int(vertices[7 + axis])) // 2
           for axis in (0, 1)):
        raise RuntimeError(f"{mode}: added node did not split the saved edge at its midpoint")
    print(f"PASS {mode}: native SVG figures with a moved and an inserted node saved from AS3", flush=True)


if __name__ == "__main__":
    main()
