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
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]  # EN/RU: Repository root / корень проекта.
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
sys.path.insert(0, str(ROOT / "ide"))
from build_paired_view import build_movie
from run import paired_exchange
from paired_overlay_checks import verify_vector_overlays
from paired_drag_checks import verify_local_drag


# EN: Seed a bounded SVG with line and cubic geometry crossing a fragment boundary.
# RU: Подготовить SVG с линиями и кубической кривой по обе стороны границы фрагмента.
def seed_vector(path, merge=False, dense=False):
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
    path.write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600">'
        f'<path d="{outline}" '
        'fill="#e04444" stroke="none"/></svg>',
        encoding="utf-8",
    )


# EN: Compile the AS test source with the same AS2, FIR and SWL pipeline as IDE assets.
# RU: Собрать тест AS тем же трактом AS2, FIR и SWL, что используется для ресурсов IDE.
def compile_movie(args, directory):
    observer = Path(__file__).resolve().with_name("paired-desktop.as")
    scripts = () if args.native_events else (observer.with_name("paired-palette.as"), observer)
    if args.profile:
        scripts = (observer.with_name("paired-profile.as"),)
    return build_movie(directory / "desktop-view.swf", args.as2, args.fir, args.swl, scripts,
                       fps=60 if args.native_events else 1)


# EN: Run the original desktop controllers in an isolated module/document directory.
# RU: Запустить исходные контроллеры desktop в отдельном каталоге модулей и документов.
def check(args, directory, movie, mode):
    directory.mkdir()
    for module in args.disvm.glob("*.dis"):
        copy2(module, directory / module.name)
    copy2(movie, directory / "desktop-view.swf")
    if args.text:
        font_root = args.disvm if getattr(args, "installed", False) else ROOT / "ide/assets"
        (directory / "fonts").mkdir()
        copy2(font_root / "fonts/NotoSansMono-Regular.ttf", directory / "fonts")
    if args.shell:
        copytree(args.disvm / "shell", directory / "shell")
    capture = directory / "scene.ppm"
    if args.editor:
        (directory / "paired-local.b").write_text("include \"sys.m\";\nvalue := 1;\n", encoding="utf-8")
    drawing = directory / "paired-drawing.svg"
    if args.sweep or args.curves:
        drawing.write_text('<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600"/>', encoding="utf-8")
    elif args.vector or args.camera or args.ink or args.merge or args.overlays:
        seed_vector(drawing, args.merge, args.overlays)

    # EN: Add the descriptor or TCP arguments to both native commands.
    # RU: Добавить аргументы дескриптора или TCP к обеим командам.
    def player(connection):
        options = ["--capture", capture] if args.capture else []
        if args.window:
            options.append("--window")
        argv = [args.player, *connection, mode, *options]
        if args.native_events:
            environment = ["env", "LD_PRELOAD=" + os.fspath(args.native_events)]
            if args.mdi:
                environment.append("FVM_PAIRED_TEST_MDI=1")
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
            if args.editor:
                environment.append("FVM_PAIRED_TEST_LOCAL_EDITOR=1")
            if args.merge:
                environment.append("FVM_PAIRED_TEST_MERGE_DRAWING=1")
            if args.sweep:
                environment.append("FVM_PAIRED_TEST_BRUSH_SWEEP=1")
            if args.curves:
                environment.append("FVM_PAIRED_TEST_BRUSH_CURVES=1")
            return [*environment, *argv]
        if args.profile:
            return ["env", "VM_FUNCTION_PROFILE=1", *argv]
        return argv

    def desktop(connection):
        document = ["--document", "/paired-local.b"] if args.editor else []
        assets = ["--assets", directory] if args.shell else []
        argv = [args.disvm / "disvm", *connection, "--at", "/rpc", *assets, *document, "--",
                "--native-spawn", mode, "desktop-paired.dis"]
        if args.ink or args.drag or args.chrome or args.editor or args.shell:
            return ["sh", "-c", 'printf "%s\\n" "$$" > paired-ink-dis.pid; exec "$@"', "paired-ink", *argv]
        return argv

    timeout = 40 if args.native_events else 15
    expected = {"paired-output.txt": "Я🙂paired" if args.native_events else "Яpaired"}
    if args.mdi:
        timeout = 65
        expected = {"paired-first.txt": "1-Первый", "paired-second.txt": "2-Второй"}
    if args.thumbnails:
        timeout = 80
        expected = {"paired-thumb-first.txt": "1-первая\nстрока один", "paired-thumb-second.txt": "2-вторая\nстрока два"}
    if args.vector or args.camera or args.merge or args.sweep or args.overlays or args.curves:
        timeout = 110 if args.camera or args.overlays else 65
        expected = {}
    provider_trace = ()
    if args.profile:
        expected = {}
    if args.editor:
        expected = {"paired-local.b": 'include "sys.m";\ncode := 1;\n# Я🙂\n'}
        provider_trace = ("PASS AS editor changed its text while Dis was suspended",)
    if args.vector:
        provider_trace = ("PASS Files palette presented before release", "PASS new SVG shows a blank page and its tools")
    if args.overlays:
        provider_trace = ("PASS dense node handle moved before release",)
    if args.sweep:
        provider_trace = ("PASS one Undo and Redo for the smoothed brush stroke",)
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
                          "PASS AS committed, undid and restored vector ink with Dis suspended")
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
    paired_exchange(directory, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                    provider_trace=provider_trace, timeout=timeout, tcp=args.tcp)
    for name, body in expected.items():
        if (directory / name).read_bytes() != body.encode("utf-8"):
            raise RuntimeError(f"{mode}: {name} did not contain the exact edited UTF-8 text")
    if args.drag:
        return verify_local_drag(directory, capture, mode)
    if args.chrome or args.shell:
        return None
    if args.editor:
        print(f"PASS {mode}: local editor syntax colors, line numbers, replacement and snapshot save")
        return None
    if args.profile:
        print(f"PASS {mode}: Debug menu opened the live FlashVM profile panel")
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
        return verify_pixels(capture, args.text)


