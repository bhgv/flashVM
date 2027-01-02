# Copyright (c) 2026 bhgv
"""Link the paired desktop presentation. / Собрать представление парного desktop."""

import argparse
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory
import xml.etree.ElementTree as ET
import zlib

from build_tutorials import SVG, path_commands

SOURCES = Path(__file__).resolve().with_name("as2")  # EN/RU: Application sources / исходники приложения.
ROOT = SOURCES.parents[1]  # Prefix for stable source names in SWD.
WELCOME_ART = SOURCES.parent / "assets" / "fvm-welcome.svg"  # Original provided monogram / предоставленный вензель.


CHROME = ("desktop-background", "rail-left", "rail-right", "window-card", "window-header",
          "tab-button", "tool-scroll", "tool-palette", "tool-pointer", "top-bar",
          "input-field", "miniature-card", "atlas-card", "atlas-frame", "atlas-miniature")


# EN: Bind original drawing recipes to the paired MovieClip primitive adapter.
# RU: Подключить исходные сценарии оформления к примитивам парного MovieClip.
def chrome_sources(work):
    for name in CHROME:
        recipe = (SOURCES / "chrome" / f"{name}.as").read_text(encoding="utf-8")
        body = re.sub(r'^ideDraw\.(clear|box|round|rect|begin|move|line|end) = true;$',
                      r'desktopPaint = _root.paintDesktopPrimitive("\1");', recipe, flags=re.MULTILINE)
        method = "paintChrome" + name.title().replace("-", "")
        source = work / f"{name}.as"
        source.write_text(f"function {method}() {{\n{body}\n}}\n", encoding="utf-8")
        yield source


# EN: Pack the supplied SVG contours into small AVM1 drawing modules.
# RU: Упаковать контуры предоставленного SVG в небольшие модули рисования AVM1.
def welcome_sources(work):
    root = ET.parse(WELCOME_ART).getroot()
    x, y, width, height = map(int, root.attrib["viewBox"].split())
    paths = root.findall(SVG + "path")
    if x or y or width < 1 or height < 1 or root.get("fill") != "none" or not paths:
        raise ValueError(f"invalid welcome artwork: {WELCOME_ART}")
    tint = root.attrib["stroke"].lstrip("#")
    if len(tint) == 3:
        tint = "".join(component * 2 for component in tint)
    ink = int(tint, 16)
    stroke = float(root.attrib["stroke-width"])
    names = []
    for index, path in enumerate(paths):
        data = path.attrib["d"]
        if "Q" in data or "C" in data:
            raise ValueError(f"expected polylines in {WELCOME_ART}")
        commands = path_commands(data, max(width, height)).split(",")
        for offset in range(0, len(commands), 180):
            function = f"paintWelcomeContour{index}_{offset}"
            names.append(function)
            block = commands[offset:offset + 180]
            batches = [",".join(block[at:at + 24]) for at in range(0, len(block), 24)]
            source = work / f"welcome-art-{index}-{offset}.as"
            calls = "".join(f'    var drawn = _root.replayDesktopSVGPath(state, "{batch}");\n'
                            for batch in batches)
            source.write_text(f"function {function}(state) {{\n{calls}}}\n", encoding="utf-8")
            yield source
    source = work / "welcome-art.as"
    calls = "".join(f"    var drawn = _root.{name}(state);\n" for name in names)
    source.write_text(f"function drawWelcomeLogo(mark, width, height) {{\n"
                      f"    var scale = Math.min(width / {width}, height / {height}) * 100;\n"
                      "    mark._xscale = scale;\n    mark._yscale = scale;\n"
                      f"    var pen = mark.lineStyle({stroke}, {ink}, 100);\n"
                      "    var state = [];\n    state.clip = mark;\n"
                      f"{calls}}}\n", encoding="utf-8")
    yield source


