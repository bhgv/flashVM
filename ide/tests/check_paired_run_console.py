# Copyright (c) 2026 bhgv
"""Verify the paired Limbo run console. / Проверить консоль запуска Limbo."""

import argparse
import os
from pathlib import Path
from shutil import copy2, copytree
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]  # EN/RU: Source root / корень исходников.
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
sys.path.insert(0, str(ROOT / "ide"))
from build_paired_view import build_movie
from run import paired_exchange

SOURCE = r"""implement Console;
include "sys.m";
Console: module { init: fn(); };
init() {
    sys := load Sys Sys->PATH;
    sys->print("stdout ready\n");
    sys->fprint(sys->fildes(2), "stderr ready\n");
    input := sys->fildes(0);
    data := array[128] of byte;
    for (;;) {
        n := sys->read(input, data, len data);
        if (n <= 0) {
            break;
        }
        sys->print("answer %s", string data[:n]);
    }
    sys->print("program EOF\n");
}
"""  # EN/RU: Three standard descriptors and EOF / Три стандартных дескриптора и EOF.


# EN: Run the real desktop and player with an observer in both dispatch modes.
# RU: Запустить штатную IDE и плеер с наблюдателем в обоих режимах исполнения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--clipboard-player", type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    observer = Path(__file__).with_name("paired-run-console.as")
    with TemporaryDirectory(prefix="paired-run-console-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.glob("*.dis"):
            copy2(module, assets / module.name)
        copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        build_movie(assets / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=10)
        for mode in ("--no-jit", "--jit"):
            for name, program, marker in (
                ("console.b", SOURCE, "PASS paired Limbo run console with input and both output streams"),
                ("debug.b", SOURCE, "PASS paired Limbo Debug started a paused task in the IDE VM"),
                ("test.as2", "var value = 42;\ntrace(value);\n",
                 "PASS paired ActionScript Test produced trace output"),
                ("debug.as1", "var value = 42;\ntrace(value);\n",
                 "PASS paired ActionScript Debug reached a source stop"),
                ("debug.as2", "var value = 42;\ntrace(value);\n",
                 "PASS paired ActionScript Debug reached a source stop"),
                ("debug.as3", "var value = 42;\ntrace(value);\n",
                 "PASS paired ActionScript Debug reached a source stop"),
            ):
                workspace = root / (mode[2:] + "-" + name)
                workspace.mkdir()
                source = workspace / name
                source.write_text(program, encoding="utf-8")

                # EN/RU: Start the desktop over the delegated endpoint. / Запустить IDE через выданный endpoint.
                def desktop(connection):
                    return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets,
                            "--document", "/" + name, "--", "--native-spawn", mode,
                            assets / "desktop-paired.dis")

                # EN/RU: Use the ordinary renderer. / Запустить обычный рендерер.
                def player(connection):
                    return (args.player, *connection, mode, "--window")

                paired_exchange(workspace, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                (marker,), timeout=30)
                if source.read_bytes() != program.encode() or list(workspace.glob("*.dis")) or list(workspace.glob("*.swf")):
                    raise RuntimeError(f"{mode}: the test run changed the workspace")
                print(f"{mode} {marker}")
        verify_editor_scenario(args, root, assets, "paired-invalid-debug.as",
                               "PASS rejected Limbo Debug keeps highlighting and opens no debug tools")
        verify_editor_scenario(args, root, assets, "paired-dis-short-debug.as",
                               "PASS paired Limbo Test then Debug stopped and stepped through the print-only draft",
                               ("PASS desktop scroll preserves the stopped Limbo task",))
        if args.clipboard_player:
            ordinary_player = args.player
            args.player = args.clipboard_player
            wheel = root / "enable-debug-wheel.as"
            wheel.write_text("shortNativeWheel = true;\n", encoding="utf-8")
            verify_editor_scenario(
                args, root, assets, "paired-dis-short-debug.as",
                "PASS paired Limbo Test then Debug stopped and stepped through the print-only draft",
                ("PASS native SDL wheel burst queued", "PASS desktop scroll preserves the stopped Limbo task"),
                extra_sources=(wheel,))
            verify_editor_scenario(args, root, assets, "paired-desktop-damage.as",
                                   "PASS native desktop damage deferred the offscreen pane")
            verify_editor_scenario(args, root, assets, "paired-system-clipboard.as",
                                   "PASS paired editor exchanged text with SDL clipboard",
                                   ("PASS editor copy reached SDL", "PASS editor cut reached SDL"))
            verify_editor_scenario(args, root, assets, "paired-desktop-scroll.as",
                                   "PASS desktop wheel overscroll skipped all edge work and preserved reversal",
                                   ("PASS desktop wheel deferred ordinary painting while moving",
                                    "PASS desktop wheel resumed ordinary painting after idle",
                                    "PASS resize retained window geometry and Cancel kept unsaved text"))
            args.player = ordinary_player
        verify_local_reload(args, root, assets)
        verify_editor_scenario(
            args, root, assets, "paired-editor-placement.as",
            "PASS paired caret move reused the source paint and the new editor avoided the active pane")
        verify_draft_language(args, root, assets)


# EN: Exercise Apply from an unnamed editor with the normal paired desktop and player.
# RU: Проверить Apply неназванного буфера через штатные рабочий стол и плеер.
def verify_local_reload(args, root, assets):
    verify_editor_scenario(args, root, assets, "paired-dis-local-reload.as",
                           "PASS paired Limbo Apply rebuilt an unnamed buffer and retained its tab, Watch pin and breakpoint")


# EN: Reproduce Limbo entered in an unsaved AS2 document and run it after explicitly changing language.
# RU: Ввести Limbo в неназванном документе AS2 и запустить после явной смены языка.
def verify_draft_language(args, root, assets):
    verify_editor_scenario(args, root, assets, "paired-draft-language.as",
                           "PASS paired AS2 draft switched to Limbo and ran without saving")


# EN: Run an unnamed-buffer scenario against the ordinary desktop and test for workspace writes.
# RU: Выполнить сценарий с черновиком в обычной IDE и проверить отсутствие записи исходника и образа.
def verify_editor_scenario(args, root, assets, observer, marker, extra_markers=(), *, extra_sources=()):
    observer = Path(__file__).with_name(observer)
    build_movie(assets / "desktop-view.swf", args.as2, args.fir, args.swl, (observer, *extra_sources), fps=10)
    scenario = extra_sources[0].stem if extra_sources else observer.stem
    for mode in ("--no-jit", "--jit"):
        workspace = root / (mode[2:] + "-" + scenario)
        workspace.mkdir()

        def desktop(connection):
            return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets,
                    "--", "--native-spawn", mode, assets / "desktop-paired.dis")

        def player(connection):
            return (args.player, *connection, mode, "--window")

        reports = root / (workspace.name + "-reports")
        reports.mkdir()
        with patch.dict(os.environ, {"FVM_IDE_CRASH_DIR": str(reports)}):
            paired_exchange(workspace, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            (marker, *extra_markers), timeout=40)
        if any(reports.glob("*.txt")):
            raise RuntimeError(f"{mode} {observer.name}: an IDE crash report was created")
        if any(path.suffix in (".b", ".dis", ".sbl") for path in workspace.iterdir()):
            raise RuntimeError(f"{mode} {observer.name}: wrote a source or build to the workspace")
        print(f"{mode} {marker}", flush=True)


if __name__ == "__main__":
    main()
