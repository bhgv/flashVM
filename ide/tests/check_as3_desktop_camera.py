# Copyright (c) 2026 bhgv
"""Replay wheel, map jumps and background drag against both installed engines.
Проверить колесо, прыжки по карте и перетаскивание фона в обоих режимах.
"""
import argparse
import base64
import os
from pathlib import Path
import shlex
import signal
import subprocess
import sys
import time
from tempfile import TemporaryDirectory
from xml.etree import ElementTree

from check_as3_brush_undo import brush_history_movie, check_brush_history_save
from check_as3_scene_export import read_movie, records
from check_installed_svg_startup import SCENE, percentile
from check_scene_onion import stage as onion_stage
from paired_as3_svg_scenes import NESTED

MOVIE_SOURCE = """package {
    import flash.display.Sprite;
    public class DebugSource extends Sprite {
        public function DebugSource() {
            super();
            trace("first line");
            trace("second line");
            trace("third line");
            trace("fourth line");
        }
    }
}
"""  # EN/RU: Three mapped guest source lines / три привязанные строки гостя.

GUTTER_PROGRAM = (
    'implement Probe;\ninclude "sys.m";\nProbe: module {init: fn();};\ninit()\n{\n'
    '    sys := load Sys Sys->PATH;\n    count := 41;\n    count++;\n    sys->print("%d", count);\n}\n'
)  # EN/RU: Named, executable Dis rows / именованные исполняемые строки Dis.


# EN/RU: Keep the starting playback frame observable / показать стартовый кадр проигрывания.
ONION_SCENE = onion_stage().replace("<metadata id=\"flashvm-scene-v1\">\n",
                                    '<metadata id="flashvm-scene-v1">\nM|1|4\n')

# EN: The selected contour is small. Its unchanged background exceeds a
# credited payload even when the editor replaces the selection outline.
# RU: Выбираемый контур мал. Неизменившийся фон занимает больше одной
# порции передачи даже при замене обводки выделения.
OBJECT_EDITOR_SCENE = ONION_SCENE.replace(
    "L|Actor|1\n",
    "".join(
        f"P|shade_{index}|0|14540253|2|1|~|M 410 {310 + index} "
        + " ".join(
            f"Q {410 + step % 16} {310 + step % 20 + index} {416 + step % 30} {310 + step % 18 + index}"
            for step in range(28)
        )
        + " Z \n"
        for index in range(8)
    )
    + "L|Actor|1\n",
    1,
)

# EN/RU: A child track precedes the root tracks / дочерняя дорожка перед корневыми.
MIXED_KEYS = ONION_SCENE.replace("M|1|4\n", "M|4|8\nS|3|73746f7028293b\nN|3|Arrival\n").replace(
    "L|Backdrop|1", "T|3|Unused|1|unused_link|64|64\nL|Child|1\nK|1\nE|3\nL|Backdrop|1")
# EN/RU: One linked static clip in two timelines, a group and a hidden layer / клип в двух таймлайнах, группе и скрытом слое.
REMOVAL_POS = "M 70 70 L 134 70 L 134 134 L 70 134 Z "
REMOVAL_REF = f"P|~|3|0|0|1|~|{REMOVAL_POS}\n"
REMOVAL_GROUP = f"A|3|0|0|1|~|{REMOVAL_POS}\n"
REMOVAL_DEFINITION = (
    "G|3|TargetShape|1\nA|0|2267477|0|1|~|M 0 0 L 64 0 L 64 64 L 0 64 Z \n"
    "C|3|3|Target|64|64|~\nU|3|3|73746f7028293b\n"
)
REMOVAL_SCENE = MIXED_KEYS.replace(
    "T|3|Unused|1|unused_link|64|64\nL|Child|1\nK|1\nE|3\n",
    REMOVAL_DEFINITION + "G|4|TargetGroup|1\n" + REMOVAL_GROUP +
    "T|5|Nested|5|nested_link|64|64\nL|Child|1\n" +
    "".join(f"K|{frame}\n" + REMOVAL_REF for frame in range(1, 7)) + "E|5\n"
).replace("K|2|1\n", REMOVAL_REF + "K|2|1\n").replace(
    "L|Guide|0\nK|1\n", "L|Guide|0|1\nK|1\n" + REMOVAL_REF
)
REMOVAL_RESULT = REMOVAL_SCENE.replace(REMOVAL_DEFINITION, "").replace(
    "G|4|TargetGroup|1\n" + REMOVAL_GROUP, "G|4|TargetGroup|0\n"
).replace(REMOVAL_REF, "")

# EN/RU: Sample the active layer at frame one / взять рисунок активного слоя в первом кадре.
UPDATE_ART = "P|~|0|2113728|0|1|~|M 0 0 L 64 0 L 64 64 L 0 64 Z \n"
UPDATE_SCENE = REMOVAL_SCENE.replace(
    next(row for row in REMOVAL_SCENE.splitlines(keepends=True) if row.startswith("P|back|")), UPDATE_ART
)
UPDATE_RESULT = UPDATE_SCENE.replace(
    REMOVAL_DEFINITION,
    "T|3|TargetShape|3|Target|64|64\nL|Layer_1|1\nK|1\n" + UPDATE_ART + "E|3\nU|3|3|73746f7028293b\n",
)

# EN/RU: A catalog larger than one bridge payload / каталог размером больше одного сообщения моста.
NAVIGATION_SCENE = NESTED.replace("M|4|4\n", "M|4|120\n").replace(
    "L|Back|1\n", "".join(
        f"T|{slot}|Unused_{slot}|{slot}|Clip_{slot}_{'a' * 52}|100|60\nL|Artwork|1\nK|1\nE|{slot}\n"
        for slot in range(4, 17)
    ) + "L|Back|1\n"
).replace(
    "K|1\nP|child|", "K|1\nP|sibling|0|12748853|0|1|~|M 40 0 L 80 0 L 80 8 L 40 8 Z \nP|child|"
)

# EN/RU: Second selectable fill for alignment / вторая заливка для выравнивания.
OBJECTS = SCENE.replace("</svg>", '<rect x="700" y="445" width="100" height="120" fill="#229955"/></svg>')

# EN/RU: Independent SVG fill and stroke / отдельные заливка и обводка SVG.
OUTLINED = SCENE.replace('fill="#e18437"', 'fill="#e18437" stroke="#245ac4" stroke-width="8"')
BRUSH_MODES = SCENE.replace("</svg>", '<path fill="none" stroke="#b63245" stroke-width="32" d="M 400 20 L 400 550"/></svg>')
BRUSH_INSIDE = BRUSH_MODES.replace("</svg>", '<rect x="540" y="200" width="80" height="170" fill="#9632a4"/></svg>')

# EN/RU: A paginated source with a UTF-16 prefix / многостраничный исходник с UTF-16.
SOURCE = ('package demo {\n  public class Outline {\n    private var rocket:String = "🚀";\n'
          '    // function Ghost():void {}\n'
          + "".join(f"    public function alpha{i:02d}():void {{}}\n" for i in range(32))
          + '    public function Choose_71():void {}\n    public function Цель():void {}\n  }\n}\n')

