#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Exercise the actual shared file dialog and elapsed-time playback on a paired desktop.
Проверить общий файловый диалог и воспроизведение по времени на парном рабочем столе.
"""
import argparse
import os
from pathlib import Path
import shutil
import sys
import subprocess
from tempfile import TemporaryDirectory
from check_as3_desktop_open import ROOT, paired_exchange
sys.path.insert(0,str(ROOT/"ide/as3/models"))
from model_layout import model_folder, family


# [GC:] EN: Compare like-for-like snapshots, not SMD against GLB or one clip
# against another. Permit small bounded owner/UI variance, never linear growth.
# RU: Сравнить одинаковые этапы, не SMD с GLB и не разные клипы. Допустить
# небольшой ограниченный разброс владельца/UI, но не линейный рост.
def check_plateau(samples, phases, alternate):
    baselines = {}
    for i, current in enumerate(samples):
        round_index, phase = divmod(i, phases)
        key = (round_index % 2 if alternate else 0, phase)
        first = baselines.setdefault(key, current)
        objects, strings = first
        object_margin = max(256, objects // 100)
        string_margin = max(65536, strings // 100)
        if current[0] > objects + object_margin or current[1] > strings + string_margin:
            raise RuntimeError(f"retained viewer GC growth: round {round_index + 1}, phase {phase}, "
                               f"baseline={first}, actual={current}")


# [GC:] EN: Count model loading and individual motion selections separately.
# Ignore earlier sessions appended to the same log.
# RU: Отдельно проверять загрузку сетки и каждую смену движения.
# Пропустить старые записи в том же файле.
def check_gc(path, offset, rounds, switches, alternate=False):
    playbacks = 0
    passes = 0
    loads = 0
    final = []
    samples = []
    with path.open("rb") as source:
        source.seek(offset)
        for row in source:
            fields = row.split()
            if not fields:
                continue
            if fields[0] == b"load_ms":
                if loads and playbacks != switches + 1:
                    raise RuntimeError("incomplete playback sequence before reload")
                if passes < 2:
                    raise RuntimeError("missing full GC pair while loading a model")
                samples.append(last)
                loads += 1
                playbacks = passes = 0
            elif fields[0] == b"failed_gc":
                raise RuntimeError("full GC or statistics failed")
            elif fields[0] == b"full_gc":
                if len(fields) != 5:
                    raise RuntimeError("incomplete full GC record")
                reclaimed, live, pinned, strings = map(int, fields[1:])
                if min(reclaimed, live, pinned, strings) < 0 or pinned > live:
                    raise RuntimeError("invalid full GC statistics")
                passes += 1
                last = (live, strings)
            elif fields[0] == b"changed_frames":
                if not loads or passes < 2:
                    raise RuntimeError("missing full GC pair for motion (link the GC test wrapper)")
                final.append(last)
                samples.append(last)
                playbacks += 1
                passes = 0
    if loads != rounds or playbacks != switches + 1 or len(final) != rounds * (switches + 1):
        raise RuntimeError("missing GC playback measurements")
    check_plateau(samples, switches + 2, alternate)
    print("PASS viewer GC", loads, "loads,", len(final), "playbacks, live objects", min(x for x,_ in final),
          max(x for x,_ in final), "string bytes", min(x for _,x in final), max(x for _,x in final))


# EN: Stage the production movie and two real files; drive SDL input in the active owner.
# RU: Подготовить штатный ролик и два реальных файла; выполнить ввод SDL у владельца.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm","player","movie","font"):
        parser.add_argument("--"+name,type=lambda s:Path(s).resolve(),required=True)
    parser.add_argument("--sample",choices=("woman","cow","scorpion","stag-beetle","shore-crab","jumping-spider","snowy-owl","flying-fox","orca","hammerhead","manta-ray","hawksbill","red-fox","hare","basset-hound","vietnamese-pot-bellied-pig","woman-detailed","woman-high","giraffe","bactrian-camel"),
                        default="woman")
    parser.add_argument("--glb",action="store_true",help="Use the matching rigged GLB from the generator")
    parser.add_argument("--gltf",action="store_true",help="Use a self-contained glTF model in JSON form")
    parser.add_argument("--embedded",action="store_true",help="Use Play and Clip+ with only the GLB model in the workspace")
    parser.add_argument("--next-glb",action="store_true",help="Reopen the same GLB, glTF, X or IQE to play its second clip")
    parser.add_argument("--cycle-external",action="store_true",
                        help="Play both GLB, glTF, X or IQE motions on an SMD with one dialog and Clip+")
    parser.add_argument("--mode",choices=("jit","no-jit"),default="jit")
    parser.add_argument("--clip",choices=("walk","defend","hop","sniff","wave","swim","dive","flap","bank"))
    parser.add_argument("--format",choices=("bvh","smd","bhv","md5anim","x","iqe","glb","gltf","amc"),default="bvh")
    parser.add_argument("--generated",type=Path,help="Already generated asset directory")
    parser.add_argument("--shot",type=lambda s:Path(s).resolve(),help="Optional initial viewport BMP")
    parser.add_argument("--wait-shot",type=lambda s:Path(s).resolve(),
                        help="Overwrite this BMP with the most recent long wait in the test window")
    parser.add_argument("--wait-ms",type=int,default=10000,
                        help="Interval between diagnostic frames during a wait, 1..300000 ms")
    parser.add_argument("--check-gc",action="store_true",
                        help="Require full GC pairs on model and motion selection with the optional paired SDL GC wrapper")
    parser.add_argument("--metrics",type=lambda s:Path(s).resolve(),help="Optional observed load and frame count")
    parser.add_argument("--pad-bytes",type=int,default=0,
                        help="Prefix the input with one hash comment of this many bytes")
    parser.add_argument("--switches",type=int,
                        help="Additional clip selections per model with --embedded, --cycle-external or --next-glb")
    parser.add_argument("--rounds",type=int,default=1,
                        help="Reload the mesh and play again in one viewer, 1..50")
    parser.add_argument("--alternate",action="store_true",
                        help="Alternate SMD and GLB of the same rig on successive rounds")
    parser.add_argument("--timeout",type=int,default=300)
    args = parser.parse_args()
    if not 1 <= args.wait_ms <= 300000:
        parser.error("--wait-ms must be between 1 and 300000")
    if args.rounds < 1 or args.rounds > 50:
        parser.error("--rounds requires 1..50")
    if args.gltf and (args.glb or args.alternate):
        parser.error("--gltf selects the JSON model alone")
    if args.alternate and (args.sample == "woman" or args.rounds < 2 or args.pad_bytes or
                           args.embedded or args.next_glb or args.cycle_external):
        parser.error("--alternate requires a generated rig, external motion and multiple unpadded rounds")
    outputs = [path for path in (args.shot,args.wait_shot,args.metrics) if path]
    if len(set(outputs)) != len(outputs):
        parser.error("use separate paths for viewport, waiting window and measurements")
    if args.embedded:
        if not (args.glb or args.gltf) or args.clip:
            parser.error("--embedded requires --glb or --gltf and no external clip")
        args.format = "gltf" if args.gltf else "glb"
        if args.switches is not None:
            args.next_glb = True
    if args.cycle_external:
        if args.glb or args.gltf or args.format not in ("glb","gltf","x","iqe") or args.embedded:
            parser.error("--cycle-external requires an SMD model and --format glb, gltf, x or iqe")
        args.next_glb = True
    if args.next_glb and args.format not in ("glb","gltf","x","iqe"):
        parser.error("--next-glb requires --format glb, gltf, x or iqe")
    if args.switches is None:
        args.switches = 1
    elif not 1 <= args.switches <= 50 or not args.next_glb:
        parser.error("--switches needs a multi-clip test and a count in 1..50")
    sea = args.sample in ("orca","hammerhead","manta-ray","hawksbill")
    air = args.sample in ("snowy-owl","flying-fox")
    primary = "flap" if air else "swim" if sea else "hop" if args.sample == "hare" else "walk"
    second = "bank" if air else "dive" if sea else "wave" if args.sample.startswith("woman") else "sniff"
    if args.sample in ("scorpion","stag-beetle","shore-crab","jumping-spider"):
        second = "defend"
    if args.sample == "giraffe":
        second = "bow"
    if args.sample == "bactrian-camel":
        second = "kneel"
    args.clip = args.clip or primary
    if args.clip not in (primary,second):
        parser.error("this model has no such clip")
    os.environ.setdefault("SDL_VIDEODRIVER","dummy")
    os.environ.setdefault("SDL_AUDIODRIVER","dummy")
    with TemporaryDirectory(prefix="viewer-motion-") as directory:
        root = Path(directory)
        if args.check_gc:
            args.metrics = args.metrics or root/"viewer.metrics"
            offset = args.metrics.stat().st_size if args.metrics.exists() else 0
        assets = root/"assets"
        assets.mkdir()
        (assets/"fonts").mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module,assets/module.name)
        shutil.copyfile(args.movie,assets/"desktop-view.swf")
        shutil.copyfile(args.font,assets/"fonts/default.ttf")
        samples = args.generated.resolve() if args.generated else root/"models"
        if not args.generated:
            command = [sys.executable,ROOT/"ide/as3/models/generate_rigs.py",samples]
            if args.sample == "woman-high":
                command.append("--high")
            subprocess.run(command,check=True)
        workspace = root/"workspace"
        workspace.mkdir()
        (workspace/".flashvm-as3-language").write_text("1")
        relative = "models/"+family(args.sample)+"/"
        model_files = workspace/relative
        model_files.mkdir(parents=True)
        samples = model_folder(samples,args.sample)
        mesh = samples/(args.sample+".smd")
        model = "model.glb" if args.glb else "model.smd"
        if args.glb or args.gltf:
            model = "model.gltf" if args.gltf else "model.glb"
            if args.pad_bytes or args.sample == "woman":
                parser.error("--glb or --gltf requires a generated rig and no text padding")
            mesh = samples/(args.sample+"-rigged"+Path(model).suffix)
        if args.pad_bytes:
            if args.pad_bytes < 2:
                parser.error("--pad-bytes must be zero or at least two")
            with (model_files/"model.smd").open("wb") as target, mesh.open("rb") as source:
                target.write(b"#"+b"x"*(args.pad_bytes-2)+b"\n")
                shutil.copyfileobj(source,target)
        else:
            shutil.copyfile(mesh,model_files/model)
        if args.alternate:
            alternate = "model.smd" if args.glb else "model.glb"
            source = samples/(args.sample+(".smd" if args.glb else "-rigged.glb"))
            shutil.copyfile(source,model_files/alternate)
        motion = "motion."+args.format
        suffix = "bvh" if args.format == "bhv" else args.format
        if args.format in ("iqe","x") and args.next_glb:
            if args.clip != primary:
                parser.error("a combined clip starts with the first generated motion")
            shutil.copyfile(samples/(args.sample+"-motions."+args.format),model_files/motion)
        elif args.format in ("glb","gltf"):
            if args.sample == "woman" or args.clip != primary:
                parser.error("GLB playback starts with the first generated motion")
            if not args.embedded:
                shutil.copyfile(samples/(args.sample+"-rigged."+args.format),model_files/motion)
        else:
            shutil.copyfile(samples/(args.sample+"-"+args.clip+"."+suffix),model_files/motion)
        mode = "--"+args.mode

        # EN: Start the ordinary SDL player with its linked frame probe.
        # RU: Запустить обычный SDL-плеер со связанным тестом кадров.
        def player(connection):
            environment = ["env","FVM_TEST_ASSET_MOTION=/"+relative+motion,"FVM_TEST_ASSET_MODEL=/"+relative+model]
            environment.append("FVM_TEST_ASSET_WAIT_MS="+str(args.wait_ms))
            environment.append("FVM_TEST_ASSET_ROUNDS="+str(args.rounds))
            if args.alternate:
                environment.append("FVM_TEST_ASSET_ALTERNATE=/"+relative+alternate)
            if args.wait_shot:
                environment.append("FVM_TEST_ASSET_WAIT_SHOT="+str(args.wait_shot))
            if args.embedded:
                environment.append("FVM_TEST_ASSET_EMBEDDED=1")
            if args.cycle_external:
                environment.append("FVM_TEST_ASSET_CYCLE=1")
            if args.next_glb:
                environment.append("FVM_TEST_ASSET_NEXT="+str(args.switches))
            if args.shot:
                environment.append("FVM_TEST_ASSET_SHOT="+str(args.shot))
            if args.check_gc:
                environment.append("FVM_TEST_ASSET_CHECK_GC=1")
            if args.metrics:
                environment.append("FVM_TEST_ASSET_METRICS="+str(args.metrics))
            return (*environment,args.player,*connection,mode,"--window")

        # EN: Run the real DisVM file service and IDE module in the same execution mode.
        # RU: Запустить штатную службу файлов DisVM и IDE в том же режиме исполнения.
        def desktop(connection):
            return (args.disvm,*connection,"--at","/rpc","--assets",assets,"--",
                    "--native-spawn",mode,assets/"desktop-paired.dis")

        markers = ("PASS shared motion file dialog and playback",)
        markers *= args.rounds
        if args.next_glb:
            markers += ("PASS repeated multi-clip motion selection and playback",)*args.rounds
            markers += ("PASS next clip playback",)*(args.rounds*args.switches)
        paired_exchange(workspace,player,desktop,
                        "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                        markers,timeout=args.timeout)
        if args.check_gc:
            check_gc(args.metrics,offset,args.rounds,args.switches if args.next_glb else 0,args.alternate)
        print("PASS",mode,args.sample,model,args.clip,args.format,flush=True)


if __name__ == "__main__":
    main()
