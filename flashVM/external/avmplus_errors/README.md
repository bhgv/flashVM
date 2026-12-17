# AVMplus error messages / Сообщения AVMplus

`messages.inc` contains the English message templates from
[`core/ErrorConstants.xml`](https://github.com/adobe-flash/avmplus/blob/65a05927767f3735db37823eebf7d743531f5d37/core/ErrorConstants.xml)
at commit `65a05927767f3735db37823eebf7d743531f5d37`. The conversion takes
each `error` element's ID and leading text, removes surrounding whitespace,
escapes it as a C++ string and sorts by numeric ID. It omits the descriptions.
The [Mozilla Public License 2.0](LICENSE.md) accompanies the table.

`messages.inc` содержит английские шаблоны сообщений из указанной версии
`core/ErrorConstants.xml`. При преобразовании сохранены номера и начальный
текст элементов `error`. Пробелы по краям удалены, строковые литералы
экранированы для C++, записи отсортированы по номеру. Подробные описания
в таблицу не входят. [Лицензия Mozilla Public License 2.0](LICENSE.md)
