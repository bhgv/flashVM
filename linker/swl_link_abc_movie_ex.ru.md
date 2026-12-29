# swl_link_abc_movie_ex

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
| swf_version | Целое 9–27, без автоматического повышения. |
| encoding | SWL_ABC_FWS (0), SWL_ABC_CWS (1), SWL_ABC_ZWS (2). Последний только для SWF13–27 и включённого LZMA SDK. |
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
