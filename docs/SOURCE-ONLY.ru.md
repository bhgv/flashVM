# Сборка только из исходников

[English](SOURCE-ONLY.md) · [Сборка](../BUILDING.ru.md) · [FlashVM](../flashVM/README.ru.md)

SWF, Dis, ABC, SWC, приложения, APK, архивы и сгенерированные бинарные ресурсы
нельзя помещать в Git или GitHub. Нельзя скрывать готовые фильмы или шрифты
в заголовках C, base64 и hex. Результаты сборки находятся только в
игнорируемых каталогах; GitHub Actions выполняет тесты, но не публикует
артефакты. Подключить локальную проверку индекса один раз:

```sh
git config core.hooksPath tools/git-hooks
python3 tools/check_source_only.py
```

Проверяются именно добавленные в индекс Git объекты, в том числе после
`git add -f`. Проверка отклоняет известные пути генерации и длинные C-массивы
с сигнатурами SWF, OpenType CFF, ELF или явной меткой генератора. Короткие
ручные протокольные литералы и исходники внешних библиотек остаются допустимы.
Это эвристика, а не доказательство отсутствия произвольной обфускации;
проверять читаемость и происхождение нужно отдельно. Самотест:
`python3 tools/test_source_only.py`. Закрытый список `tools/source-only-legacy.tsv` содержит точные
хеши неизменённых оригинальных сторонних документов/лицензий, старых снимков
экрана, исторического эталона сериализации и исходных текстов не в UTF-8.
Это не скомпилированные SWF или Dis. Новые исключения без согласования
запрещены. Предшествующая история Git не переписывается.

## Откуда берутся исполняемые примеры и ресурсы

| Исходник | Команда и результат |
|---|---|
| [Примеры AVM1](../flashVM/examples/README.md) | `cmake --build build/vm --target fvm_player_movies`, если включены примеры, тесты или desktop. Выход: `build/vm/generated-player/`. Отдельно: `python3 flashVM/scripts/build_player_movies.py --output build/player --ffmpeg ffmpeg`. FFmpeg нужен только для ADPCM. |
| [Регрессионные фильмы AVM2](../flashVM/tests/fixtures/avm2/README.ru.md) | Apache Flex 4.16.1, Player 9 `playerglobal.swc`, параметры `FLEX_HOME` / `PLAYERGLOBAL_HOME` или CMake `FVM_SWF9_MXMLC`. `cmake --build build/vm --target fvm_document_movies`. Выход: `build/vm/generated-avm2/`. Без SDK соответствующие независимые тесты отмечены выключенными, а не пройденными. |
| [Виджеты AS3](../ide/widgets/README.ru.md) | `python3 ide/widgets/build.py --output build/widgets`. Сборка DesktopIDE создаёт все шесть. Linux-диалог компилируется в SWF и C-заголовок в каталоге сборки. Java и ASC нужны только при сборке. `FVM_RUFFLE_ASC_ROOT` указывает готовую локальную копию SDK; иначе используется закреплённая разрежённая копия во внешнем кэше. |
| [Первые примеры AS2](../examples/firststeps/README.md) | `bash examples/firststeps/build.sh` — полный маршрут AS2→FIR→SWO→SWF. Пакет одной VM использует маленький сборщик `examples/firststeps/build-demo.py`, который компилирует только целочисленные выражения trace, а не весь AS2. |
| [Синтетическое видео](../examples/firststeps/video/README.md) | `bash examples/firststeps/video/build.sh build/video` (FFmpeg). |
| [Парный терминал](../ide/examples/paired-terminal/README.ru.md) | Имеющийся `build.sh` компилирует terminal.as и terminal.b инструментами проекта в заданный каталог. Профиль DesktopIDE собирает пару автоматически. |
| [CellMovie](../lib/styxrpc/tests/flashvm/fixtures/avm2/README.ru.md) | `FLEX_HOME=/sdk/flex sh lib/styxrpc/tests/flashvm/fixtures/avm2/build-cell.sh build/cells`. Генерируется для интерфейсных тестов StyxRPC с Flex; иначе нужен собранный из исходника фильм или тесты выключены. |
| [Тестовые шрифты](../flashVM/tests/fixtures/README.md) | `python3 flashVM/scripts/generate_test_font.py --output build/fonts` (Python fontTools). Сборка тестов VM генерирует TTF и [CFF](../flashVM/tests/fixtures/avm2/font4/build_face.py) с заголовками в generated-fonts; обычная библиотека VM не требует fontTools. |
| [Проверки событий ClipActions](../flashVM/frontend/tests/build_clip_movies.py) | `cmake --build build/vm --target fvm_frontend_clip_movies` при включённых тестах и desktop. Два заголовка в frontend/generated; рецепты формируют SWF8 из записей событий и операций AVM1. Прямой запуск: `python3 flashVM/frontend/tests/build_clip_movies.py --output build/clip-fixtures`. |
| [Шрифт IDE](../ide/assets/fonts/README.md) | `python3 ide/assets/fonts/prepare.py build/fonts/default.ttf`. Оригинальный шрифт OFL — сторонний ресурс, не исходник проекта. Закреплены точная версия и SHA-256; файл скачивается в кэш один раз или предоставляется локально через `FVM_NOTO_FONT`. Только локальный установочный пакет содержит TTF. |
| [Примеры линкера](../linker/examples/README.ru.md) | `python3 linker/examples/build-assets.py build/linker-assets` (Pillow). Генерирует исходное синтетическое изображение JPEG и PCM WAV 440 Гц; тесты линкера вызывают рецепт во временном каталоге. |

Java, Flex, Python и fontTools не нужны при запуске готовой VM: это инструменты
сборки и тестирования. Базовая библиотека по-прежнему может собираться без
профилей тестов и графических примеров.