# EN: Lower each AS module independently, link and replace output only after success.
# RU: Собрать каждый модуль AS, связать и заменить выход только после успешной сборки.
def build_movie(output, as2, fir, swl, observers=(), fps=60, *, symbols=False):
    output = output.resolve()
    parts = ("word", "layers", "placement", "group", "pick-layer", "pick", "resize", "viewport-preview", "pointer", "menu-pointer", "pointer-queue",
             "drag", "drag-finish", "drag-placement", "drag-replay", "drag-poll", "gesture-offer", "raise", "window-placement", "window-bounds",
             "window-grid", "window-resize-outline", "window-resize", "window-scale", "window-zoom", "window-zoom-apply",
             "pane-worker", "retire-panes", "gesture-task", "gesture-result", "gesture-send", "gesture-collect",
             "gesture-ack", "gesture-receipt", "gesture-input",
             "chrome-worker", "chrome-menu-worker", "chrome-lane", "chrome-lane-send", "chrome-submit", "chrome-start",
             "chrome-configure", "chrome-apply", "chrome-collect", "chrome-viewport-ack", "chrome-viewport",
             "chrome-draw-item", "chrome-skin", "chrome-shelf", "chrome-menu", "chrome-popup", "chrome-table",
             "chrome-window", "chrome-title-at", "chrome-tap", "chrome-root-window", "chrome-maximize",
             "welcome", "help-assets", "tutorial-art", "tutorial-layout", "tutorial", "tutorial-input",
             "chrome-replay-maximize", "chrome-show-maximize", "chrome-input", "chrome-route", "chrome-wheel", "chrome-capture", "chrome-press", "chrome-map",
             "poll", "touch", "text", "source", "clipboard",
             "diagnostic", "diagnostic-span", "diagnostic-overlay", "debug-watch", "debug-watch-index", "debug-watch-graph", "debug-watch-pages",
             "debug-watch-page-reply", "debug-watch-page-replay", "debug-dis-watch-array",
             "debug-remote", "debug-displays", "debug-display-paint", "debug-display-links", "debug-display-input", "debug-display-navigation", "debug-display-camera", "debug-display-search",
             "debug-watch-row", "debug-watch-row-data", "debug-watch-tooltip", "debug-watch-viewport", "debug-watch-view", "debug-watch-values", "debug-watch-sample", "debug-watch-removed", "debug-watch-pins", "debug-watch-format", "debug-watch-radix", "debug-watch-menu", "debug-watch-input", "debug-watch-source", "debug-watch-use", "debug-dis-stack", "debug-dis-sources", "debug-dis-display", "debug-tasks", "debug-state-file", "debug-state-records", "debug-state-restore", "debug-state-validate", "diagnostic-tooltip", "diagnostic-position",
             "editor-model", "editor-scalars", "editor-coordinates", "editor-history", "editor-keys",
             "editor-projection", "editor-navigation", "editor-operation", "editor-source-navigation", "attached-edit-worker",
             "editor-insertion-view", "editor-worker", "editor-queue", "editor-exchange", "editor-analysis",
             "editor-symbol-lex", "editor-symbol-functions", "editor-symbol-actions", "editor-symbol-limbo",
             "editor-symbol-index", "editor-symbol-wire", "editor-symbol-source", "editor-symbol-jobs",
             "editor-catalog", "editor-completion",
             "editor-completion-view", "editor-completion-input", "editor-library", "editor-shelf", "editor-shelf-row", "editor-shelf-tabs", "editor-shelf-input",
             "floating-placement", "floating-owner", "floating-note", "floating-note-input", "crash-report", "crash-source", "editor-symbol-help", "editor-markdown", "editor-code-pointer",
             "reference-code", "reference-inline", "reference-markdown", "reference-note", "reference-input", "reference-parameters",
             "reference-index", "reference-search", "reference-query",
             "editor-scrollbar", "editor-scroll-input", "content-pan",
             "editor-transport", "editor-scene", "editor-paint", "debug-breakpoint-data", "editor-breakpoints", "editor-label",
             "editor-snapshot", "editor-sync", "editor-input", "editor-focus-input", "editor-pointer", "editor-tool", "editor-search", "field",
             "file-browser", "file-dialog", "file-view", "file-input", "file-keys", "file-edit", "focus-marker",
             "scrollbar", "shell-model", "shell-worker", "shell-paint", "shell-scene", "shell-input", "shell-scroll",
             "mirror-source", "mirror-card", "mirror-pixels", "mirror", "atlas",
             "atlas-place", "atlas-refresh", "atlas-schedule", "debug-window-mirrors",
             "compose", "theme", "art", "primitive", "round", "cull", "item", "items", "item-step",
             "vector", "vector-fragment", "vector-plan", "vector-result",
             "vector-reset", "vector-paint", "vector-decode", "vector-path", "vector-node", "vector-cubic", "vector-draw",
             "vector-finish", "vector-tools", "vector-button", "vector-palette", "vector-control", "vector-input",
             "vector-pointer", "vector-unproject", "ink-style", "ink-input",
             "svg-codec-paint", "svg-codec", "svg-model", "svg-names", "svg-primitives", "svg-camera", "svg-brush", "svg-brush-model",
             "svg-timeline", "svg-timeline-grid", "svg-timeline-input", "svg-tween",
             "svg-shape-resample", "svg-shape-tween", "svg-movie", "svg-scene-limits", "svg-symbols",
             "svg-registration", "svg-layer-actions", "svg-library-place", "svg-library-actions", "svg-library-remove",
             "svg-key-retime", "svg-key-drag", "svg-key-drop-preview",
             "svg-onion-model", "svg-onion-display", "svg-onion-delivery",
             "svg-frame-model", "svg-frame-labels", "svg-frame-source", "svg-frame-input", "svg-frame-text", "svg-action-cache",
             "svg-frame-editor", "svg-frame-editor-view", "svg-frame-editor-input",
             "svg-groups", "svg-asset-order", "svg-symbol-edit", "svg-clip-timeline", "svg-clip-model", "svg-clip-properties", "svg-clip-clipboard",
             "svg-clip-window", "svg-clip-window-buttons", "svg-clip-window-input", "svg-clip-close", "svg-clip-source", "svg-clip-save",
             "svg-clip-library-ui", "svg-library-remove-ui", "svg-library-remove-input", "svg-library-input", "svg-clip-menu", "svg-clip-touch",
             "svg-scene-cover", "svg-scene-file", "svg-scene-read", "svg-scene-record-read", "svg-image-task", "svg-placement", "svg-playback",
             "svg-scene-window", "svg-scene-window-layout", "svg-scene-window-input",
             "svg-scene-panel", "svg-scene-tabs", "svg-scene-list", "svg-layer-list", "svg-frame-list", "svg-library-list",
             "svg-scene-input", "svg-object-controls", "svg-numeric-controls", "svg-clipboard",
             "svg-export", "svg-clip-actions", "svg-movie-preview", "svg-preview-build", "svg-preview-drafts", "svg-preview-events", "svg-preview-debug", "svg-debug-input", "svg-debug-watch",
             "svg-debug-source", "svg-debug-points", "tooltip", "symbol-search", "symbol-search-input", "watch-search", "editor-shelf-search", "debug-watch-reveal", "debug-source-input", "debug-condition", "debug-source-edit", "debug-watch-edit", "attached-edit", "debug-source-apply", "debug-rebuild", "svg-debug-edit-model", "debug-source-value", "debug-source-path", "debug-source-menu", "debug-source-tabs", "debug-source-bar", "debug-source-catalog", "debug-source-reader", "debug-attached-source", "debug-attached-reload",
             "debug-as3-apply", "svg-test-window", "svg-test-input", "svg-debug-tree", "svg-debug-tree-rows", "svg-debug-tree-pane", "svg-debug-tree-frames", "svg-debug-tree-input", "attached-movie-io", "attached-movie", "attached-movie-toolbar", "svg-debug-assets", "swf-link", "swf-bounds", "swf-shape",
             "swf-records", "swf-image", "swf-timeline", "swf-centering", "swf-assets", "swf-movie", "swf-tools",
             "svg-brush-arcs", "svg-brush-arc-fit", "svg-brush-arc-check", "svg-brush-edges",
             "svg-brush-contacts", "svg-brush-line-contacts", "svg-brush-circle-contact",
             "svg-brush-region", "svg-brush-span", "svg-brush-coverage", "svg-brush-grid",
             "svg-brush-ring", "svg-brush-outline", "svg-brush-exposed", "svg-brush-sweep",
             "svg-brush-fit-position", "svg-fit", "svg-cut", "svg-merge", "svg-merge-fills", "svg-polygons", "svg-picker",
             "svg-marquee", "svg-object-pick", "svg-selection", "svg-align",
             "svg-boolean-edges", "svg-boolean-rings", "svg-boolean-coverage", "svg-boolean-trace", "svg-boolean", "svg-style",
             "svg-style-view", "svg-style-window", "svg-style-input", "svg-numeric", "svg-snap-geometry",
             "svg-snap-targets", "svg-snap", "svg-gesture-edits",
             "svg-pivot-edit", "svg-affine", "svg-affine-view", "svg-gesture-drawing",
             "svg-bounds", "svg-transform", "svg-node-geometry", "svg-node-cut", "svg-node-join", "svg-path-pen", "svg-nodes",
             "svg-node-tools", "svg-tools", "svg-gesture", "svg-plan", "svg-hints", "svg-projection",
             "svg-scene-commands", "svg-commands", "svg-document", "svg-worker-operations", "svg-worker", "svg-paint",
             "svg-guides", "svg-ruler-axis", "svg-rulers", "svg-ruler-input", "svg-toolbar-icons", "svg-property-bar", "svg-tool-hints", "svg-handles", "svg-present", "svg-order", "svg-object", "svg-id-entry", "svg-property", "svg-property-pointer",
             "svg-measure-view", "svg-measure-input",
             "svg-scene", "svg-scroll", "svg-input", "svg-contact", "svg-press", "svg-pointer", "svg-keys", "svg-ink",
             "ink-start", "ink-paint", "ink-dot", "ink-sample", "ink-cancel", "ink-present", "ink-release", "ink-send",
             "ink-prepare", "ink-ready", "ink-collect", "ink-take", "ink-capsule", "ink-outline",
             "ink-simplify", "ink-clearance", "ink-wall", "ink-caps", "ink-fit", "ink-wall-ready",
             "ink-tasks", "ink-next", "palette-item", "palette-discard", "palette-begin", "palette-batch", "palette-stage", "palette-end",
             "coordinate", "begin", "end", "commit", "project-run", "metadata", "apply-record", "layout-credit", "outgoing", "terminal", "view")
    sources = tuple(SOURCES / f"desktop-paired-{part}.as" for part in parts) + tuple(observers)
    with TemporaryDirectory(prefix="desktop-view-", dir=output.parent) as temporary:
        work = Path(temporary)
        objects = []
        manifest = []
        for index, source in enumerate(tuple(chrome_sources(work)) + tuple(welcome_sources(work)) + sources):
            ir = work / f"{index}.fir"
            optimized = work / f"{index}.opt.fir"
            obj = work / f"{index}.swo"
            unit = 0
            if symbols:
                # Source unit multiples of 128 are reserved by the scene linker.
                unit = index + 1 + index // 127
                if source.parent == work:
                    path = "ide/as2/generated/" + source.name
                else:
                    try:
                        path = source.resolve().relative_to(ROOT).as_posix()
                    except ValueError:
                        path = source.name
                manifest.append(f"{unit} {source.read_bytes().hex()} {path.encode().hex()}\n")
            compile_view_object(source, ir, optimized, obj, unit, as2, fir)
            # EN/RU: One DoAction per object / Одна запись DoAction на объект.
            with obj.open("rb") as object_file:
                header = object_file.read(24)
            if int.from_bytes(header[16:20], "little") > 65536:
                raise RuntimeError(f"{source.name} exceeds the FlashVM DoAction limit of 65536 bytes")
            objects.append(obj)
        movie = work / "desktop-view.swf"
        link_options = ("--uncompressed",) if symbols else ()
        subprocess.run((swl, "link", movie, *objects, "--size", "960", "640", "--fps", str(fps), *link_options),
                       check=True)
        if symbols:
            write_movie_symbols(work, movie, output, swl, manifest)
        movie.replace(output)
    return output


