# Copyright (c) 2026 bhgv
# EN: Mirror copied FlashVM window placements for document routing.
# RU: Отразить положения окон FlashVM для маршрутизации к документам.


# EN: Parse one bounded batch from the desktop channel and mirror it with one
# layout request. Echo the publication sequence after validation. A modal
# document operation can skip obsolete places and still retire the update.
# RU: Разобрать ограниченный пакет из канала и отразить его одним запросом.
# Вернуть проверенную последовательность. Модальная операция может пропустить
# устаревшие положения, завершив их обмен.
windowplaces(codec: Uibridge, layout: chan of Idedesktop->Request,
    view: Idedesktop->Reply, event: ref Uibridge->Message, blocked, ack: int): (int, Idedesktop->Reply, int)
{
    data := array of byte event.text;
    if (event.flags <= 0 || event.first < 1 || event.first > 16 ||
        event.second != 0 || len data != event.first * 56) {
        return (ack, view, 0);
    }
    positions := array[event.first] of Idedesktop->Placement;
    sequence := 0;
    stretched := 0;
    for (index := 0; index < len positions; index++) {
        offset := index * 56;
        (keyok, key) := codec->parseword(data, offset);
        (xok, x) := codec->parseword(data, offset + 8);
        (yok, y) := codec->parseword(data, offset + 16);
        (focusok, focus) := codec->parseword(data, offset + 24);
        (hideok, hidden) := codec->parseword(data, offset + 32);
        (zoomok, zoom) := codec->parseword(data, offset + 40);
        (seqok, next) := codec->parseword(data, offset + 48);
        if (!keyok || !xok || !yok || !focusok || !hideok || !zoomok || !seqok || next <= sequence ||
            !((key >= 1 && key <= 8) || (key >= 13 && key <= 19) || key == 28) ||
            x < -2048 || x > Idedesktop->MaxViewportExtent || y < 0 || y > Idedesktop->MaxRootTop ||
            focus < 0 || focus > 8 ||
            hidden < 0 || hidden > 1 || (zoom != 0 && (zoom < 50 || zoom > 180))) {
            return (ack, view, 0);
        }
        positions[index] = Idedesktop->Placement(key, x, y, focus, hidden, zoom);
        sequence = next;
        stretched |= zoom != 0;
    }
    if (sequence <= ack) {
        return (ack, view, 0);
    }
    if (!blocked) {
        request := Idedesktop->Request(1, Idedesktop->PlaceWindows, 0, 0, 0, 0, 0,
            "", "", -1, -1, 0, nil, positions);
        view = deskcall(layout, request);
    }
    return (sequence, view, stretched && !blocked);
}


# EN: Validate a paired border drag against the current layout and bounded
# dimensions. Geometry is committed by the owner and returned in a full scene.
# RU: Проверить перенос границы и ограничения размеров. Владелец фиксирует
# геометрию и возвращает её в полном снимке.
windowresize(codec: Uibridge, layout: chan of Idedesktop->Request,
    view: Idedesktop->Reply, event: ref Uibridge->Message): Idedesktop->Reply
{
    data := array of byte event.text;
    (xok, x) := codec->parseword(data, 0);
    (yok, y) := codec->parseword(data, 8);
    (wok, wide) := codec->parseword(data, 16);
    (hok, high) := codec->parseword(data, 24);
    x = signedoffset(x);
    if (!xok || !yok || !wok || !hok || x < -2048 || x > Idedesktop->MaxViewportExtent ||
        y < 0 || y > Idedesktop->MaxRootTop ||
        wide < Idedesktop->MinWindowWidth || wide > Idedesktop->MaxWindowExtent ||
        high < Idedesktop->MinWindowHeight || high > Idedesktop->MaxWindowExtent) {
        return view;
    }
    request := Idedesktop->Request(1, Idedesktop->SizeWindow, view.ticket, event.second, x, y, 0,
        "", "", wide, high, 0, nil, nil);
    return deskcall(layout, request);
}
