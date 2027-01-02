#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Check model-family folders, relative materials and lossless legacy migration.
Проверить папки моделей, сопутствующие материалы и безопасную миграцию.
"""
import argparse
from pathlib import Path
import sys
import tempfile

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"as3/models"))
from model_layout import known_assets, migrate_flat


# EN: Every expected artifact is in the matching family, not in the root.
# RU: Все ожидаемые файлы в папке соответствующей модели, не в корне.
def check_layout(root,high):
    for relative in known_assets(high):
        path = root/relative
        if not path.is_file() or path.stat().st_size==0:
            raise ValueError(f"missing model asset: {relative}")
        if (root/path.name).exists():
            raise ValueError(f"unexpected flat model asset: {path.name}")
    for stem in ("boat","beacon"):
        path = root/stem/(stem+".obj")
        for line in path.read_text().splitlines():
            if line.startswith("mtllib ") and not (path.parent/line[7:]).is_file():
                raise ValueError(f"{path}: missing relative material")
    print("PASS grouped model assets",len(known_assets(high)),flush=True)


# EN: Report failed condition with a specific message.
# RU: Сообщить о нарушении условия указанным текстом.
def require(condition,message):
    if not condition:
        raise ValueError(message)


# EN/RU: Exercise old flat installation / проверить старую плоскую установку.
def check_migration():
    with tempfile.TemporaryDirectory() as name:
        root = Path(name)
        woman = root/"woman"
        woman.mkdir()
        (woman/"woman.smd").write_text("new model")
        (woman/"woman-wave.bvh").write_text("same data")
        (root/"woman-wave.bvh").write_text("same data")
        (root/"woman.smd").write_text("old user-edited model")
        (woman/"previous").mkdir()
        (woman/"previous/woman.smd").write_text("even older model")
        (root/"my-rig.smd").write_text("user model")
        (root/"woman-high.smd").write_text("legacy optional high sample")
        (root/"woman-walk.bvh").symlink_to(root/"my-rig.smd")
        migrate_flat(root)
        require(not (root/"woman-wave.bvh").exists(),'migration: not (root/"woman-wave.bvh").exists()')
        require(not (root/"woman.smd").exists(),'migration: not (root/"woman.smd").exists()')
        require((woman/"woman.smd").read_text()=="new model",'migration: (woman/"woman.smd").read_text()=="new model"')
        require((woman/"previous/woman.smd").read_text()=="even older model",'migration: (woman/"previous/woman.smd").read_text()=="even older model"')
        require((woman/"previous/woman-1.smd").read_text()=="old user-edited model",'migration: (woman/"previous/woman-1.smd").read_text()=="old user-edited model"')
        require((root/"my-rig.smd").read_text()=="user model",'migration: (root/"my-rig.smd").read_text()=="user model"')
        require((woman/"woman-high.smd").read_text()=="legacy optional high sample",'migration: (woman/"woman-high.smd").read_text()=="legacy optional high sample"')
        require((root/"woman-walk.bvh").is_symlink(),'migration: (root/"woman-walk.bvh").is_symlink()')
        migrate_flat(root)
        require((woman/"previous/woman-1.smd").read_text()=="old user-edited model",'migration: (woman/"previous/woman-1.smd").read_text()=="old user-edited model"')
    print("PASS lossless legacy sample migration",flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("generated",nargs="?",type=Path)
    parser.add_argument("--high",action="store_true")
    args = parser.parse_args()
    check_migration()
    if args.generated:
        check_layout(args.generated,args.high)
