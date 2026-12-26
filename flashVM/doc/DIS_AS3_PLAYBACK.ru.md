# DisVM → FlashVM · Сборка и запуск приложения AS3

[English](DIS_AS3_PLAYBACK.md) · [Формат проекта](../../ide/compileproject.ru.md) · [Примеры AVM2](../tests/fixtures/avm2/README.ru.md)

## 1. Соберите обе виртуальные машины

В Linux понадобятся компиляторы C и C++, Bash, CMake, Ninja, Git и Python 3. При первой сборке CMake может потребоваться сеть для загрузки зависимостей. Запускайте команду в корне репозитория и укажите новый каталог сборки. Если памяти мало, уменьшите число параллельных процессов через `FVM_BUILD_JOBS` (по умолчанию 4).

```sh
FVM_BUILD_JOBS=2 bash flashVM/scripts/check_dis_as3_playback.sh "$PWD/build-paired"
```

[Сценарий](../scripts/check_dis_as3_playback.sh) собирает Coco/R, FIR, линкер и AS2 View из того же дерева и передаёт пути к ним в сборку DisVM. [Модуль на Limbo](../../ide/dis/examples/as3-project/main.b) компилирует снимки проекта в SWF 9. FlashVM с профилем text-jit открывает полученные файлы. У процессов раздельные кучи. Проверку можно провести без окон и сервера Styx.

## 2. Повторите запуск без пересборки

```sh
ctest --test-dir build-paired/player --no-tests=error -V -R '^flashvm_avm2_native_project_'
```

Должны пройти два теста — `flashvm_avm2_native_project_interpreter` и `flashvm_avm2_native_project_jit`. Суффикс задаёт режим DisVM. Внутри каждого теста [сценарий](../../disVM/runtime/test_as3_project_playback.py) запускает оба режима FlashVM. В журнале для интерпретатора ожидается ноль нативных входов, для скомпилированных фильмов в JIT — больше нуля. [Тест рабочего стола](../tests/avm2_desktop_toolbar.cpp) сверяет пиксели правой панели, открывает меню, переключает его и щёлкает за пределами меню. Если исполняемый файл недоступен или тест пропущен, воспроизведение остаётся непроверенным.

## 3. Сохраните результат компиляции

CTest удаляет временные файлы. Для отдельной [проверки компилятора](../../disVM/runtime/test_as3_project.py) укажите **новый** каталог. Для интерпретатора повторите команду с `--no-jit` и другим каталогом.

```sh
python3 disVM/runtime/test_as3_project.py "$PWD/build-paired/dis/disvm" \
    flashVM/tests/fixtures/avm2/project --jit "$PWD/project-out"
python3 - <<'PY'
from pathlib import Path
lines = Path("project-out/Document.paths").read_text(encoding="ascii").splitlines()
assert lines[0] == "PATHS1"
for line in lines[1:]:
    print(bytes.fromhex(line).decode("utf-8"))
PY
```

Обычная сборка сохраняет выбранные пути в порядке проекта. В каждой строке записаны шестнадцатеричные коды байтов UTF-8. Сравните их с парами из пути и исходного текста в `Document-debug.sources` с заголовком `ABC1`. Помните, что отладочные снимки могут содержать закрытый код. Чтобы проверить библиотеку, после каталога результата укажите путь к тестовому SWC. Границы проверки приведены в [журнале](SWF_HOST_LIMITS.ru.md).