# EN/RU: Exercise the same outline filters for Limbo / те же фильтры для Limbo.
LIMBO = ('# 🚀\nOutline: type int;\nrocket: string;\n'
         + "".join(f"alpha{i:02d}: fn();\n" for i in range(32))
         + 'Choose_71: fn();\nЦель: fn();\n')
OUTLINE_SOURCES = {f"Outline.{suffix}": SOURCE for suffix in ("as1", "as2", "as3")}
OUTLINE_SOURCES["Outline.b"] = LIMBO

# EN/RU: Distinct rows reaching past both viewport edges / строки за обеими границами поля.
VIEWPORT_SOURCE = "".join(f'var row{i:02d}:String = "' + (("M" * 60) if i in (0, 12, 13, 14) else "a") + '";\n'
                          for i in range(44))

# EN/RU: Reproduce the multi-part source that delayed Quit / исходник, задерживавший выход.
LONG_DRAFT = "".join(f'var row{i:02d}:String = "' + "M" * 60 + '";\n' for i in range(44))
DRAFT_EDIT = "// правка 🚀"  # EN/RU: Exact native input / точный нативный ввод.
COMPLETION_DRAFT = "trace(1);\nArray.push"  # EN/RU: Saved source before a resize / сохранённый исходник до растягивания окна.

# EN/RU: Append a block after each terminal line / дополнить журнал после каждой команды.
SCROLL_PROGRAM = r'''implement Scroll;
include "sys.m";
Scroll: module { init: fn(); };
init() {
    sys := load Sys Sys->PATH;
    output := "";
    for (i := 0; i < 50; i++) {
        output += sys->sprint("old row %.2d\n", i);
    }
    sys->print("%s", output);
    input := sys->fildes(0);
    data := array[128] of byte;
    serial := 0;
    for (;;) {
        n := sys->read(input, data, len data);
        if (n <= 0) {
            break;
        }
        serial++;
        output = sys->sprint("reply %s", string data[:n]);
        for (i = 0; i < 16; i++) {
            output += sys->sprint("update %d row %.2d\n", serial, i);
        }
        sys->print("%s", output);
    }
    sys->print("program EOF\n");
}
'''


# EN: Stop only our Dis process. FlashVM must shift the SVG before Dis can answer.
# RU: Остановить только запущенный нами Dis. FlashVM должен сдвинуть SVG до ответа Dis.
def paused_input(process, work, settle=False, timeout=15):
    deadline = time.monotonic() + timeout
    while not (work / "table-ready").exists():
        if process.poll() is not None or time.monotonic() >= deadline:
            return False
        time.sleep(0.01)
    if settle:
        # EN/RU: Settle the initial file-open receipt / дождаться завершения первого открытия.
        time.sleep(0.25)
    # EN/RU: Give the paused replay its own budget / выделить отдельное время для жестов на паузе.
    deadline = time.monotonic() + timeout
    process.send_signal(signal.SIGSTOP)
    try:
        while time.monotonic() < deadline:
            child, status = os.waitpid(process.pid, os.WUNTRACED | os.WNOHANG)
            if child:
                if not os.WIFSTOPPED(status):
                    return False
                (work / "dis-paused").touch()
                break
            time.sleep(0.01)
        while time.monotonic() < deadline:
            if (work / "table-shifted").exists():
                return True
            time.sleep(0.01)
        return False
    finally:
        process.send_signal(signal.SIGCONT)
        (work / "dis-resumed").touch()


