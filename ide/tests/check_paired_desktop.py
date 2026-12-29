# Copyright (c) 2026 bhgv
"""Check the real desktop over one libstyxrpc session. / Проверка desktop через одну сессию."""

import argparse
import math
import os
from pathlib import Path
from shutil import copy2, copytree
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]  # EN/RU: Repository root / корень проекта.
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
sys.path.insert(0, str(ROOT / "ide"))
from build_paired_view import build_movie
from run import paired_exchange
from paired_overlay_checks import verify_vector_overlays
from paired_drag_checks import verify_local_drag
from paired_raster_checks import verify_mdi, verify_pixels, verify_selection, verify_thumbnails
from paired_svg_checks import (verify_brush_curves, verify_brush_sweep, verify_local_ink,
                               verify_long_brush, verify_merge_drawing, verify_object_id, verify_vector,
                               verify_vector_camera)


# EN: Seed a bounded SVG with line and cubic geometry crossing a fragment boundary.
# RU: Подготовить SVG с линиями и кубической кривой по обе стороны границы фрагмента.
def seed_vector(path, merge=False, dense=False, named=False):
    edge = ""
    hole = ""
    if merge:
        hole = " M 260 94 L 260 121 L 280 121 L 280 94 Z"
    else:
        if dense:
            edge = " ".join(f"L {292 - 232 * index // 480} 280" for index in range(1, 481))
        else:
            edge = " ".join(f"L {60 + 8 * index} 280" for index in range(30))
    outline = f"M 60 80 C 120 30 220 30 292 80 L 292 280 {edge} Z{hole}"
    if merge:
        outline = f"{outline} {outline}"
    other = '<rect id="reserved" x="540" y="130" width="270" height="130" fill="#229955"/>' if named else ""
    path.write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600">'
        f'<path d="{outline}" '
        f'fill="#e04444" stroke="none"/>{other}</svg>',
        encoding="utf-8",
    )


# EN: Compile the AS test source with the same AS2, FIR and SWL pipeline as IDE assets.
# RU: Собрать тест AS тем же трактом AS2, FIR и SWL, что используется для ресурсов IDE.
def compile_movie(args, directory):
    observer = Path(__file__).resolve().with_name("paired-desktop.as")
    scripts = () if args.native_events else (
        observer.with_name("paired-palette.as"), observer.with_name("paired-desktop-panes.as"),
        observer, observer.with_name("paired-desktop-file.as"))
    if args.mdi:
        scripts = (observer.with_name("paired-mdi.as"),)
    if args.stage_resize:
        scripts = (observer.with_name("paired-stage-resize.as"),)
    if args.profile:
        scripts = (observer.with_name("paired-profile.as"),)
    if args.object_ids:
        scripts = (observer.with_name("paired-object-id.as"),)
    return build_movie(directory / "desktop-view.swf", args.as2, args.fir, args.swl, scripts,
                       fps=60 if args.native_events and not args.ink and not args.object_ids else 1)


