# Перенос и встраивание

Copyright (c) 2026 bhgv

[English](porting.md) · [Руководство](../README.ru.md) · [API](index.ru.md)

| Layer | Requirements | Граница |
| --- | --- | --- |
| Styx::codec | C99, exact uint32/uint64,8-bit bytes, byte/string primitives | Original 9P codec; no allocator/OS/threads |
| Unibus::wire | C89,8-bit bytes, caller buffers, portable32-bit limbs | Existing framing/state machines; no allocator/OS/threads |
| Хостовый Styx | Linux libc/libm/pthread | x86, amd64, ARMv7 hard-float, arm64, RV32 с ABI двойной точности, riscv64 |
| Unibus::queues | C99, malloc/free, pthread | Native waiting/reordering, not an interpreter scheduler |

Для MCU сначала собрать минимальный codec target. Приложение предоставляет физические read/write/wait/poll, память, session/fid ownership и callback policy. Не менять endian/ширину wire-полей под native типы. DMA/ISR callbacks не должны вызывать блокирующие hosted functions; передавать ownership обычному service worker. SPI/I2C/CAN/радио могут требовать отдельного packet/reliability adapter перед ordered-stream протоколом.

Скопированная библиотека собирается самостоятельно. Установленный CMake SDK
содержит собственные цели и заголовки.

## 32-битные порты Linux

Хостовая сборка выбирает исходные неграфические файлы POSIX `lib9` из
`mkfile` Inferno и использует исходный диспетчер Styx. ARMv7 использует
закреплённый ARM-заголовок Inferno и его поля FPSCR. На x86 порт использует
регистры x87 и обновляет MXCSR при включённом SSE. RV32 использует поля
округления и статуса FCSR для ABI двойной точности. Адаптер futex передаёт
ядру тайм-ауты time64 на 32-битной libc и умеет использовать старый syscall
time32 для представимых тайм-аутов на старых ядрах.
[Выбор исходников](../support/sources.py) · [Заголовок ARM](../vendor/inferno/Linux/arm/include/lib9.h) · [Управление FPU](../ports/linux32/fp.c) · [ABI futex](../ports/posix/futex.h)

Настройте библиотеку с `STYX_HOSTED=ON` и укажите соответствующий QEMU
user-mode в `CMAKE_CROSSCOMPILING_EMULATOR`. Запустите CTest для исходных
тестов протокола, округления, 64-битных смещений, размеров кадров и
транспорта без дескрипторов. Исходный `native64` входит в 64-битные прогоны,
поскольку его колбэк выдаёт счётчик больше `ULONG_MAX` на ILP32.
На 32-битных целях большие смещения проверяют оригинальные тесты потоков,
каталогов и отложенного чтения. SDK и потребителей собирают одним целевым
тулчейном.

## Исходники и лицензии

SOURCES.jsonl фиксирует исходный путь и hash подготовленного алгоритма до оформления. Проверка экспорта сравнивает исполнимые токены после раскрытия readable_parts; комментарии/отступы и добавленные braces не считаются изменением алгоритма. Это не заменяет поведенческие проверки. Исходные лицензии Inferno сохранены отдельно от MIT дополнений bhgv.