# EN: Compile source with as2 and the tools in fir, staging IR in ir and optimized.
# Write obj with debug unit when nonzero. Retry overflowing relative jumps with fewer source marks.
# RU: Собрать source через as2 и инструменты из fir, сохранив промежуточный код в ir и optimized.
# Записать obj с отладочной единицей unit, если она задана. При переполнении переходов проредить метки.
def compile_view_object(source, ir, optimized, obj, unit, as2, fir):
    choices = (("--trace",), ("--trace-entry",)) if unit else ((),)
    unit_options = (str(unit),) if unit else ()
    for options in choices:
        subprocess.run((as2, *options, source, ir), check=True)
        module = source.stem.replace("-", "_").encode("ascii")
        ir.write_bytes(ir.read_bytes().replace(b"module @ide_view\n", b"module @" + module + b"\n", 1))
        # EN: The optimizer verifies the input FIR before applying any passes.
        # RU: Оптимизатор проверяет входной FIR перед выполнением проходов.
        optimization = subprocess.run((fir / "fir1_opt", ir, optimized))
        if optimization.returncode != 0:
            raise RuntimeError(f"{source}: fir1_opt failed (exit status {optimization.returncode})")
        result = subprocess.run((fir / "fir1", "object", optimized, obj, *unit_options),
                                capture_output=True, text=True)
        if result.returncode == 0:
            return
        if options != ("--trace",) or "AVM1 branch exceeds signed 16-bit range" not in result.stderr:
            raise RuntimeError(f"{source.name}: {result.stderr}")


# EN: Ask the linker for the matched pair, then repack the tagged FWS as the installed CWS.
# RU: Получить согласованную пару от линкера и упаковать размеченный FWS в поставляемый CWS.
def write_movie_symbols(work, movie, output, swl, manifest):
    sources = work / "sources.txt"
    sources.write_text("".join(manifest), encoding="ascii")
    tagged = work / "tagged.fws"
    sidecar = work / "desktop-view.swd"
    subprocess.run((swl, "symbols", movie, sources, tagged, sidecar), check=True)
    data = tagged.read_bytes()
    movie.write_bytes(b"CWS" + data[3:8] + zlib.compress(data[8:]))
    sidecar.replace(output.with_suffix(".swd"))


# EN: Parse paths to explicit project tools. / RU: Принять пути к инструментам проекта.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    for name in ("as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--script", type=Path, action="append", default=[],
                        help="link an additional AS2 source into the desktop's owner context")
    parser.add_argument("--symbols", action="store_true", help="write a matching SWD beside the SWF")
    args = parser.parse_args()
    build_movie(args.output, args.as2, args.fir, args.swl, args.script, symbols=args.symbols)


if __name__ == "__main__":
    main()
