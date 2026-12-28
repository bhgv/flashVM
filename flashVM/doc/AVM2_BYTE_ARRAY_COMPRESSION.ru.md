# Сжатие ByteArray в AVM2

[English](AVM2_BYTE_ARRAY_COMPRESSION.md) · [Роадмап AVM2](AVM2_ROADMAP.ru.md) · [SWF14–17](SWF17_SUBSET.ru.md) · [SDK](../external/lzma/README.ru.md)

Локальный ByteArray преобразует всё двоичное содержимое независимо от
текущей позиции, порядка байтов и кодировки объектов. Исходный буфер
заменяется только при успешном завершении синхронной операции в потоке владельца VM.

| Операция | Минимальный профиль FlashVM | Формат |
| --- | --- | --- |
| [compress()](AVM2_BYTE_ARRAY_COMPRESS.ru.md), [uncompress()](AVM2_BYTE_ARRAY_UNCOMPRESS.ru.md) | FP9 | RFC 1950 zlib |
| [deflate()](AVM2_BYTE_ARRAY_DEFLATE.ru.md), [inflate()](AVM2_BYTE_ARRAY_INFLATE.ru.md) | FP10.0 | RFC 1951 raw DEFLATE |
| compress(algorithm), uncompress(algorithm) | FP11.4 / SWF17 | zlib, deflate, LZMA-alone |

Класс `flash.utils.CompressionAlgorithm` доступен с FP10.0:
`ZLIB = "zlib"`, `DEFLATE = "deflate"`; `LZMA = "lzma"` — с FP11.4.
Константы только для чтения. Допуск определяется **вызывающим** фильмом,
в том числе при вызове замыкания, захваченного новым фильмом. Порог имени
класса общий с нативным компилятором AS3; это не полная проверка членов.

FlashVM использует существующий zlib и уже закреплённый в репозитории 7-Zip SDK.
LZMA-alone содержит пять байтов свойств, восемь байтов **известного** размера
распакованных данных в little-endian и поток LZMA1. Кодировщик записывает
маркер конца. Декодер принимает полный поток точного размера с маркером
или без него; неизвестный/нулевой размер, усечение и лишние байты отклоняются.
Пустой вход ByteArray для всех кодеков остаётся без изменений. Форматы
gzip, ZIP, xz и произвольные заголовки SWF/ZWS не являются форматами этих методов.

Для LZMA вместимость входного и выходного буферов и суммарные выделения
SDK ограничены лимитом ByteArray (по умолчанию 64 МиБ, если не задан).
Байты входа/выхода и прогресс кодировщика учитываются в текущем бюджете работы.
При кодировании словарь не более 1 МиБ; при декодировании словарём служит
выход, а не отдельный буфер объявленного размера. Совместное/атомарное
хранилище ByteArray это не заменяет: конкурентный доступ не поддерживается.
При подписке ApplicationDomain на память результат не может стать короче
1024 байтов. При ошибке содержимое, курсор и настройки не изменяются.

Допуск необязательного аргумента — явное решение совместимости FlashVM:
FP9–11.3 сохраняют прежние compress/uncompress без аргументов; FP11.4 принимает
все три строки. Исторический допуск селектора AIR, точные ошибки, арность и
обработка пустых потоков в Adobe Player требуют эталонных запусков.
См. [объявление AS Adobe](https://github.com/adobe-flash/avmplus/blob/master/core/ByteArray.as)
и [историю API](SWF_HISTORY.ru.md). Это не реализация среды AIR.

## Пример и проверка

```actionscript
import flash.utils.ByteArray;
import flash.utils.CompressionAlgorithm;
var bytes:ByteArray = new ByteArray();
bytes.writeUTFBytes("FlashVM");
bytes.compress(CompressionAlgorithm.LZMA); // FP11.4
bytes.uncompress(CompressionAlgorithm.LZMA);
trace(bytes.position, bytes.readUTFBytes(bytes.length)); // 0 FlashVM
```

Соберите и запустите `flashvm_tests_avm2_byte_array_compression`.
Тест формирует собственный ABC, не требуя ASC. Проверяются SWF9/10/16/17
в одном контексте владельца, AUTO и ограничение FP11.3, интерпретатор и JIT,
старый zlib, независимые образцы raw/LZMA, ошибочные заголовки и превышение
лимита, рефлексия и захваченные методы, откат domainMemory и GC.
Для независимого декодирования выходного файла:

```sh
python3 flashVM/tests/avm2_byte_array_compression_oracle.py PATH_TO_TEST
```

[Регрессия ABC](../tests/avm2_byte_array_compression.cpp) ·
[Python/liblzma oracle](../tests/avm2_byte_array_compression_oracle.py) ·
[Вызов](../src/avm2/byte_array_compression.cpp) ·
[Формат LZMA](../src/avm2/byte_array_lzma.cpp) · [raw/zlib](../src/avm2/byte_array_zlib.cpp).

[CAS ByteArray FP11.5](AVM2_BYTE_ARRAY_ATOMIC.ru.md): отдельный контракт. [Сжатие общей памяти с 0.2768](AVM2_BYTE_ARRAY_SHARED_CODECS.ru.md): ограниченный снимок и условная публикация.
