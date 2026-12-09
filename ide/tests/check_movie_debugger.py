# Copyright (c) 2026 bhgv
"""Run Dis IDE's movie debugger in both engines. / Проверить отладчик ролика в обоих движках."""

import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_paired_desktop import build_movie
from check_scene_timeline import run_grid

SCRIPT = """var payload = new Object();
payload.count = 6;
var alias = payload;
payload.self = alias;
function bump(value) {
    var total = value + 1;
    return total;
}
var after = bump(alias.count);
payload.count = 8;
trace("DONE " + after);
this.gotoAndPlay(2);"""  # EN/RU: Known source lines and aliases / известные строки и ссылки.

CHECKS = ("PASS movie debugger listed the second script before it ran",
          "PASS movie debugger accepted a line from the source pane",
          "PASS movie debugger exposed locals and a navigable alias graph",
          "PASS movie debugger offered a source tooltip and Watch pins",
          "PASS movie debugger highlighted the changed subfield",
          "PASS Watch displayed aliases, moved one card and shared the desktop camera",
          "PASS Watch pages its copied fields and identifies an incomplete value",
          "PASS Watch followed a connector, displayed its value tip and fitted all cards",
          "PASS movie debugger navigated to declaration and use",
          "PASS movie debugger followed source tabs and restored backward and forward visits",
          "PASS attached source locations opened VFS files and preserved history",
          "PASS attached source opened in the ordinary language editor at the selected line",
          "PASS attached Apply kept the accepted buffer and Cancel kept the ordinary editor open",
          "PASS attached Apply refused to replace a file changed on disk",
          "PASS attached reload refreshed the open source tab from its virtual buffer",
          "PASS source caret revealed Watch values and live suggestions selected a nested field",
          "PASS source editor shelf resized",
          "PASS editable source rebuilt the movie with retained Watch, tabs and shifted breakpoints",
          "PASS movie debugger returned to the caller and resumed")  # EN/RU: Provider evidence / вывод плеера.


# EN: Create a valid SVG scene with the same frame script on Stage or in a MovieClip.
# RU: Собрать сцену SVG с одним сценарием на сцене или внутри MovieClip.
def scene(nested, script=SCRIPT):
    outline = "M 100 100 L 200 100 L 200 160 L 100 160 Z "
    second = 'trace("FRAME TWO");\nthis.stop();'
    source = f"S|1|{script.encode('utf-8').hex()}\nS|2|{second.encode('utf-8').hex()}\n"
    if nested:
        source = ("T|1|Actor|1|Actor|100|60\n" + source + "L|Body|1\nK|1\n"
                  "P|art|0|2382532|0|1|~|M 0 0 L 100 0 L 100 60 L 0 60 Z \nK|2\nE|1\n")
    root_key = "" if nested else "K|2\n"
    return ('<svg xmlns="http://www.w3.org/2000/svg">\n  <metadata id="flashvm-scene-v1">\n'
            + source + "L|Layer_1|1\nK|1\n"
            + f"P|marker|{int(nested)}|2382532|0|1|~|{outline}\n{root_key}"
            + f'</metadata>\n<path id="marker" fill="#245ac4" d="{outline.rstrip()}"/></svg>')


# EN: Build with the standard IDE tools, then require acknowledgements from both unmodified VMs.
# RU: Собрать штатными инструментами IDE и проверить подтверждения обеих штатных VM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    tests = Path(__file__).resolve().parent
    sources = tuple(tests / name for name in ("paired-movie-debugger-watch.as", "paired-movie-debugger-displays.as",
                                             "paired-movie-debugger-links.as",
                                             "paired-movie-debugger-clips.as",
                                             "paired-movie-debugger-tabs.as", "paired-movie-debugger-edit.as",
                                             "paired-movie-debugger-find.as", "paired-attached-source-edit.as",
                                             "paired-movie-debugger-point.as", "paired-movie-debugger.as"))
    with TemporaryDirectory(prefix="paired-movie-debugger-") as directory:
        root = Path(directory)
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, sources, fps=1)
        for mode, engine in (("--no-jit", "interpreter"), ("--jit", "JIT")):
            for nested in (False, True):
                scope = "MovieClip-1" if nested else "Stage"
                traces = (*CHECKS, f"PASS movie debugger frame {scope}/frame-1.as {engine}")
                if nested:
                    traces += ("PASS MovieClip tree distinguishes a library clip from its graphics sprite",
                               "PASS Graphics toggle keeps nested MovieClips visible")
                files = (("attached-one.as", "var one = 1;\ntrace(one);\n" + "\n" * 36),
                         ("attached-two.b", "implement Test;\ninit() {}\n"))
                run = root / f"{scope}-{engine}"
                run_grid(args, run, movie, mode, scene(nested), "", traces, extra_files=files, capture=True)
                # The only change to this file is the simulated external write.
                expected = "Implement Test;\ninit() {}\n"
                if (run / "attached-two.b").read_text(encoding="utf-8") != expected:
                    raise RuntimeError("attached source Apply changed the workspace file")
                saved = "/attached-two.b"
                recent = run / ".flashvm-recent"
                if recent.exists() and saved in recent.read_text(encoding="utf-8"):
                    raise RuntimeError("attached source Apply was recorded as a save")
                print(f"PASS {scope} in {engine}", flush=True)


if __name__ == "__main__":
    main()
