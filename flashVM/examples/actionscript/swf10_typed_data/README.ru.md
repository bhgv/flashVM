# Урок: типизированные данные и общий граф AMF3

Урок преобразует целые отсчёты в числовой вектор, помещает две ссылки на него в Dictionary и копирует граф через ByteArray. Восстановленный граф сохраняет внутренние общие ссылки и независим от исходного.

## Шаги

1. Добавить 3, 1, 2 в растущий Vector целых и выполнить числовую сортировку.
2. Преобразовать в Vector чисел Number и записать 1.25 в индекс ноль. Исходные целые сохраняются.
3. Создать сильный Dictionary, записать один числовой вектор под ключами first и alias.
4. Записать граф в новый ByteArray с кодировкой 3 по умолчанию, сбросить position и прочитать. Перед чтением результата проверить тип.
5. Изменить индекс 1 восстановленного вектора. Обе восстановленные ссылки видят 7.5, исходник видит 2.

ByteArray владеет управляемой памятью; ссылки Dictionary и Vector принадлежат контексту VM. Недостижимые объекты освобождает GC. Сериализация синхронна, ограничена бюджетом и может дать исключение на неподдержанных или повреждённых графах. SOL, сеть, межпоточное разделение и произвольные псевдонимы классов не используются.

[English](README.md) · [Исходник](TypedDataTutorial.as) · [Руководство](../../../doc/AVM2_SWF10_CONTAINERS.ru.md)

## Сборка и запуск

Из корня репозитория, нужны CMake, Ninja, компиляторы C/C++, Java, Python 3 и Git. Указанная ревизия предоставляет ASC и декларации для компиляции. Runner оборачивает ABC в SWF 10 и загружает его в FlashVM.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_timeline
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_typed_data/TypedDataTutorial.as
```

Runner сверяет трассы в обоих движках с оптимизацией ASC и без неё. При наличии JIT проверяются нативные входы. Временные файлы компилятора очищаются автоматически.

## Ожидаемый вывод каждого режима

```text
typed 1,2,3 1.25,2,3
graph true true
alias 7.5 2
```

## API и реализация

| API | Роль в программе |
|---|---|
| Конструктор Vector, push | Управляемое хранилище и три элемента, [контракт](../../../doc/AVM2_SWF10_CONTAINERS.ru.md#vector). |
| sort(Array.NUMERIC) | Числовая сортировка на месте, [контракт](../../../doc/AVM2_SWF10_CONTAINERS.ru.md#vector). |
| Приведение Vector, чтение/запись [], join | Копирование и приведение, проверяемый доступ и текст, [контракт](../../../doc/AVM2_SWF10_CONTAINERS.ru.md#vector). |
| Конструктор Dictionary, чтение/запись [] | Общие ссылки под строковыми ключами, [контракт](../../../doc/AVM2_SWF10_CONTAINERS.ru.md#dictionary). |
| Конструктор ByteArray, writeObject | Выделение буфера и сериализация графа с общими ссылками, [контракт](../../../doc/AVM2_SWF10_CONTAINERS.ru.md#amf3). |
| position, readObject | Позиция и чтение нового графа в VM, [контракт](../../../doc/AVM2_SWF10_CONTAINERS.ru.md#amf3). |
| as, ===, !==, trace | Проверка типа, идентичность, трассировка хосту, [типы](../../../src/avm2/types.cpp), [обработчики](../../../src/avm2/handlers.cpp). |
