# Copyright (c) 2026 bhgv
"""Verify direct timeline drawing and its saved keys in the installed IDE.
Проверить рисование на таймлайне и сохранённые ключи в установленной IDE.
"""
import argparse
import os
from pathlib import Path
import shlex
import signal
import subprocess
from tempfile import TemporaryDirectory
from xml.etree import ElementTree

from check_as3_desktop_camera import MIXED_KEYS

# EN/RU: Two same-direction brush pieces and one intentional, oppositely wound hole.
# Две одинаково направленные части мазка и настоящее встречное отверстие.
BRUSH_OVERLAP = (
    "M 140 150 L 350 150 L 350 205 L 140 205 Z "
    "M 280 150 L 485 150 L 485 205 L 280 205 Z "
    "M 385 165 L 385 188 L 420 188 L 420 165 Z "
)
# EN: Format the brush's integer cubic caps from the endpoints of its captured segment.
# RU: Воспроизвести целые кубические торцы кисти по паре отсчётов.
def brush_segment(x, y, rise, radius):
    length = (4 + rise * rise) ** 0.5
    tx, ty = 2 * radius / length, rise * radius / length
    ends = ((ty, -tx), (tx, ty), (-ty, tx), (-tx, -ty))
    points = []
    for dx, dy, start in ((x + 2, y + rise, 0), (x, y, 2)):
        for edge in (start, start + 1):
            ax, ay = ends[edge]
            bx, by = ends[(edge + 1) % 4]
            factor = 0.55228475
            controls = (dx + ax + factor * bx, dy + ay + factor * by,
                        dx + bx + factor * ax, dy + by + factor * ay, dx + bx, dy + by)
            points.append("C " + " ".join(str(int(value + 0.5)) for value in controls))
    offset_x, offset_y = int(x + ty + 0.5), int(y - tx + 0.5)
    top_x, top_y = int(x + 2 + ty + 0.5), int(y + rise - tx + 0.5)
    bottom_x, bottom_y = int(x - ty + 0.5), int(y + tx + 0.5)
    return (f"M {offset_x} {offset_y} L {top_x} {top_y} {points[0]} {points[1]} "
            f"L {bottom_x} {bottom_y} {points[2]} {points[3]} Z ")


