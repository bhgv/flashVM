# Copyright (c) 2026 bhgv
"""Exercise attached debugger rebuilds against two real external runtimes."""

import argparse
import os
from pathlib import Path
from shutil import copy2
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
from run import paired_exchange, stream_pair

FLASH = 'var marker = 1;\ntrace(marker);\nthis.stop();\n'
DIS = '''implement ReloadTarget;
include "sys.m";
ReloadTarget: module {init: fn();};
init()
{
    sys := load Sys Sys->PATH;
    for (count := 0;; ++count) {
        sys->sleep(20);
    }
}
'''


def verify_dis(args, work, mode):
    source = work / "reload_target.b"
    source.write_text(DIS)
    original = work / "original.dis"
    subprocess.run([args.limbo, "-g", "-I", ROOT / "disVM/upstream/module", "-o", original, source],
                   check=True, timeout=15)
    (work / ".flashvm-debug-project").write_text("dis /reload_target.b /replacement.dis\n")
    commands, command_writer = stream_pair()
    responses, reply_writer = stream_pair()
    with commands, command_writer, responses, reply_writer, subprocess.Popen(
        [args.runtime / "disvm", "--debug-fds", str(commands.fileno()), str(reply_writer.fileno()),
         mode, original.name], cwd=work, pass_fds=(commands.fileno(), reply_writer.fileno()),
        env=dict(os.environ, DVM_DEBUG_RELOAD_IMAGE=str(work / "replacement.dis")),
    ) as target:
        commands.close()
        reply_writer.close()
        try:
            client, server = stream_pair()
            with client, server, subprocess.Popen([args.player, "--fd", str(server.fileno()), mode],
                                                   cwd=work, pass_fds=(server.fileno(),)) as provider:
                server.close()
                try:
                    result = subprocess.run(
                        [args.runtime / "disvm", "--styx-mount-fd", str(client.fileno()), "--at", "/presentation",
                         "--fd", "8", str(command_writer.fileno()), "--fd", "9", str(responses.fileno()),
                         "--", mode, "check.dis"],
                        cwd=work, pass_fds=(client.fileno(), command_writer.fileno(), responses.fileno()),
                        capture_output=True, text=True, timeout=20,
                    )
                finally:
                    client.close()
                    if provider.poll() is None:
                        provider.kill()
            print(result.stdout, end="")
            if result.returncode or "PASS attached DisVM" not in result.stdout:
                raise RuntimeError(result.stdout + result.stderr)
        finally:
            target.kill()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("runtime", "limbo", "player", "fixture"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="attached-reload-") as directory:
        root = Path(directory)
        subprocess.run([args.limbo, "-I", ROOT / "disVM/upstream/module",
                        "-I", ROOT / "ide/dis/bridge", "-o", root / "check.dis",
                        ROOT / "ide/dis/tests/attached_reload.b"], check=True, timeout=15)
        subprocess.run([args.fixture, root / "initial.pair"], check=True, timeout=15)
        combined = (root / "initial.pair").read_bytes()
        split = int.from_bytes(combined[4:8], "little")
        for mode, tcp in (("--no-jit", False), ("--jit", True)):
            for kind in ("flash", "flash-project", "dis"):
                work = root / (kind + mode)
                work.mkdir()
                for name in ("check.dis", "idedebug.dis", "idefileops.dis"):
                    copy2((root if name == "check.dis" else args.runtime) / name, work / name)
                if kind == "dis":
                    verify_dis(args, work, mode)
                    continue
                (work / "initial.swf").write_bytes(combined[:split])
                (work / "initial.swd").write_bytes(combined[split:])
                (work / "frame-1.as").write_text(FLASH)
                recipe = "flash /frame-1.as"
                if kind == "flash-project":
                    recipe = "flash-scene /project.swlp /scripts.txt"
                    (work / "project.swlp").write_text(
                        "SWLP1 24 2 T 4 2 A @129 F L other A @130 F E "
                        "P 4 1 1 0 0 1 0 0 authored A @1 F L second F E\n")
                    (work / "scripts.txt").write_text("1 frame-1.as\n129 clip.as\n130 other.as\n")
                    (work / "clip.as").write_text("this._x = 5;\n")
                    (work / "other.as").write_text("this._x = 15;\n")
                    with (work / "frame-1.as").open("a") as source:
                        source.write('var child = this.createEmptyMovieClip("external", 8);\n'
                                     'child.loadMovie("/assets/child.swf");\n')
                    recipe += "\nmovie /assets/child.swf /child.swlp /child-scripts.txt"
                    (work / "child.swlp").write_text("SWLP1 24 1 A @1 F E\n")
                    (work / "child-scripts.txt").write_text("1 external.as\n")
                    (work / "external.as").write_text(
                        "var externalMarker = 1;\n"
                        "var samples = []; var i = 0; while (i < 64) { samples[i] = 1000 + i; i = i + 1; }\n"
                        "trace(externalMarker);\nthis.stop();\n")
                (work / ".flashvm-debug-project").write_text(recipe + "\n")
                paired_exchange(work,
                                lambda connection: [args.player, *connection, mode, "--symbols", "initial.swd"],
                                lambda connection: [args.runtime / "disvm", *connection, "--at", "/rpc", "--",
                                                    mode, "check.dis"],
                                "PASS attached FlashVM", timeout=20, tcp=tcp)


if __name__ == "__main__":
    main()
