# dvm_evdev_config_valid

[English](dvm_evdev_config_valid.md) · [Урок ввода Linux](../EVDEV.ru.md)

## Синтаксис

```c
#include "input_evdev.h"
int dvm_evdev_config_valid(const DvmEvdevConfig *config);
```

CMake: `disvm_input_evdev`, Linux, C99, включены DVM_MEDIA_HOSTED и DVM_MEDIA_EVDEV.

## Параметры и результат

| Поле | Контракт |
|---|---|
| config | Структура заимствована только для чтения; NULL недопустим |
| paths | Заимствованные различные NUL-строки `/dev/input/event` с 1–10 десятичными цифрами; пустые свободные слоты не проверяются |
| count | 1–4 занятых пути |
| width, height | Фиксированные размеры сцены в пикселях, каждый 1–8388608 включительно |

Ненулевой результат означает правильную форму, ноль — отказ. Нет
выделения памяти, I/O, перечисления устройств, проверки прав и изменения
структуры. Независимые вызовы с неизменными аргументами безопасны.
Проверяется синтаксис, не доступность устройств.

## Пример

```c
DvmEvdevConfig cfg = {{"/dev/input/event4", "/dev/input/event5"}, 2, 800, 600};
if (!dvm_evdev_config_valid(&cfg)) return 1;
DvmInputTree *tree = dvm_input_tree_create(&dvm_input_evdev, &cfg, 0);
if (!tree) return 1;
/* Обслужить соединённый транспорт; уничтожить сервер до дерева. */
dvm_input_tree_destroy(tree);
```

`dvm_input_evdev` — заимствованная таблица драйвера. Структура и её строки
должны быть действительны и неизменны до уничтожения дерева. Callback open
проверяет устройства при допуске data-fid; receive может ждать их с учётом
отмены, close потребляет собственный захват. Используйте существующее
дерево, не вызывайте одновременно receive/close на этом захвате.

[Создание дерева](dvm_input_tree_create.ru.md) · [Команда](disvm-input-device.ru.md) ·
[Заголовок](../input_evdev.h) · [Реализация](../input_evdev.c) ·
[Исполняемый тест](../tests/input_evdev.c)