# EN: Exercise the worker through the packaged Dis VFS and real credited fragments.
# RU: Проверить поток через файловую систему пакета Dis и фрагменты с кредитами.
def check_vector_worker(args, root):
    package, workspace = root / "assets", root / "separate-workspace"
    (package / "fonts").mkdir(parents=True)
    workspace.mkdir()
    for module in ("desktop-paired.dis", "uibridge.dis", "idebulk.dis"):
        copy2(args.disvm / module, package)
    copy2(ROOT / "ide/assets/fonts/NotoSansMono-Regular.ttf", package / "fonts")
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


# EN: Verify source geometry, the added shape and painted SVG pixels.
# RU: Проверить исходный контур, новую фигуру и пиксели отображённого SVG.
def verify_vector(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if (len(shapes) != 2 or "C 120 30 220 30 292 80" not in shapes[0].attrib.get("d", "")
            or shapes[1].attrib.get("d", "").strip() != "M 327 280 L 777 280 L 777 513 L 327 513 Z"):
        raise RuntimeError("the saved SVG must preserve the cubic and contain the new closed shape: " +
                           drawing.read_text(encoding="utf-8"))
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong vector desktop raster extent")
    def pixel(x, y):
        offset = len(header) + (960 * y + x) * 3
        return data[offset:offset + 3]

    original = sum(pixel(x, y) == bytes.fromhex("e04444") for x in range(123, 209) for y in range(440, 510))
    added = sum(pixel(x, 564) == bytes.fromhex("c8d6f0") for x in range(235, 360))
    if original < 1000 or added < 80:
        raise RuntimeError("the raster lost the SVG fill or the added rectangle")
    print("PASS SVG opened, rendered across fragments, edited with SDL2 and saved through Dis")
    return data


# EN: Check exact SVG points before/after reset and the clipped final camera.
# RU: Проверить точные координаты SVG до и после сброса и обрезку итоговой камеры.
def verify_vector_camera(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if (len(shapes) != 3 or "C 120 30 220 30 292 80" not in shapes[0].attrib["d"]
            or shapes[1].attrib["d"].strip() != "M 420 314 L 621 314 L 621 418 L 420 418 Z"
            or shapes[2].attrib["d"].strip() != "M 327 280 L 777 280 L 777 513 L 327 513 Z"):
        raise RuntimeError("the camera did not remap the drawing gesture: " + drawing.read_text(encoding="utf-8"))
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong camera desktop raster extent")
    # The zoomed curve crosses the top of the white viewport; the pane gutter
    # one pixel above it must retain its background.
    expected = ((180, 411, "e04444"), (180, 410, "f2f3f1"), (230, 480, "e04444"), (260, 480, "ffffff"))
    for x, y, rgb in expected:
        at = len(header) + (960 * y + x) * 3
        if data[at:at + 3].hex() != rgb:
            raise RuntimeError(f"wrong camera projection or clip at {x},{y}")
    print("PASS SVG camera wheel, marquee, reset, saved page coordinates and clipped raster")
    return data


# EN: Match the surviving brush contour and its separate final area in the raster.
# RU: Проверить единственный сохранённый штрих и его отдельную область на растре.
def verify_local_ink(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if (len(shapes) != 2 or shapes[0].attrib["fill"] != "#e04444"
            or shapes[1].attrib["fill"] != "#245ac4" or "Z" not in shapes[1].attrib["d"]):
        raise RuntimeError("expected one committed brush contour: " + drawing.read_text(encoding="utf-8"))
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong local ink raster extent")

    def pixel(x, y):
        at = len(header) + (960 * y + x) * 3
        return data[at:at + 3].hex()

    if pixel(255, 490) != "ffffff" or pixel(255, 518) != "245ac4" or pixel(376, 523) != "245ac4":
        raise RuntimeError("canceled preview leaked or released contour lost its later samples")
    print("PASS local ink preview, cancellation and one saved multi-fragment stroke")
    return data


# EN: Read the persisted colour islands and the real gap exposed by moving the stroke.
# RU: Проверить сохранённые островки и просвет после переноса мазка по реальным пикселям.
def verify_merge_drawing(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if [shape.attrib.get("fill") for shape in shapes] != ["#e04444", "#e04444", "#245ac4"]:
        raise RuntimeError("expected two red islands and the moved blue stroke\n" +
                           drawing.read_text(encoding="utf-8"))
    if shapes[2].attrib.get("d", "").count("C") != 4:
        raise RuntimeError("moved straight stroke lost its four cubic arcs")
    upper = shapes[0].attrib.get("d", "")
    if upper.count("C 120 30 220 30 292 80") != 1 or upper.count("M 260 94 L 260 121 L 280 121 L 280 94") != 1:
        raise RuntimeError("vector cut lost the original cubic or hole of the doubled source\n" +
                           drawing.read_text(encoding="utf-8"))
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong Merge Drawing raster extent")
    expected = ((215, 454, "e04444"), (215, 470, "ffffff"), (215, 485, "e04444"),
                (195, 569, "245ac4"), (212, 440, "ffffff"), (208, 440, "e04444"))
    for x, y, color in expected:
        at = len(header) + (960 * y + x) * 3
        if data[at:at + 3].hex() != color:
            raise RuntimeError(f"wrong Merge Drawing pixel at {x},{y}: {data[at:at + 3].hex()}")
    print("PASS paired Merge Drawing preserves the cubic and hole of the doubled source")
    return data


# EN: Match the closed and long open pointer gestures against saved SVG and pixels.
# RU: Сверить замкнутый и длинный открытый жесты по сохранённому SVG и пикселям.
def verify_brush_sweep(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if [shape.attrib.get("fill") for shape in shapes] != ["#245ac4", "#245ac4"]:
        raise RuntimeError("expected independent closed and open blue sweeps")
    outline = shapes[0].attrib.get("d", "")
    if outline.count("M") != 2 or outline.count("C") != 4:
        raise RuntimeError(f"closed sweep lost its hole or fixed-nib corners: {outline}")
    open_sweep = shapes[1].attrib.get("d", "")
    if len(open_sweep) <= 957 or open_sweep.count("M") != 1 or open_sweep.count("C") < 43:
        raise RuntimeError(f"open sweep lost its multi-fragment cubic contour: {open_sweep}")
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong brush sweep raster extent")
    expected = ((220, 448, "245ac4"), (220, 540, "245ac4"), (160, 490, "245ac4"),
                (285, 490, "245ac4"), (220, 490, "ffffff"), (146, 490, "ffffff"),
                (204, 477, "ffffff"), (210, 470, "ffffff"),
                (170, 556, "245ac4"), (395, 560, "245ac4"), (260, 568, "ffffff"))
    for x, y, color in expected:
        at = len(header) + (960 * y + x) * 3
        if data[at:at + 3].hex() != color:
            raise RuntimeError(f"wrong brush sweep pixel at {x},{y}: {data[at:at + 3].hex()}")
    print("PASS 40 ms brush anchors, editable loop, and multi-fragment cubic open sweep")
    return data


# EN: Check both editable controls and the raster coverage of three round sweeps.
# RU: Проверить редактируемые ручки и пиксели заливки трёх мазков круглой кисти.
def verify_brush_curves(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if [shape.get("fill") for shape in shapes] != ["#245ac4"] * 3:
        raise RuntimeError("expected three independent brush fills")
    arc, crossing, loop = [shape.get("d", "") for shape in shapes]
    if arc.count("M") != 1 or arc.count("Z") != 1 or "L" in arc or not 6 <= arc.count("C") <= 10:
        raise RuntimeError(f"open arc missing its two curved walls and round ends: {arc}")
    if crossing.count("M") != 2 or crossing.count("Z") != 2:
        raise RuntimeError(f"crossing did not get one exterior and one hole: {crossing}")
    rings = loop.split("M ")[1:]
    if len(rings) != 2 or any(ring.count("C") < 3 or ring.count("Z") != 1 for ring in rings):
        raise RuntimeError(f"circular loop lost its editable curved walls: {loop}")
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong brush curve raster extent")
    expected = ((222, 438, "245ac4"), (200, 455, "ffffff"),
                (334, 476, "245ac4"), (334, 515, "ffffff"),
                (197, 496, "245ac4"), (197, 526, "ffffff"))
    for x, y, color in expected:
        at = len(header) + (960 * y + x) * 3
        if data[at:at + 3].hex() != color:
            raise RuntimeError(f"wrong brush curve pixel at {x},{y}: {data[at:at + 3].hex()}")
    print("PASS cubic brush walls, united crossing and circular hole")
    return data


# EN: Check the composed 960 × 640 desktop rather than just the protocol output.
# RU: Проверить собранный растр desktop 960 × 640 вместе с обменом по протоколу.
def verify_pixels(path, text):
    header = b"P6\n960 640\n255\n"
    data = path.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong desktop raster extent")
    def pixel(x, y):
        offset = len(header) + (960 * y + x) * 3
        return data[offset:offset + 3]

    expected = ((5, 400, "636c6f"), (858, 400, "494f51"), (954, 400, "ffffff"),
                (90, 52, "535a5c"), (200, 78, "9bc1d3"), (200, 110, "f2f3f1"),
                (200, 370, "6ba3be"), (200, 400, "f2f3f1"))
    for x, y, color in expected:
        actual = pixel(x, y).hex()
        if actual != color:
            raise RuntimeError(f"desktop raster at {x},{y}: expected {color}, received {actual}")
    print("PASS desktop raster: restored stage, translucent rails and original window chrome")
    if text:
        caption = sum(pixel(x, y)[0] > 170 for y in range(76, 93) for x in range(102, 195))
        first_letter = sum(pixel(x, y)[0] < 150 for y in range(100, 117) for x in range(102, 108))
        edit = sum(pixel(x, y)[0] < 150 for y in range(100, 117) for x in range(108, 149))
        console = sum(pixel(x, y)[0] < 150 for y in range(395, 420) for x in range(102, 220))
        if caption < 40 or first_letter < 8 or edit < 40 or console < 40:
            raise RuntimeError(f"missing desktop text pixels: {caption=}, {first_letter=}, {edit=}, {console=}")
        print("PASS TextField ink: editor caption, Unicode edit and console")
    return data


# EN: Verify painted content in the active and hidden/reordered cards and a transparent map cursor.
# RU: Проверить содержимое активной и переставленной скрытой карточки и прозрачную рамку карты.
def verify_thumbnails(path):
    header = b"P6\n960 640\n255\n"
    data = path.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong thumbnail desktop raster extent")

    def pixel(x, y):
        offset = len(header) + (960 * y + x) * 3
        return data[offset:offset + 3]

    expected = ((10, 73, "ecf3f9"), (10, 345, "f2f3f3"), (40, 410, "f2f3f1"),
                (924, 432, "f2f3f1"), (924, 560, "444c58"))
    for x, y, color in expected:
        if pixel(x, y).hex() != color:
            raise RuntimeError(f"live thumbnail or map pixels at {x},{y}: {pixel(x, y).hex()} != {color}")
    # The miniature font occupies fractions of pixels against the pale card.
    for top in (132, 404):
        ink = sum(pixel(x, y)[0] < 230 for y in range(top, top + 4) for x in range(9, 31))
        if ink < 6:
            raise RuntimeError(f"preview contained no document ink at row {top}: {ink=}")
    outline = 0
    for y in range(410, 450):
        for x in range(908, 952):
            red, green, blue = pixel(x, y)
            outline += red - blue > 60 and green - blue > 40
    if outline < 80:
        raise RuntimeError("the overview viewport outline is missing from the raster")
    print("PASS live shelf/map rasters, MDI reveal through cards, and reordered inactive preview")
    return data


# EN: Check the actual placement, length and caret edge of the final native selection.
# RU: Проверить положение, длину и границу каретки в итоговом выделении мышью.
def verify_selection(path):
    header = b"P6\n960 640\n255\n"
    data = path.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong native desktop raster extent")

    def pixel(x, y):
        offset = len(header) + (960 * y + x) * 3
        return data[offset:offset + 3]

    selected = bytes.fromhex("ccdeff")
    if pixel(180, 72) != bytes.fromhex("535a5c") or pixel(200, 84) != bytes.fromhex("6ba3be"):
        raise RuntimeError("Ctrl+wheel did not move the header to the scaled desktop position")
    highlight = sum(pixel(x, y) == selected for y in range(106, 125) for x in range(144, 158))
    suffix = sum(pixel(x, y) == selected for y in range(106, 125) for x in range(160, 192))
    caret = sum(pixel(158, y) == bytes.fromhex("2355aa") for y in range(106, 125))
    if highlight < 80 or suffix or caret < 12:
        raise RuntimeError(f"selection and caret differ: {highlight=}, {suffix=}, {caret=}")
    print("PASS SDL2 pointer selection and Ctrl+wheel: two Unicode scalars with a visible scaled caret")
    return data


# EN: Check the native resize extent and the visible active MDI tab and body.
# RU: Проверить новый размер окна, активную вкладку MDI и её содержимое.
def verify_mdi(path):
    width, height = 860, 620
    header = b"P6\n860 620\n255\n"
    data = path.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + width * height * 3:
        raise RuntimeError("SDL resize did not publish the matching 860 × 620 scene")

    def pixel(x, y):
        offset = len(header) + (width * y + x) * 3
        return data[offset:offset + 3]

    expected = ((5, 500, "646d70"), (858, 500, "4b5052"), (180, 86, "6ba3be"),
                (230, 112, "b7d9e7"), (590, 112, "53616b"), (230, 145, "6ba3be"))
    for x, y, color in expected:
        if pixel(x, y).hex() != color:
            raise RuntimeError(f"resized MDI raster at {x},{y}: {pixel(x, y).hex()} != {color}")
    ink = sum(pixel(x, y)[0] < 150 for y in range(160, 178) for x in range(110, 168))
    if ink < 40:
        raise RuntimeError(f"the selected MDI child's body was not drawn: {ink=}")
    print("PASS SDL2 window resize and MDI: acknowledged extent, active tab and nested editor raster")
    return data


# EN: Verify both dispatch modes using installed artifacts or explicit build tools.
# RU: Проверить оба режима исполнения с установленными продуктами или указанными компиляторами.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disvm", type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--installed", action="store_true", help="use the movie, font and player installed in --disvm")
    for name in ("player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve())
    parser.add_argument("--capture", action="store_true", help="check pixel output with a raster-enabled player")
    parser.add_argument("--text", action="store_true", help="serve the project font through VFS and verify text pixels")
    parser.add_argument("--window", action="store_true", help="open the player window during the run")
    parser.add_argument("--tcp", action="store_true", help="connect both VMs over direct TCP loopback")
    parser.add_argument("--native-events", type=lambda path: Path(path).resolve(),
                        help="load the Linux SDL2 event fixture and exercise the production SWF")
    scenarios = parser.add_mutually_exclusive_group()
    scenarios.add_argument("--profile", action="store_true", help="open a live profile in the paired IDE")
    scenarios.add_argument("--mdi", action="store_true", help="exercise native resize and MDI in the SDL2 fixture")
    scenarios.add_argument("--thumbnails", action="store_true", help="exercise real shelf and overview navigation")
    scenarios.add_argument("--drag", action="store_true", help="translate a frozen window while Dis is suspended")
    scenarios.add_argument("--chrome", action="store_true", help="exercise the three local desktop controllers")
    scenarios.add_argument("--overlays", action="store_true", help="check touch cancellation and vector overlays")
    scenarios.add_argument("--vector", action="store_true", help="open, edit and save an SVG through the real window")
    scenarios.add_argument("--camera", action="store_true", help="zoom, draw and reset the paired SVG camera")
    scenarios.add_argument("--ink", action="store_true", help="preview and cancel ink while the test Dis child is suspended")
    scenarios.add_argument("--editor", action="store_true", help="edit locally while the test Dis child is suspended")
    scenarios.add_argument("--shell", action="store_true", help="edit a shell line while the test Dis child is suspended")
    scenarios.add_argument("--merge", action="store_true", help="cut a fill with the brush and move the resulting stroke")
    scenarios.add_argument("--sweep", action="store_true", help="draw one closed vector brush loop with SDL input")
    scenarios.add_argument("--curves", action="store_true", help="exercise curved brush fills and crossing topology")
    args = parser.parse_args()
    if args.profile and args.native_events:
        parser.error("--profile uses a scripted menu observer")
    tools = (args.player, args.as2, args.fir, args.swl)
    if args.installed:
        if not args.native_events:
            parser.error("--installed requires --native-events to exercise the production SWF")
        if any(tools):
            parser.error("--installed reads artifacts from --disvm without build tool paths")
        args.player = args.disvm / "flashvm_styx_player"
    elif not all(tools):
        parser.error("building a test movie requires --player, --as2, --fir and --swl")
    if (args.mdi or args.thumbnails or args.vector or args.camera or args.ink or args.merge or args.sweep or args.curves or
            args.overlays or args.drag or args.chrome or args.editor or args.shell) and not args.native_events:
        parser.error("the selected desktop scenario requires --native-events")
    if args.native_events:
        args.text = args.window = True
    args.capture = args.capture or args.text
    with TemporaryDirectory(prefix="paired-desktop-") as temporary:
        directory = Path(temporary)
        movie = args.disvm / "desktop-view.swf" if args.installed else compile_movie(args, directory)
        interpreted = check(args, directory / "interpreter", movie, "--no-jit")
        compiled = check(args, directory / "jit", movie, "--jit")
        if interpreted != compiled:
            raise RuntimeError("JIT and interpreter produced different desktop rasters")
        if args.text and not args.native_events and not args.profile:
            check_vector_worker(args, directory / "worker")


if __name__ == "__main__":
    main()
