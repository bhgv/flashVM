# Copyright (c) 2026 bhgv
# EN: Offer native FlashVM package demos without requiring command-line options.
# RU: Запуск примеров установленных пакетов FlashVM через меню.

from pathlib import Path
import subprocess
import sys


# EN: Discover actual demo binaries under prefix. Prefer JIT packages for each host.
# RU: Найти установленные примеры в prefix, отдавая предпочтение пакетам с JIT.
def vm_product_entries(prefix):
    root = prefix / "flashvm"
    kinds = (
        ("20", "Clutter3D — демо слоёв MovieClip (GLX или готовый SDK)", "clutter3d", "flashvm_example_clutter3d_layers"),
        ("21", "Linux framebuffer — демо с прямым выводом", "fb", "flashvm_example_linux_fb"),
        ("22", "FlashVM — консольный запуск SWF", "console", "flashvm-console"),
        ("23", "Clutter3D — демо слоёв MovieClip (EGL / GLES2)", "clutter3d", "flashvm_example_clutter3d_layers"),
        ("24", "SDL3 GPU — демо слоёв MovieClip", "sdl3-gpu", "flashvm_example_sdl3_gpu"),
    )
    entries = {}
    for key, label, kind, binary in kinds:
        if kind == "fb" and not sys.platform.startswith("linux"):
            continue
        matches = [path for suffix in ("", ".exe") for path in root.glob(f"*/{binary}{suffix}") if path.is_file()]
        if kind == "clutter3d":
            matches = [path for path in matches if ("-clutter3d-gles2" in path.parent.name) == (key == "23")]
        if kind == "console":
            matches = [path for path in matches if (path.parent / "constant.swf").is_file()]
        if matches:
            selected = min(matches, key=lambda path: (
                kind == "console" and "-headless" not in path.parent.name,
                not path.parent.name.endswith("-jit"), path.parent.name, path.name,
            ))
            entries[key] = (kind, label, selected)
    return entries


# EN: Ask for an explicit input ABI and device paths. Return argv or None on back.
# RU: Запросить тип ввода и пути устройств. Вернуть argv или None при возврате.
def framebuffer_arguments():
    print("Выберите свободную Linux-консоль с доступом к framebuffer и устройству ввода.")
    framebuffer = input("Framebuffer [/dev/fb0] (q — назад): ").strip()
    if framebuffer == "q":
        return None
    args = ["--fb", framebuffer or "/dev/fb0"]
    print("  1 — evdev (/dev/input/eventN)")
    print("  2 — мышь (/dev/input/mice, /dev/input/mouse0 или /dev/mouse)")
    print("  3 — только вывод, без устройства ввода")
    while True:
        choice = input("Устройство ввода (Enter — назад): ").strip()
        if choice == "":
            return None
        if choice == "3":
            return args
        if choice == "1":
            path = input("Путь evdev (Enter — назад): ").strip()
            return args + ["--evdev", path] if path else None
        if choice == "2":
            path = input("Путь мыши [/dev/input/mice] (q — назад): ").strip()
            return None if path == "q" else args + ["--mouse", path or "/dev/input/mice"]
        print("Введите 1, 2 или 3.")


# EN: Start a selected binary with literal argv. Return None if the user goes back.
# RU: Запустить выбранную программу с буквальными аргументами. При возврате вернуть None.
def launch_vm_product(entry):
    kind, label, program = entry
    args = []
    if kind == "fb":
        args = framebuffer_arguments()
        if args is None:
            return None
    elif kind == "console":
        value = input("Файл SWF [constant.swf] (q — назад): ").strip()
        if value == "q":
            return None
        movie = Path(value).expanduser().resolve() if value else program.parent / "constant.swf"
        args = [str(movie)]
    print("Запуск " + label, flush=True)
    return subprocess.call([str(program), *args], cwd=program.parent)