# EN: Run the original desktop controllers in an isolated module/document directory.
# RU: Запустить исходные контроллеры desktop в отдельном каталоге модулей и документов.
def check(args, directory, movie, mode):
    directory.mkdir()
    for module in args.assets.glob("*.dis"):
        copy2(module, directory / module.name)
    copy2(movie, directory / "desktop-view.swf")
    font = args.assets / "fonts/default.ttf"
    if not font.is_file():
        subprocess.run([sys.executable, ROOT / "ide/assets/fonts/prepare.py", font], check=True)
    (directory / "fonts").mkdir()
    copy2(font, directory / "fonts")
    if args.shell:
        copytree(args.assets / "shell", directory / "shell")
    if args.tutorials:
        copytree(args.assets / "help", directory / "help")
    capture = directory / "scene.ppm"
    if args.editor:
        (directory / "paired-local.b").write_text("include \"sys.m\";\nvalue := 1;\n", encoding="utf-8")
    if args.installed_document:
        (directory / "source Я.b").write_text("seed", encoding="utf-8")
    drawing = directory / "paired-drawing.svg"
    if args.sweep or args.curves or args.long_brush:
        drawing.write_text('<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600"/>', encoding="utf-8")
    elif args.vector or args.camera or args.ink or args.merge or args.overlays or args.object_ids:
        seed_vector(drawing, args.merge, args.overlays, args.object_ids)

    # EN: Add the descriptor or TCP arguments to both native commands.
    # RU: Добавить аргументы дескриптора или TCP к обеим командам.
    def player(connection):
        options = ["--capture", capture] if args.capture else []
        if args.window:
            options.append("--window")
        argv = [args.player, *connection, mode, *options]
        if args.native_events:
            environment = ["env", "LD_PRELOAD=" + os.fspath(args.native_events)]
            if args.installed_document:
                environment.append("FVM_PAIRED_TEST_DOCUMENT=1")
            if args.mdi:
                environment.append("FVM_PAIRED_TEST_MDI=1")
            if args.stage_resize:
                environment.append("FVM_PAIRED_TEST_STAGE_RESIZE=1")
            if args.thumbnails:
                environment.append("FVM_PAIRED_TEST_THUMBNAILS=1")
            if args.overlays:
                environment.append("FVM_PAIRED_TEST_OVERLAYS=1")
            if args.vector:
                environment.append("FVM_PAIRED_TEST_VECTOR=1")
            if args.camera:
                environment.append("FVM_PAIRED_TEST_VECTOR_CAMERA=1")
            if args.drag:
                environment.append("FVM_PAIRED_TEST_LOCAL_DRAG=1")
            if args.chrome:
                environment.append("FVM_PAIRED_TEST_LOCAL_CHROME=1")
            if args.shell:
                environment.append("FVM_PAIRED_TEST_LOCAL_SHELL=1")
            if args.ink:
                environment.append("FVM_PAIRED_TEST_LOCAL_INK=1")
            if args.object_ids:
                environment.append("FVM_PAIRED_TEST_OBJECT_ID=1")
            if args.editor:
                environment.append("FVM_PAIRED_TEST_LOCAL_EDITOR=1")
            if args.tutorials:
                environment.append("FVM_PAIRED_TEST_TUTORIALS=1")
            if args.merge:
                environment.append("FVM_PAIRED_TEST_MERGE_DRAWING=1")
            if args.sweep:
                environment.append("FVM_PAIRED_TEST_BRUSH_SWEEP=1")
            if args.curves or args.long_brush:
                environment.append("FVM_PAIRED_TEST_BRUSH_CURVES=" + ("long" if args.long_brush else "1"))
            return [*environment, *argv]
        if args.profile:
            return ["env", "VM_FUNCTION_PROFILE=1", "STYXRPC_DIAGNOSTICS=1", *argv]
        return argv

    def desktop(connection):
        document = ["--document", "/paired-local.b"] if args.editor else []
        if not args.native_events and not args.profile:
            # EN: Open both editor slots. An empty path starts the welcome page.
            # RU: Открыть оба редактора. Пустой путь запускает приветственную страницу.
            document = ["--new", "/Editor 1.txt"]
        if args.installed_document:
            document = ["--document", "/source Я.b"]
        if args.merge or args.curves or args.long_brush:
            document = ["--document", "/paired-drawing.svg"]
        assets = ["--assets", directory] if args.shell else []
        argv = [args.disvm / "disvm", *connection, "--at", "/rpc", *assets, *document, "--",
                "--native-spawn", mode, "desktop-paired.dis"]
        if args.ink or args.drag or args.chrome or args.editor or args.shell or args.tutorials:
            return ["sh", "-c", 'printf "%s\\n" "$$" > paired-ink-dis.pid; exec "$@"', "paired-ink", *argv]
        return argv

    timeout = 40 if args.native_events else 15
    expected = {"paired-output.txt": "Я🙂paired" if args.native_events else "Яpaired"}
    if args.installed_document:
        expected = {"source Я.b": "menu-seed"}
    if args.mdi:
        timeout = 65
        expected = {"paired-first.txt": "1-Первый", "paired-second.txt": "2-Второй"}
    if args.thumbnails:
        timeout = 80
        expected = {"paired-thumb-first.txt": "1-первая\nстрока один", "paired-thumb-second.txt": "2-вторая\nстрока два"}
    if (args.vector or args.camera or args.merge or args.sweep or args.overlays or
            args.curves or args.long_brush or args.object_ids):
        timeout = 110 if args.camera or args.overlays else 65
        expected = {}
    provider_trace = ()
    if args.mdi:
        provider_trace = ("PASS MDI saved both owners and returned to the first tab",)
    if args.stage_resize:
        expected = {}
        provider_trace = ("PASS Stage reports the initial IDE client area",
                          "PASS Stage.onResize observed the 860x620 client area",
                          "PASS Stage matches the acknowledged IDE viewport")
    if args.profile:
        expected = {}
        provider_trace = ("PASS paired AS2 read the native execution profile and StyxRPC counters",)
    if args.editor:
        expected = {"paired-local.b": 'include "sys.m";\ncode := 1;\n# Я🙂\n'}
        provider_trace = ("PASS AS editor changed its text while Dis was suspended",
                          "PASS workspace field changed while Dis was suspended")
    if args.tutorials:
        expected = {}
        provider_trace = ("PASS Help submenu opened a Markdown lesson with vector SVG artwork",
                          "PASS Help switched to Russian while Dis was suspended",
                          "PASS Help paged to the lesson steps while Dis was suspended")
    if args.vector:
        provider_trace = ("PASS editor title and console text visible before input",
                          "PASS Files palette presented before release", "PASS new SVG shows a blank page and its tools",
                          "PASS SVG toolbar opened Style and edited X in place after toggling magnets and setting zero")
    if args.overlays:
        provider_trace = ("PASS dense node handle moved before release",)
    if args.sweep:
        provider_trace = ("PASS one Undo and Redo for the smoothed brush stroke",)
    if args.long_brush:
        provider_trace = ("PASS long brush released with Save and Quit already queued",)
    if args.object_ids:
        provider_trace = ("PASS named SVG object moved with SDL and requested Save",)
    if args.drag:
        expected = {}
        provider_trace = ("PASS title press presented with Dis suspended and without pointer motion",
                          "PASS six drags driven independently of frame presentation",
                          "PASS local drag: 48 translated frames while Dis was suspended",
                          "PASS 64 additional placements with Dis suspended",
                          "PASS second title press raised the overlapping window before any Dis reply",
                          "PASS shelf drop hid the second capture with Dis suspended",
                          "PASS editor motion followed by window drag and Files palette")
    if args.ink:
        timeout = 100
        expected = {}
        provider_trace = ("PASS local ink drew and canceled while Dis was suspended",
                          "PASS 201 local ink motions before release",
                          "PASS SVG toolbar changed after release with Dis suspended",
                          "PASS AS committed, undid and restored vector ink with Dis suspended",
                          "PASS SVG plus button widened the live brush with Dis suspended",
                          "PASS SVG minus button narrowed the live brush with Dis suspended")
    if args.shell:
        expected = {"shell-ok.txt": "shell-ok\n"}
        provider_trace = ("PASS AS shell line changed with Dis suspended",)
    if args.chrome:
        expected = {}
        provider_trace = ("PASS local palette opened with Dis suspended",
                          "PASS local shelf scrolled with wheel and Dis suspended",
                          "PASS local shelf scrolled by mouse drag",
                          "PASS local shelf scrolled with two fingers",
                          "PASS local table panned with Dis suspended",
                          "PASS local title double click maximized with Dis suspended",
                          "PASS local title double tap restored with Dis suspended")
    try:
        paired_exchange(directory, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                        provider_trace=provider_trace, timeout=timeout, tcp=args.tcp)
    except subprocess.TimeoutExpired as error:
        if not args.mdi:
            raise
        step = max((int(path.stem.removeprefix("mdi-step-")) for path in directory.glob("mdi-step-*.txt")), default=0)
        raise RuntimeError(f"{mode}: no MDI completion after submitting step {step}") from error
    for name, body in expected.items():
        actual = (directory / name).read_bytes()
        if actual != body.encode("utf-8"):
            raise RuntimeError(f"{mode}: {name} did not contain the exact edited UTF-8 text: {actual!r}")
    if args.installed_document:
        header = b"P6\n960 640\n255\n"
        image = capture.read_bytes()
        if not image.startswith(header) or len(image) != len(header) + 960 * 640 * 3:
            raise RuntimeError("installed DesktopIDE did not capture a complete raster")
        print(f"PASS {mode}: installed DesktopIDE rendered and saved the document")
        return None
    if args.stage_resize:
        data = capture.read_bytes()
        header = b"P6\n860 620\n255\n"
        if not data.startswith(header) or len(data) != len(header) + 860 * 620 * 3:
            raise RuntimeError(f"{mode}: Stage resize did not produce the full resized desktop raster")
        print(f"PASS {mode}: Stage follows the native SDL window and the IDE renders the acknowledged size")
        return data
    if args.drag:
        return verify_local_drag(directory, capture, mode)
    if args.chrome or args.shell:
        return None
    if args.tutorials:
        print(f"PASS {mode}: Help submenu, bilingual Markdown, vector diagram and local pagination")
        return None
    if args.editor:
        print(f"PASS {mode}: local editor syntax colors, line numbers, replacement and snapshot save")
        return None
    if args.profile:
        print(f"PASS {mode}: AS2 read the native execution profile and StyxRPC reports")
        return None
    if args.overlays:
        return verify_vector_overlays(drawing, capture)
    if args.camera:
        return verify_vector_camera(drawing, capture)
    if args.ink:
        samples = sorted(map(int, (directory / "paired-ink-latency.txt").read_text(encoding="ascii").splitlines()))
        if len(samples) != 201 or samples[0] < 0:
            raise RuntimeError("missing SDL motion-to-present samples")
        median = samples[len(samples) // 2] / 1000
        p95 = samples[(len(samples) * 95 + 99) // 100 - 1] / 1000
        tool = float((directory / "paired-ink-tool.txt").read_text(encoding="ascii"))
        print(f"{mode}: {len(samples)} local SDL motions to present while Dis was suspended, "
              f"median {median:.2f} ms, p95 {p95:.2f} ms, tool after release {tool:.2f} ms")
        return verify_local_ink(drawing, capture)
    if args.merge:
        return verify_merge_drawing(drawing, capture)
    if args.sweep:
        return verify_brush_sweep(drawing, capture)
    if args.curves:
        return verify_brush_curves(drawing, capture)
    if args.long_brush:
        return verify_long_brush(drawing, capture)
    if args.object_ids:
        verify_object_id(drawing)
        paired_exchange(directory, lambda connection: [args.player, *connection, mode, "--window"],
                        lambda connection: [args.disvm / "disvm", *connection, "--at", "/rpc",
                                            "--document", "/paired-drawing.svg", "--", "--native-spawn",
                                            mode, "desktop-paired.dis"],
                        "PASS MovieClip desktop: independent panes and acknowledged shutdown", tcp=args.tcp)
        print(f"PASS {mode}: ActionScript found the two reopened MovieClips by exact SVG IDs")
        return drawing.read_bytes()
    if args.vector:
        elapsed = float((directory / "paired-files-latency.txt").read_text())
        print(f"{mode}: Files palette visible before release ({elapsed:.2f} ms)")
        return verify_vector(drawing, capture)
    print(f"PASS {mode}: desktop saved the UTF-8 edit on the mounted pair")
    if args.capture:
        if args.thumbnails:
            return verify_thumbnails(capture)
        if args.mdi:
            return verify_mdi(capture)
        if args.native_events:
            return verify_selection(capture)
        return verify_pixels(capture, args.text, args.window)


# EN: Exercise the worker through the packaged Dis VFS and real credited fragments.
# RU: Проверить поток через файловую систему пакета Dis и фрагменты с кредитами.
def check_vector_worker(args, root):
    package, workspace = root / "assets", root / "separate-workspace"
    (package / "fonts").mkdir(parents=True)
    workspace.mkdir()
    for module in ("desktop-paired.dis", "uibridge.dis", "idebulk.dis"):
        copy2(args.disvm / module, package)
    subprocess.run([sys.executable, ROOT / "ide/assets/fonts/prepare.py",
                    package / "fonts/default.ttf"], check=True)
    source = ROOT / "ide/dis/tests/paired-vector-worker.b"
    includes = ("disVM/upstream/module", "disVM/module", "ide/dis/bridge", "ide/dis/app")
    flags = [arg for directory in includes for arg in ("-I", ROOT / directory)]
    subprocess.run((args.disvm / "bootstrap/limbo-bootstrap", *flags, "-o", package / "desktop-ide.dis", source),
                   check=True, timeout=20)
    observer = Path(__file__).resolve().with_name("paired-vector-worker.as")
    build_movie(package / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=1)
    images = []
    for mode in ("--no-jit", "--jit"):
        capture = workspace / (mode[2:] + ".ppm")
        child = subprocess.run((args.disvm / "disvm", "--styx-local-pair", args.player, mode, "--capture", capture,
                                "--", "--at", "/rpc", "--assets", package, "--document", "", "--", "--native-spawn",
                                mode, package / "desktop-paired.dis"),
                               check=True, capture_output=True, text=True, cwd=workspace, timeout=40)
        if "PASS paired worker scene acknowledged" not in child.stdout:
            raise RuntimeError(child.stdout + child.stderr)
        counters = ("native_entries", "interpreter_entries", "compiled_bodies", "gc.workers",
                    "gc.completed", "gc.detached", "gc.released", "gc.omitted_rows")
        phases = ("gc.capture_owner_ms", "gc.capture_owner_max_ms",
                  "gc.commit_owner_ms", "gc.commit_owner_max_ms")
        fields = dict(line.split("=", 1) for line in child.stdout.splitlines() if "=" in line)
        observed = {key: int(fields[key]) for key in counters if key in fields}
        if set(observed) != set(counters) or (mode == "--no-jit" and observed["native_entries"]):
            raise RuntimeError("unexpected FlashVM execution counters: " + child.stdout)
        if observed["gc.workers"] != 2 or not all(observed[key] for key in counters[4:7]):
            raise RuntimeError("background GC did not retire allocations during SVG scene updates: " + child.stdout)
        elapsed = [float(fields[key]) for key in phases]
        if not all(math.isfinite(value) and value >= 0 for value in elapsed):
            raise RuntimeError("invalid FlashVM GC owner timing: " + child.stdout)
        if elapsed[1] > elapsed[0] or elapsed[3] > elapsed[2]:
            raise RuntimeError("GC peak exceeds total owner time: " + child.stdout)
        print(mode, "FlashVM", *(f"{key}={fields[key]}" for key in counters + phases))
        data = capture.read_bytes()
        header = b"P6\n960 640\n255\n"
        if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
            raise RuntimeError("unexpected staged vector raster")
        red = bytes.fromhex("e04444")
        blue = bytes.fromhex("2e78d2")
        body = len(header) + 3 * 960 * 100
        mirror_end = len(header) + 3 * 960 * 69
        if data[body:].count(red) < 1000 or data[body:].count(blue) < 1000:
            raise RuntimeError("both SVG panes must render their own contour")
        if data[len(header):mirror_end].count(blue) < 30:
            raise RuntimeError("the mirror was captured before its vector contour was painted")
        images.append(data)
        print(f"PASS {mode}: two SVG streams queued before painting, both panes and mirror committed")
    if images[0] != images[1]:
        raise RuntimeError("JIT and interpreter produced different vector worker rasters")


# EN: Verify both dispatch modes using installed artifacts or explicit build tools.
# RU: Проверить оба режима исполнения с установленными продуктами или указанными компиляторами.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disvm", type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--installed", action="store_true", help="use the installed application and its sibling VM packages")
    parser.add_argument("--assets", type=lambda path: Path(path).resolve(), help="DesktopIDE bytecode and resources")
    for name in ("player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve())
    parser.add_argument("--capture", action="store_true", help="check pixel output with a raster-enabled player")
    parser.add_argument("--text", action="store_true", help="verify text pixels from the bundled VFS font")
    parser.add_argument("--window", action="store_true", help="open the player window during the run")
    parser.add_argument("--tcp", action="store_true", help="connect both VMs over direct TCP loopback")
    parser.add_argument("--native-events", type=lambda path: Path(path).resolve(),
                        help="load the Linux SDL2 event fixture and exercise the production SWF")
    scenarios = parser.add_mutually_exclusive_group()
    scenarios.add_argument("--profile", action="store_true", help="check the live profile and StyxRPC report with a window")
    scenarios.add_argument("--stage-resize", action="store_true", help="check Stage against the acknowledged SDL viewport")
    scenarios.add_argument("--mdi", action="store_true", help="exercise native resize and MDI in the SDL2 fixture")
    scenarios.add_argument("--thumbnails", action="store_true", help="exercise real shelf and overview navigation")
    scenarios.add_argument("--drag", action="store_true", help="translate a frozen window while Dis is suspended")
    scenarios.add_argument("--chrome", action="store_true", help="exercise the three local desktop controllers")
    scenarios.add_argument("--overlays", action="store_true", help="check touch cancellation and vector overlays")
    scenarios.add_argument("--vector", action="store_true", help="open, edit and save an SVG through the real window")
    scenarios.add_argument("--object-ids", action="store_true", help="name an object and find it from AS after reopening")
    scenarios.add_argument("--camera", action="store_true", help="zoom, draw and reset the paired SVG camera")
    scenarios.add_argument("--ink", action="store_true", help="preview and cancel ink while the test Dis child is suspended")
    scenarios.add_argument("--editor", action="store_true", help="edit locally while the test Dis child is suspended")
    scenarios.add_argument("--shell", action="store_true", help="edit a shell line while the test Dis child is suspended")
    scenarios.add_argument("--tutorials", action="store_true", help="open, switch language and page the native Help window")
    scenarios.add_argument("--merge", action="store_true", help="cut a fill with the brush and move the resulting stroke")
    scenarios.add_argument("--sweep", action="store_true", help="draw one closed vector brush loop with SDL input")
    scenarios.add_argument("--curves", action="store_true", help="exercise curved brush fills and crossing topology")
    scenarios.add_argument("--long-brush", action="store_true", help="save a long brush gesture and quit on release")
    args = parser.parse_args()
    if args.profile and args.native_events:
        parser.error("--profile drives the desktop command lane from an AS2 fixture")
    tools = (args.player, args.as2, args.fir, args.swl)
    if args.assets is None:
        args.assets = args.disvm.parent / "desktop-ide" if args.installed else args.disvm
    if args.installed:
        if args.mdi:
            parser.error("--mdi links a desktop observer and needs the build tools")
        if args.stage_resize:
            parser.error("--stage-resize links a Stage observer and needs the build tools")
        if args.object_ids:
            parser.error("--object-ids links a same-context ActionScript observer and needs the build tools")
        if not args.native_events:
            parser.error("--installed requires --native-events to exercise the production SWF")
        if any(tools):
            parser.error("--installed reads the sibling player without build tool paths")
        args.player = args.disvm.parent / "flashvm/flashvm_styx_player"
    elif not all(tools):
        parser.error("building a test movie requires --player, --as2, --fir and --swl")
    native_scenario = (args.stage_resize or args.mdi or args.thumbnails or args.vector or args.camera or args.ink or args.merge or args.sweep or
                       args.curves or args.long_brush or args.overlays or args.drag or args.chrome or args.editor or
                       args.shell or args.object_ids or args.tutorials)
    if native_scenario and not args.native_events:
        parser.error("the selected desktop scenario requires --native-events")
    args.installed_document = args.installed and not native_scenario
    if args.native_events:
        args.text = args.window = True
    if args.profile:
        args.window = True
    args.capture = args.capture or args.text
    with TemporaryDirectory(prefix="paired-desktop-") as temporary:
        directory = Path(temporary)
        movie = args.assets / "desktop-view.swf" if args.installed else compile_movie(args, directory)
        interpreted = check(args, directory / "interpreter", movie, "--no-jit")
        compiled = check(args, directory / "jit", movie, "--jit")
        if interpreted != compiled:
            raise RuntimeError("JIT and interpreter produced different desktop rasters")
        if args.text and not args.native_events and not args.profile:
            check_vector_worker(args, directory / "worker")


if __name__ == "__main__":
    main()
