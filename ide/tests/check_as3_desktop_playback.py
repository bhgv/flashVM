# Copyright (c) 2026 bhgv
"""Check that the AS3 desktop compiles and renders an isolated Test Movie.
Проверить сборку и отрисовку отдельного Test Movie из IDE на AS3.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_paired_run_console import ROOT, paired_exchange

SOURCE = """package {
    import flash.display.Sprite;
    import flash.events.MouseEvent;
    public class Preview extends Sprite {
        public function Preview() {
            super();
            var brush:* = this.graphics;
            brush.beginFill(0x24b892);
            brush.drawRect(16, 16, 150, 100);
            brush.endFill();
            trace("native Test Movie");
            this.addEventListener("click", this.pressShape);
        }

        private function pressShape(event:MouseEvent):void {
            var samples:* = [];
            for (var index:Number = 0; index < 48; index = index + 1) {
                samples.push(1000 + index);
            }
            samples[1] = "é";
            this.drawPressed(0xc85825);
        }

        private function drawPressed(shade:Number):void {
            var brush:* = this.graphics;
            brush.clear();
            brush.beginFill(shade); // цвет 🎨
            brush.drawRect(16, 16, 150, 100);
            brush.endFill();
        }
    }
}
"""  # EN/RU: Distinct guest pixels and trace / отличимые пиксели и trace гостя.

# EN/RU: The step edits the object shown in the caller's Watch / шаг меняет объект в Watch вызывающей функции.
WATCH_SOURCE = SOURCE.replace('import flash.events.MouseEvent;',
                              'import flash.events.MouseEvent;\n    import flash.utils.Dictionary;').replace(
    'var samples:* = [];', 'var samples:* = [];\n            var alias:* = samples;').replace(
    'this.drawPressed(0xc85825);',
    'var entry:* = {count: 41};\n            entry.self = entry;\n            samples[2] = entry;\n'
    '            this.drawPressed(0xc85825, samples[2]);').replace(
    'drawPressed(shade:Number):void {',
    'drawPressed(shade:Number, state:*):void {\n            state.count = 42;\n'
    '            var lookup:* = new Dictionary(); lookup[1] = [state, 17]; lookup["1"] = "text";'
    ' lookup[state] = 3; state.dictionary = lookup;\n            delete state.count;')


WATCH_MARKERS = (
    "PASS AS3 Watch expanded the caller's captured array",
    "PASS AS3 Watch loaded additional fields from the stopped guest",
    "PASS AS3 Watch replaced a stopped array value and read it from the fresh VM snapshot",
    "PASS AS3 copied the edited SWF value in binary",
    "PASS AS3 copied the exact bytes and Latin-1 view of a SWF string",
    "PASS AS3 Watch opened the nested object in the caller's array",
    "PASS AS3 Watch kept the caller and refreshed the expanded object after Step Over",
    "PASS AS3 Watch cards showed named aliases, an array reference and an expanded self cycle",
    "PASS AS3 Watch highlighted the changed field after Step Over",
    "PASS AS3 Watch kept the scrolled card viewport after Step Over",
    "PASS AS3 Watch expanded typed Dictionary keys and their copied values",
    "PASS AS3 Watch expanded the positional tuple nested in a Dictionary",
    "PASS AS3 Watch marked a deleted field and copied its previous value",
    "PASS AS3 Watch cleared the removed row at the following stop",
    "PASS AS3 Watch copied, formatted and edited the clicked nested field in place",
    "PASS AS3 Watch displayed a paged expression, highlighted its changed result and copied the previous result",
    "PASS AS3 Watch moved a card, panned and zoomed independently, fitted the graph and revealed exact search results",
    "PASS AS3 Watch pinned and removed the exact field directly from its card",
    "PASS AS3 resumed and closed the stepped movie",
)  # EN/RU: Required guest UI receipts / обязательные подтверждения из интерфейса гостя.

TASKS_SOURCE = """package {
    import flash.display.Sprite;
    import flash.events.MouseEvent;
    import flashvm.Channel;
    public class Tasks extends Sprite {
        private var inbox:*;
        private var task:*;

        public function Tasks() {
            super();
            var input:* = new Channel("local", 1);
            this.inbox = input;
            this.task = Tasks.waitForClick(input);
            var brush:* = this.graphics;
            brush.beginFill(0x24b892);
            brush.drawRect(16, 16, 230, 160);
            brush.endFill();
            this.addEventListener("click", this.wake);
            trace("worker waiting for the timeline");
        }

        public static asinc function waitForClick(input:*):void {
            var value:* = input.recv();
            var index:Number = 0;
            while (index < 300000) {
                index = index + 1;
            }
        }

        private function wake(event:MouseEvent):void {
            var input:* = this.inbox;
            input.send("resume", 1);
        }
    }
}
"""


# EN: Run the paired AS3 package, open a native SWF guest and retire it in both engines.
# RU: Запустить пакет AS3, открыть штатного гостя SWF и завершить его в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--assets", type=Path, help="Use the installed AS3 auxiliary modules and SWF")
    parser.add_argument("--timeout", type=int, default=45, help="Seconds allowed for one desktop replay")
    parser.add_argument("--debug", action="store_true", help="step a compiled Debug Movie before playback")
    parser.add_argument("--apply", action="store_true", help="reject an invalid draft and run a rebuilt Debug Movie")
    parser.add_argument("--watch", action="store_true", help="expand and page a stopped caller's Watch object")
    closing = parser.add_mutually_exclusive_group()
    closing.add_argument("--close-edit", action="store_true", help="close a local Debug Movie during a Watch edit")
    closing.add_argument("--close-watch", action="store_true", help="close a local Debug Movie with a Watch page queued")
    parser.add_argument("--tasks", action="store_true", help="switch between independent SWF guest tasks")
    parser.add_argument("--inspector-shelf", action="store_true", help="click the contextual debugger column instead of using inspector shortcuts")
    args = parser.parse_args()
    os.environ.pop("FVM_REPLAY_INSPECTOR_SHELF", None)
    if args.inspector_shelf:
        os.environ["FVM_REPLAY_INSPECTOR_SHELF"] = "1"
    close_guest = args.close_watch or args.close_edit
    if args.tasks and (args.apply or args.watch or close_guest):
        parser.error("--tasks uses a separate guest from Apply and Watch")
    if close_guest and (args.apply or args.watch):
        parser.error("closing ends the guest during Watch and cannot be combined with --apply or --watch")
    args.debug = args.debug or args.apply or args.watch or close_guest or args.tasks
    source_name = "Tasks.as3" if args.tasks else "Preview.as3"
    source = TASKS_SOURCE if args.tasks else WATCH_SOURCE if args.watch else SOURCE
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-playback-") as directory:
        root = Path(directory)
        assets = args.assets.resolve() if args.assets else root / "assets"
        if args.assets is None:
            assets.mkdir()
            for module in args.disvm.parent.glob("*.dis"):
                shutil.copyfile(module, assets / module.name)
            shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
            subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                            "--disvm", args.disvm), check=True, timeout=30)
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            work.mkdir()
            (work / source_name).write_text(source, encoding="utf-8")
            if args.apply:
                (work / "rebuild.txt").write_text(SOURCE.replace("0xc85825", "0xa060d0"), encoding="utf-8")

            # EN/RU: Open the Watch fixture through the current startup route / открыть файл Watch при запуске.
            def desktop(connection):
                document = ("--document", "/" + source_name) if args.watch else ()
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, *document, "--",
                        "--native-spawn", mode, assets / "desktop-paired.dis")

            # EN/RU: Provide the SDL driver with the fixture's mapped line / передать SDL-сценарию номер строки.
            def player(connection):
                fixture = WATCH_SOURCE if args.watch else SOURCE
                anchor = "state.count = 42;" if args.watch else "brush.beginFill(shade);"
                line = next(number for number, row in enumerate(fixture.splitlines(), 1)
                            if row.strip().startswith(anchor))
                debug = ("FVM_REPLAY_MOVIE_DEBUG=1", f"FVM_REPLAY_BREAK_LINE={line}") if args.debug else ()
                apply = ("FVM_REPLAY_MOVIE_APPLY=1",) if args.apply else ()
                watch = ()
                if args.watch:
                    watch = ("FVM_REPLAY_MOVIE_WATCH_STEP=1",)
                elif close_guest:
                    watch = ("FVM_REPLAY_MOVIE_WATCH=1",)
                close_watch = ("FVM_REPLAY_MOVIE_CLOSE_WATCH=1",) if args.close_watch else ()
                if args.close_edit:
                    close_watch = ("FVM_REPLAY_MOVIE_CLOSE_EDIT=1",)
                tasks = ("FVM_REPLAY_MOVIE_TASKS=1",) if args.tasks else ()
                return ("env", "-u", "FVM_REPLAY_MOVIE_DEBUG", "-u", "FVM_REPLAY_MOVIE_APPLY",
                        "-u", "FVM_REPLAY_MOVIE_WATCH", "-u", "FVM_REPLAY_MOVIE_WATCH_STEP", "-u", "FVM_REPLAY_MOVIE_TASKS",
                        "-u", "FVM_REPLAY_MOVIE_CLOSE_WATCH", "-u", "FVM_REPLAY_MOVIE_CLOSE_EDIT",
                        "LD_PRELOAD=" + str(args.native_events),
                        *debug, *apply, *watch, *close_watch, *tasks, args.player, *connection, mode, "--window")

            stops = ("PASS AS3 Debug Movie stopped at entry",
                     "PASS AS3 Debug Movie reached a new stop after the source step",
                     "PASS AS3 installed a mapped SWF breakpoint",
                     "PASS AS3 Debug Movie stopped inside the nested pointer handler",
                     "PASS AS3 showed different locals after selecting the caller",
                     "PASS AS3 selected the exact Unicode line from the compiled source",
                     "PASS AS3 closed a Debug Movie while the guest was stopped") if args.debug else ()
            if args.apply:
                stops += ("PASS AS3 guest rejected an invalid breakpoint condition",
                          "PASS AS3 rejected an invalid draft while the old guest remained stopped",
                          "PASS AS3 installed a rebuilt SWF at its entry stop",
                          "PASS AS3 restored the breakpoint in the rebuilt SWF")
            elif args.debug:
                stops += ("PASS AS3 cleared the SWF breakpoint",)
            markers = (*stops, "PASS AS3 presented the compiled SWF and guest trace",
                       "PASS AS3 forwarded the pointer to the SWF guest",
                       "PASS AS3 closed the guest movie and returned to the source")
            if args.tasks:
                markers = ("PASS AS3 selected an independent Debug Movie worker",
                           "PASS AS3 returned to the worker's same stop without pausing the timeline",
                           "PASS AS3 closed a Debug Movie with a stopped worker")
            if args.watch:
                markers = WATCH_MARKERS
            if close_guest:
                pending = ("PASS guest Close clicked with a retained Watch page request",)
                if args.close_edit:
                    pending = ("PASS AS3 Watch loaded additional fields from the stopped guest",
                               "PASS guest Close clicked with a stopped array write queued")
                markers = (*stops[:4], "PASS AS3 Watch expanded the caller's captured array", *pending,
                           "PASS AS3 retired the guest and returned to the source during Watch",
                           "PASS AS3 closed a Debug Movie while the guest was stopped")
            paired_exchange(work, player, desktop,
                            "PASS MovieClip desktop: independent panes and acknowledged shutdown", markers,
                            timeout=args.timeout)
            if (work / source_name).read_bytes() != source.encode():
                raise RuntimeError(f"{mode}: the debugger modified the workspace source")
            name = ("Debug Movie task selection" if args.tasks else "Debug Movie with Apply" if args.apply
                    else "Debug Movie with Watch close" if close_guest else "Debug Movie with Watch" if args.watch
                    else "Debug Movie" if args.debug else "Test Movie")
            print(f"PASS {mode}: isolated SWF {name} from the AS3 desktop", flush=True)


if __name__ == "__main__":
    main()
