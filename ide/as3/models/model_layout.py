#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Own the sample layout and safely consolidate old flat installed samples.
Единая раскладка тестовых моделей и безопасная миграция старой плоской папки.
"""
from pathlib import Path
import filecmp
import shutil

HERE = Path(__file__).resolve().parent
REFERENCE = ("boat/boat.obj","boat/palette.mtl","beacon/beacon.obj",
             "beacon/palette.mtl","brilliant/brilliant.stl",
             "cad-flange/cad-flange.obj","woman/woman.smd")
RIGS = {
    "woman": ("walk","wave"), "woman-detailed": ("walk","wave"), "woman-high": ("walk","wave"),
    "cow": ("walk","sniff"), "vietnamese-pot-bellied-pig": ("walk","sniff"),
    "basset-hound": ("walk","sniff"), "red-fox": ("walk","sniff"), "hare": ("hop","sniff"),
    "giraffe": ("walk","bow"), "bactrian-camel": ("walk","kneel"),
    "orca": ("swim","dive"), "hammerhead": ("swim","dive"),
    "manta-ray": ("swim","dive"), "hawksbill": ("swim","dive"),
    "emperor-penguin": ("waddle","dive"), "snowy-owl": ("flap","bank"), "flying-fox": ("flap","bank"),
    "stag-beetle": ("walk","defend"), "scorpion": ("walk","defend"),
    "shore-crab": ("walk","defend"), "jumping-spider": ("walk","defend")
}
MOTION_EXTENSIONS = ("amc","bvh","iqe","md5anim","smd","x")


# EN: Keep every resolution of the woman in one folder.
# RU: Все варианты детализации девушки лежат в одной папке.
def family(stem):
    return "woman" if stem in ("woman","woman-detailed","woman-high") else stem


# EN: Calculate a family directory without touching disk.
# RU: Получить путь к папке модели без операций с диском.
def model_folder(root,stem):
    return root/family(stem)


# EN: Create only the family directory used for writing.
# RU: Создать только папку модели, в которую ведётся запись.
def make_folder(root,stem):
    path = model_folder(root,stem)
    path.mkdir(parents=True,exist_ok=True)
    return path


# EN: Enumerate exact authored/generated names. Do not glob unrelated user files.
# RU: Перечислить точные имена примеров, не захватывать произвольные файлы пользователя.
def known_assets(high=True):
    paths = set(REFERENCE)
    paths.update(("planet/planet.glb","balloon/balloon.ply"))
    for stem,clips in RIGS.items():
        if stem=="woman-high" and not high:
            continue
        base = family(stem)+"/"+stem
        paths.add(base+".smd")
        for clip in clips:
            for ext in MOTION_EXTENSIONS:
                paths.add(base+"-"+clip+"."+ext)
        for ext in ("iqe","x"):
            paths.add(base+"-motions."+ext)
        if stem!="woman":
            for ext in ("glb","gltf"):
                paths.add(base+"-rigged."+ext)
        if stem in ("woman-high","woman-detailed"):
            paths.add(base+"-textured.glb")
            paths.add(base+"-atlas.png")
    return sorted(paths)


# EN: Copy only viewable original models and their materials. The installer
# keeps generators and raw provenance separately in source/as3/models.
# RU: Копировать только исходные модели для просмотра и их материалы.
# Генераторы и исходные данные остаются в source/as3/models.
def copy_reference(root):
    for relative in REFERENCE:
        source = HERE/relative
        dest = root/relative
        dest.parent.mkdir(parents=True,exist_ok=True)
        if source.resolve()!=dest.resolve():
            shutil.copyfile(source,dest)


# EN: Keep a different legacy file under previous/ without overwriting it.
# RU: Сохранить отличающийся старый файл в previous/, ничего не перезаписывая.
def preserve_legacy(source,directory):
    directory.mkdir(parents=True,exist_ok=True)
    dest = directory/source.name
    index = 1
    while dest.exists() or dest.is_symlink():
        if dest.is_file() and not dest.is_symlink() and filecmp.cmp(source,dest,shallow=False):
            source.unlink()
            return
        dest = directory/(source.stem+"-"+str(index)+source.suffix)
        index += 1
    source.rename(dest)


# EN: Consolidate known flat samples after generation. Remove only identical
# duplicates; retain different files. Leave unrelated user data and symlinks alone.
# RU: Собрать известные плоские примеры после генерации. Удалять только
# побайтовые дубликаты; отличающиеся файлы сохранять, чужие имена и ссылки не трогать.
def migrate_flat(root):
    for relative in known_assets():
        target = root/relative
        source = root/target.name
        if not source.is_file() or source.is_symlink() or target.is_symlink():
            continue
        if not target.exists():
            target.parent.mkdir(parents=True,exist_ok=True)
            source.rename(target)
            continue
        if not target.is_file():
            continue
        if filecmp.cmp(source,target,shallow=False):
            source.unlink()
        else:
            preserve_legacy(source,target.parent/"previous")
