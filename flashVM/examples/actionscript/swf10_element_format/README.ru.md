# Управляемый формат текста ElementFormat

[English](README.md) · [Исходник](ElementFormatMovie.as) · [Ожидаемая трасса](ElementFormatMovie.trace.txt) · [Справка ElementFormat](../../../doc/AVM2_SWF10_ELEMENT_FORMAT.ru.md)

## 1. Запустите пример

В корне репозитория понадобятся компиляторы C и C++, CMake, Ninja, Git, Java и Python 3. Если указанная версия ASC уже получена, пропустите первые три команды. Результат выводится в трассу без окна.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-text -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-text --parallel 4 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_graphics_options_admission
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-text/flashvm_tests_avm2_timeline \
  --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_element_format/ElementFormatMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-text/flashvm_tests_avm2_graphics_options_admission --ruffle ruffle-asc \
  --swf-version 9 --expect-unsupported flashVM/examples/actionscript/swf10_element_format/ElementFormatMovie.as
```

## 2. Прочитайте трассу

1. Сравните defaults и explicit — полный набор полей конструктора и независимое описание шрифта.
2. Убедитесь, что описание при присоединении блокируется. Ошибочные размеры, параметры и типы оставляют формат неизменным.
3. Проверьте clone — независимый незаблокированный формат и его собственная копия описания. Попытка разблокировать исходный формат не должна пройти.
4. Формат пока не выполняет раскладку текста; для проверки реального удержания объектов после GC используйте [ElementFormatGCMovie](../../../tests/fixtures/avm2/swf10_element_format_gc/ElementFormatGCMovie.as).

Оба варианта ASC и оба режима VM сравнивают трассу. В SWF 9 статическая зависимость от ElementFormat должна отклоняться. Отдельная динамическая проба проверяет отсутствие класса.
