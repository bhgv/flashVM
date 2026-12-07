# Copyright (c) 2026 bhgv
"""Replay SDL input on maximized IDE panes. / Проверить ввод SDL в развёрнутых окнах IDE."""

import argparse
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]  # Repository root / корень репозитория.
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
from run import paired_exchange

SHELL_TRACE = (
    "PASS maximized terminal scrolled with the SDL wheel",
    "PASS maximized terminal scrolled with two SDL contacts",
    "PASS maximized terminal thumb followed the SDL drag",
    "PASS maximized terminal followed new input to the bottom",
)  # Renderer milestones / события штатного рендера.
SVG_TRACE = (
    "PASS maximized SVG moved horizontally with the SDL thumb drag",
    "PASS maximized SVG moved vertically with the SDL thumb drag",
    "PASS maximized SVG reset restored its original viewport",
)  # SVG camera milestones / события камеры SVG.


# EN: Seed the shell transcript or SVG stage and verify one process pair.
# RU: Подготовить журнал shell или лист SVG и проверить одну пару процессов.
def check(args, directory, scenario, mode):
    directory.mkdir()
    document = []
    trace = SHELL_TRACE
    if scenario == "svg":
        (directory / "scroll.svg").write_text(
            '<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600">'
            '<rect x="300" y="75" width="160" height="135" fill="#d53544"/>'
            '<rect x="490" y="240" width="115" height="128" fill="#189052"/>'
            '<rect x="620" y="390" width="130" height="95" fill="#413dc0"/>'
            '</svg>\n', encoding="ascii",
        )
        document = ["--document", "/scroll.svg"]
        trace = SVG_TRACE
    else:
        (directory / "rows").write_text("".join(f"terminal output Я 🙂 line {number:03}\n" for number in range(115)),
                                       encoding="utf-8")

    # EN: Start the packaged Dis controller with the scenario's workspace as its root.
    # RU: Запустить контроллер Dis из пакета в рабочем каталоге сценария.
    def desktop(connection):
        return [args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", args.assets,
                *document, "--", "--native-spawn", mode, args.assets / "desktop-paired.dis"]

    # EN: Inject contacts into the SDL queue of the shared-SDL player.
    # RU: Передать касания в очередь SDL плеера с динамической SDL.
    def player(connection):
        return ["env", f"LD_PRELOAD={args.native_events}", f"FVM_PAIRED_TEST_SCROLLBARS={scenario}",
                args.player, *connection, mode, "--window"]

    paired_exchange(directory, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                    provider_trace=trace, timeout=35)
    if scenario == "shell" and (directory / "followed").read_text(encoding="ascii") != "ok\n":
        raise RuntimeError(f"{mode}: terminal input did not survive scrolling")
    print(f"PASS {mode}: {scenario} scrollbars after maximizing")


# EN: Validate both VM dispatch modes with the installed layout and SDL event fixture.
# RU: Проверить оба режима VM с установленной компоновкой и событиями SDL.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--assets", type=lambda path: Path(path).resolve(), help="DesktopIDE bytecode and resources")
    args = parser.parse_args()
    if args.assets is None:
        args.assets = args.disvm.parent / "desktop-ide"
    with TemporaryDirectory(prefix="paired-maximized-scrollbars-") as directory:
        root = Path(directory)
        for scenario in ("shell", "svg"):
            for mode in ("--no-jit", "--jit"):
                check(args, root / (scenario + mode), scenario, mode)


if __name__ == "__main__":
    main()
