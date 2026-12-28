# ByteArray.shareable (FP11.5)

[English](AVM2_BYTE_ARRAY_SHAREABLE.md) · [CAS](AVM2_BYTE_ARRAY_ATOMIC.ru.md) · [Worker](AVM2_STANDARD_WORKERS.ru.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.ru.md)

```actionscript
public function get shareable():Boolean
public function set shareable(value:Boolean):void
```

С 0.2767 вызывающий профиль FP11.5/SWF18 и новее может перенести локальную
`flash.utils.ByteArray` в общую нативную арену группы Worker. По умолчанию
false. Старому профилю недоступно и отражение свойства. Прямые аргументы
ByteArray в Worker.setSharedProperty и MessageChannel.send передают ID слота
группы, а не AMF-копию. В принимающей куче создаётся отдельное представление
со своими position, endian и objectEncoding (0, bigEndian, AMF3 по умолчанию);
общими являются только байты и длина.

```actionscript
var buffer:ByteArray = new ByteArray();
buffer.length = 1024;
buffer.shareable = true;
worker.setSharedProperty("counter", buffer);
// В worker: getSharedProperty("counter") as ByteArray.
// Атомарный инкремент выровненного нативного int32:
var old:int;
do {
    old = buffer.atomicCompareAndSwapIntAt(0, -1, -1);
} while (buffer.atomicCompareAndSwapIntAt(0, old, old + 1) != old);
```

Пример предполагает неотрицательный счётчик без переполнения. В FlashVM
shareable=false создаёт локальную копию для данного представления, не меняя
другие представления и переданные ID. Эту семантику, начальные параметры и
точные коды ошибок предстоит сверить с историческими Player/AIR.

## Время жизни и лимиты

- До 64 опубликованных слотов группы без повторного использования до
  удаления арены. Суммарная ёмкость буферов ограничена лимитом ByteArray
  группы. Неудачная публикация или resize сохраняет прежние байты.
- Группа и представления независимо удерживают арену. ID в очереди действителен
  на протяжении жизни группы; удерживаемый старый объект безопасен после
  смены корня, но его ID нельзя передать в новую группу.
- Единственный нативный мьютекс сериализует доступы арены. Под ним нет
  гостевых преобразований, callback или GC. CAS не lock-free. Скалярные
  операции потока, индексирование, длина, bytesAvailable и инструкции
  domainMemory используют защищённый доступ. Живая подписка хотя бы одного
  представления сохраняет общий минимум domainMemory в 1024 байта.
- readBytes/writeBytes и снимки копируют под коротким lock чтения до записи
  назначения; транзакции двух буферов нет. AMF3 и FileReference.save получают
  ограниченный снимок; вложенные AMF ByteArray теряют общую идентичность.
  BitmapData.setPixels читает в защищённой области.
- [Текст, AMF и сжатие общей ByteArray](AVM2_BYTE_ARRAY_SHARED_CODECS.ru.md) доступны с 0.2768. Чтение использует снимок, сжатие публикуется при совпадении общей памяти со снимком. Старые нативные потребители сырых указателей (включая
  loader/stream, Stage3D, shader и audio) отвергают общий буфер и запрещают
  дальнейшее разделение принятых локальных буферов. Это защитные ограничения,
  не заявленная историческая семантика. Их перевод на защищённый доступ/
  снимки и регрессии остаются в роадмапе.

[Реализация](../src/avm2/byte_array_shared.cpp) ·
[Области доступа](../src/avm2/byte_array_shared.hpp) ·
[Транспорт Worker](../src/avm2/standard_worker_packet.cpp) ·
[Собственная регрессия](../tests/avm2_shared_byte_array.cpp).
