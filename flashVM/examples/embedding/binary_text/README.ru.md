# Обратимое преобразование бинарных данных в C90

[English](README.md) · [Описание](../../../doc/BINARY_TEXT.ru.md) · [Все примеры](../../README.md)

Туториал передаёт исходные три байта через текстовое поле без контекста VM,
динамических выделений, файловой системы и сети.

## Сборка и запуск

Из корня репозитория любым компилятором C90:

```sh
cc -std=c90 -pedantic-errors -IflashVM/include \
  flashVM/src/capi/binary_text.c flashVM/examples/embedding/binary_text/main.c \
  -o /tmp/fvm-binary-text
/tmp/fvm-binary-text
```

Или включите FVM_BUILD_EXAMPLES в обычной сборке CMake FlashVM и соберите
`flashvm_examples_embedding_binary_text_main`. Новых зависимостей нет.

Ожидаемый вывод:

```text
Base64: AEH/
Hex: 0041FF
Restored: 3 bytes
```

## Шаги

1. Запросить точный размер кодирования с NULL и нулевой ёмкостью выхода.
2. Записать в отдельный достаточный буфер и вывести с ограничением длины,
   не полагаясь на NUL.
3. Декодировать в отдельный бинарный буфер, проверить длину и сравнить
   все байты, включая 0 и 255.
4. Переключиться на hex через тот же API.

В [main.c](main.c) пояснения к операциям и времени жизни. Параметры,
ошибки и владение: [fvm_binary_text_encode](../../../doc/FVM_BINARY_TEXT_ENCODE.ru.md)
и [fvm_binary_text_decode](../../../doc/FVM_BINARY_TEXT_DECODE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_binary_text_decode` | function | [include/flashvm/binary_text.h:56](../../../include/flashvm/binary_text.h#L56) |
| `fvm_binary_text_encode` | function | [include/flashvm/binary_text.h:37](../../../include/flashvm/binary_text.h#L37) |
<!-- source-links:end -->
