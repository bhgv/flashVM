# Подготовка текстового блока и редактирование абзаца

[English](README.md) · [API](../../../doc/AVM2_SWF10_TEXT_BLOCK.ru.md) · [Исходник](TextBlockMovie.as) · [Трасса](TextBlockMovie.trace.txt)

Учебный SWF 10 работает без окон, системного шрифта и FONTS. Он не рисует TextLine: здесь изучаются индексы содержания и независимые настройки компоновки.

## Сборка и запуск

Из корня репозитория, с Git, C/C++, CMake, Ninja, Python 3 и Java. Если ASC уже получен, пропустите первые три команды. Для проверки с FONTS используйте text-jit.defs и другой каталог сборки.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-block -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-block --parallel 4 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_group_tree
ctest --test-dir build-block --output-on-failure --no-tests=error -R '^flashvm_tests_avm2_group_tree$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-block/flashvm_tests_avm2_timeline --ruffle ruffle-asc --swf-version 10 \
  flashVM/examples/actionscript/swf10_text_block/TextBlockMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-block/flashvm_tests_avm2_timeline --ruffle ruffle-asc --swf-version 10 --ticks 2 \
  flashVM/tests/fixtures/avm2/swf10_block_gc/BlockGCMovie.as
```

## По шагам

1. Создаём текстовый лист с суррогатной парой, графический маркер и конечный текст. GroupElement и вложенная группа определяют дерево, не отрисовывая его.
2. Создаём два TabStop, первый с начальным, второй с десятичным выравниванием, и SpaceJustifier. Передаём их с FontDescription в конструктор TextBlock; свойства для будущей компоновки задаются отдельно от листьев.
3. Трассы owner/edit/ungroup проверяют логические индексы UTF-16 и живые ссылки через родителя. Замена трёх единиц на две сдвигает все последующие индексы на одну.
4. Меняем исходный вектор и выравниватель, затем объекты, полученные из блока. Проверяем, что сохранённая конфигурация не изменилась.
5. Клонируем выравниватель и используем фабрику локали; ja-JP даёт EastAsianJustifier, en_US — SpaceJustifier. Меняем стиль исходного японского объекта после присвоения.
6. Пробуем повторное присоединение занятого корня или ребёнка, неупорядоченные и пустые записи табуляции, отрицательные значения и auto-поворот. Ошибки перехватываются, настройки остаются прежними.
7. Проверяем фиксированные члены и пустое состояние линий; переносим корень, сначала отсоединив его. Пользовательские данные старого блока остаются доступны.

Тест [BlockGCMovie](../../../tests/fixtures/avm2/swf10_block_gc/BlockGCMovie.as) оставляет только один лист и проверяет блок после GC на втором такте. Прямой [C-тест](../../../tests/avm2_group_tree.cpp) проверяет общий интерфейс владения и индексов. Сверяйте обе трассы ASC и оба режима FlashVM, включая счётчики фактических нативных входов JIT.

## API

[TextBlock / TabStop / TextJustifier / SpaceJustifier / EastAsianJustifier](../../../doc/AVM2_SWF10_TEXT_BLOCK.ru.md) · [GroupElement](../../../doc/AVM2_SWF10_GROUP_ELEMENT.ru.md) · [ContentElement](../../../doc/AVM2_SWF10_CONTENT_ELEMENT.ru.md). [TextLine](../../../doc/AVM2_SWF10_TEXT_LINE.ru.md) и [пример со шрифтом](../swf10_font_metrics/README.ru.md) демонстрируют первый профиль визуальной компоновки. Этот SWF проверяет также пустой блок и отсутствие шрифта.
