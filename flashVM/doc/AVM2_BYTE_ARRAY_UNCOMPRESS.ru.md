# ByteArray.uncompress

[English](AVM2_BYTE_ARRAY_UNCOMPRESS.md) · [Обзор сжатия](AVM2_BYTE_ARRAY_COMPRESSION.ru.md)

`flash.utils.ByteArray.uncompress(algorithm:String = "zlib"):void`

Распаковывает весь локальный ByteArray в формате zlib (RFC 1950), raw DEFLATE or LZMA-alone.
Доступность: FP9 без аргумента; FP11.4 разрешает один селектор. Необязательный algorithm: точная строка с учётом регистра `zlib`, `deflate` или `lzma` (FP11.4).

Возвращает void. При успехе с непустым входом `position` равна 0;
`endian` и `objectEncoding` сохраняются. Пустой вход не меняется.
Буфер принадлежит получателю. Синхронно, только в потоке владельца,
с заданными лимитами памяти и работы. Неверный поток вызывает IOError 2058. Неизвестный селектор: ArgumentError 2008; null/undefined: TypeError 1507. Неверная арность:
ArgumentError 1063. Недоступный версионный метод: ReferenceError 1069.
Уменьшение domainMemory с подпиской ниже 1024 байтов: RangeError 1506.
При ошибке байты и курсор сохраняются. При исчерпании бюджета возвращается
статус VM, частичный результат не публикуется.

См. [пример и ограничения](AVM2_BYTE_ARRAY_COMPRESSION.ru.md),
[вызов](../src/avm2/byte_array_compression.cpp) и
[регрессию ABC](../tests/avm2_byte_array_compression.cpp).
