# swl_link_abc_movie_ex

С версии 0.3.57 [swl_is_air_target](src/abc_movie.c) возвращает 1 для номеров SWF 44, 50 и 51, иначе 0. Функция принимает один unsigned и не выделяет память. Для этих трёх версий укажите формат AIR из [swl.h](include/swl.h). Сочетание формата Player с версией AIR или наоборот даёт 0 до вызова writer. Версия ABC остаётся 46.16. Фильм не содержит дескриптора, подписи или расширений AIR.

В [командной строке](src/abc_command.inc) выполните `swl abc out.swf main.abc --air-swf-version 51` для упаковки main.abc в CWS. Добавьте `--uncompressed` для FWS. Сочетание с `--swf-version` или `--zws` даёт код 2 до открытия выхода. [Проверка](tests/check_zws.py) сопоставляет распакованные тела фильмов.

[English](swl_link_abc_movie_ex.md) · [SWL](README.ru.md) · [Старый API](swl_link_abc_movie.ru.md).

C99-библиотека `swl_core`, начиная с 0.3.34. Собирает один кадр из
готовых ABC 46.16, задавая версию SWF и формат контейнера. Использует
тот же код сборки тегов, что и исходная функция.

```c
#include "swl.h"
int swl_link_abc_movie_ex(const SwlOptions *options, const SwlAbcBlock *blocks, size_t count,
    const char *document_class, unsigned swf_version, SwlAbcEncoding encoding,
    SwlWriter writer, void *user, char *error, size_t capacity);
```

| Параметр | Договор |
| --- | --- |
| options, blocks/count, document_class | Правила исходного API. Заимствованы на время вызова. |
| AIR | SWF 44, 50 или 51. Только SWL_ABC_AIR_FWS (16) и SWL_ABC_AIR_CWS (17). |
| swf_version (Player) | Целое 9–43, без автоматического повышения. |
| encoding (Player) | SWL_ABC_FWS (0), SWL_ABC_CWS (1), SWL_ABC_ZWS (2). Последний только для SWF13–43 и включённого LZMA SDK. |
| writer/user | Один вызов с полным результатом; указатель действителен только во время callback. |
| error/capacity | Необязательный буфер ошибки вызывающего. |

Результат 1 при принятии выходных байтов, иначе 0. Ошибки версии, формата,
ABC-заголовка, памяти и сжатия не вызывают writer. Отказ самого writer
возвращается как ошибка. Вход не меняется. Старый API и структура SwlOptions
не изменены. Это выбор версии контейнера, **не** проверка доступности всех
классов/методов данной версии Flash. SWLP1/SWC link пока сохраняет старую
версию; общий каталог API и компилятор требуют отдельных этапов.

## Пример

```sh
mkdir -p build/linker
(cd build/linker && cmake ../../linker)
cmake --build build/linker
(cd build/linker && ctest -V)
# После компиляции собственного ABC 46.16:
build/linker/swl abc movie.swf movie.abc --swf-version 13 --zws
```

Вынесенная сборка может отключить SWL_ENABLE_ZWS. FWS/CWS сохраняются.
[C-декларация](include/swl.h) · [Реализация](src/abc_movie.c) ·
[Тест C](tests/abc_movie.c) · [Независимая распаковка Python](tests/check_zws.py).
