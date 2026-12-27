# Синхронный ShaderJob: сырой выход

[English](README.md) · [API](../../../doc/AVM2_SWF10_SHADER_JOB.ru.md)
· [Исходник фильма](ShaderJobMovie.as)

Пример формирует в памяти PBJ версии 1: out = _OutCoord + gain.
Присваивает gain.value = [2, 4], запускает сетку 2 × 2 через
start(true) и читает упакованные float2-значения из ByteArray.
Переключает задание на Vector.<Number>, проверяет отказ без частичной
публикации, дополняет короткий float2 нулём и восстанавливает исходное
значение метаданных (через null и замену дескриптора).
Собранных SWF или PBJ в репозитории нет.

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_tests_avm2_timeline --ruffle /path/to/ruffle \
    --swf-version 10 flashVM/examples/actionscript/swf10_shader_job/ShaderJobMovie.as
```

[Ожидаемая трасса](ShaderJobMovie.trace.txt). Проверяются оба режима
исполнения. Последнее отложенное задание отменяется до первого отсчёта. Прогресс между тиками проверяется в [туториале очереди](../swf10_shader_async/README.ru.md).
