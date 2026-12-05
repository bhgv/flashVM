# Copyright (c) 2026 bhgv
# EN: Interactive presentation/build options; callbacks keep command execution outside.
# RU: Интерактивные настройки представления и сборки; исполнение команд остаётся снаружи.


import os
from pathlib import Path


# The option number, frontend, VM profiles and label form one menu entry.
PRESENTATIONS = {
    "1": ("sdl", "player", "SDL2 — окно, ввод, звук и JIT (по умолчанию)"),
    "2": ("sdl", "agg", "SDL2 — окно, ввод и звук в интерпретаторе"),
    "3": ("sdl", "agg,player", "SDL2 — обе сборки, интерпретатор и JIT"),
    "4": ("none", "minimal", "Только консоль"),
    "5": ("clutter3d", "player", "Clutter3D — демо ввода и слоёв MovieClip"),
    "6": ("fb", "player", "Linux framebuffer — прямой вывод и ввод с устройства"),
}


# EN: Read the prepared SDK prefix. Return a literal absolute path or None on back.
# RU: Запросить каталог готового SDK. Вернуть абсолютный путь или None при возврате.
def choose_clutter_sdk(args):
    default = getattr(args, "clutter_sdk", None) or os.environ.get("FVM_CLUTTER3D_SDK")
    prompt = f"Каталог готового Clutter3D SDK [{default}] (q — назад): " if default else (
        "Каталог готового Clutter3D SDK (Enter — назад): "
    )
    while True:
        value = input(prompt).strip()
        if value == "q" or not (value or default):
            return None
        sdk = Path(value or default).expanduser().resolve()
        if (sdk / "clutter3d-source.json").is_file():
            return str(sdk)
        print(f"В {sdk} нет файла clutter3d-source.json. Инструкция: flashVM/external/clutter3d/README.md")


# EN: Record the chosen host and VM profiles. Enter accepts the current choice or SDL/JIT.
# RU: Сохранить хост и профили VM. Enter принимает текущий вариант или SDL/JIT.
def choose_presentation(args):
    current = (getattr(args, "frontend", None), args.vm_profiles)
    default = next((key for key, row in PRESENTATIONS.items() if row[:2] == current), "1")
    print("\nFlashVM: что собрать?")
    for key, (_, _, label) in PRESENTATIONS.items():
        print(f"  {key}. {label}")
    while True:
        key = input(f"Вариант FlashVM [{default}]: ").strip() or default
        if key not in PRESENTATIONS:
            print("Введите номер варианта.")
            continue
        frontend, profiles, _ = PRESENTATIONS[key]
        sdk = choose_clutter_sdk(args) if frontend == "clutter3d" else None
        if frontend == "clutter3d" and sdk is None:
            continue
        args.frontend = frontend
        args.clutter_sdk = sdk
        args.vm_profiles = profiles
        args.no_player = frontend == "none"
        args.player = not args.no_player
        return


# Edit all remaining build settings without requiring command-line switches.
# args is the parsed settings object. Returns after the user accepts the settings.
# RU: Изменить args через callback ask_yes(prompt); вернуть после подтверждения.
def choose_settings(args, ask_yes, include_vm=True):
    if not ask_yes("Изменить дополнительные настройки сборки?"):
        return
    while True:
        print(
            "\nНастройки: 1 — параллельные задания ({}), 2 — конфигурация ({})".format(
                args.jobs, args.config
            )
        )
        print(
            "  3 — каталог сборки ({}), 4 — каталог установки ({})".format(
                args.build_root or "build/workspace", args.out or "out"
            )
        )
        print(
            "  5 — установка результатов ({}), 6 — профили FlashVM ({})".format(
                "выключена" if args.no_install else "включена", args.vm_profiles or "авто"
            )
        )
        print(
            "  7 — только показать команду ({}), Enter — начать сборку".format(
                "да" if args.dry_run else "нет"
            )
        )
        if include_vm:
            print(f"  8 — выбрать хост FlashVM ({getattr(args, 'frontend', None) or 'SDL2'})")
        value = input("Настройка: ").strip()
        if not value:
            return
        if value == "1":
            count = input("Число параллельных заданий [{}]: ".format(args.jobs)).strip()
            if count.isdigit() and int(count) > 0:
                args.jobs = int(count)
            elif count:
                print("Нужно положительное целое число.")
        elif value == "2":
            config = input("Release, Debug, RelWithDebInfo [{}]: ".format(args.config)).strip()
            if config in ("Release", "Debug", "RelWithDebInfo", "MinSizeRel"):
                args.config = config
            elif config:
                print("Неизвестная конфигурация.")
        elif value in ("3", "4"):
            path = input("Каталог (Enter — оставить текущий): ").strip()
            if path:
                if value == "3":
                    args.build_root = path
                else:
                    args.out = path
        elif value == "5":
            args.no_install = not ask_yes(
                "Устанавливать бинарные файлы, примеры и команды запуска?"
            )
        elif value == "6":
            profiles = input("Профили через запятую: default,minimal,agg,cairo,player: ").strip()
            if profiles and all(
                item in ("default", "minimal", "agg", "cairo", "player")
                for item in profiles.split(",")
            ):
                args.vm_profiles = profiles
            elif profiles:
                print("Неизвестный профиль.")
        elif value == "7":
            args.dry_run = ask_yes("Только показать команду, не собирать?")
        elif value == "8" and include_vm:
            choose_presentation(args)
        else:
            print("Введите номер настройки или Enter.")


