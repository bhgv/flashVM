# XML и данные форм в ActionScript

[English](AVM1_XML_DATA.md) · [Стандартные объекты](STANDARD_OBJECTS.ru.md) · [Совместимость SWF 1–8](SWF8_ROADMAP.ru.md)

`XML` читает и редактирует дерево документа, а `LoadVars` обменивается
полями в кодировке URL. При подключённом поставщике данных плеер может
загружать внешние ресурсы для обоих классов. `XML` и `XMLNode` доступны с
SWF 5, `LoadVars` с SWF 6, а его метод `decode()` с SWF 7.

## Чтение и правка документа

```actionscript
var document = new XML();
document.ignoreWhite = true;
document.parseXML('<list><item id="old">Tea &amp; milk</item></list>');
if (document.status == 0) {
    var item = document.firstChild.firstChild;
    var newItem = document.createElement("item");
    newItem.appendChild(document.createTextNode("Coffee"));
    document.firstChild.insertBefore(newItem, item);
    trace(document.toString());
}
```

`parseXML()` заменяет содержимое документа. После успешного разбора
`status` равен нулю. При ошибке синтаксиса или превышении лимитов он
отрицательный. `ignoreWhite` отбрасывает узлы, состоящие из одних пробелов
и переводов строк. Пример выводит
`<list><item>Coffee</item><item id="old">Tea &amp; milk</item></list>`.
Разбор включает текст CDATA, стандартные и числовые ссылки. Декларация XML
и DOCTYPE сохраняются как текст. Загрузки внешних DTD и раскрытия
пользовательских сущностей нет.

Свойства `nodeName`, `nodeValue`, `nodeType`, `attributes`, `parentNode`
и ссылки на детей и соседей позволяют обходить дерево. `childNodes` выдаёт
массив, который обновляется при правке дерева методами `appendChild()`,
`insertBefore()` и `removeNode()`. `cloneNode(true)` копирует потомков в отдельное дерево.
В SWF 8 доступны `localName`, `prefix`, `namespaceURI`,
`getNamespaceForPrefix()` и `getPrefixForNamespace()`. Свойство `idMap`
в SWF 8 накапливает ID между разборами и заменяет запись, когда в новом
документе встречается тот же ID. В примере `document.idMap.old` находит
второй узел `item`.

## Загрузка документа или формы

```actionscript
var form = new LoadVars();
form.onLoad = function(ok) {
    if (ok) {
        trace(this.message);
    }
};
form.load("message.txt");
```

Сохраните `message=hello+world` в UTF-8 в файле `message.txt` рядом с SWF.
Запустите `flashvm_player --loads 4 movie.swf`. `load()` возвращает true
после постановки запроса в очередь. Стандартный `onData` разбирает тело и
вызывает `onLoad(ok)`. Собственный `onData` получает всё тело как строку
или `undefined` при ошибке и сам решает, какое уведомление вызвать.
`getBytesLoaded()` возвращает принятое число байтов. `getBytesTotal()`
получает итоговое значение после успешной загрузки.

`form.decode(text)` разбирает поля без загрузки. `form.toString()`
кодирует собственные перечислимые поля. Вызов
`form.sendAndLoad(url, recipient, "GET")` добавляет поля к запросу и
передаёт ответ объекту `LoadVars` или `XML`. HTTP POST, пользовательские
заголовки, `send()`, `onHTTPStatus` и `XMLSocket` ещё в работе.

Относительные адреса разрешаются от фильма, вызвавшего метод. Настольный
плеер использует заданный бюджет загрузок и поставщика данных. В сборках
с фоновым поставщиком `--async-loads` переносит приём HTTP в отдельный поток
и доставляет результат между действиями VM. Исходный XML, вывод XML и
загружаемые данные ограничены 1 МиБ. Предел разбора XML составляет
128 уровней вложенности и 65 536 узлов.

## Встраивание и исходники

Хост может [назначить получатель запросов](FVM_AVM1_SET_DATA_REQUEST.ru.md)
и [передавать прогресс и результат](FVM_AVM1_DATA_UPDATE.ru.md). Перенос
графа между контекстами сохраняет ссылки и методы XML. Активные загрузки
и их отмена принадлежат хосту.

[Дерево XML](../src/standard/xml/xml_tree.cpp) · [Класс XML](../src/standard/xml/xml_objects.cpp) · [Класс LoadVars](../src/standard/data/loadvars.cpp) · [Тест плеера](../frontend/tests/data_object_loading.py)
