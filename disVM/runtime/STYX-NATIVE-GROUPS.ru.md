# Живые группы полей Limbo

[English](STYX-NATIVE-GROUPS.md) · [Отдельные поля](STYX-NATIVE-FIELDS.ru.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)

Group публикует исходное хранилище скаляров плоского ADT или нативного массива целиком. DisVM резервирует отдельный файл для каждого поля. StyxNamed передаёт форму и точные ссылки одним сообщением. ActionScript получает Object для ADT или Array для массива. Обычное чтение и присваивание обращаются к исходному хранилищу.

1. Подготовьте парный каталог VFS и [инициализируйте Styxfield](styx-field-api/init.ru.md).
2. Вызовите [publishrecord](styx-field-api/publishrecord.ru.md), [publishints](styx-field-api/publishints.ru.md), [publishbigs](styx-field-api/publishbigs.ru.md) или [publishstrings](styx-field-api/publishstrings.ru.md). Передайте свободный абсолютный префикс. Если участник должен писать, запросите этот доступ.
3. Отправьте `group.message` через [Port.sendvalue](styx-named-api/sendvalue.ru.md). В ActionScript `var row = port.recv(); row.count = 12;` меняет нативное поле `count`. Для `big` такая проекция возвращает точный десятичный String.
4. Держите группу открытой до подтверждения последнего обращения. Снимите поля через [Group.close](styx-field-api/group-close.ru.md).

Нативный массив сохраняет свою длину. ActionScript может добавлять локальные свойства к проекции. В нативном ADT или массиве остаются поля и индексы, существовавшие при публикации. Если несколько значений должны меняться вместе, согласуйте операции на уровне приложения.
