# SWF 10 · Возможности и режим Multitouch от хоста

[English](README.md) · [API](../../../doc/AVM2_MULTITOUCH.ru.md) ·
[Исходник](MultitouchMovie.as) · [Эталонная трасса](MultitouchMovie.trace.txt)

Фильм читает начальный режим и возможности хоста, записывает режим
статически и через рефлексию, проверяет ошибочный режим и свойство только
для чтения. Закреплённая декларация ASC содержит inputMode и константы,
но не getters возможностей: они проверяются через отражённый класс,
а не подменяются свойствами AS3.

Настройте сборку с тестами и закреплёнными исходниками ASC через
`-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`. В каталоге сборки:

```sh
cmake --build . --target flashvm_tests_avm2_multitouch
ctest -R '^flashvm_tests_avm2_multitouch(_swf9)?$' -V
```

Тест собирает исходник с оптимизацией и без, упаковывая его в SWF 10
либо SWF 9. Два независимых контекста начинают с 0/gesture и
5/touchPoint; трассы должны отражать их независимые состояния.
При наличии JIT требуются настоящие нативные входы без fallback.
Без ASC тест явно пропускается (77). Сгенерированные SWF и ABC остаются
только в каталоге сборки. Физический датчик не требуется.

API: Multitouch, MultitouchInputMode, getDefinitionByName,
fvm_input_set/get_max_touch_points, fvm_input_set/get_multitouch_mode.
См. [хост C90](../../embedding/touch_input/README.ru.md).