# EN/RU: Both traces exceed the exact cutter's command budget / оба мазка превышают лимит точного объединения.
BRUSH_CAPSULES = "".join(brush_segment(x, 270, 0, 8) for x in range(140, 484, 2))
THIN_CAPSULES = "".join(brush_segment(x, 324 + (x - 140) // 2, 1, 4) for x in range(140, 484, 2))
ROTATE_SOURCE = "this._rotation += 5; this.gotoAndPlay(1);"
AS2_TEST_MOVIE = (
    '<svg xmlns="http://www.w3.org/2000/svg">\n  <metadata id="flashvm-scene-v1">\n'
    f"M|20|1\nT|1|Spinner|1|Spinner|130|90\nS|1|{ROTATE_SOURCE.encode().hex()}\n"
    "L|Spin|1\nK|1\nP|wheel|0|2267477|0|1|~|M 12 5 L 125 5 L 125 33 L 12 33 Z \n"
    "E|1\nL|Paint|1\nK|1\n"
    f"P|brush|0|2382532|0|1|~|{BRUSH_OVERLAP}{BRUSH_CAPSULES}\n"
    f"P|thin|0|2382532|0|1|~|{THIN_CAPSULES}\n"
    "P|spinner|1|0|0|1|~|M 625 338 L 755 338 L 755 428 L 625 428 Z \n"
    f'</metadata>\n<path fill="#245ac4" d="{BRUSH_OVERLAP}"/>\n</svg>\n'
)
# EN/RU: Keep the render and Output queues busy on the same ticks / обновлять растр и Output в одни и те же такты.
AS2_TRACING_MOVIE = AS2_TEST_MOVIE.replace(
    ROTATE_SOURCE.encode().hex(),
    (ROTATE_SOURCE + ' trace("TURN " + this._rotation);').encode().hex(),
)
MOVIE_REPORTS = ("PASS AS2 Test SWF filled overlaps and kept the intentional hole",
                 "PASS AS2 Test SWF kept the round brush stroke continuous",
                 "PASS AS2 Test SWF presented animation during continuous pointer motion",
                 "PASS AS2 Test SWF copied successive trace lines from Output",
                 "AS2 Test SWF repeat first frame in")

# EN/RU: One bordered fill across the held key's brush track / заливка с обводкой поперёк мазка.
OBSTACLE = "P|back|0|14779447|24|1|~:2236962,100,100,-1|M 440 330 L 560 330 L 560 450 L 440 450 Z "
PROTECTED_KEYS = MIXED_KEYS.replace(next(row for row in MIXED_KEYS.splitlines()
                                        if row.startswith("P|back|")), OBSTACLE)


# EN: Split the saved metadata into its original and newly authored path rows.
# RU: Разделить метаданные на исходные и вновь нарисованные контуры.
def verify(path):
    source = ElementTree.fromstring(MIXED_KEYS).find("{*}metadata").text.splitlines()
    result = ElementTree.parse(path).find("{*}metadata").text.splitlines()
    nested = result.index("L|Child|1") + 2
    if not result[nested].startswith("P|~|0|") or result[nested + 1] != "E|3":
        raise RuntimeError("drawing did not stay in the applied MovieClip key")
    base = result.index("L|Backdrop|1")
    actor = result.index("L|Actor|1")
    sample = result.index("K|3|1")
    guard = result.index("L|Guide|0")
    held = result[base:actor]
    new = result[sample:result.index("K|4", sample)]
    if len(held) != 4 or held[1] != "K|1" or not held[-1].startswith("P|~|0|"):
        raise RuntimeError(f"rectangle changed the wrong held key: {held}")
    if len(new) != 5 or " C " not in new[3] or " C " not in new[4] or new[4].rstrip().endswith(" Z"):
        raise RuntimeError(f"sampled key lost the ellipse or open cubic pen path: {new}")
    if not new[1].startswith("P|current|0|") or not new[2].startswith("P|badge|2|"):
        raise RuntimeError(f"sampled key flattened or reordered the original artwork: {new}")
    if result[guard:] != source[source.index("L|Guide|0"):] or (
            result[:nested] + result[nested + 1:base] != source[:source.index("L|Backdrop|1")]):
        raise RuntimeError("drawing changed a hidden layer or the library and frame metadata")
    untouched = result[:nested] + result[nested + 1:base + 3] + result[actor:sample] + result[sample + len(new):]
    if untouched != source:
        raise RuntimeError("another key changed or the attempt on a locked layer added a path")
    return result


# EN: Verify both Pencil results stay in the held key, with the cancelled drag absent.
# RU: Проверить оба результата карандаша в удерживаемом ключе и отсутствие отменённого штриха.
def verify_pencil(path):
    source = ElementTree.fromstring(MIXED_KEYS).find("{*}metadata").text.splitlines()
    result = ElementTree.parse(path).find("{*}metadata").text.splitlines()
    insert = source.index("L|Actor|1")
    line, dot = result[insert:insert + 2]
    if result[:insert] + result[insert + 2:] != source:
        raise RuntimeError("Pencil modified a different key or retained the cancelled drag")
    if not line.startswith("P|~|0|2382532|8|0|~|M ") or line.count(" L ") < 3 or " Z" in line:
        raise RuntimeError(f"Pencil stroke lost its open geometry or stroke paint: {line}")
    if not dot.startswith("P|~|0|2382532|0|1|~|M ") or dot.count(" C ") != 4 or not dot.rstrip().endswith(" Z"):
        raise RuntimeError(f"Pencil tap lost the round filled nib: {dot}")
    return result


# EN: Require fitted closed outlines on the held key, with all other scene rows intact.
# RU: Проверить замкнутые контуры в удерживаемом ключе и неизменность остальных строк.
def verify_brush(path):
    source = ElementTree.fromstring(MIXED_KEYS).find("{*}metadata").text.splitlines()
    result = ElementTree.parse(path).find("{*}metadata").text.splitlines()
    target = source.index("L|Actor|1")
    if result[:target] + result[target + 2:] != source:
        raise RuntimeError("Brush modified another exposure or saved a cancelled gesture")
    stroke, dot = result[target:target + 2]
    for shape in (stroke, dot):
        if not shape.startswith("P|~|0|2382532|0|1|") or " C " not in shape or not shape.endswith(" Z"):
            raise RuntimeError(f"Brush lost its filled closed outline: {shape}")
    if stroke == dot:
        raise RuntimeError("Brush saved the same outline twice")
    return result


# EN: Read the clipped SVG's polygon winding at one page sample.
# RU: Проверить обход многоугольников отсечённого SVG в одной точке листа.
def filled_at(rings, x, y):
    winding = 0
    for ring in rings:
        for (x0, y0), (x1, y1) in zip(ring, ring[1:] + ring[:1]):
            if min(y0, y1) <= y < max(y0, y1) and x0 + (y - y0) * (x1 - x0) / (y1 - y0) > x:
                winding += 1 if y1 > y0 else -1
    return winding != 0


# EN: Compare untouched rows and prove the fitted path has gaps instead of merely hiding under paint.
# RU: Сверить исходные строки и проверить разрывы контура в защищённых областях.
def verify_protection(path, mode):
    original = ElementTree.fromstring(PROTECTED_KEYS).find("{*}metadata").text.splitlines()
    result = ElementTree.parse(path).find("{*}metadata").text.splitlines()
    at = original.index("L|Actor|1")
    if len(result) != len(original) + 1 or result[:at] + result[at + 1:] != original:
        raise RuntimeError("protected brush changed a pre-existing shape or key")
    prefix = "P|~|0|2382532|0|1|~|"
    if not result[at].startswith(prefix):
        raise RuntimeError(f"protected brush did not save one editable fill: {result[at]}")
    rings = []
    for part in result[at][len(prefix):].split("Z"):
        words = part.split()
        if words:
            if words[0] != "M" or any(word != "L" for word in words[3::3]):
                raise RuntimeError("brush did not export the clipped polygon")
            rings.append([(int(words[i + 1]), int(words[i + 2])) for i in range(0, len(words), 3)])
    ys = [y for ring in rings for _, y in ring]
    y = (min(ys) + max(ys)) / 2
    expected = (True, False, mode == "fills", False, True)
    actual = tuple(filled_at(rings, x, y) for x in (400, 440, 500, 560, 600))
    if actual != expected:
        raise RuntimeError(f"wrong fitted protection in {mode}: {actual} (expected {expected})")
    return result


# EN: Replay real SDL gestures in two installed engine modes, and compare the saved scene rows.
# RU: Воспроизвести реальные жесты SDL в двух режимах и сравнить строки сохранённой сцены.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--timeout", type=int, default=70)
    tools = parser.add_mutually_exclusive_group()
    tools.add_argument("--as2-test-motion", action="store_true", help="verify Test SWF during pointer motion")
    tools.add_argument("--brush-mode", choices=("fills", "behind"), help="verify timeline brush protection")
    tools.add_argument("--brush", action="store_true", help="exercise raster Brush preview and fitted paths")
    tools.add_argument("--pencil", action="store_true", help="exercise open Pencil strokes, taps and cancellation")
    args = parser.parse_args()
    out = args.out.resolve()
    assets = out / "desktop-ide-as3"
    with TemporaryDirectory(prefix="scene-art-") as directory:
        work = Path(directory)
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        scenario = "ink" if args.pencil or args.brush else "art"
        if args.brush_mode:
            scenario = "protection"
        if args.brush:
            flags.append("-DSCENE_BRUSH")
        source = Path(__file__).with_name(
            "paired-sdl-as2-test-motion.c" if args.as2_test_motion else f"paired-sdl-as3-scene-{scenario}.c")
        library = work / "scene-art.so"
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, source, "-o", library, "-ldl"], check=True)
        env = dict(os.environ, LD_PRELOAD=str(library), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
        if args.as2_test_motion:
            env["FVM_PAIRED_FRAME_TIMING"] = "1"
        if args.brush_mode:
            env["FVM_SCENE_BRUSH_MODE"] = args.brush_mode
        drawing = work / "Scene.svg"
        transcript = work / "desktop.log"
        baseline = None
        for mode in ("--no-jit", "--jit"):
            fixture = AS2_TRACING_MOVIE if args.as2_test_motion else PROTECTED_KEYS if args.brush_mode else MIXED_KEYS
            drawing.write_text(fixture, encoding="utf-8")
            command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
                       mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", "/Scene.svg",
                       "--", "--native-spawn", mode, assets / "desktop-paired.dis")
            with transcript.open("w") as log, subprocess.Popen(
                    command, cwd=work, env=env, stdout=log, stderr=subprocess.STDOUT,
                    start_new_session=True) as process:
                try:
                    process.wait(timeout=args.timeout)
                except subprocess.TimeoutExpired:
                    os.killpg(process.pid, signal.SIGKILL)
                    process.wait()
                    raise RuntimeError(f"{mode} scene art replay timed out\n{transcript.read_text()}") from None
                report = transcript.read_text()
                if process.returncode or "PASS MovieClip desktop: independent panes and acknowledged shutdown" not in report:
                    raise RuntimeError(f"{mode} scene art replay failed\n{report}")
            if args.as2_test_motion:
                if not all(observation in report for observation in MOVIE_REPORTS) or drawing.read_text() != fixture:
                    raise RuntimeError(f"{mode} Test SWF lost pixels, paused on input or rewrote the scene\n{report}")
                for key, pane in ((49, "Movie Preview"), (50, "Output")):
                    pane_frames = report.splitlines().count(f"FVM_PAIRED_PANE_FRAME {key}")
                    if pane_frames < 2:
                        raise RuntimeError(f"{mode} {pane} did not reuse the desktop layers\n{report}")
                    print(f"{mode} {pane} presented {pane_frames} updates of its retained pane", flush=True)
                for line in report.splitlines():
                    if line.startswith(("AS2 Test SWF first frame", "AS2 Test SWF repeat first frame", "AS2 Test SWF presented")):
                        print(f"{mode} {line}", flush=True)
                result = fixture
            elif args.brush_mode:
                result = verify_protection(drawing, args.brush_mode)
            elif args.brush:
                result = verify_brush(drawing)
            else:
                result = verify_pencil(drawing) if args.pencil else verify(drawing)
            if baseline is not None and result != baseline:
                raise RuntimeError("the two execution modes saved different scene metadata")
            baseline = result
            outcome = "Pencil stroke, tap and Undo/Redo on a held key" if args.pencil else "authored the held and sampled keys"
            if args.brush:
                outcome = "Brush preview before release, fitted fills, Undo/Redo and cancellation"
            if args.brush_mode:
                outcome = f"{args.brush_mode} protected the preview and the saved timeline contour"
            if args.as2_test_motion:
                outcome = "AS2 Test SWF brush fill and animation under mouse motion"
            print(f"PASS {mode} {outcome} with native SDL", flush=True)


if __name__ == "__main__":
    main()
