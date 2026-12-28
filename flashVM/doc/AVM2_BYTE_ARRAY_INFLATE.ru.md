# ByteArray.inflate

[English](AVM2_BYTE_ARRAY_INFLATE.md) · [Обзор сжатия](AVM2_BYTE_ARRAY_COMPRESSION.ru.md)

`flash.utils.ByteArray.inflate():void`

Распаковывает весь локальный ByteArray в формате raw DEFLATE (RFC 1951).
Доступность: FP10.0. Без параметров.

Возвращает void. При успехе с непустым входом `position` равна 0;
`endian` и `objectEncoding` сохраняются. Пустой вход не меняется.
Буфер принадлежит получателю. Синхронно, только в потоке владельца,
с заданными лимитами памяти и работы. Неверный поток вызывает IOError 2058. Неверная арность:
ArgumentError 1063. Недоступный версионный метод: ReferenceError 1069.
Уменьшение domainMemory с подпиской ниже 1024 байтов: RangeError 1506.
При ошибке байты и курсор сохраняются. При исчерпании бюджета возвращается
статус VM, частичный результат не публикуется.

См. [пример и ограничения](AVM2_BYTE_ARRAY_COMPRESSION.ru.md),
[вызов](../src/avm2/byte_array_compression.cpp) и
[регрессию ABC](../tests/avm2_byte_array_compression.cpp).
