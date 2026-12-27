# Отмена и повтор подготовки PBJ из C90

[English](README.md) · [Контракт C API](../../../doc/PBJ_PREPARE_POLL.ru.md)

## Введение

Хост может прервать продолжительную подготовку шейдера до передачи
неизменяемого скомпилированного плана исполнителю. Частичный декодер
или план не публикуется. Пример использует свою скалярную программу PBJ
в виде исходных записей, без управляемой VM и бинарного файла.

## Сборка и запуск

Из корня репозитория:

```sh
gcc -std=c90 -pedantic-errors -Wall -Wextra -Werror \
    -IflashVM/include flashVM/src/capi/pbj*.c \
    flashVM/examples/embedding/pbj_prepare/main.c \
    -lm -o /tmp/pbj-prepare
/tmp/pbj-prepare
```

В настроенной сборке FlashVM CMake 3.10 также регистрирует цель
`flashvm_examples_embedding_pbj_prepare_main`.

## Разбор примера

1. [main.c](main.c) объявляет версию 1, скаляры x и y, MOV из x в y.
   Открываем через [`fvm_pbj_open_diagnostic_poll`](../../../include/flashvm/pbj.h#L126): два прохода разбора
   печатают байтовые смещения. Лишь при успехе публикуется программа.
   Сразу после открытия проверяем [последний выход](../../../doc/FVM_PBJ_LAST_OUTPUT.ru.md)
   и [банки IF/SELECT](../../../doc/FVM_PBJ_VALIDATE_CONTROL_BANKS.ru.md):
   индекс записи 2, допустимые банки. Оба запроса используют сводку,
   созданную на проходе заполнения, без дополнительного обхода.

2. Храним локальный флаг отмены и передаём его адрес как opaque.
   Callback печатает проход и прогресс, возвращает [`FVM_ERROR`](../../../include/flashvm/flashvm.h#L45) до
   записи 1 компиляции при установленном флаге. План не публикуется.
3. Сбрасываем флаг и снова вызываем
   [`fvm_pbj_number_plan_create_profile_poll`](../../../include/flashvm/pbj_number_plan.h#L155) для того же неизменяемого
   декодера. Компилятор посещает все четыре записи и одну команду в
   проверке применимости анализа дополнения. Дополнительный анализ здесь не нужен.
4. Освобождаем декодер через [`fvm_pbj_close`](../../../include/flashvm/pbj.h#L134), запускаем независимый план
   через [`fvm_pbj_number_plan_run`](../../../include/flashvm/pbj_number_plan.h#L37) со входом 2.5. Проверяем результат,
   освобождаем план через [`fvm_pbj_float_plan_destroy`](../../../include/flashvm/pbj_float.h#L65). Все выходы,
   включая ошибки, освобождают опубликованные выделения.

Ожидаемые основные строки среди сообщений прогресса:

```text
directory: output record 2, valid control banks
cancelled: no plan published
retry: 2.5
```

[Регрессия](../../../tests/pbj_prepare.c) дополнительно проверяет оба
разбора, все проходы дополнения, вложенные ветви, сохранение выходов и
повтор подготовки. Общий адаптер интерпретатора/JIT использует тот же
контракт опроса, учитывая существующий бюджет исполнения владельца.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../../../include/flashvm/flashvm.h#L45) |
| `fvm_pbj_close` | function | [include/flashvm/pbj.h:134](../../../include/flashvm/pbj.h#L134) |
| `fvm_pbj_float_plan_destroy` | function | [include/flashvm/pbj_float.h:65](../../../include/flashvm/pbj_float.h#L65) |
| `fvm_pbj_number_plan_create_profile_poll` | function | [include/flashvm/pbj_number_plan.h:155](../../../include/flashvm/pbj_number_plan.h#L155) |
| `fvm_pbj_number_plan_run` | function | [include/flashvm/pbj_number_plan.h:37](../../../include/flashvm/pbj_number_plan.h#L37) |
| `fvm_pbj_open_diagnostic_poll` | function | [include/flashvm/pbj.h:126](../../../include/flashvm/pbj.h#L126) |
<!-- source-links:end -->
