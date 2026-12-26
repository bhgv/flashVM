# Проверка параметров Flash Text Engine из фильма

[English](README.md) · [Исходник](TextOptionsTutorial.as) · [Все 65 констант](../../../doc/AVM2_SWF10_TEXT_OPTIONS.ru.md)

## Запуск из корня репозитория

Нужны CMake, Ninja, компиляторы C/C++, Python 3 и Java. Подготовьте указанную ревизию Ruffle ASC первыми тремя командами из [урока о встроенном шрифте](../swf10_font4/README.ru.md). Для исполнения примера не нужны системные шрифты, экран и сетевой сервис.

```sh
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_timeline \
  flashvm_tests_avm2_graphics_options_admission
asc=flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py
example=flashVM/examples/actionscript/swf10_text_options/TextOptionsTutorial.as
gate=flashVM/tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as
python3 "$asc" --ruffle ruffle-asc --runner build-text/flashvm_tests_avm2_timeline "$example"
python3 "$asc" --ruffle ruffle-asc --runner build-text/flashvm_tests_avm2_timeline \
  --swf-version 9 "$gate"
python3 "$asc" --ruffle ruffle-asc --runner build-text/flashvm_tests_avm2_graphics_options_admission \
  --swf-version 9 --expect-unsupported "$example"
```

## Разбор проверок

1. Запросите в `ApplicationDomain.currentDomain` наличие `flash.text.engine.FontLookup`. В пакете `flash.text` такого класса нет. Найдите класс через `getDefinitionByName` и сравните с импортированным.
2. Оставьте у получателя тип Object, чтобы VM сама читала константы. `FontLookup.EMBEDDED_CFF` совпадает с `FontType.EMBEDDED_CFF`. Свойство принадлежит классу и не перечисляется. Запись по вычисляемому ключу вызывает 1074. При следующем чтении по-прежнему получается `embeddedCFF`.
3. Сравните с [трассой](TextOptionsTutorial.trace.txt) для всех 18 классов. Для опыта замените последний `option.UPPERCASE` на `option.LOWERCASE`. Изменится только последнее значение, и проверка сообщит о несовпадении. Восстановите исходную строку перед повтором.
4. [Проверка SWF 9](../../../tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as) ожидает `gate false false` и `absent 1065`. Последняя команда помещает исходные статические ссылки в SWF 9. Оба движка отклоняют такой ввод до первого trace. Отклонённый байткод не засчитывается как исполнение в JIT.

Каждый допущенный фильм запускается в интерпретаторе и нативном JIT при обоих режимах ASC. Отдельный путь компиляции и воспроизведения через DisVM описан в [уроке о нативном проекте](../../../doc/DIS_AS3_PLAYBACK.ru.md).
