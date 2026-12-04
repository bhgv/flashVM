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
передаёт ответ объекту `LoadVars` или `XML`.

## Отправить тело HTTP-запроса

`LoadVars.sendAndLoad(url, recipient)` по умолчанию отправляет
закодированные поля методом POST. `XML.sendAndLoad(url, recipient)`
отправляет сериализованный документ. Установите обработчик на получателе,
чтобы получить статус и данные ответа.

```actionscript
var sender = new LoadVars();
sender.item = "coffee";
sender.addRequestHeader("X-Example", "order");
var reply = new LoadVars();
reply.onHTTPStatus = function(code) {
    this.httpStatus = code;
};
sender.sendAndLoad("submit", reply);
```

При запуске SWF по HTTP серверный обработчик `submit` по соседнему адресу
получит `item=coffee`. Ответ HTTP 200 с телом `accepted=yes` присвоит
`reply.accepted` строку `"yes"`. Используйте настольную сборку с CURL или
SOCKET_HTTP. Параметр `--async-loads` позволяет кадрам идти во время запросов.

Тип содержимого задаётся через `contentType` или заголовок Content-Type.
В `addRequestHeader()` можно передать пару имени и значения либо массив
чередующихся имён и значений. Повторный заголовок заменяет прежний
независимо от регистра имени. Заголовки передачи назначает хост.
Зарезервированные имена и управляющие символы отбрасываются.
В SWF 8 `onHTTPStatus(code)` приходит до `onData` и `onLoad`. Ноль означает,
что код HTTP-ответа недоступен. Новый запрос из обработчика статуса
замещает прежний ответ.

Запустите плеер с `--async-loads --redirects 2` или
`--background-loads --redirects 2`, чтобы разрешить две переадресации
на запрос. При 301, 302 и 303 запрос POST становится GET без тела и
пользовательских заголовков. При 307 и 308 скопированный POST повторяется
только при совпадении схемы, имени узла и порта. При отключённой
переадресации получатель видит её код, затем ошибку загрузки.

Получатель получает один `onHTTPStatus` на весь запрос. Событие передаёт
код итогового ответа либо ноль, если последняя попытка завершилась без
итогового ответа. При остановке переадресации по настройкам передаётся её
код. Хост отбрасывает тела промежуточных ответов и использует общий срок
для всего запроса. [Политика переадресации](HTTP_REDIRECTS.ru.md#переадресация-запросов-actionscript)

Относительные адреса разрешаются от фильма, вызвавшего метод. Настольный
плеер использует заданный бюджет загрузок и поставщика данных. В сборках
с фоновым поставщиком `--async-loads` переносит приём HTTP в отдельный поток
и доставляет результат между действиями VM. Исходный XML, вывод XML и
загружаемые данные ограничены 1 МиБ. Предел разбора XML составляет
128 уровней вложенности и 65 536 узлов.

## Встраивание и исходники

Хост может [назначить очередь GET/POST](FVM_AVM1_SET_DATA_REQUEST_EX.ru.md)
или [использовать обработчик GET](FVM_AVM1_SET_DATA_REQUEST.ru.md)
и [передавать прогресс и результат](FVM_AVM1_DATA_UPDATE.ru.md). Перенос
графа между контекстами сохраняет ссылки и методы XML. Активные загрузки
и их отмена принадлежат хосту.

[Дерево XML](../src/standard/xml/xml_tree.cpp) · [Класс XML](../src/standard/xml/xml_objects.cpp) · [Класс LoadVars](../src/standard/data/loadvars.cpp) · [Тест GET](../frontend/tests/data_object_loading.py) · [Тест POST](../frontend/tests/data_post.py)

## Междоменные данные HTTP

Для фильма, загруженного по HTTP(S), встроенный транспорт данных настольного
плеера сравнивает схему, узел и фактический порт фильма с каждым адресом
запроса или перенаправления. Перед междоменным запросом он загружает
`/crossdomain.xml` с адреса назначения. Допуск возможен по полному ответу
HTTP 200 с политикой до 16 КиБ. Перенаправление самой политики запрещено.
Запрос данных подключается к числовому адресу узла, выдавшего политику,
и сохраняет исходные заголовок Host и имя узла для TLS.

Для узла фильма в политике требуется правило `allow-access-from`. Для
назначения HTTPS правила по умолчанию требуют, чтобы фильм тоже был
загружен по HTTPS. Исключение задаётся как `secure="false"`. Для каждого
пользовательского заголовка POST требуется `allow-http-request-headers-from`.
Тип по умолчанию `application/x-www-form-urlencoded` разрешается основным
правилом доступа. Запрещающая или некорректная политика, в том числе
значение `none` в `site-control` или `X-Permitted-Cross-Domain-Policies`,
блокирует отправку запроса данных. Об ошибках сообщают обычные обработчики.

Основную политику проверяют встроенные поставщики данных, в том числе
при загрузке FLV через NetStream. Кадры связанного Video доступны через
BitmapData.draw. Отдельный режим просмотра с запретом чтения пикселей
остаётся открытым. Приложение с собственным нативным обработчиком отвечает
за его правила безопасности. Загрузка исполняемых ресурсов и локальная
песочница подчиняются своим правилам. Другие адреса файлов политики HTTP
остаются открытыми.

[Поставщик](../frontend/common/http_cross_domain.c) ·
[Проверка с loopback](../frontend/tests/http_cross_domain.py) ·
[Справочник ActionScript NetStream](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html)
