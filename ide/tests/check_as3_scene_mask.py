#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Save and reopen a timeline mask through the paired AS3 desktop.
# RU: Сохранить и повторно открыть маску таймлайна в парном рабочем столе AS3.

import argparse
import os
from pathlib import Path
import shlex
import signal
import subprocess
import tempfile
import xml.etree.ElementTree as ET


MASK_FIRST = "M 130 100 L 450 100 L 450 490 L 130 490 Z"
MASK_SECOND = "M 530 100 L 850 100 L 850 490 L 530 490 Z"
ART = "M 270 180 L 730 180 L 730 410 L 270 410 Z"
ART_ROW = f"P|art|0|2267477|0|1|~|{ART}"
SCENE = f'''<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600">
  <metadata id="flashvm-scene-v1">
M|4|2
L|Stencil|1
K|1
P|first|0|14697540|0|1|~|{MASK_FIRST}
K|2
P|second|0|14697540|0|1|~|{MASK_SECOND}
L|Artwork|1
K|1
{ART_ROW}
</metadata>
  <path id="first" fill="#e04444" d="{MASK_FIRST}"/>
  <path id="art" fill="#229955" d="{ART}"/>
</svg>
'''


# EN: Require accepted edits and acknowledged shutdown through the real paired runtime.
# RU: Проверить принятые правки и подтверждённое завершение в штатной парной среде.
def replay(out, work, mode, filename, timeout, reopen=False):
    assets = out / "desktop-ide-as3"
    command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
               mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", "/" + filename,
               "--", "--native-spawn", mode, assets / "desktop-paired.dis")
    env = dict(os.environ, LD_PRELOAD=str(work.parent / "mask.so"), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    if reopen:
        env["FVM_REOPEN_SCENE_MASK"] = "1"
    with subprocess.Popen(command, cwd=work, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          start_new_session=True, text=True) as process:
        try:
            report, _ = process.communicate(timeout=timeout)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            report, _ = process.communicate()
            raise RuntimeError(f"{mode} {filename} mask replay timed out\n{report}") from None
    if reopen:
        expected = ["PASS AS3 reopened the clipped exposure from SVG"]
    else:
        expected = ["PASS AS3 applied a timeline mask and removed the mask artwork from paint",
                    "PASS AS3 clipped the second exposure with its own mask key",
                    "PASS AS3 cleared the mask without changing the target artwork",
                    "PASS AS3 restored the timeline mask with Undo and Redo"]
    expected.append("PASS MovieClip desktop: independent panes and acknowledged shutdown")
    if process.returncode or not all(line in report.splitlines() for line in expected):
        raise RuntimeError(f"{mode} {filename} mask replay failed\n{report}")
    print(report, end="", flush=True)


# EN: Verify that only the mask relation changed in metadata and the ordinary SVG cover is clipped.
# RU: Проверить единственную новую связь в метаданных и обрезку обычной обложки SVG.
def check_saved(path):
    document = ET.parse(path)
    namespace = "{http://www.w3.org/2000/svg}"
    metadata = document.find(f"{namespace}metadata").text
    expected = SCENE.split('<metadata id="flashvm-scene-v1">', 1)[1].split("</metadata>", 1)[0].strip()
    if metadata.strip() != expected.replace("L|Artwork|1", "L|Artwork|1|0|Stencil"):
        raise AssertionError(f"authored mask or untouched key rows missing\n{metadata}")
    cover = document.findall(f".//{namespace}path")
    if len(cover) != 1 or cover[0].get("fill") != "#229955" or cover[0].get("d") == ART:
        raise AssertionError(f"unexpected SVG cover\n{path.read_text(encoding='utf-8')}")


# EN: Compile only the borrowed SDL probe, then exercise both usual runtime modes.
# RU: Собрать лишь перехватчик SDL, затем прогнать оба штатных режима среды.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--timeout", type=int, default=65)
    parser.add_argument("--mode", choices=("interp", "jit"), action="append")
    args = parser.parse_args()
    out = args.out.resolve()
    with tempfile.TemporaryDirectory(prefix="as3-scene-mask-") as temp:
        root = Path(temp)
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        harness = Path(__file__).with_name("paired-sdl-as3-scene-mask.c")
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, harness, "-o", root / "mask.so", "-ldl"], check=True)
        for mode in args.mode or ("interp", "jit"):
            work = root / mode
            work.mkdir()
            (work / "Scene.svg").write_text(SCENE, encoding="utf-8")
            runtime_mode = "--no-jit" if mode == "interp" else "--jit"
            replay(out, work, runtime_mode, "Scene.svg", args.timeout)
            if (work / "Scene.svg").read_text(encoding="utf-8") != SCENE:
                raise AssertionError("Save As modified the source fixture")
            check_saved(work / "Masked.svg")
            replay(out, work, runtime_mode, "Masked.svg", args.timeout, reopen=True)
            print(f"PASS AS3 timeline mask save and reopen ({mode})", flush=True)


if __name__ == "__main__":
    main()