# EN: Require visible transitions and native adoption, not just receipt of SDL events.
# RU: Проверить видимые переходы и принятие растера помимо доставки событий SDL.
def replay(out, work, mode, scenario, filename="Scene.svg", timeout=35, view="AS3", example=None, brush_mode=None,
           object_console=False, object_canvas=False, brush_replay=None, reopen_brush=False):
    assets = out / ("desktop-ide" if view == "AS2" else "desktop-ide-as3")
    history = None
    if brush_replay is not None:
        assets, history = brush_replay
    document = "/" + filename
    command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
               mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", document,
               "--", "--native-spawn", mode, assets / "desktop-paired.dis")
    env = dict(os.environ, LD_PRELOAD=str(work / "camera.so"), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
               FVM_PAIRED_FRAME_TIMING="1", FVM_IDE_CRASH_DIR=str(work / "reports"))
    if object_console:
        env["FVM_OBJECT_BUILD_FROM_CONSOLE"] = "1"
    if object_canvas:
        env["FVM_OBJECT_CANVAS"] = "1"
    if reopen_brush:
        saved_svg = (work / filename).read_bytes()
        env["FVM_OBJECT_REOPEN_BRUSH"] = "1"
    if history is not None:
        env["FVM_OBJECT_BRUSH_HISTORY"] = history
    if example is not None:
        env["FVM_HELP_EXAMPLE"] = str(example)
    if brush_mode is not None:
        env["FVM_REPLAY_BRUSH_MODE"] = brush_mode
    if scenario == "image-import" and mode == "--jit":
        env["FVM_REPLAY_IMAGE_PALETTE"] = "1"
    if scenario == "api-context" and filename.endswith(".as2"):
        env["FVM_REPLAY_API_TUTORIAL_AVM1"] = "1"
    if scenario == "api-context" and mode == "--jit":
        env["FVM_REPLAY_API_TUTORIAL_RU"] = "1"
    if scenario == "completion-resize":
        env["FVM_REPLAY_COMPLETION_RESIZE"] = "1"
    if scenario == "text-scroll-mdi":
        env["FVM_REPLAY_GROUPED_TEXT_SCROLL"] = "1"
        (work / "mdi-wheel-sent").unlink(missing_ok=True)
    for marker in ("table-ready", "dis-paused", "table-shifted", "dis-resumed"):
        (work / marker).unlink(missing_ok=True)
    with subprocess.Popen(command, cwd=work, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          start_new_session=True, text=True) as process:
        if history is not None:
            shifted = paused_input(process, work, timeout=timeout)
        else:
            shifted = scenario in ("windows", "auxiliary", "chrome", "wide", "selection", "drawing", "source-gutter", "movie-source", "terminal-scroll", "source-flow", "completion-resize", "help-examples", "api-context", "course-links", "movieclip-lesson", "debug-session", "object-editor", "onion", "mixed-keys", "timing", "frame-source", "library-place", "image-import", "library-removal", "library-update", "scene-navigation") or paused_input(
                process, work, settle=scenario in ("ink", "brush-modes", "brush-selection", "draft-nodes", "pen", "outline", "text-scroll", "text-scroll-mdi"),
                timeout=timeout if scenario in ("ink", "brush-modes", "brush-selection", "draft-nodes", "pen", "source-catalog") else 15)
        try:
            report, _ = process.communicate(timeout=timeout)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            report, _ = process.communicate()
            raise RuntimeError(f"{mode} {scenario} replay timed out\n{report}") from None
    lines = report.splitlines()
    expected = ["AS3 table phase 7", "FVM_PAIRED_CAMERA move 0 -120", "FVM_PAIRED_CAMERA settle 0 -120",
                "FVM_PAIRED_CAMERA settle 0 -40", "FVM_PAIRED_CAMERA settle 0 -80",
                "PASS AS3 retained the wheel reversal across the file dialog layouts",
                "PASS MovieClip desktop: independent panes and acknowledged shutdown"]
    if scenario == "chrome":
        expected = ["PASS desktop window bevels, paper and shadows", "PASS desktop Files button, pointer and three columns",
                    "PASS desktop Files dismissed", expected[-1]]
    if scenario == "wide":
        expected = ["PASS AS3 maximized SVG followed 2560 and 3840 pixel viewports",
                    "PASS AS3 kept the normal SVG pane beyond x=2048 across full layouts", expected[-1]]
    if scenario == "windows":
        expected = ["PASS AS3 Scene minimized and restored through its own shelf card and minimap tile",
                    "PASS AS3 exposed a covered window on mouse down before releasing",
                    "PASS AS3 Scene and SVG moved by the same camera offset", expected[-1]]
        if sum(line.startswith("FVM_PAIRED_DRAG 41 ") for line in lines) < 2:
            raise RuntimeError(f"{mode} native auxiliary drag frames missing\n{report}")
    if scenario == "auxiliary":
        expected = ["PASS AS3 Output restored through its own shelf card and minimap tile",
                    "PASS AS3 Movie Preview and Output followed the shared desktop camera", expected[-1]]
        if sum(line.startswith("FVM_PAIRED_DRAG 50 ") for line in lines) < 2:
            raise RuntimeError(f"{mode} native Output drag frames missing\n{report}")
    if scenario == "scene":
        expected = [f"AS3 scene phase {index}" for index in range(26)] + [expected[-1]]
    if scenario == "onion":
        phases = [line for line in lines if line.startswith("AS3 onion phase ")]
        if phases != [f"AS3 onion phase {step}" for step in range(7)]:
            raise RuntimeError(f"{mode} incomplete onion transitions {phases}\n{report}")
        expected = ["PASS AS3 showed adjacent vector and nested bitmap with transparent edges over an opaque backdrop",
                    "PASS AS3 hid only the adjacent artwork while playing",
                    "PASS AS3 restored onion skin when playback reached the last frame", expected[-1]]
    if scenario == "image-import":
        expected = ["PASS AS3 rejected a truncated image and imported the intact bitmap", expected[-1]]
    if scenario == "library-update":
        expected = ["PASS AS3 updated a shared MovieClip, undid and redid the replacement", expected[-1]]
    if scenario == "scene-navigation":
        expected = ["PASS entered numeric guides and snapped the ruler zero on release",
                    "PASS selected a layer and frame from the scene matrix",
                    "PASS native double-click entered Holder then Pulse in place with muted context", expected[-1]]
    if scenario == "library-removal":
        expected = ["PASS AS3 reviewed two pages, cancelled and deleted the MovieClip with Undo and Redo", expected[-1]]
    if scenario == "library-place":
        expected = ["PASS AS3 placed a library bitmap and replayed its history", expected[-1]]
    if scenario == "frame-source":
        expected = ["PASS AS3 Output copied the exact AS2 frame trace",
                    "PASS Debug Movie followed an AS2 frame step to the exact compiled line",
                    "PASS AS3 saved the edited frame through the right shelf",
                    expected[-1]]
    if scenario == "timing":
        expected = ["PASS AS3 saved timeline fields through the right shelf", expected[-1]]
    if scenario == "mixed-keys":
        expected = ["PASS AS3 selected and toggled the root Actor layer",
                    "PASS AS3 retimed the Actor key with raster artwork and its Stop flag",
                    "PASS AS3 undid and redid the mixed key move", expected[-1]]
    if scenario == "selection":
        expected = [f"AS3 selection phase {index}" for index in range(10)] + [expected[-1]]
    if scenario == "drawing":
        expected = ["PASS independent fill and stroke controls", "PASS wide drawing dock and compact color controls",
                    "PASS relative transform duplicate and toolbar Undo", expected[-1]]
    if scenario == "outline":
        expected = ["PASS AS3 source shelf opened the installed API and extension catalogs",
                    "PASS AS3 outline paged, filtered and followed the live draft with Dis paused", expected[-1]]
    if scenario == "source-gutter":
        expected = ["PASS AS3 selected source text by dragging inside the native field",
                    "PASS AS3 selected a full source line including its newline",
                    "PASS AS3 moved the selected line through a drag",
                    "PASS AS3 copied the selected line with Ctrl pressed only at release",
                    "PASS AS3 gutter numbers, bookmark relocation and unsaved change",
                    "PASS AS3 gutter switched to saved change after the disk receipt",
                    "PASS AS3 resized the shelf in both directions and kept the gutter aligned",
                    "PASS AS3 gutter drew and cleared a confirmed Dis breakpoint", expected[-1]]
    if scenario == "movie-source":
        expected = ["PASS Debug Movie source gutter drew the guest-confirmed breakpoint",
                    "PASS Debug Movie stopped at the breakpoint chosen in the source gutter",
                    "PASS Debug Movie source followed Continue to the exact stopped line",
                    "PASS Debug Movie indicated the next line with a gutter arrow",
                    "PASS Debug Movie source followed Step without closing",
                    "PASS Debug Movie kept the live draft while stepping from the right shelf",
                    "PASS Debug Movie source gutter cleared the guest-confirmed breakpoint",
                    "PASS Debug Movie refused an unmapped line without drawing a breakpoint", expected[-1]]
    if scenario == "text-scroll":
        expected = ["PASS AS3 source consumed fractional wheel on both axes, diagonally and with Shift, "
                    "cancelled and released outside with Dis paused", expected[-1]]
    if scenario == "text-scroll-mdi":
        expected = ["PASS AS3 grouped source scrolled with Dis paused", expected[-1]]
    if scenario == "terminal-scroll":
        expected = ["PASS AS3 terminal kept scrollback and followed new output only from the end", expected[-1]]
    if scenario == "debug-session":
        expected = ["PASS bound editor shows the next execution line",
                    "PASS bound AS2 completion opened and inserted the MovieClip property",
                    "PASS bound source context added the selected property to Movie Watch",
                    "PASS debugger help illustrated the visible controls and open submenu as SVG",
                    "PASS Movie Watch fitted the graph above the breakpoint footer",
                    "PASS Movie Watch fitted a scalar card to its single value",
                    "PASS Movie Watch moved the AS2 scalar card while the pointer was held",
                    "PASS Movie Watch shows the compiled scene's authored layers",
                    "PASS F2 set a guest-confirmed breakpoint on the call line in the bound editor",
                    "PASS Movie Watch and Pause stay visible while the guest runs",
                    "PASS paused the guest from the retained debugger controls", expected[-1]]
    if reopen_brush:
        expected = ["PASS the saved brush appeared in a fresh desktop session",
                    "PASS the reopened brush editor contained the exact saved AS2 script",
                    "PASS Test Movie ran the restored brush's saved AS2 script", expected[-1]]
    elif scenario == "object-editor" and object_canvas:
        expected = ["PASS the bound source closed using the title button",
                    "PASS the SVG arrow selected a figure while its source editor stayed open",
                    "PASS the fresh brush opened an editable bound script from its context menu"]
        if history is None:
            expected.append("PASS the fresh brush and its script were saved in the same SVG")
        else:
            expected.extend(["PASS source was editable while Dis and the fit were blocked",
                             "PASS Undo removed the last brush and preserved the two earlier strokes",
                             "PASS Save wrote the surviving brush strokes"])
            if history == "redo":
                expected.extend(["PASS Redo restored the cancelled brush after the earlier Save",
                                 "PASS Save wrote the restored brush and its script"])
        expected.append("PASS MovieClip desktop: independent panes and acknowledged shutdown")
    elif scenario == "object-editor":
        expected = (["PASS Build Run from the console opened the bound AS2 rotation script"] if object_console else
                    ["PASS AS3 selected artwork on an existing scene timeline",
                     "PASS the bound AS2 editor displayed its single this completion",
                     "PASS object code reopened the same unsaved draft with keyboard focus",
                     "PASS the bound compiler marked the source with a balloon that can span the shelf",
                     "PASS the diagnostic balloon moved away from the mouse pointer",
                     "PASS Escape hid the message and F8 reopened it on the same error",
                     "PASS Build Run opened a movie for the bound AS2 rotation script",
                     "PASS Debug opened the exact bound AS2 source at a scene stop",
                     "PASS Debug Movie followed an AS2 object script step in the same source window",
                     "PASS Debug continued the bound AS2 MovieClip and produced its trace",
                     "PASS Debug closed the movie after continuation"]) + [expected[-1]]
    if scenario == "help-examples":
        output = ("Array.sort: 20,10,3", "ByteArray: IDE", "Graphics: rectangle 80", "Timer: 1",
                  "Event: complete, accepted=false", "Timeline: 1/1", "TextField: Draft 5 true")
        expected = ["PASS AS3 edited and ran Array.sort: 3,10,20" if example == len(output) else
                    f"PASS AS3 searched and ran {output[example]}", expected[-1]]
    if scenario == "movieclip-lesson":
        expected = ["PASS AS3 read the MovieClip exercise and followed its offline linkage guide", expected[-1]]
    if scenario == "course-links":
        expected = ["PASS AS3 followed Steps.as3 in the course and opened the installed source as an editor draft", expected[-1]]
    if scenario == "api-context":
        expected = ["PASS API Tutorial opened the exact method example",
                    "PASS API Tutorial opened a different example for the property or constant", expected[-1]]
    if scenario == "source-catalog":
        expected = ["PASS AS3 expanded an API class with the arrow keys and grouped its symbols",
                    "PASS AS3 followed the localized ZIP reference link on a white page",
                    "PASS AS3 read the Russian constant declaration, behavior and working sorting example from ZIP",
                    "PASS AS3 restored minimized help from its shelf card",
                    "PASS AS3 inserted the selected API constant by double-click and saved it",
                    "PASS AS3 opened the selected constant's example from the context menu",
                    "PASS AS3 read the English function signature, parameter units and timer example from ZIP",
                    "PASS AS3 edited and saved with help minimized",
                    "PASS AS3 repainted the resized native window while Dis was paused",
                    "PASS AS3 enabled the open Files menu when the viewport reply arrived",
                    "PASS AS3 clicked the Files control at the new right edge",
                    "PASS AS3 restored the native width and its Files hit target", expected[-1]]
    if scenario == "source-flow":
        expected = ["PASS AS3 saved a multi-part draft with a supplementary character",
                    "PASS AS3 painted the saved multi-part draft",
                    "PASS AS3 selected a local completion from its context menu",
                    "PASS AS3 selected an automatically opened API completion with the keyboard", expected[-1]]
    if scenario == "completion-resize":
        # EN: The SDL replay releases the corner only after the pane covers a new pixel.
        # RU: SDL-сценарий отпускает угол лишь после появления окна в новой точке.
        if not any(int(dx) > 0 and int(dy) > 0 for _, dx, dy in
                   (line.split()[1:] for line in lines if line.startswith("FVM_PAIRED_RESIZE "))):
            raise RuntimeError(f"{mode} did not present a retained resize frame\n{report}")
        expected = ["PASS AS3 opened and applied automatic completion after dragging the editor larger",
                    "PASS AS3 opened and applied Ctrl+Space completion in the resized editor", expected[-1]]
    if scenario == "pen":
        expected = [expected[-1]]
        samples = [int(line.split()[4]) for line in lines if line.startswith("AS3 Pen sample ")]
        if len(samples) != 12:
            raise RuntimeError(f"{mode} expected 12 visible Pen samples\n{report}")
        print(f"{mode} Pen after 96 cubic anchors p95={percentile(samples)} ms, max={max(samples)} ms", flush=True)
    if scenario == "ink":
        expected = ["PASS AS3 switched from Brush to Selection with the stroke still visible",
                    "PASS AS3 kept the first pointer tap while switching to the selection tool",
                    "PASS AS3 saved the brush as a filled SVG path",
                    "PASS AS3 brush remained visible on release and Undo cleared it",
                    "PASS AS3 restored the local stroke with Redo while Dis was stopped",
                    "PASS AS3 translated, undid and redid the local brush stroke",
                    "PASS AS3 moved a local brush node and replayed the edit",
                    "PASS AS3 copied, deleted, cut and pasted the local outline with Undo and Redo",
                    "PASS AS3 applied numeric position and duplicated a local outline with Undo and Redo", expected[-1]]
        samples = [int(line.split()[4]) for line in lines if line.startswith("AS3 brush sample ")]
        if len(samples) != 19:
            raise RuntimeError(f"{mode} expected 19 visible brush samples\n{report}")
        print(f"{mode} brush samples p95={percentile(samples)} ms, max={max(samples)} ms", flush=True)
    if scenario == "brush-modes":
        expected = ["PASS AS3 protected the stroke while the pointer was down",
                    "PASS AS3 kept the fitted outline clipped with Dis stopped", expected[-1]]
    if scenario == "brush-selection":
        expected = ["PASS AS3 recolored the retained draft through Selection, with local Undo and Redo", expected[-1]]
    if scenario == "draft-nodes":
        expected = ["PASS AS3 applied all nine draft node commands and replayed the geometry with Dis stopped", expected[-1]]
    if not shifted or process.returncode or not all(item in lines for item in expected):
        raise RuntimeError(f"{mode} {scenario} replay failed\n{report}")
    if reopen_brush:
        if (work / filename).read_bytes() != saved_svg or list(work.glob("*.as2")):
            raise RuntimeError(f"{mode} reopened brush source changed the saved SVG or wrote a standalone file")
        print(f"PASS {mode} AS3 reopened the restored brush and ran its saved AS2 script in Test Movie",
              flush=True)
        return
    if scenario == "chrome":
        if (work / filename).read_bytes() != SCENE.encode():
            raise RuntimeError(f"{mode} {view} opening Files changed the drawing")
        print(f"PASS {mode} {view} window, rail, Files grid, pointer and dismissal", flush=True)
        return
    if scenario == "wide":
        print(f"PASS {mode} AS3 maximized SVG resize and normal pane placement on the 4K desktop", flush=True)
        return
    if scenario == "windows":
        print(f"PASS {mode} AS3 window order, native drag, Scene shelf and camera", flush=True)
        return
    if scenario == "auxiliary":
        print(f"PASS {mode} AS3 Movie Preview and Output shelf, minimap, native drag and camera", flush=True)
        return
    if scenario == "source-catalog":
        print(f"PASS {mode} AS3 API categories, help minimize/restore/close, bilingual ZIP, insertion, resize and Files receipt",
              flush=True)
        return
    if scenario == "help-examples":
        print(f"PASS {mode} {expected[0][5:]}", flush=True)
        return
    if scenario == "movieclip-lesson":
        print(f"PASS {mode} AS3 MovieClip lesson steps, code and offline guide link", flush=True)
        return
    if scenario == "api-context":
        if (work / filename).read_bytes() != b"trace(1);\n":
            raise RuntimeError(f"{mode} browsing API examples changed {filename}")
        locale = "RU" if mode == "--jit" else "EN"
        print(f"PASS {mode} {filename} opens distinct {locale} API examples", flush=True)
        return
    if scenario == "course-links":
        source = Path(__file__).resolve().parents[1] / "as3/course/Steps.as3"
        for copy in ("CourseReader.txt", "CourseEditor.txt"):
            if (work / copy).read_bytes() != source.read_bytes():
                raise RuntimeError(f"{mode} {copy} changed the bundled course source")
        if (work / "Steps.as3").exists():
            raise RuntimeError(f"{mode} opening the course example created a file without Save")
        print(f"PASS {mode} Steps.as3 lesson link, exact reader copy and editable draft", flush=True)
        return
    if scenario == "debug-session":
        print(f"PASS {mode} bound AS2 completion, Movie Watch layout, SVG control help and Continue/Pause", flush=True)
        return
    if scenario == "object-editor":
        if history is not None:
            check_brush_history_save(work, filename, mode, history)
            result = ("Redo saved one restored brush and its original AS2 script" if history == "redo" else
                      "Undo during brush fitting and Save without the cancelled drawing or code")
            print(f"PASS {mode} AS3 {result}", flush=True)
            return
        elif object_canvas:
            root = ElementTree.parse(work / filename).getroot()
            scene = next(node.text for node in root if node.get("id") == "flashvm-scene-v1")
            rows = scene.splitlines()
            code = 'trace("fresh brush");'.encode().hex()
            clips = [row.split("|")[1] for row in rows if row.startswith("C|") and row.endswith("|" + code)]
            layer = rows.index("L|Actor|1")
            next_layer = next((i for i in range(layer + 1, len(rows)) if rows[i].startswith("L|")), len(rows))
            if len(clips) != 1 or not any(row.startswith("P|~|" + clips[0] + "|") for row in rows[layer:next_layer]):
                raise RuntimeError(f"{mode} did not save the exact new brush clip and its AS2 source on Actor")
            if list(work.glob("*.as2")):
                raise RuntimeError(f"{mode} wrote a separate AS2 file for a brush draft")
        timings = ", ".join(line for line in lines if line.startswith(("Object script opened in ", "Object script reopened ")))
        label = "bound editor title close, SVG selection and context menu on fresh ink" if object_canvas else (
            "bound AS2 Run from the Build console" if object_console else "bound AS2 diagnostic, Run and source-level Debug")
        print(f"PASS {mode} AS3 {label}. {timings}", flush=True)
        return
    if scenario == "drawing":
        print(f"PASS {mode} AS3 compact colors, numeric transform duplicate and visual Undo", flush=True)
        return
    if scenario == "outline":
        if (work / filename).read_bytes() != OUTLINE_SOURCES[filename].encode():
            raise RuntimeError(f"{mode} outline wrote to the source file")
        print(f"PASS {mode} AS3 live outline for {filename} with Dis paused", flush=True)
        return
    if scenario == "source-gutter":
        if (work / filename).read_text(encoding="utf-8") != "# inserted\n" + GUTTER_PROGRAM:
            raise RuntimeError(f"{mode} source gutter changed unrelated file bytes")
        print(f"PASS {mode} AS3 source numbers, bookmarks, saved marks, breakpoint and shelf divider", flush=True)
        return
    if scenario == "movie-source":
        if (work / filename).read_bytes() != MOVIE_SOURCE.encode():
            raise RuntimeError(f"{mode} Movie Source changed the workspace file")
        print(f"PASS {mode} AS3 Debug Movie source points and unmapped line refusal", flush=True)
        return
    if scenario == "text-scroll":
        if (work / filename).read_bytes() != VIEWPORT_SOURCE.encode() or any(
                line.startswith("FVM_PAIRED_CAMERA move ") for line in lines):
            raise RuntimeError(f"{mode} text scroll changed the source file or moved the desktop")
        patches = [line.split()[1:] for line in lines if line.startswith("FVM_PAIRED_TEXT_VIEWPORT ")]
        if len(patches) < 4 or any(int(top) < 30 or int(right) > 480 or int(bottom) > 265
                                   for _, _, top, right, bottom in patches):
            raise RuntimeError(f"{mode} did not keep wheel presentations inside the editor body\n{report}")
        print(f"PASS {mode} AS3 two-axis fine wheel, Shift-wheel and bounded source redraw with Dis paused", flush=True)
        return
    if scenario == "text-scroll-mdi":
        patches = [line.split()[1:] for line in lines if line.startswith("FVM_PAIRED_TEXT_VIEWPORT ")]
        if (work / filename).read_bytes() != VIEWPORT_SOURCE.encode() or not shifted or not patches or any(
                int(key) < 13 or int(top) < 80 or int(right) > 850 or int(bottom) > 410
                for key, _, top, right, bottom in patches):
            raise RuntimeError(f"{mode} did not present a bounded grouped text update\n{report}")
        print(f"PASS {mode} AS3 grouped editor body scrolled with Dis paused", flush=True)
        return
    if scenario == "terminal-scroll":
        if (work / filename).read_bytes() != SCROLL_PROGRAM.encode():
            raise RuntimeError(f"{mode} terminal replay changed the source file")
        print(f"PASS {mode} AS3 terminal scrollback and following live output from Limbo", flush=True)
        return
    if scenario == "source-flow":
        if (work / filename).read_bytes() != (LONG_DRAFT + DRAFT_EDIT + "\nrow00\nArray.push").encode():
            raise RuntimeError(f"{mode} saved draft differs from the original plus the edit and completion")
        print(f"PASS {mode} AS3 multi-part source input, exact save, coloring, completion and close", flush=True)
        return
    if scenario == "completion-resize":
        if (work / filename).read_bytes() != (COMPLETION_DRAFT + "\nArray.join\nArray.reverse").encode():
            raise RuntimeError(f"{mode} resized editor saved unexpected completion text")
        print(f"PASS {mode} AS3 automatic and Ctrl+Space completion after editor resize", flush=True)
        return
    if scenario == "pen":
        paths = ElementTree.parse(work / "Scene.svg").getroot().findall("{http://www.w3.org/2000/svg}path")
        pen = [path for path in paths if path.get("stroke") == "#245ac4" and path.get("fill") == "none"]
        if len(pen) != 2:
            raise RuntimeError(f"{mode} expected two saved Pen paths")
        drawn, closed = (path.get("d", "").split() for path in pen)
        if drawn.count("C") != 96 or "Z" in drawn or not closed or closed[-1] != "Z":
            raise RuntimeError(f"{mode} expected an open path of 96 cubics and a closed path")
        print(f"PASS {mode} AS3 Pen handles with Dis paused and exact open/closed SVG paths", flush=True)
        return
    if scenario == "scene":
        if (work / "Scene.svg").read_text(encoding="utf-8") != OBJECTS:
            raise RuntimeError("Scene controls changed the original file")
        print(f"PASS {mode} AS3 local tabs, scroll and drag, pen, layer visibility, alignment and Undo", flush=True)
        return
    if scenario == "scene-navigation":
        if (work / filename).read_bytes() != NAVIGATION_SCENE.encode():
            raise RuntimeError(f"{mode} navigation altered the saved scene")
        print(f"PASS {mode} AS3 layer matrix, nested native double-click, exact guides and snapped ruler zero", flush=True)
        return
    if scenario == "onion":
        if (work / filename).read_bytes() != ONION_SCENE.encode():
            raise RuntimeError(f"{mode} onion replay changed the source file")
        print(f"PASS {mode} AS3 onion skin with adjacent vector, nested bitmap and playback", flush=True)
        return
    if scenario == "image-import":
        image = base64.b64encode((work / "Sprite.png").read_bytes()).decode("ascii")
        definition = f"B|4|Bitmap_4|png|64|64|{image}\n"
        placement = "P|~|4|0|0|1|~|M 70 70 L 134 70 L 134 134 L 70 134 Z \n"
        wanted = MIXED_KEYS.replace("L|Backdrop|1", definition + "L|Backdrop|1", 1)
        wanted = wanted.replace("L|Actor|1", placement + "L|Actor|1", 1)
        expected_rows = ElementTree.fromstring(wanted).find("{*}metadata")
        actual = ElementTree.parse(work / "Imported.svg").getroot().find("{*}metadata")
        if actual is None or actual.text != expected_rows.text or (work / filename).read_bytes() != MIXED_KEYS.encode():
            raise RuntimeError(f"{mode} import changed other records or the source SVG")
        print(f"PASS {mode} AS3 image import, one Undo/Redo and saved SVG", flush=True)
        return
    if scenario == "library-update":
        expected_rows = ElementTree.fromstring(UPDATE_RESULT).find("{*}metadata")
        actual = ElementTree.parse(work / "Updated.svg").getroot().find("{*}metadata")
        if actual is None or actual.text != expected_rows.text or (work / filename).read_bytes() != UPDATE_SCENE.encode():
            raise RuntimeError(f"{mode} update changed unrelated rows or the source SVG")
        print(f"PASS {mode} AS3 MovieClip Update, Undo, Redo and saved SVG", flush=True)
        return
    if scenario == "library-removal":
        expected_rows = ElementTree.fromstring(REMOVAL_RESULT).find("{*}metadata")
        actual = ElementTree.parse(work / "Removed.svg").getroot().find("{*}metadata")
        if actual is None or actual.text != expected_rows.text or (work / filename).read_bytes() != REMOVAL_SCENE.encode():
            raise RuntimeError(f"{mode} removal changed unrelated rows or the source SVG")
        print(f"PASS {mode} AS3 MovieClip review, Cancel, Undo, Redo and saved SVG", flush=True)
        return
    if scenario == "library-place":
        placement = "P|~|1|0|0|1|~|M 70 70 L 134 70 L 134 134 L 70 134 Z \n"
        wanted = MIXED_KEYS.replace("L|Actor|1", placement + "L|Actor|1", 1).replace("E|3\n", placement + "E|3\n", 1)
        expected_rows = ElementTree.fromstring(wanted).find("{*}metadata")
        actual = ElementTree.parse(work / "Placed.svg").getroot().find("{*}metadata")
        if actual is None or actual.text != expected_rows.text or (work / filename).read_bytes() != MIXED_KEYS.encode():
            raise RuntimeError(f"{mode} library placement changed unrelated rows or the source SVG")
        print(f"PASS {mode} AS3 library placement, Undo, Redo and saved SVG", flush=True)
        return
    if scenario == "frame-source":
        wanted = MIXED_KEYS.replace("S|3|", "S|1|" + b'trace("FRAME_PROOF");\nstop();'.hex() + "\nS|3|")
        if (work / "Edited.svg").read_bytes() != wanted.encode() or (work / filename).read_bytes() != MIXED_KEYS.encode():
            raise RuntimeError(f"{mode} frame edit changed unrelated scene data")
        for path in ("Draft.as2", "Recovered.as2"):
            if (work / path).read_bytes() != 'trace("Загрузка");\n'.encode():
                raise RuntimeError(f"{mode} frame file round trip changed {path}")
        _, movie, offset = read_movie(work / "Script.swf", 8)
        frame = 1
        actions = []
        labels = []
        for tag, payload in records(movie, offset):
            if tag == 1:
                frame += 1
            elif tag == 12:
                actions.append((frame, b"FRAME_PROOF" in payload, b"stop\0" in payload))
            elif tag == 43:
                labels.append((frame, payload))
        if frame != 9 or actions != [(1, True, True), (3, False, True)] or labels != [(3, b"Arrival\0")]:
            raise RuntimeError(f"{mode} SWF 8 changed frame actions or label")
        print(f"PASS {mode} AS3 loaded and saved AS2, verified Output and Debug Movie source, preserved SVG and exported SWF 8", flush=True)
        return
    if scenario == "timing":
        wanted = MIXED_KEYS.replace("M|4|8", "M|24|17").replace("N|3|Arrival", "N|1|Launch\nN|3|Arrival")
        wanted = wanted.replace("L|Child|1", "M|12|6\nN|1|Inside\nL|Child|1")
        if (work / "Edited.svg").read_bytes() != wanted.encode() or (work / filename).read_bytes() != MIXED_KEYS.encode():
            raise RuntimeError(f"{mode} timing edit changed the cover, library or another frame")
        _, movie, offset = read_movie(work / "Timed.swf", 17, version=9, fps=24)
        frame = 1
        labels = []
        child = []
        for tag, payload in records(movie, offset):
            if tag == 1:
                frame += 1
            elif tag == 43:
                labels.append((frame, payload))
            elif tag == 39 and payload[:4] == b"\x03\0\x06\0":
                child = list(records(payload, 4))
        if (sum(tag == 1 for tag, _ in child) != 6 or
                [data for tag, data in child if tag == 43] != [b"Inside\0"]):
            raise RuntimeError(f"{mode} SWF 9 lost clip duration or label")
        if frame != 18 or labels != [(1, b"Launch\0"), (3, b"Arrival\0")]:
            raise RuntimeError(f"{mode} SWF 9 lost the timing or labels")
        print(f"PASS {mode} AS3 edited labels, rate and duration in SVG and exported SWF 9", flush=True)
        return
    if scenario == "mixed-keys":
        actual = ElementTree.parse(work / "Edited.svg").getroot().find("{*}metadata")
        wanted = ElementTree.fromstring(MIXED_KEYS.replace("K|2|1", "K|3|3")).find("{*}metadata")
        if actual is None or actual.text != wanted.text or (work / filename).read_bytes() != MIXED_KEYS.encode():
            raise RuntimeError(f"{mode} mixed timeline edit changed other scene rows or lost the moved flags")
        print(f"PASS {mode} AS3 edited root layers and retained the library, bitmap, frame script and label", flush=True)
        return
    if scenario == "selection":
        paths = ElementTree.parse(work / "Scene.svg").getroot().findall("{http://www.w3.org/2000/svg}path")
        fills = sum(path.get("fill") == "#e18437" and path.get("stroke") == "none" for path in paths)
        strokes = sum(path.get("fill") == "none" and path.get("stroke") == "#245ac4" for path in paths)
        if len(paths) != 4 or fills != 2 or strokes != 2:
            raise RuntimeError(f"{mode} expected two saved fill and two saved stroke pieces")
        print(f"PASS {mode} AS3 separate fill, stroke and marquee editing", flush=True)
        return
    if scenario == "brush-modes":
        paths = ElementTree.parse(work / filename).findall("{*}path")
        fills = [path for path in paths if path.get("fill") == "#245ac4"]
        if not any(path.get("stroke") == "#b63245" for path in paths) or len(fills) != 1:
            raise RuntimeError(f"{mode} {brush_mode} expected the clipped brush and the protected stroke")
        pieces = fills[0].get("d", "").split("M ")[1:]
        if brush_mode == "inside":
            expect = [(384,), (416, 540), (620, 670)]
        else:
            expect = [(384,), (416,)] if brush_mode == "fills" else [(140,), (670,)]
        if len(pieces) != len(expect) or any(
                f"{x} 292" not in piece for piece, edges in zip(pieces, expect) for x in edges):
            raise RuntimeError(f"{mode} {brush_mode} the saved SVG did not match the protected edges")
        if brush_mode == "inside-draft":
            green = [path for path in paths if path.get("fill") == "#229955"]
            outline = green[0].get("d", "") if len(green) == 1 else ""
            first = [int(word) for word in fills[0].get("d", "").split() if word not in "MLQCZ"]
            second = [int(word) for word in outline.split() if word not in "MLQCZ"]
            if outline.count("M ") != 2 or not second or max(second[::2]) > max(first[::2]):
                raise RuntimeError(f"{mode} a second stroke escaped the first draft's protected fill")
        print(f"PASS {mode} AS3 {brush_mode} kept the live and fitted brush clipped with Dis stopped, then saved", flush=True)
        return
    if scenario == "brush-selection":
        paths = ElementTree.parse(work / filename).findall("{*}path")
        if [path.get("fill") for path in paths] != ["#e18437", "#229955"]:
            raise RuntimeError(f"{mode} expected only the original fill and the recolored path")
        print(f"PASS {mode} AS3 Selection recolored the retained brush with Dis stopped, undid, redid and saved", flush=True)
        return
    if scenario == "draft-nodes":
        wanted = ElementTree.parse(work / "expected-draft.svg").find("{*}path")
        paths = ElementTree.parse(work / filename).findall("{*}path")
        saved = [item for item in paths if item.get("fill") == "#245ac4"]
        if (len(saved) != 1 or len(paths) != 2 or paths[0].get("fill") != "#e18437" or
                saved[0].get("d", "").split() != wanted.get("d", "").split() or
                saved[0].get("data-flashvm-joins") != wanted.get("data-flashvm-joins")):
            raise RuntimeError(f"{mode} expected the original figure and the exact open draft with its join modes")
        print(f"PASS {mode} AS3 nine draft node commands, Undo/Redo with Dis stopped and exact SVG Save", flush=True)
        return
    if scenario == "ink":
        paths = ElementTree.parse(work / filename).findall("{*}path")
        brush = [path for path in paths if path.get("fill") == "#245ac4"]
        if len(brush) != 1 or len(paths) != 2 or paths[0].get("fill") != "#e18437":
            raise RuntimeError(f"{mode} expected the edited brush and the original figure in the saved SVG")
        words = brush[0].get("d", "").split()
        endpoints = []
        index = 0
        while index < len(words):
            stride = {"M": 3, "L": 3, "C": 7, "Z": 1}[words[index]]
            index += stride
            if stride > 1:
                endpoints.append((int(words[index - 2]), int(words[index - 1])))
        if not any(30 <= x <= 70 and 330 <= y <= 355 for x, y in endpoints):
            raise RuntimeError(f"{mode} the moved anchor is missing from the saved SVG")
        print(f"PASS {mode} AS3 brush and local selection edits with Dis stopped, then explicit Save", flush=True)
        return
    print(f"PASS {mode} AS3 scroll with Dis paused, reversal, tile adoption, minimap jumps, fixed shelves and drag", flush=True)


