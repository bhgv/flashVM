#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Repeat different static models in the real viewer / Повторно открывать статические модели."""
import argparse
import os
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory
from check_as3_desktop_open import paired_exchange


# [GC:] EN: Require two explicit full collections for each successful model
# replacement; retain live object and string counts for comparison.
# RU: Проверить два полных прохода GC для каждой успешно загруженной модели;
# сохранить число живых объектов и байты строк для сравнения.
def check_gc(metrics, rounds):
    passes = 0
    models = []
    for row in metrics.read_text().splitlines():
        fields = row.split()
        if not fields:
            continue
        if fields[0] == "full_gc":
            if len(fields) != 5:
                raise RuntimeError("Incomplete GC statistics")
            reclaimed,live,pinned,strings = map(int,fields[1:])
            if min(reclaimed,live,pinned,strings) < 0 or pinned > live:
                raise RuntimeError("Invalid GC statistics")
            passes += 1
            last = (live,strings)
        elif fields[0] == "failed_gc":
            raise RuntimeError("Full GC failed")
        elif fields[0] == "load_ms":
            if passes < 2:
                raise RuntimeError("Missing full GC pair while replacing static model")
            models.append(last)
            passes = 0
    if len(models) != rounds:
        raise RuntimeError("Missing model GC measurements")
    print("PASS static viewer GC",rounds,"models; live/string counts:",models)


# EN: Stage the actual IDE SWF, DisVM services and normal source assets in a
# temporary workspace. RU: Подготовить штатный SWF, службы DisVM и обычные
# исходные модели во временном рабочем каталоге.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm","player","movie","font","model","alternate"):
        parser.add_argument("--"+name,type=lambda s:Path(s).resolve(),required=True)
    parser.add_argument("--rounds",type=int,default=4)
    parser.add_argument("--mode",choices=("jit","no-jit"),default="jit")
    parser.add_argument("--timeout",type=int,default=300)
    parser.add_argument("--shot",type=lambda s:Path(s).resolve())
    parser.add_argument("--metrics",type=lambda s:Path(s).resolve(),required=True)
    args = parser.parse_args()
    if not 2 <= args.rounds <= 50 or args.model == args.alternate:
        parser.error("Use two different files and 2..50 rounds")
    if args.metrics.exists():
        parser.error("Use a new measurements path")
    os.environ.setdefault("SDL_VIDEODRIVER","dummy")
    os.environ.setdefault("SDL_AUDIODRIVER","dummy")
    with TemporaryDirectory(prefix="viewer-static-") as directory:
        root = Path(directory)
        assets = root/"assets"
        (assets/"fonts").mkdir(parents=True)
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module,assets/module.name)
        shutil.copyfile(args.movie,assets/"desktop-view.swf")
        shutil.copyfile(args.font,assets/"fonts/default.ttf")
        workspace = root/"workspace"
        workspace.mkdir()
        (workspace/".flashvm-as3-language").write_text("1")
        first = "first"+args.model.suffix.lower()
        second = "second"+args.alternate.suffix.lower()
        shutil.copyfile(args.model,workspace/first)
        shutil.copyfile(args.alternate,workspace/second)
        mode = "--"+args.mode

        # EN: Start the normal player with static selection and full GC probe.
        # RU: Запустить обычный плеер с режимом статических моделей и пробой GC.
        def player(connection):
            env = ["env","FVM_TEST_ASSET_STATIC=1","FVM_TEST_ASSET_MODEL=/"+first,
                   "FVM_TEST_ASSET_ALTERNATE=/"+second,"FVM_TEST_ASSET_ROUNDS="+str(args.rounds),
                   "FVM_TEST_ASSET_CHECK_GC=1","FVM_TEST_ASSET_METRICS="+str(args.metrics)]
            if args.shot:
                env.append("FVM_TEST_ASSET_SHOT="+str(args.shot))
            return (*env,args.player,*connection,mode,"--window")

        # EN: Launch the paired desktop owner. RU: Запустить владельца парного рабочего стола.
        def desktop(connection):
            return (args.disvm,*connection,"--at","/rpc","--assets",assets,"--",
                    "--native-spawn",mode,assets/"desktop-paired.dis")

        paired_exchange(workspace,player,desktop,
                        "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                        ("PASS shared static model file dialog",)*args.rounds,timeout=args.timeout)
        check_gc(args.metrics,args.rounds)


if __name__ == "__main__":
    main()
