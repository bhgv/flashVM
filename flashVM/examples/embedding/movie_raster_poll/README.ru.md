# Атомарное воспроизведение сцены с опросом из C90

[English](README.md) · [Публичный C ABI](../../../doc/FVM_MOVIE_RASTER_DRAW_SHADER_POLL.ru.md) · [Слой PBJ](../../../doc/PBJ_SHADER_LAYER.ru.md)

## Введение

Хост может записать сцену, созданную на AS3, и воспроизвести независимый
растр уже после уничтожения исходного контекста. Туториал реализует
необязательный callback отсчётов PBJ и атомарный повтор целого кадра только
через публичные объявления C90. GUI и бинарные ресурсы в Git не нужны.

## Сборка и запуск

Сконфигурируйте существующий профиль player-jit с растеризацией посредством
CMake 3.10. Соберите цель `flashvm_examples_embedding_movie_raster_poll_main`.
Импорты ASC и закреплённый компилятор описаны в
[туториале ShaderJob](../../actionscript/swf10_shader_job/README.ru.md).
Из корня репозитория запустите:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_examples_embedding_movie_raster_poll_main \
    --ruffle /path/to/ruffle --swf-version 10 \
    flashVM/examples/embedding/movie_raster_poll/RasterShaderPollMovie.as
```

Раннер компилирует оригинальный AS3 дважды (с оптимизацией и без неё) во
временные SWF, передаёт пути программе C. Можно вызвать программу напрямую
с путём отдельно собранного фильма. Пример проверяет свой эталон пикселей
и вызовов callback, а не стандартный файл трассы; последний доступен для
отдельной проверки обычным раннером шкалы.

Для CTest укажите при конфигурировании
`-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle` и запустите в каталоге сборки
`ctest -R '^flashvm_examples_embedding_movie_raster_poll_main$' -V`.
Используется тот же раннер исходников. Если ASC не настроен, тест без
аргументов явно пропускается (код 77), а не выдаёт успех или ошибку
отсутствия файла. Неверно настроенный ASC, ошибка компиляции или вывода
остаются ошибками теста.

## Разбор примера

1. [RasterShaderPollMovie.as](RasterShaderPollMovie.as) объявляет
   красный прямоугольник шириной два пикселя, PBJ ближайшей выборки основного
   источника с индексом 7 и одно расширение вправо. Начальной отрисовки
   bitmap, заполняющей кэш, нет.
2. [main.c](main.c) загружает фильм и продвигает один тик в интерпретаторе.
   Тот же код запускает JIT, если он имеется, проверяя машинные входы без
   возврата к интерпретатору.
3. Вызываем [`fvm_movie_raster_capture`](../../../include/flashvm/movie_raster.h#L19) для растра шесть на три пикселя с
   прозрачным фоном. Уничтожаем контекст и runtime до воспроизведения.
4. Заполняем все байты назначения числом 77, включая четыре лишних байта
   каждой строки. Callback отклоняет отсчёт 2 (третий, последний); API
   возвращает [FVM_ERROR](../../../include/flashvm/flashvm.h#L45), все байты по-прежнему равны 77.
5. Повторяем вывод с индексом отказа за сеткой. Происходят три вызова
   callback, выводятся два красных пикселя и прозрачное расширение,
   заполнение строк остаётся 77. Освобождаем через [`fvm_movie_raster_destroy`](../../../include/flashvm/movie_raster.h#L43).

Ожидаемый вывод на режим:

```text
capture mode 1 native 0
refused sample 2: frame unchanged
completed: two red pixels; transparent extension and padding
```

В поддерживаемых JIT-сборках второй прогон указывает режим 2 и ненулевое
число машинных входов. Нативная регрессия дополнительно проверяет ноль
вызовов при попадании в кэш и общий предел работы владельца, блокирующий
публикацию отказавшего отдельного слоя. Опрос охватывает только реальные
CPU-отсчёты PBJ; см. [контракт API](../../../doc/FVM_MOVIE_RASTER_DRAW_SHADER_POLL.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../../../include/flashvm/flashvm.h#L45) |
| `fvm_movie_raster_capture` | function | [include/flashvm/movie_raster.h:19](../../../include/flashvm/movie_raster.h#L19) |
| `fvm_movie_raster_destroy` | function | [include/flashvm/movie_raster.h:43](../../../include/flashvm/movie_raster.h#L43) |
<!-- source-links:end -->
