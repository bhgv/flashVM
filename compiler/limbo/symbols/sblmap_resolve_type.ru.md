# sblmap_resolve_type

[English](sblmap_resolve_type.md)

Подключите [`sblmap.h`](include/sblmap.h) и библиотеку `limbo_sblmap`.

```c
const SblType *sblmap_resolve_type(const SblMap *map, const SblType *type);
```

Разрешает заимствованный тип `type` с тегом `@` по таблице его карты `map`.
Тип без ссылки возвращается как есть. При пустом типе или невозможности
разрешить ссылку, в том числе при циклических ссылках, возвращает `NULL`.

Результат заимствуется до уничтожения карты. Запрос выполняется без
ввода-вывода и допускает параллельные чтения. Разрешайте тип каждого поля
в той карте, из которой получено объявление. Для массива `array_type`
вызов `sblmap_resolve_type(map, array_type->element)` возвращает
объявленную раскладку элемента.

[Реализация](src/functions.c) · [Типы полей кадра](sblmap_slot_type.ru.md)
