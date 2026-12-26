# Урок AS3: Чтение настоящего выбранного локального файла

[Окно SWF](../../../doc/LINUX_SWF_FILE_WINDOW.ru.md) доступно при FLASHVM_FILE_CHOOSER=swf в профиле с FONTS; GTK3 нужен только в режиме gtk3.

[English](README.md) · [Исходник ActionScript](NativeFileLoadTutorial.as) · [Контракт Linux](../../../doc/LINUX_FILE_REFERENCE_LOAD.ru.md)

Приложение 32×32 пикселя демонстрирует настоящий диалог GTK и управляемый ByteArray без браузера и HTTP-сервера. Первый щелчок по синему полю открывает нативный выбор. Для воспроизводимой проверки выберите бинарный файл из четырёх байтов или пустой файл. При успехе приложение запускает второе чтение из COMPLETE и отменяет его из OPEN. Зелёный цвет означает проверку первых байтов и отсутствие публикации второго запроса; янтарный — отмену выбора; красный — ошибку.

## Требования и сборка

Linux с SDL2, GTK 3.20+, настоящей сессией X11 или Wayland и закреплёнными импортами ASC. Соберите плеер без HTTP-провайдера (по умолчанию OFF; ниже явно указаны оба параметра):

```sh
cmake -S flashVM -B build-desktop -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_BUILD_DESKTOP_FRONTEND=ON -DFVM_PLAYER_HTTP=OFF -DFVM_PLAYER_SOCKET_HTTP=OFF
cmake --build build-desktop --target flashvm_player flashvm_frontend_local_file_test
ctest --test-dir build-desktop -R '^flashvm_native_local_file$' -V
```

Из корня репозитория при наличии закреплённой копии Ruffle в `ruffle-asc` и Java:

```sh
PYTHONPATH=flashVM/frontend/tests python3 - <<'PY'
from pathlib import Path
from native_file_load import build_imports, compile_movie
folder = Path("build-local-file").resolve()
folder.mkdir()
imports = folder / "imports"
imports.mkdir()
print(compile_movie(build_imports(Path("ruffle-asc").resolve(), imports),
                    folder / "swf", True))
PY
printf '\101\000\102\377' > build-local-file/sample.bin
touch build-local-file/empty.bin
FLASHVM_FILE_CHOOSER=gtk3 ./build-desktop/frontend/flashvm_player --no-jit build-local-file/swf/NativeFileLoadTutorial.swf
```

Повторите с `--jit`. Выберите sample.bin или empty.bin в диалоге либо нажмите Escape. Фикстура намеренно принимает только эти данные; реальное приложение должно проверить собственный формат.

## Разбор исходника

- Конструктор создаёт панель MovieClip и FileReference, рисует синее поле, регистрирует слушателей. Автоматического открытия файла нет.
- Обработчик нативной мыши единожды вызывает `browse()`. Хост проверяет действие пользователя, предлагает выбрать обычный файл, удерживает ограниченный дескриптор, передаёт метаданные и SELECT.
- SELECT проверяет демонстрационные размеры и вызывает [load()](../../../doc/AVM2_FILE_REFERENCE_LOAD.ru.md). OPEN и PROGRESS проверяют цель события и выбранное число байтов. Для пустого файла ненулевой прогресс не требуется.
- COMPLETE читает [data](../../../doc/AVM2_FILE_REFERENCE_DATA.ru.md) с нулевой позиции; бинарные значения 65, 0, 66, 255 проверяются без преобразования в строки.
- Слушатель запускает ещё один запрос, удерживая прежний ByteArray. OPEN отменяет повтор, EXIT_FRAME ждёт несколько кадров перед зелёным цветом. Неожиданное событие, ошибка ввода/вывода или безопасности фиксирует красный цвет.
- Нативный владелец закрывает рабочий поток, освобождает дескрипторы и закрепления после окончания сеанса.

## Автоматический нативный тест

На отдельном X11-сервере с XTest и Pillow укажите `FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY` только равным этому серверу (не управляйте активным рабочим столом пользователя):

```sh
FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY=:97 python3 flashVM/frontend/tests/native_file_load.py \
  --player build-desktop/frontend/flashvm_player --ruffle ruffle-asc
```

Тест собирает два варианта ASC и проверяет бинарный файл, пустой файл и отмену выбора в обоих режимах VM. Проверяются настоящие пиксели и счётчики входов JIT/интерпретатора, а не макет хоста или название режима. CTest дескрипторов не зависит от окна.

См. также: [жизненный цикл FileReference](../../../doc/AVM2_SWF10_FILE_LOAD.ru.md), [C API завершения](../../../doc/FVM_AVM2_FILE_LOAD_COMPLETE.ru.md), [рабочий поток Linux](../../../frontend/linux/file_transfer.c).
