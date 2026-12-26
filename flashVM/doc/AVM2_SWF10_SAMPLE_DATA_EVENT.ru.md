# flash.events.SampleDataEvent (SWF 10)

[English](AVM2_SWF10_SAMPLE_DATA_EVENT.md) · [Модель событий](AVM2_SCENES_EVENTS.ru.md) · [Урок](../examples/actionscript/swf10_sample_data_event/README.ru.md)

Типизированные данные события динамического звука. Реализация использует тот же нативный конструктор событий, управляемые поля, диспетчеризацию членов и клонирование, что и существующие подклассы Event. Сам объект не генерирует отсчёты; [динамический Sound](AVM2_SWF10_DYNAMIC_SOUND.ru.md) использует его в безопасных точках владельца.

## API

| Член AS3 | Назначение и контракт |
|---|---|
| `new SampleDataEvent(type:String, bubbles:Boolean=false, cancelable:Boolean=false, position:Number=0, data:ByteArray=null)` | Создаёт Event с позицией аудиоотсчёта и необязательным управляемым буфером. |
| `SAMPLE_DATA:String` | Статический тип события только для чтения — `"sampleData"`. |
| `position:Number` | Позиция аудиоотсчёта для чтения и записи. Это не курсор байтов. |
| `data:ByteArray` | Управляемая ссылка для чтения и записи; допускается null. |
| `clone():Event` | Новый SampleDataEvent с прежними флагами и значениями. ByteArray общий, не копируется. |
| `toString():String` | Использует type, bubbles, cancelable, eventPhase, position и data события. |

Нативный класс допускается с SWF 10; вызывающий код SWF 9 не может получить его через рефлексию или статическую ссылку на класс. Обычная доставка EventDispatcher синхронна и использует существующую модель target/currentTarget класса Event. Замена свойства data не изменяет ранее созданный клон события. Изменения общего ByteArray, включая курсор, видны обоим событиям. Буфер принадлежит контексту VM события и остаётся достижимым через существующие управляемые индексированные поля.

## Реализация и тесты

- [Регистрация класса](../src/avm2/builtin_names.cpp), [допуск версии](../src/avm2/builtin_version.hpp).
- [Типизированные поля, значения по умолчанию, константы и доступ](../src/avm2/payload_events.cpp), [общий конструктор](../src/avm2/event_construction.cpp), [форматирование](../src/avm2/event_string.inc).
- [Реализация ByteArray](../src/avm2/byte_array.cpp), [проверки события](../tests/fixtures/avm2/swf10/SampleDataEventMovie.as), [проверка исторического допуска](../tests/fixtures/avm2/swf9_spatial_gate/SampleDataEventGateMovie.as), [проверка удержания через GC](../tests/fixtures/avm2/swf10/SampleDataEventGCMovie.as), [регрессия прежних событий](../tests/fixtures/avm2/swf9_spatial_gate/LegacyPayloadEventMovie.as).

Нативный дескриптор общий для интерпретатора и JIT; новые публичные функции C и платформенный код не вводятся. Страница описывает только объект события. Планирование и генерация данных Sound описаны [отдельно](AVM2_SWF10_DYNAMIC_SOUND.ru.md); физический ввод-вывод устройств, микрофон и Speex — отдельные задачи; см. [R08](SWF13_3D_ROADMAP.ru.md).

Related / См. также: [Sound.extract](AVM2_SWF10_SOUND_EXTRACT.ru.md), which reads an already loaded source independently of automatic dynamic generation. / Чтение загруженного источника независимо от динамической генерации.
