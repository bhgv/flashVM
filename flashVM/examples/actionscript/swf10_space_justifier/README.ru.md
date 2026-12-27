# Выравнивание межсловных пробелов

[English](README.md) · [Исходник](SpaceJustifierMovie.as) · [Контракт](../../../doc/AVM2_FTE_SPACE_JUSTIFIER.ru.md)

## Сборка и запуск

C-хост регистрирует собственный геометрический TTF проекта как **FVM Justify**;
системный шрифт не нужен. Нужны компиляторы C/C++, CMake, Ninja, Git, Java,
Python 3 и fontTools. Из корня репозитория получить закреплённый независимый
ASC, собрать хост и обычный тест C:

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_fte_justify flashvm_tests_text_layout_justify_all
ctest --test-dir build-text --no-tests=error --output-on-failure -R '^flashvm_tests_(avm2_fte_justify|text_layout_justify_all)$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-text/flashvm_tests_avm2_fte_justify \
  --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_space_justifier/SpaceJustifierMovie.as
```

Имеющуюся закреплённую копию можно использовать без повторного клонирования.
Заголовки шрифтов и фильмы генерируются в каталогах сборки и временных
каталогах, не коммитятся.

## Разбор программы

1. ElementFormat выбирает точный шрифт хоста, 40px; выключенный кернинг даёт
   однозначные буквы по 24px и пробелы по 12px.
2. TextElement задаёт "A V A V"; TextBlock владеет им. Присвойте SpaceJustifier
   с allButLast и false letterSpacing. Его копия независима от переданного объекта.
3. При ширине 90 первая строка потребляет четыре символа, включая концевой
   пробел. Естественная ширина 60, фактическая 90, межсловный пробел имеет
   ширину 42, V находится при x=66. Концевой атом нулевой ширины.
4. Скомпонуйте следующую строку по предыдущей. Её естественная и фактическая
   ширина 60. При allIncludingLast последняя строка тоже растягивается до 90.
5. Обычная строка и строка без промежутка сохраняют естественную ширину.
   Неподдержанные табуляция и межбуквенное растяжение вызывают Error
   без присоединения строки.
6. Добавьте первый нативный TextLine на сцену. [C-хост](../../../tests/avm2_fte_justify.cpp)
   проверяет независимую геометрию и удержанный атом сцены после GC.
   Runner компилирует обе версии ASC, сравнивает всю [трассу](SpaceJustifierMovie.trace.txt)
   в интерпретаторе и нативном JIT, включая счётчики исполнения.

Для эксперимента измените запрошенную ширину, сравните фактическую и естественную;
восстановите исходник перед точным сравнением трассы. Полная типографическая
совместимость Adobe не заявляется. Остальные профили указаны в
[справке](../../../doc/AVM2_FTE_SPACE_JUSTIFIER.ru.md).

### Дополнительные проверки

- CRLF: первая строка A V\r\n занимает 5 единиц UTF-16, ширина 90 до следующей строки шириной 60. Концевой LF при allButLast сохраняет 60; allIncludingLast даёт 90.
- Разные размеры и краски: A и пробел в 40 px, V в 20 px. Естественная ширина 48, итоговая 90, пробел 54, V начинается в 78. Нативный хост проверяет тот же снимок после GC и две краски; обычный C JUSTIFY сохраняет ширину конца каждого абзаца.
