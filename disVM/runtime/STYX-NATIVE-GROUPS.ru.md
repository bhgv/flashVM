# Живые группы полей Limbo

[English](STYX-NATIVE-GROUPS.md) · [Отдельные поля](STYX-NATIVE-FIELDS.ru.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)

Group публикует исходное хранилище скаляров вложенного ADT или нативного массива целиком. DisVM резервирует отдельный файл для каждого поля. Styxnamed передаёт форму и точные ссылки одним сообщением. ActionScript получает Object для обычного ADT, Table для корневого `pick` или Array для нативного массива. Обычное чтение и присваивание обращаются к исходному хранилищу.

1. Подготовьте парный каталог VFS и [инициализируйте Styxfield](styx-field-api/init.ru.md).
2. Вызовите [publishrecord](styx-field-api/publishrecord.ru.md), [publishints](styx-field-api/publishints.ru.md), [publishbigs](styx-field-api/publishbigs.ru.md) или [publishstrings](styx-field-api/publishstrings.ru.md). Передайте свободный абсолютный префикс. Если участник должен писать, запросите этот доступ.
3. Отправьте `group.message` через [Port.sendvalue](styx-named-api/sendvalue.ru.md). В ActionScript `var row = port.recv(); row.profile.detail.offset = 12;` меняет нативное поле `offset`. Для `big` такая проекция возвращает точный десятичный String.
4. Держите группу открытой до подтверждения последнего обращения. Снимите поля через [Group.close](styx-field-api/group-close.ru.md).

Нативный массив сохраняет свою длину. ActionScript может добавлять локальные свойства к проекции. В нативном ADT или массиве остаются поля и индексы, существовавшие при публикации. Если несколько значений должны меняться вместе, согласуйте операции на уровне приложения.

Limbo может открыть ту же форму как [проекцию Table](styx-named-api/project.ru.md). Парный пример проверяет встроенный ADT, замену ссылки, захваченные и пустые массивы, точные 64-битные числа и откат.

Чтобы опубликовать массив ссылок на нативные записи, используйте [publishrecords](styx-field-api/publishrecords.ru.md). Повторяющиеся ссылки используют один гибридный Table в итоговом Array. Живые поля доступны через каждый индекс.

Для корневого `pick` Table содержит точное имя `tag` и живые слоты общих полей и полей активного варианта. Хостовый компилятор выводит тип отдельного варианта из конструктора. В ActionScript можно обращаться к самому Table и получать позиционный снимок текущих полей через [toTuple](../../compiler/as2/view/LIMBO-TO-TUPLE.ru.md). [Парный пример с вариантами](../../lib/styxrpc/tests/flashvm/PICK-RECORD.ru.md)
