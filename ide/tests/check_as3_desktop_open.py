# Copyright (c) 2026 bhgv
"""Exercise the paired AS3 file command with SDL input and a real Dis workspace.
Проверить файловую команду AS3 с вводом SDL и штатной рабочей областью Dis.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]  # EN/RU: Repository root / корень проекта.
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
from run import paired_exchange


# EN: Build the real AS3 presentation and exercise both paired VM modes.
# RU: Собрать штатное представление AS3 и проверить оба режима парных VM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--reports", action="store_true", help="open and verify native profile and transport reports")
    parser.add_argument("--welcome-events", type=lambda path: Path(path).resolve(),
                        help="also check a cold start and reopen a saved recent source")
    parser.add_argument("--tutorial-help", type=lambda path: Path(path).resolve(),
                        help="also read a bilingual lesson from the generated help volumes")
    args = parser.parse_args()
    if args.tutorial_help and not args.welcome_events:
        parser.error("--tutorial-help requires --welcome-events")
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-open-") as work:
        root = Path(work)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        if args.tutorial_help:
            shutil.copytree(args.tutorial_help, assets / "help")
        subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                        "--disvm", args.disvm), check=True, timeout=30)
        for mode in ("--no-jit", "--jit"):
            workspace = root / mode[2:]
            workspace.mkdir()
            source = workspace / "probe-Я.as3"
            source.write_text('trace("Открыт");\n', encoding="utf-8")
            (workspace / "second.as3").write_text('trace("Second");\n', encoding="utf-8")

            def player(connection):
                reports = ("FVM_PAIRED_TEST_AS3_REPORTS=1", "VM_FUNCTION_PROFILE=1",
                           "STYXRPC_DIAGNOSTICS=1") if args.reports else ()
                return ("env", "LD_PRELOAD=" + str(args.native_events),
                        *reports, args.player, *connection, mode, "--window")

            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--",
                        "--native-spawn", mode, assets / "desktop-paired.dis")

            if args.reports:
                paired_exchange(workspace, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 copied the live native profile report",
                                 "PASS AS3 copied the native StyxRPC report"), timeout=25)
                print(f"PASS {mode}: independent read-only diagnostic reports", flush=True)
                continue

            if args.welcome_events:
                check_welcome(args, mode, workspace, desktop)
            if args.tutorial_help:
                check_welcome(args, mode, workspace, desktop, tutorial=True)
                if (workspace / ".flashvm-as3-language").read_bytes() != b"1":
                    raise RuntimeError(f"{mode}: wrong persisted lesson language")
                check_welcome(args, mode, workspace, desktop, tutorial=True, reopening=True)

            paired_exchange(workspace, player, desktop,
                            "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            ("PASS AS3 keyboard selected and opened the Limbo dialog",
                             "PASS AS3 Open cancellation cleared the Limbo dialog",
                             "PASS AS3 Open displayed the requested workspace document",
                             "PASS AS3 received and painted source text through the workspace channel",
                             "PASS AS3 exchanged Unicode with the SDL clipboard and ignored empty paste",
                             "PASS AS3 cancelled an IME reading and committed only the final text",
                             "PASS AS3 moved the pane by native pointer input",
                             "PASS AS3 scrolled the workspace and restored the same window geometry",
                             "PASS AS3 previewed, cancelled and committed a drag of the empty table",
                             "PASS AS3 retained the resized pane after the next Limbo snapshot",
                             "PASS AS3 switched focus between two workspace panes",
                             "PASS AS3 selected an open source from the Limbo shelf",
                             "PASS AS3 previewed, cancelled and confirmed shelf reordering without changing focus",
                             "PASS AS3 maximized the pane by double-click and restored its previous size",
                             "PASS AS3 docked the source by its title and restored it by dragging the shelf card",
                             "PASS AS3 cancelled closing a source with unsaved edits",
                             "PASS AS3 saved the result of Undo",
                             "PASS AS3 cancelled Save As through the Limbo dialog",
                             "PASS AS3 submitted a Unicode Save As path",
                             "PASS AS3 Save wrote to the new path after Save As",
                             "PASS AS3 closed the focused pane and kept the other document",
                             "PASS AS3 saved the second edited source after switching focus",
                             "PASS AS3 reopened the saved source from the workspace",
                             "PASS AS3 moved and resized the MDI container through Limbo",
                             "PASS AS3 switched between two documents in one Limbo MDI group",
                             "PASS AS3 maximized and restored the MDI group without changing the selected tab",
                             "PASS AS3 detached the focused MDI tab into an ordinary editor",
                             "PASS AS3 Find selected the Unicode match in the live Limbo document",
                             "PASS AS3 Replace applied both Unicode matches in the live Limbo document",
                             "PASS AS3 asked for confirmation before quitting with unsaved edits"),
                            timeout=25)
            expected = {
                source: 'trace("Открыт");\n',
                workspace / "отмена.as3": 'trace("Открыт");\n',
                workspace / "копия.as3": 'trace("Я 🚀");\n',
                workspace / "second.as3": 'trace("Второй");\n',
            }
            for path, contents in expected.items():
                actual = path.read_bytes()
                if actual != contents.encode("utf-8"):
                    raise RuntimeError(f"{mode}: wrong UTF-8 bytes for {path.name}: {actual[:96]!r}")
            if args.welcome_events:
                history = (workspace / ".flashvm-recent").read_text(encoding="utf-8")
                length, paths = history.split(":", 1)
                recent = workspace / paths[:int(length)].lstrip("/")
                if recent not in expected:
                    raise RuntimeError(f"{mode}: unexpected first recent source {recent.name!r}")
                check_welcome(args, mode, workspace, desktop, expected[recent])


# EN: Restart the native owner and read the chosen source from its rendered editor.
# RU: Перезапустить владельца и прочитать выбранный исходник из отрисованного редактора.
def check_welcome(args, mode, workspace, desktop, contents=None, tutorial=False, reopening=False):
    def player(connection):
        recent = ("FVM_AS3_RECENT_CONTENTS=" + contents,) if contents is not None else ()
        help_test = ("FVM_AS3_TUTORIAL=1",) if tutorial else ()
        preference = ("FVM_AS3_REOPEN_TUTORIAL=1",) if reopening else ()
        return ("env", "LD_PRELOAD=" + str(args.welcome_events), *recent, *help_test, *preference,
                args.player, *connection, mode, "--window")

    marker = ("PASS AS3 startup dialog cancelled and welcome card dismissed" if contents is None else
              "PASS AS3 reopened the saved recent source after restart")
    if tutorial:
        marker = ("PASS AS3 restored the tutorial language after restart" if reopening else
                  "PASS AS3 read the installed tutorial in English and Russian")
    paired_exchange(workspace, player, desktop,
                    "PASS MovieClip desktop: independent panes and acknowledged shutdown", (marker,), timeout=25)
    print(f"{mode} {marker}", flush=True)


if __name__ == "__main__":
    main()
