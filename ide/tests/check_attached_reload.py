# Copyright (c) 2026 bhgv
"""Exercise attached debugger rebuilds against two real external runtimes."""

import argparse
from contextlib import ExitStack
import os
from pathlib import Path
import select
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
    (sys, samples) := (load Sys Sys->PATH, array[40] of { * => 41 });
    for (count := 0;; ++count) {
        sys->sleep(samples[36] - 21);
        count = increment(sys, count);
    }
}

increment(sys: Sys, value: int): int
{
    sys->sleep(1);
    return value + 1;
}
'''

DISPLAY_BOOT = '''
    image := sys->open("/initial.swf", Sys->OREAD);
    output := sys->open("/screen/.upload", Sys->OWRITE);
    data := array[8196] of byte;
    size := sys->readn(image, data[4:], len data - 4);
    data[0] = byte (size >> 24);
    data[1] = byte (size >> 16);
    data[2] = byte (size >> 8);
    data[3] = byte size;
    if (size <= 0 || output == nil || sys->write(output, data, size + 4) != size + 4) {
        raise "fail: linked display upload";
    }
    sys->print("linked display ready\\n");
'''

DIS_RESIDENT = '''
launch(sys: Sys): int
{
    spawn observer(sys);
    return 0;
}

observer(sys: Sys)
{
    marker := 9731;
    for (;;) {
        sys->sleep(marker % 200 + 50);
        ++marker;
    }
}
'''


def verify_dis(args, work, mode, mounted=False):
    source = work / "reload_target.b"
    include = work / "values.m"
    include.write_text("Seed: con 41;\n")
    residents = DIS_RESIDENT
    if mounted:
        (work / "mounted-target").touch()
        residents = residents.replace("    spawn observer(sys);",
            '    if (sys->open("/app-mount/.state", Sys->OREAD) == nil) { raise "fail: lost mount"; }\n'
            '    sys->print("mounted application ready\\n");\n    spawn observer(sys);')
    program = DIS.replace('include "sys.m";', 'include "sys.m"; include "values.m";')
    program = program.replace("* => 41", "* => Seed").replace("for (count := 0;", "for (count := launch(sys);")
    source.write_text(program + residents)
    original = work / "original.dis"
    subprocess.run([args.limbo, "-g", "-I", work, "-I", ROOT / "disVM/upstream/module", "-o", original, source],
                   check=True, timeout=15)
    (work / ".flashvm-debug-project").write_text("dis /reload_target.b\n")
    with ExitStack() as stack:
        pairs = [stream_pair() for _ in range(4 if mounted else 3)]
        for pair in pairs:
            for stream in pair:
                stack.enter_context(stream)
        (commands, command_writer), (responses, reply_writer), (events, event_writer) = pairs[:3]
        inherited = [commands, reply_writer, event_writer]
        argv = [args.runtime / "disvm"]
        if mounted:
            client, server = pairs[3]
            app_provider = stack.enter_context(subprocess.Popen(
                [args.player, "--fd", str(server.fileno()), mode], cwd=work, pass_fds=(server.fileno(),)))
            stack.callback(lambda: app_provider.kill() if app_provider.poll() is None else None)
            server.close()
            argv += ["--styx-mount-fd", str(client.fileno()), "--at", "/app-mount", "--"]
            inherited.append(client)
        argv += ["--debug-fds", str(commands.fileno()), str(reply_writer.fileno()),
                 "--debug-events", str(event_writer.fileno()), "--native-spawn", mode, original.name]
        target = stack.enter_context(subprocess.Popen(argv, cwd=work,
            pass_fds=tuple(stream.fileno() for stream in inherited),
            env=dict(os.environ, DVM_DEBUG_RELOAD_IMAGE=str(work / "replacement.dis")),
            stdout=subprocess.PIPE if mounted else None))
        stack.callback(lambda: target.kill() if target.poll() is None else None)
        if mounted:
            client.close()
        commands.close()
        reply_writer.close()
        event_writer.close()
        try:
            client, server = stream_pair()
            display_client, display_server = stream_pair()
            with client, server, display_client, display_server, subprocess.Popen(
                [args.player, "--fd", str(server.fileno()), mode],
                cwd=work, pass_fds=(server.fileno(),),
            ) as provider, subprocess.Popen(
                [args.player, "--fd", str(display_server.fileno()), mode],
                cwd=work, pass_fds=(display_server.fileno(),),
            ) as display:
                server.close()
                display_server.close()
                try:
                    result = subprocess.run(
                        [args.runtime / "disvm", "--styx-mount-fd", str(client.fileno()), "--at", "/presentation",
                         "--fd", "8", str(command_writer.fileno()), "--fd-wait", "9", str(responses.fileno()),
                         "--fd-wait", "10", str(events.fileno()),
                         "--library-bidir-fd", str(display_client.fileno()), "--library-at", "/debug-display",
                         "--", mode, "check.dis"],
                        cwd=work, pass_fds=(client.fileno(), command_writer.fileno(), responses.fileno(),
                                            display_client.fileno(), events.fileno()),
                        capture_output=True, text=True, timeout=20,
                    )
                finally:
                    client.close()
                    display_client.close()
                    if provider.poll() is None:
                        provider.kill()
                    if display.poll() is None:
                        display.kill()
            print(result.stdout, end="")
            expected = ("PASS attached DisVM", "PASS Dis resident selection",
                        "PASS attached Dis Watch restored its array range under the replacement session")
            if result.returncode or any(marker not in result.stdout for marker in expected):
                raise RuntimeError(result.stdout + result.stderr)
            if list(work.glob("replacement*")):
                raise RuntimeError("attached Dis rebuild created a host image or symbol file")
            if include.read_text() != "Seed: con 41;\n":
                raise RuntimeError("attached Dis rebuild changed its VFS include")
            if mounted:
                peer_alive = app_provider.poll() is None
                target.kill()
                stdout, _ = target.communicate(timeout=5)
                if not peer_alive or stdout.count(b"mounted application ready\n") != 3:
                    raise RuntimeError(f"Mount was not retained across both rebuilds: {stdout!r}")
                print("PASS mounted DisVM retained the same Styx peer through Step and Continue")
        finally:
            if target.poll() is None:
                target.kill()


# EN: Run a Dis application that owns its own paired FlashVM, then attach through debugger pipes.
# RU: Запустить Dis с собственным FlashVM и подключиться через отладочные дескрипторы.
def verify_linked_dis(args, work, mode):
    source = work / "reload_target.b"
    source.write_text(DIS.replace("    for (count := 0;", DISPLAY_BOOT + "    for (count := launch(sys);", 1)
                      + DIS_RESIDENT)
    original = work / "original.dis"
    subprocess.run([args.limbo, "-g", "-I", ROOT / "disVM/upstream/module", "-o", original, source],
                   check=True, timeout=15)
    (work / "linked-display").touch()
    with ExitStack() as stack:
        pairs = [stream_pair() for _ in range(5)]
        for pair in pairs:
            for stream in pair:
                stack.enter_context(stream)
        (commands, command_writer), (responses, reply_writer), (guest, display), (ide, player), (events, event_writer) = pairs

        # EN: Retire every child before closing its inherited carriers.
        # RU: Завершить дочерние процессы до закрытия переданных соединений.
        def launch(argv, *streams, **options):
            process = stack.enter_context(subprocess.Popen(
                argv, cwd=work, pass_fds=tuple(stream.fileno() for stream in streams), **options))
            stack.callback(lambda: process.kill() if process.poll() is None else None)
            return process

        launch([args.player, "--fd", str(display.fileno()), mode], display)
        launch([args.player, "--fd", str(player.fileno()), mode], player)
        target = launch([args.runtime / "disvm", "--styx-mount-fd", str(guest.fileno()), "--at", "/screen",
                         "--debug-display", "--", "--debug-fds", str(commands.fileno()), str(reply_writer.fileno()),
                         "--debug-events", str(event_writer.fileno()), "--native-spawn", mode, original.name],
                        guest, commands, reply_writer, event_writer, stdout=subprocess.PIPE)
        for inherited in (display, player, guest, commands, reply_writer, event_writer):
            inherited.close()
        ready, _, _ = select.select([target.stdout], [], [], 5)
        if not ready or target.stdout.readline() != b"linked display ready\n":
            raise RuntimeError("The Dis target did not upload its own display")
        result = subprocess.run(
            [args.runtime / "disvm", "--styx-mount-fd", str(ide.fileno()), "--at", "/presentation",
             "--fd", "8", str(command_writer.fileno()), "--fd-wait", "9", str(responses.fileno()),
             "--fd-wait", "10", str(events.fileno()),
             "--", mode, "check.dis"], cwd=work,
            pass_fds=(ide.fileno(), command_writer.fileno(), responses.fileno(), events.fileno()),
            capture_output=True, text=True, timeout=20,
        )
        print(result.stdout, end="")
        if result.returncode or "PASS Dis controlled its own paired SWF display" not in result.stdout:
            raise RuntimeError(result.stdout + result.stderr)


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
            for kind in ("flash", "flash-project", "dis", "dis-mounted", "dis-linked"):
                work = root / (kind + mode)
                work.mkdir()
                for name in ("check.dis", "idedebug.dis", "idefileops.dis"):
                    copy2((root if name == "check.dis" else args.runtime) / name, work / name)
                (work / "initial.swf").write_bytes(combined[:split])
                if kind in ("dis", "dis-mounted"):
                    verify_dis(args, work, mode, mounted=kind == "dis-mounted")
                    continue
                if kind == "dis-linked":
                    verify_linked_dis(args, work, mode)
                    continue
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
