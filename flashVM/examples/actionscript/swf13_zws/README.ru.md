# Один документ SWF 13 в трёх контейнерах

[English](README.md) · [Контейнер и C API](../../../doc/SWF13_ZWS.ru.md)

`ZwsMovie.as` суммирует значения типизированного Vector и выводит сумму; хост C проверяет размеры
Stage. Локальный CMake-тест (с настроенным существующим ASC SDK) собирает
оптимизированный и неоптимизированный ABC, независимо упаковывает каждый
в FWS, CWS и ZWS средствами Python zlib/lzma и загружает в обоих режимах.
Сверяются метаданные, trace, границы сцены и нативные входы без fallback на
платформах с доступным JIT.

Из настроенного каталога сборки VM:
```sh
cmake --build . --target flashvm_tests_avm2_zws
ctest -V -R '^flashvm_tests_avm2_zws$'
```

SWF и ABC существуют только во временных тестовых каталогах. Ожидается
`zws 22`. Тест проверяет ошибки размеров, свойств, обрезанного и
лишнего потока, тегов, бюджета памяти, а также сохранение старого фильма.

AS3 API: Vector, Sprite и trace. C API:
[`fvm_swf_inspect`](../../../include/flashvm/swf.h#L49), [`fvm_load_memory`](../../../include/flashvm/flashvm.h#L90), [`fvm_swf_info`](../../../include/flashvm/swf.h#L53), [`fvm_swf_stage_bounds`](../../../include/flashvm/swf.h#L45),
[`fvm_swf_root`](../../../include/flashvm/swf.h#L146), [`fvm_execution_set_mode`](../../../include/flashvm/execution_mode.h#L79), [`fvm_execution_get_stats`](../../../include/flashvm/execution_mode.h#L92).
См. [загрузку](../../../doc/SWF_LOADING.ru.md) и [каталог API](../../../doc/API_INDEX.ru.md).

Для дополнительной проверки [кодировщика SWL](../../../../linker/swl_encode_zws.ru.md) соберите линкер и передайте `--encoder /путь/к/swl` скрипту `tests/fixtures/avm2/swf13/run_zws.py` вместе с теми же runner, ASC SDK и исходником. Его ZWS проверяется вместе с остальными корректными упаковками.

## Необязательная строгая проверка потока без маркера

Установите библиотеку и заголовки разработчика liblzma 5.4 или новее только
на тестовом хосте. С настроенным ASC SDK включите независимую проверку из
того же каталога сборки (синтаксис CMake 3.10):

```sh
cmake -DFVM_TEST_ZWS_MARKERLESS=ON .
cmake --build . --target flashvm_tests_avm2_zws
ctest -V -R '^flashvm_tests_avm2_zws
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_execution_get_stats` | function | [include/flashvm/execution_mode.h:92](../../../include/flashvm/execution_mode.h#L92) |
| `fvm_execution_set_mode` | function | [include/flashvm/execution_mode.h:79](../../../include/flashvm/execution_mode.h#L79) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../../../include/flashvm/flashvm.h#L90) |
| `fvm_swf_info` | function | [include/flashvm/swf.h:53](../../../include/flashvm/swf.h#L53) |
| `fvm_swf_inspect` | function | [include/flashvm/swf.h:49](../../../include/flashvm/swf.h#L49) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../../../include/flashvm/swf.h#L146) |
| `fvm_swf_stage_bounds` | function | [include/flashvm/swf.h:45](../../../include/flashvm/swf.h#L45) |
<!-- source-links:end -->

```

[Исходник помощника](../../../tests/fixtures/avm2/swf13/markerless_encoder.c)
собирается как C90 и связывается только с liblzma; библиотеки плеера
не меняются. Он кодирует точное тело свежего фильма с двумя наборами свойств
LZMA, проверяет строгой распаковкой с запретом маркера полный расход потока
и совпадение исходных байтов, передаёт поток существующему тесту VM.
Для каждой настройки оптимизации ASC выполняются два дополнительных
корректных и четыре некорректных случая в обоих движках, в том числе
откат при ошибочном входе. При OFF раннер явно сообщает, что независимые
случаи без маркера не запущены.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_execution_get_stats` | function | [include/flashvm/execution_mode.h:92](../../../include/flashvm/execution_mode.h#L92) |
| `fvm_execution_set_mode` | function | [include/flashvm/execution_mode.h:79](../../../include/flashvm/execution_mode.h#L79) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../../../include/flashvm/flashvm.h#L90) |
| `fvm_swf_info` | function | [include/flashvm/swf.h:53](../../../include/flashvm/swf.h#L53) |
| `fvm_swf_inspect` | function | [include/flashvm/swf.h:49](../../../include/flashvm/swf.h#L49) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../../../include/flashvm/swf.h#L146) |
| `fvm_swf_stage_bounds` | function | [include/flashvm/swf.h:45](../../../include/flashvm/swf.h#L45) |
<!-- source-links:end -->
