# Copyright (c) 2026 bhgv
# EN: Select the presentation records changed by a palette-only layout update.
# RU: Отобрать записи отображения, меняющиеся при переключении палитры.


# EN: Borrow items from the new scene and keep the palette plus its old/new toolbar
# buttons. previous/current are visible toolbar item IDs, or zero for no palette.
# Return a separate array of borrowed descriptors in their original paint order.
# RU: Взять из нового снимка палитру и её прежнюю/новую кнопку панели.
# previous/current — ID элементов панели или ноль. Порядок отрисовки сохраняется.
paletteitems(items: array of ref Idedesktop->Item, previous, current: int): array of ref Idedesktop->Item
{
    selected := array[len items] of ref Idedesktop->Item;
    count := 0;
    for (index := 0; index < len items; index++) {
        item := items[index];
        button := item.parent == 3 && (item.id == previous || item.id == current);
        drawer := item.parent == 4 && (item.id == 55 || (item.id >= 71 && item.id <= 88));
        if (button || drawer) {
            selected[count++] = item;
        }
    }
    return selected[:count];
}


# EN: Encode a borrowed item's copied geometry, style and counted text using
# the shared ItemView layout. The returned string is owned by the caller.
# RU: Записать геометрию, стиль и текст item в общем формате ItemView.
# Возвращённая строка принадлежит вызывающему.
itemviewtext(codec: Uibridge, item: ref Idedesktop->Item): string
{
    return codec->hexword(item.parent) + codec->hexword(item.x) + codec->hexword(item.y)
        + codec->hexword(item.width) + codec->hexword(item.height) + codec->hexword(item.style)
        + codec->hexword(item.caret) + codec->hexword(item.mirror) + codec->hexword(item.anchor) + item.text;
}


# EN: Send borrowed palette descriptors in bounded ItemView batches. A zero
# item slot marks a batch and the last word counts its records. Constant labels
# and Iderecent's control-free filenames cannot contain the unit separator.
# RU: Отправить элементы палитры порциями ItemView. Нулевой слот отмечает
# порцию, последнее слово хранит число записей. Заголовки и очищенные
# Iderecent имена файлов не содержат разделителя.
sendpaletteitems(codec: Uibridge, output: chan of array of byte, ticket: int, items: array of ref Idedesktop->Item)
{
    separator := string array[] of {byte 31};
    batch := "";
    count := 0;
    for (index := 0; index < len items; index++) {
        item := items[index];
        record := codec->hexword(item.id) + itemviewtext(codec, item);
        if (count != 0 && len array of byte batch + 1 + len array of byte record > codec->MaxText) {
            send(codec, output, Idedesktop->ItemView, ticket, 0, count, batch);
            batch = "";
            count = 0;
        }
        if (count) {
            batch += separator;
        }
        batch += record;
        count++;
    }
    if (count) {
        send(codec, output, Idedesktop->ItemView, ticket, 0, count, batch);
    }
}