# EN: Use the installed package and the same SVG as the launcher test.
# RU: Использовать установленный пакет и тот же SVG, что в проверке запуска.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--timeout", type=int, default=35, help="Seconds to finish after the replay begins")
    parser.add_argument("--scenario", choices=("camera", "windows", "auxiliary", "chrome", "wide", "scene", "ink", "brush-modes", "brush-selection", "draft-nodes", "pen", "selection", "drawing", "outline", "source-gutter", "movie-source",
                                              "text-scroll", "text-scroll-mdi", "terminal-scroll", "source-flow", "completion-resize", "source-catalog", "help-examples", "api-context", "course-links", "movieclip-lesson", "debug-session", "object-editor", "onion", "mixed-keys", "timing", "frame-source", "library-place", "image-import", "library-removal", "library-update", "scene-navigation"),
                        default="camera")
    parser.add_argument("--object-console", action="store_true", help="run the bound AS2 console regression")
    parser.add_argument("--object-canvas", action="store_true", help="check the bound editor title and fresh artwork")
    history = parser.add_mutually_exclusive_group()
    history.add_argument("--object-brush-undo", dest="brush_history", action="store_const", const="undo",
                         help="save after Undo during the AS brush fit")
    history.add_argument("--object-brush-redo", dest="brush_history", action="store_const", const="redo",
                         help="restore and save a brush undone during fitting")
    parser.add_argument("--example", type=int, choices=range(8), action="append",
                        help="Run selected help examples (7 checks editing); default is all")
    args = parser.parse_args()
    with TemporaryDirectory(prefix="desktop-camera-") as directory:
        work = Path(directory)
        brush_replay = None
        if args.brush_history:
            brush_replay = (brush_history_movie(args.out.resolve(), work, args.brush_history), args.brush_history)
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        driver = {"completion-resize": "source-flow", "text-scroll-mdi": "text-scroll"}.get(args.scenario, args.scenario)
        source = Path(__file__).with_name(f"paired-sdl-as3-{driver}.c")
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, source, "-o", work / "camera.so", "-ldl"],
                       check=True)
        for mode in ("--no-jit", "--jit"):
            if args.scenario == "chrome":
                (work / "Scene.svg").write_bytes(SCENE.encode())
                language = work / ".flashvm-as3-language"
                language.unlink(missing_ok=True)
                replay(args.out.resolve(), work, mode, args.scenario, timeout=args.timeout, view="AS2")
                if mode == "--jit":
                    language.write_text("1", encoding="ascii")
                replay(args.out.resolve(), work, mode, args.scenario, timeout=args.timeout)
            elif args.scenario == "outline":
                (work / ".flashvm-as3-language").write_text("1" if mode == "--jit" else "0", encoding="ascii")
                for filename, fixture in OUTLINE_SOURCES.items():
                    (work / filename).write_text(fixture, encoding="utf-8")
                    replay(args.out.resolve(), work, mode, args.scenario, filename, args.timeout)
            elif args.scenario == "source-gutter":
                (work / "Gutter.b").write_text(GUTTER_PROGRAM, encoding="utf-8")
                replay(args.out.resolve(), work, mode, args.scenario, "Gutter.b", args.timeout)
            elif args.scenario == "movie-source":
                (work / "DebugSource.as3").write_text(MOVIE_SOURCE, encoding="utf-8")
                replay(args.out.resolve(), work, mode, args.scenario, "DebugSource.as3", args.timeout)
            elif args.scenario in ("text-scroll", "text-scroll-mdi"):
                (work / "Viewport.as3").write_text(VIEWPORT_SOURCE, encoding="utf-8")
                replay(args.out.resolve(), work, mode, args.scenario, "Viewport.as3", args.timeout)
            elif args.scenario == "terminal-scroll":
                (work / "Scroll.b").write_text(SCROLL_PROGRAM, encoding="utf-8")
                replay(args.out.resolve(), work, mode, args.scenario, "Scroll.b", args.timeout)
            elif args.scenario == "help-examples":
                (work / "Outline.as3").write_text(SOURCE, encoding="utf-8")
                for index in args.example or range(8):
                    replay(args.out.resolve(), work, mode, args.scenario, "Outline.as3", args.timeout, example=index)
                    if index == 7 and ((work / "ArraySort.as3").exists() or
                                       (work / "Outline.as3").read_text(encoding="utf-8") != SOURCE):
                        raise RuntimeError(f"{mode} opening an editable example changed workspace sources")
            elif args.scenario == "source-catalog":
                (work / "Outline.as3").write_text(SOURCE, encoding="utf-8")
                replay(args.out.resolve(), work, mode, args.scenario, "Outline.as3", args.timeout)
            elif args.scenario == "movieclip-lesson":
                (work / "Lesson.as2").write_text("trace(1);\n", encoding="ascii")
                (work / ".flashvm-as3-language").write_text("1" if mode == "--jit" else "0", encoding="ascii")
                replay(args.out.resolve(), work, mode, args.scenario, "Lesson.as2", args.timeout)
            elif args.scenario == "api-context":
                for filename in ("Examples.as2", "Examples.as3"):
                    (work / filename).write_text("trace(1);\n", encoding="ascii")
                    (work / ".flashvm-as3-language").write_text("1" if mode == "--jit" else "0", encoding="ascii")
                    replay(args.out.resolve(), work, mode, args.scenario, filename, args.timeout)
            elif args.scenario == "course-links":
                (work / "Outline.as3").write_text(SOURCE, encoding="utf-8")
                (work / ".flashvm-as3-language").write_text("1" if mode == "--jit" else "0", encoding="ascii")
                replay(args.out.resolve(), work, mode, args.scenario, "Outline.as3", args.timeout)
            elif args.scenario == "source-flow":
                (work / "Draft.as3").write_text(LONG_DRAFT, encoding="utf-8")
                replay(args.out.resolve(), work, mode, args.scenario, "Draft.as3", args.timeout)
            elif args.scenario == "completion-resize":
                (work / "Draft.as3").write_text(COMPLETION_DRAFT, encoding="utf-8")
                replay(args.out.resolve(), work, mode, args.scenario, "Draft.as3", args.timeout)
            elif args.scenario == "scene-navigation":
                (work / "Scene.svg").write_bytes(NAVIGATION_SCENE.encode())
                replay(args.out.resolve(), work, mode, args.scenario, timeout=args.timeout)
            elif args.scenario in ("mixed-keys", "timing", "frame-source", "library-place", "image-import", "library-removal", "library-update"):
                if args.scenario == "image-import":
                    bitmap = next(row for row in MIXED_KEYS.splitlines() if row.startswith("B|1|"))
                    data = base64.b64decode(bitmap.split("|")[6])
                    (work / "Sprite.png").write_bytes(data)
                    (work / "Broken.png").write_bytes(data[:33])
                    (work / "Imported.svg").unlink(missing_ok=True)
                if args.scenario == "frame-source":
                    (work / "Draft.as2").write_bytes('trace("Загрузка");\n'.encode())
                    (work / "Recovered.as2").unlink(missing_ok=True)
                    (work / "Script.swf").unlink(missing_ok=True)
                if args.scenario in ("timing", "frame-source", "library-place", "image-import", "library-removal", "library-update"):
                    (work / ".flashvm-as3-language").write_text("1" if mode == "--jit" else "0", encoding="ascii")
                fixture = {"library-removal": REMOVAL_SCENE, "library-update": UPDATE_SCENE}.get(
                    args.scenario, MIXED_KEYS)
                (work / "Scene.svg").write_bytes(fixture.encode())
                (work / "Removed.svg").unlink(missing_ok=True)
                (work / "Updated.svg").unlink(missing_ok=True)
                (work / "Placed.svg").unlink(missing_ok=True)
                (work / "Edited.svg").unlink(missing_ok=True)
                (work / "Timed.swf").unlink(missing_ok=True)
                replay(args.out.resolve(), work, mode, args.scenario, timeout=args.timeout)
            elif args.scenario == "brush-modes":
                for brush_mode in ("behind", "fills", "inside", "inside-background", "inside-draft"):
                    fixture = BRUSH_INSIDE if brush_mode == "inside" else BRUSH_MODES
                    (work / "Scene.svg").write_text(fixture, encoding="utf-8")
                    replay(args.out.resolve(), work, mode, args.scenario, timeout=args.timeout, brush_mode=brush_mode)
            else:
                fixture = {"scene": OBJECTS, "windows": SCENE, "auxiliary": MIXED_KEYS, "object-editor": OBJECT_EDITOR_SCENE, "debug-session": ONION_SCENE, "selection": OUTLINED, "onion": ONION_SCENE}.get(args.scenario, SCENE)
                (work / "Scene.svg").write_text(fixture, encoding="utf-8")
                replay(args.out.resolve(), work, mode, args.scenario, timeout=args.timeout,
                       object_console=args.scenario == "object-editor" and args.object_console,
                       object_canvas=args.scenario == "object-editor" and (args.object_canvas or brush_replay is not None),
                       brush_replay=brush_replay)
                if args.scenario == "object-editor" and args.brush_history == "redo":
                    replay(args.out.resolve(), work, mode, args.scenario, timeout=args.timeout, reopen_brush=True)


if __name__ == "__main__":
    main()
