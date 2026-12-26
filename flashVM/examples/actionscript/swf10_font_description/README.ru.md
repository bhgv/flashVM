# Две надписи с общим шаблоном шрифта

[English](README.md) · [Исходник](FontRequestMovie.as) · [Ожидаемая трасса](FontRequestMovie.trace.txt) · [Справка FontDescription](../../../doc/AVM2_SWF10_FONT_DESCRIPTION.ru.md)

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
  --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_font_description/FontRequestMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-text/flashvm_tests_avm2_graphics_options_admission --ruffle ruffle-asc \
  --swf-version 9 --expect-unsupported flashVM/examples/actionscript/swf10_font_description/FontRequestMovie.as
```

## 2. Прочитайте трассу

1. Сравните `defaults` и `explicit`. Обе записи созданы без блокировки. Во второй все шесть аргументов указаны явно.
2. Заблокируйте исходную запись и попробуйте изменить жирность. Строки `locked normal` и `still true` показывают, что запись и попытка снять блокировку отклонены.
3. Измените копию. В строке `copy` сохранено имя семейства на кириллице, в `source` видно прежнее начертание. В конце трассы посмотрите результат передачи неверных параметров. После каждой ошибки сохранено прежнее значение.
4. В примере нет шрифта, поэтому ожидается `absent false`. Запустите [пример со встроенным шрифтом](../swf10_font4/README.ru.md), чтобы проверить успешный поиск после сборки мусора. Оба примера используют одну реализацию.

Оба варианта ASC должны совпасть с трассой SWF 10. Для SWF 9 ожидается отказ до запуска конструктора из-за статической зависимости. Поиск только во время исполнения показан в [TextOptionsGateMovie](../../../tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as).
