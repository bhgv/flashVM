# Кодеки общей ByteArray (FP11.5)

[English](AVM2_BYTE_ARRAY_SHARED_CODECS.md) · [Общая память](AVM2_BYTE_ARRAY_SHAREABLE.ru.md) · [Контракт сжатия](AVM2_BYTE_ARRAY_COMPRESSION.ru.md) · [CAS](AVM2_BYTE_ARRAY_ATOMIC.ru.md)

С 0.2768 UTF, multibyte, toString, AMF0/AMF3 и имеющиеся методы zlib/raw
DEFLATE/LZMA работают с shareable ByteArray. Допуск методов, аргументы,
порядок байтов, имена кодировок и AMF зависят от профиля вызывающего.
Разделение памяти не добавляет методы старому профилю. Курсор и
objectEncoding остаются локальными для представления.

| Методы | Общий доступ и ошибки |
|---|---|
| readUTF(), readUTFBytes(length:uint), toString() | Прочитать стабильный снимок диапазона под lock арены; декодировать после unlock. readUTF сохраняет прежнее потребление двухбайтового префикса при EOF. toString не меняет position. |
| writeUTF(value:String), writeUTFBytes(value:String) | Приведение до захвата lock, рост и запись всего поля под lock. Предел UTF — 65535 кодированных байт. |
| readMultiByte(length:uint,charSet:String), writeMultiByte(value:String,charSet:String) | Та же таблица кодировок, что для локального буфера; снимок чтения либо предварительно кодированная запись. |
| readObject(), writeObject(value:*) | AMF0/AMF3, стабильный источник или подготовленный выход. Гостевые callback сериализации вне lock арены. Вложенные ByteArray — AMF-копии. Реентерабельное изменение курсора владельца отменяет внешнюю AMF-операцию. |
| compress(algorithm:String="zlib"), uncompress(algorithm:String="zlib"), deflate(), inflate() | См. [контракты алгоритмов и версий](AVM2_BYTE_ARRAY_COMPRESSION.ru.md). Снимок, преобразование, затем условная публикация. |

```actionscript
import flash.utils.ByteArray;
var shared:ByteArray = new ByteArray();
shared.shareable = true;
shared.writeUTF("Hello");
shared.position = 0;
trace(shared.readUTF()); // Hello
shared.compress("zlib");
shared.uncompress("zlib");
trace(shared.readUTF()); // Hello
```

## Конкуренция, лимиты и отказ

Чтение видит один захваченный диапазон, даже если другой Worker позже
изменит длину общей памяти. При успешном декодировании перемещается лишь
курсор данного представления. Запись сериализуется на нативной публикации;
подготовка AMF не является транзакцией над графом входных объектов.
Реентерабельная смена shareable при заимствовании кодеком запрещена
(без изменения значения допустима); под нативным lock арены нет гостевых
приведений, callback или выделений в гостевых кучах.

Для сжатия суммарная ёмкость снимка и результата не превышает лимит
ByteArray вызывающего. LZMA дополнительно использует имеющийся остаточный
лимит рабочей памяти; внутренние выделения zlib и прежняя общая память
отдельны от лимита снимка/результата. При публикации под lock сравниваем
длину и байты с исходным снимком; если они отличаются, IllegalOperationError
без перезаписи изменённых данных. Промежуточная запись идентичных байтов
не важна. Автоматического повтора нет. Преобразование с превышением общей
ёмкости арены или нарушением живой подписки domainMemory (минимум 1024 байта)
не публикуется. Повреждённый сжатый вход сохраняет прежнюю IO-ошибку;
превышение бюджета и отказ выделения сохраняют память и курсор.
Успешное сжатие ставит локальный курсор в конец; распаковка — на ноль.

Это защитная политика FlashVM, не заявленная точная семантика конкурентных
операций Adobe. Историческая и межплатформенная приёмка открыты. [Нативные потребители ByteArray](AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.ru.md) допускают общую память с 0.2769.

## Проверка

Нативная регрессия `flashvm_tests_avm2_shared_byte_array_codecs` выполняет
собственные гостевые вызовы SWF18: два представления, UTF/CP1251,
AMF0/AMF3 (включая снимок самой ByteArray), три формата сжатия, EOF,
ошибочный поток, детерминированный конфликт устаревшего снимка, минимум
domainMemory, общая ёмкость и защита реентерабельной привязки. Оба режима
исполнения; старые локальные регрессии кодеков и AMF независимы.

[Снимок и условная публикация](../src/avm2/byte_array_shared_snapshot.cpp) ·
[Текст](../src/avm2/byte_array_data.cpp) · [Кодировки](../src/avm2/byte_array_charset.cpp) ·
[AMF](../src/avm2/byte_array_amf.cpp) · [zlib](../src/avm2/byte_array_zlib.cpp) ·
[LZMA](../src/avm2/byte_array_lzma.cpp) · [Регрессия](../tests/avm2_shared_byte_array_codecs.cpp).
