# Сохранение локальных данных через SharedObject

[English](AVM1_SHARED_OBJECT.md) · [Хранилище хоста](FVM_AVM1_SET_SHARED_OBJECT_STORAGE.ru.md) · [Совместимость SWF 1–8](SWF8_ROADMAP.ru.md)

`SharedObject.getLocal()` хранит данные между запусками SWF. Одинаковые
имя и область дают тот же объект внутри контекста. Данные находятся в
свойстве `data`. Меняйте его поля и вызывайте `flush()`, если изменения
нужно сохранить сразу.

## Сосчитать запуски фильма

Поместите сценарий на шкалу однокадрового SWF 8.

```actionscript
var settings = SharedObject.getLocal("launches");
this.createTextField("message", 1, 8, 8, 220, 24);
if (settings == null) {
    message.text = "Storage unavailable";
} else {
    if (settings.data.count == undefined) {
        settings.data.count = 0;
    }
    settings.data.count += 1;
    message.text = "Launch " + settings.data.count;
    if (settings.flush() == false) {
        message.text += " (save failed)";
    }
}
```

Дважды запустите тот же SWF в настольном плеере. При первом запуске с чистым
профилем появится `Launch 1`, при следующем — `Launch 2`. При закрытии
плеер сохраняет изменённые записи, доступные хосту. По умолчанию файлы
хранятся в системном каталоге данных пользователя для FlashVM. Переменная
`FLASHVM_SHARED_OBJECTS_DIR` позволяет указать другой существующий каталог.

`getLocal(name)` использует путь вызывающего фильма. В
`getLocal(name, localPath)` можно передать путь фильма или его предка.
Например, `"/"` даёт общую запись в пределах источника. У HTTP-источников
и локальных файлов независимые области. Булево true в аргументе secure
требует HTTPS и выбирает защищённую область. Недопустимая область или
ошибка чтения возвращает null. При отсутствии файла создаются пустые данные.

`getSize()` измеряет текущий размер закодированной записи в байтах.
`clear()` удаляет сохранённый файл и создаёт пустой объект данных.
`flush(minDiskSpace)` запрашивает минимальный объём свободного места в
байтах. Настольный плеер возвращает логический результат. Диалог квоты и
удалённые SharedObject остаются в работе.

SOL поддерживает скаляры AMF0, обычные объекты, разреженные массивы, чтение
плотных массивов, даты, документы XML и ссылки на сложные объекты.
Запись использует формат ECMA Array и пропускает функции и нативные ресурсы.
Размер локального SOL ограничен 1 МиБ.
Встраиваемая VM без обработчика хранилища держит объекты на время сеанса.


## Использовать локальную запись из AS3

`flash.net.SharedObject.getLocal()` использует то же хранилище хоста.
AS3 читает SOL с AMF0 и AMF3. Перед открытием записи задайте
`SharedObject.defaultObjectEncoding` со значением `ObjectEncoding.AMF0`
или `ObjectEncoding.AMF3`. Начальное значение — AMF3. У открытого экземпляра
есть своё свойство `objectEncoding` для следующих сохранений. Недопустимое
значение вызывает `ArgumentError #2008`. Для совместного чтения с AVM1
используйте AMF0. AMF3 сохраняет обычные объекты, массивы, даты, ByteArray
и общие ссылки. Для сохранения записи с прежним XMLDocument выберите AMF0.
Псевдонимы классов, значения XML и пользовательские методы сериализации
в локальных SOL с AMF3, а также удалённая синхронизация остаются в работе.

`setProperty(name, value)` записывает поле в живой объект `data`.
Вызовы `setProperty(name)` и
`setProperty(name, null)` удаляют поле. `flush(minDiskSpace)`
возвращает `SharedObjectFlushStatus.FLUSHED` после записи у хоста.
Отказ записи выдаёт ошибку 2130 в AS3. Следующий flush может
повторить её с теми же данными. При завершении контекста владелец
записывает изменённые графы. Проверка AS3 открывает SOL с AMF0 при текущем
значении AMF3 и сверяет восстановленные значения, XMLDocument и общие ссылки.
[Проверка AMF0](../tests/fixtures/avm2/demo/Player9SharedObjectMovie.as) ·
[Проверка AMF3](../tests/fixtures/avm2/demo/Player9SharedObjectEncodingMovie.as) ·
[Проверка хранилища](../tests/reference/avm2_shared_object.cpp)

## Открыть записи из Flash Player

Перед запуском настольного плеера задайте `FLASHVM_SHARED_OBJECTS_FORMAT=adobe`
для выбора формата SOL с AMF0 от Adobe. Плеер читает и записывает ключи в
выбранном профиле с префиксом `shared-adobe-`. Формат `flashvm` по умолчанию
использует префикс `shared-`. В обоих случаях область фильма и имя файла
определяются правилами FlashVM.

Flash Player 7 и 8 оставляют нулевой индекс под объект `data` и включают
документы XML в таблицу ссылок. Поля со ссылкой на `data` восстанавливаются как undefined. В прежнем формате FlashVM таблица начинается с первого
вложенного объекта или массива. Оба формата используют сигнатуру TCSO.
Выберите формат по происхождению записи до её открытия.
[Настройка хоста](FVM_AVM1_SET_SHARED_OBJECT_STORAGE_EX.ru.md)


## Восстановление зарегистрированного класса

Регистрируйте одно и то же имя класса до открытия записи при каждом запуске.
AMF0 сохраняет имя и перечислимые данные объекта. При чтении фильм
предоставляет свой прототип и конструктор. Задавайте значения по умолчанию
так, чтобы конструктор сохранял уже загруженные поля.

```actionscript
function Preferences() {
    if (this.volume == undefined) {
        this.volume = 70;
    }
}
Object.registerClass("demo.Preferences", Preferences);
var settings = SharedObject.getLocal("preferences");
if (settings != null && settings.data.audio == undefined) {
    settings.data.audio = new Preferences();
    settings.flush();
}
```

Конструктор видит восстановленный объект и может получить ту же полную
запись через `getLocal()`. При неизвестном имени класса возвращается обычный
Object. Повреждённая запись отклоняется до вызова скриптовых конструкторов.
Типизированные аргументы из LocalConnection читаются как обычные объекты
данных. [Разрешение имён](../src/standard/shared/sol_class.cpp) ·
[Проверка чтения и записи](../tests/avm1_typed_shared_object.cpp)

[Реализация](../src/standard/shared/shared_object.cpp) · [Проверка плеера](../frontend/tests/shared_object_storage.py)
