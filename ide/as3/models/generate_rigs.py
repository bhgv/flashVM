#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Generate all original/CC0 test assets locally; no network or binary assets in Git.
Создать все тестовые модели (авторские/CC0) локально, без сети и бинарных ресурсов в Git.
"""
import argparse
import sys
from pathlib import Path
from animal_rigs import generate as animal, generate_hound
from forest_rigs import generate_forest
from flight_rigs import generate_flight
from marine_rigs import generate_marine
from reef_rigs import generate_reef
from arthropods import generate_arthropods
from shore_rigs import generate_shore
from giraffe_rig import generate_giraffe
from camel_rig import generate_camel
from penguin_rig import generate_penguin
from human_rig import generate as human
from rig_assets import human_clips
from generate import BONES
from model_layout import copy_reference, make_folder, migrate_flat

sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from build_glb_example import planet
from build_ply_example import balloon


# EN: Generate into output directory. With --high include an additional 4x triangle
# stress variant, not required for ordinary IDE installation.
# RU: Создать в output. С --high дополнительно вариант нагрузки с четырёхкратным
# числом треугольников, необязательный при обычной установке IDE.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output",type=Path)
    parser.add_argument("--high",action="store_true")
    args = parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    copy_reference(args.output)
    (make_folder(args.output,"planet")/"planet.glb").write_bytes(planet())
    (make_folder(args.output,"balloon")/"balloon.ply").write_bytes(balloon())
    human_clips(make_folder(args.output,"woman"),"woman",BONES)
    animal(args.output,True,.078)
    animal(args.output,False,.09)
    generate_hound(args.output,.055)
    generate_forest(args.output)
    generate_marine(args.output)
    generate_reef(args.output)
    generate_arthropods(args.output)
    generate_shore(args.output)
    generate_giraffe(args.output)
    generate_camel(args.output)
    generate_flight(args.output)
    generate_penguin(args.output)
    human(args.output)
    if args.high:
        human(args.output,True)
    migrate_flat(args.output)


if __name__ == "__main__":
    main()
