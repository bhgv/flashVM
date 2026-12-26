# Урок AS3: SampleDataEvent и общий ByteArray

[English](README.md) · [Исходник](SampleDataEventTutorial.as) · [API SampleDataEvent](../../../doc/AVM2_SWF10_SAMPLE_DATA_EVENT.ru.md)

## Сборка и запуск

Используйте профиль player-images и закреплённые объявления ASC, описанные в [скрипте тестов](../../../tests/fixtures/avm2/swf10/run_asc_trace.py). Из корня репозитория:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline \
  flashVM/examples/actionscript/swf10_sample_data_event/SampleDataEventTutorial.as
```

## Пошаговый разбор

1. Документ наследуется от MovieClip. Вызов super инициализирует объект отображения; stop исключает повтор шкалы.
2. Выделите ByteArray, запишите точно представимый float 0.25 и верните байтовую позицию в ноль. Это синтетическое значение, а не записанный или проигрываемый звук.
3. Создайте SampleDataEvent с position 128 (позицией аудиоотсчёта), без всплытия, без отмены и с буфером. clone создаёт другое событие, но удерживает тот же ByteArray.
4. Зарегистрируйте типизированный обработчик receive у независимого EventDispatcher. dispatchEvent синхронно вызывает его. Обработчик читает один float, передвигая общий курсор буфера на четыре байта. Затем снимите подписку, чтобы освободить её.
5. Позиция аудиоотсчёта клона остаётся 128; курсор его ByteArray теперь равен четырём. Сравните результат с [трассой](SampleDataEventTutorial.trace.txt):

```text
alias true true
sample 128 0.25
cursor 128 4
```

Интерпретатор и JIT должны выдать одинаковые строки; расхождение означает ошибку объекта события, общей ссылки или диспетчеризации. ByteArray управляемый и не требует ручного освобождения. Нельзя читать null или усечённый буфер; в рабочем коде до чтения float проверяйте null и доступное число байтов.

## Справочник API

- [SampleDataEvent](../../../doc/AVM2_SWF10_SAMPLE_DATA_EVENT.ru.md) — типизированные данные и клонирование.
- [EventDispatcher и Event](../../../doc/AVM2_SCENES_EVENTS.ru.md) — жизненный цикл подписки.
- [Реализация ByteArray](../../../src/avm2/byte_array.cpp) — writeFloat, readFloat и position.

Пример не производит звук. Реальный callback Sound и аудиоустройство ещё требуют отдельной реализации.
