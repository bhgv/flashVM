# Выбор хоста при сборке FlashVM

[English](VM-FRONTENDS.md) · [Рабочее пространство](../README.ru.md)

Из корня репозитория выберите хост флагом `--frontend`. По умолчанию действует
`--frontend sdl`, который собирает SDL2-плеер для SWF. Перед первой сборкой SDL
однократно загрузите закреплённые подмодули командой `git submodule update --init --recursive`.

```sh
./build-workspace.sh --projects vm
./build-workspace.sh --projects vm --frontend clutter3d --clutter-sdk /absolute/clutter3d-sdk
./build-workspace.sh --projects vm --frontend fb
./build-workspace.sh --projects vm --frontend none
```

| Значение | Что собирается | Что требуется |
| --- | --- | --- |
| `sdl` | `flashvm_player` | Встроенная SDL2 или установленный SDK, указанный через `SDL2_DIR`. |
| `clutter3d` | `flashvm_example_clutter3d`, `flashvm_example_clutter3d_layers` | Подготовленный SDK форка Clutter/Cogl через `--clutter-sdk` или `FVM_CLUTTER3D_SDK`. [Сборка SDK](../flashVM/external/clutter3d/README.md). |
| `fb` | `flashvm_example_linux_fb` | ABI framebuffer и устройств ввода ядра Linux. [Устройства и параметры](../flashVM/examples/frontends/linux_fb/README.md). |
| `none` | `flashvm-console` | Консольный SWF-раннер и библиотека для встраивания. |

Clutter3D показывает ввод и композицию сохранённых слоёв MovieClip. Пример fb
пишет растровую область прямо в настроенный framebuffer и принимает один
источник ввода. В обеих сборках рядом с демонстрациями устанавливается
`flashvm-console`. Графический плеер произвольных SWF доступен в режиме `sdl`.
[Демонстрация слоёв](../flashVM/examples/frontends/clutter3d/LAYERS.ru.md)

Укажите пути при запуске установленного примера на Linux-консоли с доступом к
устройствам. `--evdev` открывает один `/dev/input/eventN`. `--mouse` читает
трёхбайтовый поток mousedev, обычно `/dev/input/mouse0` или `/dev/input/mice`.
Путь `/dev/mouse` работает, если система предоставляет такой поток по этому пути.

```sh
out/flashvm/agg-fb/flashvm_example_linux_fb --fb /dev/fb0 --evdev /dev/input/event3
out/flashvm/agg-fb/flashvm_example_linux_fb --fb /dev/fb0 --mouse /dev/mouse
```

Флаг `--vm-profiles` по-прежнему выбирает растеризатор и возможности VM.
Профиль `NO_GRAPHICS` остаётся консольным. `--frontend` действует на FlashVM.
Флаг `--no-player` дополнительно отключает необязательный SDL-плеер DisVM.

## Повторная сборка

Для переиспользования объектных файлов оставляйте тот же каталог сборки,
компилятор, конфигурацию и профиль VM. Режимы `clutter3d` и `fb` добавляют
суффикс к имени каталога. Например, для `--vm-profiles player` используются
`vm-player`, `vm-player-clutter3d` и `vm-player-fb` в `build/workspace`.
При повторном запуске CMake показывает сообщения конфигурации. Компиляция
требуется при изменении исходников, зависимостей или флагов компилятора.
`--no-install` пропускает копирование локальных пакетов.
