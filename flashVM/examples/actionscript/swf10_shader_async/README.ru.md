# Кооперативный ShaderJob: порции владельца и завершение

[English](README.md) · [Справка ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.ru.md)
· [Справка ShaderEvent](../../../doc/AVM2_SWF10_SHADER_EVENT.ru.md)
· [Исходник фильма](ShaderAsyncMovie.as)

## Что показывает пример

Константный PBJ float4 формируется из читаемых записей. Фильм создаёт два
длинных задания Vector и по короткому заданию ByteArray и BitmapData.
Он отменяет первый Vector после настоящей порции, меняет цель второго
до завершения, затем перезапускает получателя в обработчике завершения.

1. `start()` или `start(false)` допускает задание и возвращает управление с нулевым прогрессом.
2. На опросе владельца или тике кадра FlashVM исполняет максимум 64 отсчёта
   одного задания, возвращая незавершённое задание в конец очереди.
3. Приложение видит промежуточный прогресс, но не частичную запись цели.
4. При завершении сначала публикуется исходная цель, затем доставляется
   одно типизированное событие `ShaderEvent.COMPLETE`. Получатель и исходная цель переживают GC хоста.
5. Отмена удаляет ожидающее задание без записи и завершения.

## Используемый API

| API | Назначение |
| --- | --- |
| [ShaderJob](../../../doc/AVM2_SWF10_SHADER_JOB.ru.md) | Конструктор, shader, target, width, progress, start, cancel |
| [ShaderEvent](../../../doc/AVM2_SWF10_SHADER_EVENT.ru.md) | COMPLETE, bitmapData, byteArray, vector, цель события |
| [EventDispatcher](../../../doc/AVM2_SCENES_EVENTS.ru.md) | Подписка и отписка |
| [C-исполнитель диапазона](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_RANGE.ru.md) | Общий нативный обход отсчётов |
| [Опрос таймера владельца](../../../doc/TIMERS.ru.md) | Кооперативная очередь без тика сцены |

## Запуск из исходников

Соберите тестовый исполнитель timeline с CMake 3.10 и поддерживаемыми проектом
параметрами. Из корня репозитория, с ASC в каталоге $RUFFLE:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/workspace/vm/flashvm_tests_avm2_timeline \
    --ruffle "$RUFFLE" --swf-version 10 --ticks 10 \
    flashVM/examples/actionscript/swf10_shader_async/ShaderAsyncMovie.as
```

[Ожидаемая трасса](ShaderAsyncMovie.trace.txt). Проверяются оба режима ASC,
интерпретатор и нативный JIT; исполнитель явно собирает мусор между тиками.
Это кооперативное вычисление CPU, а не работа отдельного потока или GPU.
