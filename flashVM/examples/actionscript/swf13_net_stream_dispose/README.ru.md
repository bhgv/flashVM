# Освободить и повторно использовать NetStream (SWF13)

[English](README.md) · [API](../../../doc/AVM2_NET_STREAM_DISPOSE.ru.md)

[Документ](NetStreamDisposeMovie.as) связывает две поверхности Video с
одним NetStream и локальным соединением. Тестовый хост публикует
синтетический пиксель при каждой метке `paint`, без загрузки медиа.

1. Открыть локальное NetConnection и привязать оба Video.
2. Запустить прогрессивный запрос; хост принимает его и показывает пиксель.
3. Вызвать close и убедиться, что обычные поверхности ещё хранят кадр.
4. Вызвать dispose через связанный Function. Лишний аргумент должен дать
   ошибку; корректный вызов очищает оба кадра, сохраняя связи.
5. Повторить play, дважды dispose и снова play. Вне документа тест проверяет
   открытый C ABI и StageVideo, в том числе после цикла GC.

[Ожидаемый trace](NetStreamDisposeMovie.trace.txt) описывает FP11.0.
Старые профили выводят только `hidden`. Компиляция документа — независимым
раннером ASC; сгенерированные SWF и ABC не добавляются в Git.

Из корня репозитория (совместимо с CMake 3.10):

```sh
mkdir -p build-net-dispose
cd build-net-dispose
cmake ../flashVM -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_TESTS=ON \
  -DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle
cmake --build . --target flashvm_tests_avm2_net_stream_dispose
ctest -V -R '^flashvm_tests_avm2_net_stream_dispose$'
```

Тест запускает интерпретатор и реальный нативный JIT в SWF12/13 при семи
профилях. Нужен ASC; пропуск теста не считается успехом. Графический
дисплей и декодер не требуются.
