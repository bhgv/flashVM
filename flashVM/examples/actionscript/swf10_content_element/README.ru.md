# Текст и графика как элементы FTE

[English](README.md) · [Исходник](ContentElementMovie.as) · [Ожидаемая трасса](ContentElementMovie.trace.txt) · [Контракт ContentElement и TextElement](../../../doc/AVM2_SWF10_CONTENT_ELEMENT.ru.md)

## 1. Запуск

Выполните из корня репозитория в Linux с компиляторами C/C++, CMake, Ninja, Git, Java и Python 3. Если закреплённый ASC уже установлен, пропустите первые три команды. Пример работает без окна и системных шрифтов; он проверяет модель содержимого, а не вёрстку.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_graphics_options_admission flashvm_tests_avm2_content_text
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-text/flashvm_tests_avm2_timeline \
  --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_content_element/ContentElementMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-text/flashvm_tests_avm2_graphics_options_admission --ruffle ruffle-asc \
  --swf-version 9 --expect-unsupported flashVM/examples/actionscript/swf10_content_element/ContentElementMovie.as
ctest --test-dir build-text -R '^flashvm_tests_avm2_content_text$' --output-on-failure
```


## 2. Разбор исходника и результата

- Импорты выбирают нативные классы; MovieClip запускает AS3-конструктор на первом кадре. TextElement без аргументов возвращает null для text и rawText, -1 для индекса отсутствующего блока. Отдельная переменная базового типа проверяет наследование, имя класса и абстрактный конструктор.
- ElementFormat и EventDispatcher сохраняются как управляемые ссылки. После присоединения стиль блокируется. Вывод adopted подтверждает ссылочную идентичность, поворот, длину UTF-16 и NUL. При замене пары суррогатов на кириллический символ длина меняется с 6 до 5. Null удаляет символ, а одинаковые индексы в конце вставляют восклицательный знак.
- Три неверных диапазона ловят RangeError 2006. Сравнение со старой строкой показывает отсутствие изменений. Отдельно удаляется только младший суррогат, а charCodeAt показывает сохранённый старший. Проба emptyInsert вставляет строку в null. Marker создаётся настоящим GraphicElement и исчезает из видимого текста, но не rawText.
- Новый формат не блокируется при ошибке конструктора. При успешной замене блокируется; прежний остаётся заблокирован. userData хранит объект, hasOwnProperty проверяет фиксированные свойства, propertyIsEnumerable возвращает false. Запись rawText и несовместимого диспетчера отклоняется; явный null снимает удерживаемые ссылки.
- Shape используется как обычный объект сцены. Задайте его имя и масштаб, затем создайте GraphicElement с независимыми размерами. Изменение резервируемого места не трогает масштаб и родителя Shape. Переданный null снимает ссылку на графику, сохраняя логический маркер.
- Vector.<ContentElement> имеет null в начальной ячейке, принимает TextElement и GraphicElement, отклоняет обычный Shape с TypeError. Этот же вектор служит входом GroupElement. В конце ссылки на диспетчер и формат очищены; остальное освободит GC.

## 3. API и время жизни

| API | Для чего применяется |
| --- | --- |
| ContentElement | Базовый тип, свойства и маркер GRAPHIC_ELEMENT; напрямую не создаётся. |
| TextElement, replaceText | Текст и замена в UTF-16, включая NUL и суррогаты; операция не блокирует поток. |
| GraphicElement | Удержание объекта сцены и резерв места без изменения сцены. |
| ElementFormat.locked | Проверка блокировки взятого в use формата. |
| Vector.<ContentElement> | Типизированное удержание обоих видов листьев. |
| [fvm_fte_replace_text](../../../src/avm2/content_text.cpp#L59) / [fvm_fte_visible_text](../../../src/avm2/content_text.cpp#L136) | Внутренние C90 функции в [заголовке](../../../src/avm2/content_text.h); вызов потоком-владельцем, аргументы удерживаются, результат публикуется при успехе. |

Сверьте обе трассы ASC и оба режима FlashVM с [ожидаемым результатом](ContentElementMovie.trace.txt). CTest отдельно проверяет [нативные функции](../../../tests/avm2_content_text.c); [GC-фикстура](../../../tests/fixtures/avm2/swf10_content_element_gc/ContentElementGCMovie.as) освобождает локальные корни и проверяет управляемые ссылки на втором такте:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-text/flashvm_tests_avm2_timeline \
  --ruffle ruffle-asc --swf-version 10 --ticks 2 flashVM/tests/fixtures/avm2/swf10_content_element_gc/ContentElementGCMovie.as
```

При выполнении в SWF 9 статическая зависимость от новых классов должна отклоняться. [Группы](../swf10_group_element/README.ru.md) и [метрики](../swf10_font_metrics/README.ru.md) реализованы в отдельных уроках. [Владение TextBlock и настройки](../swf10_text_block/README.ru.md) доступны; визуальная раскладка и события строк впереди.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fte_replace_text` | function | [src/avm2/content_text.cpp:59](../../../src/avm2/content_text.cpp#L59) |
| `fvm_fte_visible_text` | function | [src/avm2/content_text.cpp:136](../../../src/avm2/content_text.cpp#L136) |
<!-- source-links:end -->
