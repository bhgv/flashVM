# Проверка многоязычной надписи со встроенным шрифтом

[English](README.md) · [Исходник AS3](Font4Movie.as) · [API](../../../doc/AVM2_SWF10_FONT4.ru.md) · [C API хоста](../../../doc/FVM_SWF_FONT4_OPEN.ru.md)

## Сборка из корня репозитория

Нужны компиляторы C/C++, CMake, Ninja, Python 3, Git и Java. Если указанная ревизия Ruffle уже есть, пропустите первые три команды. [Упаковщик](../../../tests/fixtures/avm2/font4/run.py) использует компилятор ASC и объявления из неё. Установите Python-пакет fontTools: [рецепт CFF](../../../tests/fixtures/avm2/font4/build_face.py) строит собственные контуры при упаковке AS3 и сборке тестов C. Готовых шрифтов и заголовков в Git нет. Заголовок C находится в build-text/generated-fonts/fixtures/avm2/font4/face.inc.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_timeline flashvm_tests_swf_font4
ctest --test-dir build-text --output-on-failure --no-tests=error -R '^flashvm_tests_swf_font4$'
python3 flashVM/tests/fixtures/avm2/font4/run.py --ruffle ruffle-asc \
  --runner build-text/flashvm_tests_avm2_timeline --output build-text/Font4Movie.swf
```

## Как прочитать результат

1. Упаковщик вставляет DefineFont4 до класса документа и связывает ID 42 с `ShapesFont`. При компиляции одного AS3 шрифт в фильм не попадёт. В файл сохраняется FWS без оптимизации. Результат выводится в трассу, видимого текстового поля в этом примере нет.
2. До регистрации вызовите [FontDescription.isFontCompatible](../../../doc/AVM2_SWF10_FONT_DESCRIPTION.ru.md). В строке `local` должно быть `true`. Создайте экземпляр класса и дважды вызовите `Font.registerFont`. Метод `Font.enumerateFonts(false)` вернёт один шрифт. Прочитайте константу через класс и проверьте, кому она принадлежит и участвует ли в перечислении.
3. В строке `styles` из четырёх вариантов подходит только жирный курсив `fvm shapes`. Сохраните шрифт в поле класса. При втором EXIT_FRAME после сборки мусора проверьте **AБ**, **Z**, U+1F7E5 и пустую строку. В учебном шрифте буква Б и символ вне BMP отображаются одним квадратом. Буква Z специально отсутствует.
4. Сравните с [ожидаемой трассой](Font4Movie.trace.txt). Проверяются оба режима ASC, форматы FWS и CWS, интерпретатор и нативный JIT. Отдельный [фильм SWF 9](../../../tests/fixtures/avm2/font4/Font4GateMovie.as) проверяет ошибку 1069.

```text
linked FVM Shapes true
faces 1 embeddedCFF
constant true true false
FVM Shapes boldItalic embeddedCFF
coverage true false true true
```

Попробуйте заменить Б на Z. Первый результат coverage станет false, и проверка эталона должна сообщить о несовпадении. Перед общим прогоном восстановите строку. При [`FVM_UNSUPPORTED`](../../../include/flashvm/flashvm.h#L48) во время открытия проверьте профиль шрифтов. Чтобы нарисовать текст, проследите в [тесте C](../../../tests/swf_font4.c) путь от шрифта до [раскладки и контуров](../../../doc/TEXT_LAYOUT.ru.md).

Снимок метрик, размер и независимый Rectangle также проверяются; см. [урок FontMetrics](../swf10_font_metrics/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../../../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
