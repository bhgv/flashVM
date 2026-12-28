# Copyright (c) 2026 bhgv
"""Exercise the actual Limbo worker and AVM2 engines using authored sources.
Проверить реальный worker Limbo и AVM2 на авторских исходниках.
"""
import argparse
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
from zipfile import ZipFile

import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "compiler"))
from tests_as3_target_playback import verify


def check(runtime, runner, directory, fixtures, mode, enabled):
    """Mount only source inputs, then run one real native module.
    Смонтировать только исходники и выполнить реальный нативный модуль.
    """
    archive = directory / "source-tree.zip"
    with ZipFile(archive, "w") as data:
        data.write(fixtures / "TargetDocument.as3", "TargetDocument.as3")
        data.write(fixtures / "answer.as3", "demo/answer.as3")
    shutil.copyfile(fixtures / "TargetDocument.swlp", directory / "TargetDocument.swlp")
    result = subprocess.run(
        [str(runtime), "--mount-archive", str(archive), "/source-tree",
         "--native-spawn", mode, str(runtime.parent / "as3-target.dis")],
        cwd=directory, text=True, capture_output=True, timeout=180,
        env=dict(os.environ, TMPDIR=str(directory / "unavailable")))
    print(result.stdout, end="")
    if result.returncode or ("PASS native Dis AS3 exact targets and revision-bound worker ZWS=%d" %
                             enabled) not in result.stdout:
        raise RuntimeError(result.stdout + result.stderr)

    for version in range(13, 18):
        for scene in (False, True):
            for optimize in (0, 1):
                prefix = "%d-%s-%d-" % (version, "scene" if scene else "single", optimize)
                paths = [directory / (prefix + c + ".swf") for c in "FCZ"]
                if not enabled:
                    if not all(p.is_file() for p in paths[:2]) or paths[2].exists():
                        raise RuntimeError("SDK-off native module published incorrect containers")
                    continue
                fws, cws, zws = (p.read_bytes() for p in paths)
                verify(fws, cws, zws, version)
                malformed, huge, future = (directory / (name + ".swf") for name in
                                           ("short", "huge", "future"))
                malformed.write_bytes(zws[:16])
                huge.write_bytes(zws[:4] + struct.pack("<I", 0x7fffffff) + zws[8:])
                future.write_bytes(zws[:3] + b"\x12" + zws[4:])
                flags = ["--coco"] + (["--scene"] if scene else [])
                subprocess.run([str(runner)] + flags + ["3", "1"] +
                               [str(p) for p in paths + [malformed, huge, future]],
                               check=True, timeout=90)
                print("PASS Dis worker SWF%d mode=%s scene=%s optimize=%d" %
                      (version, mode, scene, optimize), flush=True)


def main():
    """Run the actual Dis target worker in both dispatch modes.
    Выполнить реальный worker целей Dis в обоих режимах.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runtime", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--zws", choices=("ON", "OFF"), required=True)
    args = parser.parse_args()
    fixtures = Path(__file__).resolve().parents[1] / "compiler" / "examples" / "as3-target"
    for mode in ("--no-jit", "--jit"):
        with tempfile.TemporaryDirectory(prefix="native-as3-exact-") as work:
            check(args.runtime.resolve(), args.runner.resolve(), Path(work),
                  fixtures, mode, args.zws == "ON")


if __name__ == "__main__":
    main()
