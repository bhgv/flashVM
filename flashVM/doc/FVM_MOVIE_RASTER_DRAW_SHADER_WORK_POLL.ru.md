# fvm_movie_raster_draw_shader_work_poll

[English](FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.md) · [Подготовка PBJ](PBJ_PREPARE_POLL.ru.md) · [ABI опроса отсчётов](FVM_MOVIE_RASTER_DRAW_SHADER_POLL.ru.md) · [Пример C90](../examples/embedding/movie_raster_poll/README.ru.md)

## C ABI

Публичный заголовок: [flashvm/movie_raster.h](../include/flashvm/movie_raster.h).

```c
FVM_Result fvm_movie_raster_draw_shader_work_poll(const FVM_MovieRaster *job,
    FVM_RasterSurface *surface, size_t scratch_limit, FVM_PbjPreparePoll prepare,
    FVM_MovieRasterShaderSamplePoll sample, void *opaque);
```

| Аргумент | Контракт |
| --- | --- |
| job | Заимствованная независимая запись растра, не исходная VM. Жива и неизменна на время вывода. |
| surface | Строки RGBA8 вызывающего, совпадающие положительные размеры, действительная память, шаг не меньше width × 4. |
| scratch_limit | Лимит частного растра кадра и вложенных слоёв в байтах, ограниченный существующими 96 МиБ. Декодер, план и кэш имеют отдельные пределы. |
| prepare | Необязательный [FVM_PbjPreparePoll](PBJ_PREPARE_POLL.ru.md) перед каждой посещённой записью/командой подготовки декодера и плана. |
| sample | Необязательный [FVM_MovieRasterShaderSamplePoll](../include/flashvm/movie_raster.h#L49) перед фактическим выходным отсчётом. |
| opaque | Общее заимствованное состояние хоста; не хранится после возврата. Любой callback независимо может быть NULL. |

Оба callback возвращают [`FVM_OK`](../include/flashvm/flashvm.h#L44) либо точный отказ. Контракт поверхности
тот же, что у функции только для отсчётов: готовить полный частный кадр,
копировать видимые байты строк только при успехе, не менять заполнение
строк. Ошибка любого прохода сохраняет все байты вызывающего, включая
области прежних команд текущей попытки. Завершённый независимый кэш
может использоваться снова. Даже два NULL не отменяют атомарность.
Запись не содержит указателей VM, управляемых объектов подготовки или
владения callback хоста.

## Callback с учётом работы

```c
typedef FVM_Result (*FVM_MovieRasterShaderSamplePoll)(void *opaque,
    size_t completed, size_t total, size_t operations);
```

Область отсчётов начинается с нуля у каждого исполненного шейдера.
Аргумент `operations` — статическое число декодированных команд плана,
включая команды управления и пропущенных ветвей. Хост может списывать
`1 + operations` единиц перед исполнением, как консервативный бюджет
ShaderGrid владельца. Отказ до вычисления сохраняет полный кадр. Не
менять и не вызывать запись повторно из callback, не передавать исключения
через C ABI.

При подготовке области прогресса начинаются заново в каждом проходе
каждой программы. Например, шейдер ближайшей выборки с пятью записями
посещает пять записей COUNT, пять FILL, пять COMPILE и одну команду CHECK
анализа дополнения. Без синтетических каналов два дополнительных прохода
не выполняются. Хост может списывать одну единицу за посещение при
подготовке. Конечный callback не гарантирован.

Готовый кэш не вызывает подготовки и отсчётов. Реально исполненные
отсчёты за пределами кадра также учитываются, отказ callback не скрывается
повтором необязательного кэша/плитки. Прочее рисование, операции внутри
одной записи, выделения и копирование, GPU не покрыты этим опросом.

## Проверка

[Нативная регрессия](../tests/display_shader_work_poll.cpp) строит две
исходные программы слоёв с разным числом команд, отказывает при
компиляции второй, проверяет готовый кэш первой и сохранность кадра.
Повтор отказывает на последнем отсчёте, затем проверяет успешный вывод,
пиксели, точный учёт и заполнение строк. Проверены готовый кэш и каждый
необязательный callback отдельно.

[Пример C90 с исходным фильмом](../examples/embedding/movie_raster_poll/main.c)
записывает настоящую сцену с шейдером из интерпретатора и нативного JIT,
уничтожает VM до воспроизведения, отказывает через старый опрос
отсчёта, затем через новую подготовку и повторяет вывод с точными
счётчиками.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movie_raster_draw_shader_work_poll` | function | [include/flashvm/movie_raster.h:63](../include/flashvm/movie_raster.h#L63) |
| `FVM_MovieRaster` | struct | [src/render/movie_raster.cpp:123](../src/render/movie_raster.cpp#L123) |
| `FVM_MovieRasterShaderSamplePoll` | callback typedef | [include/flashvm/movie_raster.h:49](../include/flashvm/movie_raster.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PbjPreparePoll` | callback typedef | [include/flashvm/pbj.h:114](../include/flashvm/pbj.h#L114) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
