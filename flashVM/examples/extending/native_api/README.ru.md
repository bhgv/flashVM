# Локальный callback через согласованную таблицу C-функций

[English](README.md) · [Описание](../../../doc/NATIVE_API.ru.md) · [Все примеры](../../README.md)

Этот пример C89 демонстрирует доверенную нативную часть, использующую
адреса, выданные хостом FlashVM. Он не загружает динамический модуль
и не имитирует удалённый контекст.

## Сборка и запуск

Включите FVM_BUILD_EXAMPLES в обычной сборке FlashVM с CMake (совместим с 3.10).
Из каталога сконфигурированной сборки:

```sh
cmake --build . --target flashvm_examples_extending_native_api_main
./flashvm_examples_extending_native_api_main
```

Ожидаемый вывод:

```text
Native ABI v1: twice(21) = 42
```

## Шаги

1. Инициализировать размер таблицы, запросить v1 для ABI ядра сборки.
2. Создать runtime и контекст их прежним API хоста.
3. Зарегистрировать callback через таблицу и передать один Number.
4. Проверить тип и результат, уничтожить контекст до runtime.
   У простого callback нет userdata; настоящий rooted callback должен
   удерживать захват до исчезновения всех вызываемых ссылок.

В [main.c](main.c) пояснения к операциям, включая освобождение. См.
[fvm_native_api_query](../../../doc/FVM_NATIVE_API_QUERY.ru.md),
[договоры callback](../../../doc/EXTENDING_API.ru.md) и
[договор Lua-подобного стека](../../../doc/LUA_STYLE_API.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_native_api_query` | function | [include/flashvm/native_api.h:86](../../../include/flashvm/native_api.h#L86) |
<!-- source-links:end -->
