# Copyright (c) 2026 bhgv
"""Save and reopen a nested MovieClip with a brush and frame script in DesktopIDE.
Сохранить и заново открыть вложенный MovieClip с мазком и скриптом кадра в DesktopIDE.
"""

import argparse
import os
from pathlib import Path
import shlex
import signal
import subprocess
from tempfile import TemporaryDirectory
from xml.etree import ElementTree

from paired_as3_svg_scenes import NESTED


SCRIPT = 'trace("NESTED_BRUSH");'  # Exact AS2 fixture / Точный исходник AS2.
SHUTDOWN = "PASS MovieClip desktop: independent panes and acknowledged shutdown"


# EN: Run the installed paired desktop from one document in the supplied VM mode.
# RU: Запустить установленную парную IDE с выбранным документом и режимом VM.
def replay(out, work, probe, mode, filename, stage, timeout):
    assets = out / "desktop-ide-as3"
    command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
               mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", "/" + filename,
               "--", "--native-spawn", mode, assets / "desktop-paired.dis")
    env = dict(os.environ, LD_PRELOAD=str(probe), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
               FVM_LIBRARY_NESTED_BRUSH=stage)
    with subprocess.Popen(command, cwd=work, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          start_new_session=True, text=True) as process:
        try:
            output, _ = process.communicate(timeout=timeout)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            output, _ = process.communicate()
            raise RuntimeError(f"{mode} nested brush {stage} timed out\n{output}") from None
    proof = {
        "save": "PASS nested brush and frame script saved",
        "reopen": "PASS reopened Pulse frame contained the exact AS2 script",
        "cancel": "PASS Cancel kept the pending nested brush and edited AS2",
        "save-close": "PASS saved both nested drafts before closing",
        "discard": "PASS closed the IDE without saving the nested drafts",
        "verify-save": "PASS reopened the saved nested brush and changed frame script",
        "verify-discard": "PASS reopened the original nested artwork and frame script",
    }[stage]
    expected = [SHUTDOWN, proof]
    if stage == "reopen":
        expected.extend(("PASS new artwork in the reopened clip supported Undo and Redo",
                         "PASS Test Movie ran the restored nested frame script"))
    if process.returncode or any(marker not in output.splitlines() for marker in expected):
        raise RuntimeError(f"{mode} nested brush {stage} did not finish\n{output}")
    for marker in expected[1:]:
        print(f"{mode} {marker}", flush=True)


# EN: Read the exact authored rows, separate from the rendered SVG cover.
# RU: Прочитать авторские строки отдельно от обложки SVG.
def scene_rows(svg):
    scene = ElementTree.fromstring(svg).find("{*}metadata[@id='flashvm-scene-v1']")
    if scene is None or scene.text is None:
        raise RuntimeError("Nested brush SVG lost the scene metadata")
    return scene.text.splitlines()


# EN: Require one added brush and one script on the first key of Pulse.
# Removing those records must recover source, including Holder's reference.
# RU: Проверить один добавленный мазок и скрипт первого кадра Pulse.
# Остальные строки, включая ссылку Holder, должны совпасть с исходными.
def check_saved(svg, source, script=SCRIPT):
    rows = scene_rows(svg)
    original = scene_rows(source)
    begin = original.index("T|2|Pulse|1|pulse_link|100|60")
    first = original.index("K|1", begin)
    second = original.index("K|2", first)
    script_row = f"S|1|{script.encode().hex()}"
    if rows.count(script_row) != 1 or rows[begin + 1] != script_row:
        raise RuntimeError("The exact script did not attach to Pulse frame 1")
    rows.pop(begin + 1)
    brush = rows[second:second + 1]
    if (len(brush) != 1 or not brush[0].startswith("P|~|0|2382532|0|1|")
            or "M " not in brush[0] or not brush[0].rstrip().endswith("Z")
            or rows[:second] + rows[second + 1:] != original):
        raise RuntimeError("Expected one new blue closed contour on Pulse frame 1")


# EN: Build the SDL input probe and exercise independent save/reopen pairs per mode.
# RU: Собрать ввод SDL и выполнить отдельные пары сохранения и открытия для обоих режимов.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=lambda path: Path(path).resolve())
    parser.add_argument("--timeout", type=int, default=90)
    parser.add_argument("--mode", action="append", choices=("no-jit", "jit"))
    args = parser.parse_args()
    with TemporaryDirectory(prefix="as3-nested-brush-") as directory:
        root = Path(directory)
        probe = root / "library.so"
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        driver = Path(__file__).with_name("paired-sdl-as3-library.c")
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, driver, "-o", probe, "-ldl"], check=True)
        for option in args.mode or ("no-jit", "jit"):
            mode = "--" + option
            work = root / option
            work.mkdir()
            source = NESTED.encode()
            original = work / "Scene.svg"
            script_file = work / "BrushFrame.as2"
            original.write_bytes(source)
            script_file.write_text(SCRIPT, encoding="utf-8")
            replay(args.out, work, probe, mode, "Scene.svg", "save", args.timeout)
            saved = (work / "Saved.svg").read_bytes()
            check_saved(saved, source)
            if original.read_bytes() != source or script_file.read_text(encoding="utf-8") != SCRIPT:
                raise RuntimeError(f"{mode}: Save As changed the original SVG or imported script")
            script_file.unlink()
            original.unlink()
            replay(args.out, work, probe, mode, "Saved.svg", "reopen", args.timeout)
            if (work / "Saved.svg").read_bytes() != saved or list(work.glob("*.as2")):
                raise RuntimeError(f"{mode}: reopening changed the saved SVG or wrote a loose script")


if __name__ == "__main__":
    main()
