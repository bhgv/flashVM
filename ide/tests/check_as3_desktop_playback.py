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
            this.drawPressed(0xc85825);
        }

        private function drawPressed(shade:Number):void {
            var brush:* = this.graphics;
            brush.clear();
            brush.beginFill(shade);
            brush.drawRect(16, 16, 150, 100);
            brush.endFill();
        }
    }
}
"""  # EN/RU: Distinct guest pixels and trace / отличимые пиксели и trace гостя.


# EN: Run the paired AS3 package, open a native SWF guest and retire it in both engines.
# RU: Запустить пакет AS3, открыть штатного гостя SWF и завершить его в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--debug", action="store_true", help="step a compiled Debug Movie before playback")
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-playback-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                        "--disvm", args.disvm), check=True, timeout=30)
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            work.mkdir()
            (work / "Preview.as3").write_text(SOURCE, encoding="utf-8")

            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--",
                        "--native-spawn", mode, assets / "desktop-paired.dis")

            def player(connection):
                line = next(number for number, row in enumerate(SOURCE.splitlines(), 1)
                            if row.strip() == "brush.beginFill(shade);")
                debug = ("FVM_REPLAY_MOVIE_DEBUG=1", f"FVM_REPLAY_BREAK_LINE={line}") if args.debug else ()
                return ("env", "-u", "FVM_REPLAY_MOVIE_DEBUG", "LD_PRELOAD=" + str(args.native_events),
                        *debug, args.player, *connection, mode, "--window")

            stops = ("PASS AS3 Debug Movie stopped at entry",
                     "PASS AS3 Debug Movie reached a new stop after the source step",
                     "PASS AS3 installed a mapped SWF breakpoint",
                     "PASS AS3 Debug Movie stopped inside the nested pointer handler",
                     "PASS AS3 showed different locals after selecting the caller",
                     "PASS AS3 cleared the SWF breakpoint",
                     "PASS AS3 closed a Debug Movie while the guest was stopped") if args.debug else ()
            paired_exchange(work, player, desktop,
                            "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            (*stops, "PASS AS3 presented the compiled SWF and guest trace",
                             "PASS AS3 forwarded the pointer to the SWF guest",
                             "PASS AS3 closed the guest movie and returned to the source"),
                            timeout=30)
            name = "Debug Movie" if args.debug else "Test Movie"
            print(f"PASS {mode}: isolated SWF {name} from the AS3 desktop", flush=True)


if __name__ == "__main__":
    main()
