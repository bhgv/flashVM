# Выбор хоста при сборке FlashVM

[English](VM-FRONTENDS.md) · [Рабочее пространство](../README.ru.md)

## Меню сборки

Запустите `python3 build-menu.py` из корня и выберите **FlashVM**. В строке
выбора хоста Enter принимает **SDL2 с JIT**. В этом же списке есть SDL2 с
интерпретатором, обе сборки SDL2, консоль, Clutter3D и Linux framebuffer.
В меню **Clutter3D** выберите **OpenGL / GLX** (по умолчанию) или **OpenGL ES 2 / EGL**.
При первой сборке под Linux проект загрузит закреплённые исходники Clutter/Cogl
и соберёт компактный SDK. Можно также ввести путь к готовому SDK. Если задана
`FVM_CLUTTER3D_SDK`, клавиша Enter принимает этот путь.
[Зависимости и сборка SDK](../flashVM/external/clutter3d/README.md)

После установки меню показывает доступные запуски. Сборки Clutter3D для GLX и
GLES2 устанавливаются в разные пакеты и запускаются из отдельных пунктов меню. Для Linux framebuffer оно
запрашивает путь framebuffer и вид ввода. Можно выбрать evdev, поток мыши или
вывод без ввода. Для консоли меню предлагает комплектный `constant.swf`
или путь к своему SWF. `build_menu.py` открывает то же меню.

## Команды для автоматизации

Флаг `--frontend` выбирает хост в `build-workspace.sh`. Перед первой сборкой
SDL загрузите закреплённые подмодули командой `git submodule update --init --recursive`.

```sh
./build-workspace.sh --projects vm
./build-workspace.sh --projects vm --frontend clutter3d
./build-workspace.sh --projects vm --frontend clutter3d --clutter-renderer gles2
./build-workspace.sh --projects vm --frontend fb
./build-workspace.sh --projects vm --frontend none
```

| Значение | Что собирается | Что требуется |
| --- | --- | --- |
| `sdl` | `flashvm_player` | Встроенная SDL2 или установленный SDK, указанный через `SDL2_DIR`. |
| `clutter3d` | `flashvm_example_clutter3d`, `flashvm_example_clutter3d_layers` | Зависимости для сборки под Linux или готовый SDK форка Clutter/Cogl через `--clutter-sdk` или `FVM_CLUTTER3D_SDK`. [Сборка SDK](../flashVM/external/clutter3d/README.md). |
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
`vm-player`, `vm-player-clutter3d-glx`, `vm-player-clutter3d-gles2` и
`vm-player-fb` в `build/workspace`. Кэш SDK хранится в каталоге сборки и
переиспользуется до изменения ревизии исходников, патчей или рецепта сборки.
При повторном запуске CMake показывает сообщения конфигурации. Компиляция
требуется при изменении исходников, зависимостей или флагов компилятора.
`--no-install` пропускает копирование локальных пакетов.
