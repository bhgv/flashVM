# Выбор хоста при сборке FlashVM

[English](VM-FRONTENDS.md) · [Рабочее пространство](../README.ru.md)

## Владение интерфейсом и границы роадмапа

Виджеты, контролы, компоновка и взаимодействие реализуются средствами FlashVM
и её скриптового слоя. Frontend — тонкий хост окна/поверхности, вывода кадров,
ввода/IME и системных/мультимедийных служб. Существующие учебные GTK3/Qt5 —
исторические опциональные примеры, не задачи и не условия приёмки R55.
Не добавлять зависимости от наборов виджетов; вернуться к ним лишь после R55
по отдельному решению пользователя. См. [роадмап](../flashVM/doc/SWF13_3D_ROADMAP.ru.md).

## Меню сборки

Запустите `python3 build-menu.py` из корня и выберите **FlashVM**. В строке
выбора хоста Enter принимает **SDL2 с JIT**. В этом же списке есть SDL2 с
интерпретатором, обе сборки SDL2, консоль, Clutter3D, Linux framebuffer и SDL3 GPU.
В меню **Clutter3D** выберите **OpenGL / GLX** (по умолчанию) или **OpenGL ES 2 / EGL**.
При первой сборке под Linux проект загрузит закреплённые исходники Clutter/Cogl
и соберёт компактный SDK со встроенной JSON-GLib. Можно также ввести путь к готовому SDK. Если задана
`FVM_CLUTTER3D_SDK`, клавиша Enter принимает этот путь.
[Зависимости и сборка SDK](../flashVM/external/clutter3d/README.md)

После установки меню показывает доступные запуски. Сборки Clutter3D для GLX и
GLES2 устанавливаются в разные пакеты и запускаются из отдельных пунктов меню. Для Linux framebuffer оно
запрашивает путь framebuffer и вид ввода. Можно выбрать evdev, поток мыши или
вывод без ввода. Для консоли меню предлагает комплектный `constant.swf`
или путь к своему SWF. `python3 build_menu.py` открывает то же меню. При выборе DesktopIDE
сборка устанавливает её оконный плеер SDL2 вместе с выбранной демонстрацией.

## Команды для автоматизации

Флаг `--frontend` выбирает хост в `build-workspace.sh`. Если подмодуль SDL2
пуст, при первой сборке закреплённый выпуск SDL2 загрузится в кэш сборки.
В Linux сборка встроенной SDL2 проверяет совместимость сканера с целевыми
заголовками Wayland. [Wayland SDK и сканер](../external/sdl2/README.md#wayland)
Остальные зависимости подключаются по своим инструкциям.

```sh
./build-workspace.sh --projects vm
./build-workspace.sh --projects vm --frontend sdl3-gpu
./build-workspace.sh --projects vm --frontend clutter3d
./build-workspace.sh --projects vm --frontend clutter3d --clutter-renderer gles2
./build-workspace.sh --projects vm --frontend fb
./build-workspace.sh --projects vm --frontend none
```

| Значение | Что собирается | Что требуется |
| --- | --- | --- |
| `sdl` | `flashvm_player` | Встроенная SDL2 или установленный SDK, указанный через `SDL2_DIR`. |
| `sdl3-gpu` | `flashvm_example_sdl3_gpu` | SDL 3.4 с GPU-рендерером. В Linux CMake 3.10+ собирает закреплённые исходники SDL 3.4.22. Готовый статический SDK можно указать через `SDL3_DIR`. |
| `clutter3d` | `flashvm_example_clutter3d`, `flashvm_example_clutter3d_layers` | Зависимости для сборки под Linux или готовый SDK форка Clutter/Cogl через `--clutter-sdk` или `FVM_CLUTTER3D_SDK`. [Сборка SDK](../flashVM/external/clutter3d/README.md). |
| `fb` | `flashvm_example_linux_fb` | ABI framebuffer и устройств ввода ядра Linux. [Устройства и параметры](../flashVM/examples/frontends/linux_fb/README.md). |
| `none` | `flashvm-console` | Консольный SWF-раннер и библиотека для встраивания. |

Clutter3D показывает ввод и композицию сохранённых слоёв MovieClip. Пример fb
пишет растровую область прямо в настроенный framebuffer и принимает один
источник ввода. В обеих сборках рядом с демонстрациями устанавливается
`flashvm-console`. Графический плеер произвольных SWF доступен в режиме `sdl`.
[Демонстрация слоёв](../flashVM/examples/frontends/clutter3d/LAYERS.ru.md)

## Демонстрация слоёв MovieClip на SDL3 GPU

Выберите **FlashVM → SDL3 GPU**, а после сборки запустите демо из меню.
Подвижное окно можно перетаскивать и масштабировать колёсиком. Окно открывает
SDL3. Двумерный рендерер поверх SDL GPU рисует текстурированные треугольники
с аффинными преобразованиями и смешиванием альфы. FlashVM растеризует локальные
изображения MovieClip. Программа печатает имя активного GPU-драйвера.
Режим `flashvm_example_sdl3_gpu --smoke` проверяет четыре начальные загрузки
текстур, отсутствие повторных загрузок при сдвиге, масштабировании и смене
прозрачности и читает смешанный пиксель. Пакет включает демо и консольный раннер.

| Система | Бэкенд SDL GPU в SDL 3.4 |
| --- | --- |
| Linux, включая SteamOS | Vulkan |
| Windows | Vulkan или Direct3D 12 (D3D12 требует Windows 10+) |
| macOS | Metal на совместимых GPU, macOS 10.14+ |
| Android | Vulkan на совместимых устройствах |
| iOS и tvOS | Metal на физических устройствах, iOS/tvOS 13+ и A9 или новее |
| Xbox One и Xbox Series X/S | Direct3D 12 через Xbox GDK |
| Nintendo Switch | Vulkan через отдельный порт SDL для Nintendo SDK |

Это охват API SDL. Меню FlashVM собирает нативный исполняемый файл. Мобильным
и консольным системам нужна отдельная упаковка. Для сборки под Linux нужны
заголовки оконной системы ([зависимости SDL](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies)).
[Требования SDL GPU к драйверам](https://wiki.libsdl.org/SDL3/CategoryGPU#system-requirements)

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
