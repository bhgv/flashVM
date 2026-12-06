# Copyright (c) 2026 bhgv
"""Check window edges, scrollbars, maximize stacking and shelf geometry in SDL."""

import argparse
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory

from check_paired_desktop import build_movie, paired_exchange


def verify(args, package, workspace, suffix, mode):
    """Run the actual paired application and verify the completed visual sequence."""
    workspace.mkdir()
    document = workspace / f"source.{suffix}"
    document.write_text("".join(f"{line:03} " + "abc def " * 24 + "\n" for line in range(160)), encoding="ascii")

    def player(connection):
        return ("env", f"LD_PRELOAD={args.native_events}", args.player, *connection, mode, "--window")

    def desktop(connection):
        return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", package,
                "--document", f"/{document.name}", "--", "--native-spawn", mode, package / "desktop-paired.dis")

    paired_exchange(workspace, player, desktop, "PASS MovieClip desktop", timeout=40)
    proof = (workspace / "window-proof.txt").read_text(encoding="ascii")
    if not proof.startswith("PASS"):
        raise RuntimeError(f".{suffix} {mode}: {proof}")
    print(f".{suffix} {mode}: {proof}", flush=True)


def main():
    """Build the SDL observer once and test plain text and code in both modes."""
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="window-controls-") as directory:
        root = Path(directory)
        package = root / "assets"
        package.mkdir()
        for module in args.disvm.glob("*.dis"):
            copy2(module, package / module.name)
        fonts = Path(__file__).resolve().parents[1] / "assets/fonts"
        copytree(fonts, package / "fonts")
        here = Path(__file__).parent
        observers = (here / "paired-window-controls-input.as", here / "paired-window-controls-layout.as")
        build_movie(package / "desktop-view.swf", args.as2, args.fir, args.swl, observers)
        for suffix in ("b", "txt"):
            for mode in ("--no-jit", "--jit"):
                verify(args, package, root / f"{suffix}-{mode[2:]}", suffix, mode)


if __name__ == "__main__":
    main()
