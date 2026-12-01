# Copyright (c) 2026 bhgv
# EN: Reconcile completed local drags and acknowledge their ordered sequence.
# RU: Согласовать локальные переносы и подтвердить их в порядке ввода.


# EN: Process the ready FIFO prefix before publishing one new scene. A stale
# base, a guarded dialog or a mismatched hit retires the proposal without
# changing layout. Subsequent hits use the placements accepted in this batch.
# RU: Обработать готовую часть очереди перед публикацией одного снимка.
# Устаревший билет, диалог или другое попадание отменяют перенос.
# Следующие попадания проверяются по уже принятым положениям окон.
windowdrops(codec: Uibridge, picking: Idepick, layout: chan of Idedesktop->Request,
    view: Idedesktop->Reply, event: ref Uibridge->Message, width, height, blocked, dropack: int): (int, int, Idedesktop->Reply)
{
    data := array of byte event.text;
    if (event.first < 1 || event.first > 16 || event.second != 0 || len data != event.first * 56) {
        return (dropack, 0, view);
    }
    admitted := event.flags == view.ticket && !blocked;
    retained := admitted && view.drawer == 0;
    for (offset := 0; offset < len data; offset += 56) {
        (seqok, sequence) := codec->parseword(data, offset + 24);
        if (!seqok || sequence <= dropack) {
            retained = 0;
            continue;
        }
        dropack = sequence;
        if (!admitted) {
            continue;
        }
        (endxok, endx) := codec->parseword(data, offset);
        (endyok, endy) := codec->parseword(data, offset + 8);
        (hitok, hit) := codec->parseword(data, offset + 16);
        (xok, startx) := codec->parseword(data, offset + 32);
        (yok, starty) := codec->parseword(data, offset + 40);
        (modeok, dragmode) := codec->parseword(data, offset + 48);
        if (!endxok || !endyok || !hitok || hit <= 0 || !xok || !yok ||
            !modeok || (dragmode != 1 && dragmode != 6) ||
            startx < 0 || startx >= width || starty < 0 || starty >= height ||
            endx < 0 || endx >= width || endy < 0 || endy >= height ||
            picking->topmost(view.items, startx, starty, width, view.zoom, view.pan, view.scroll) != hit) {
            retained = 0;
            continue;
        }
        before := dragroot(view.items, hit);
        startphase := 1;
        if (dragmode == 6) {
            startphase = 9;
        }
        request := Idedesktop->Request(1, Idedesktop->Pointer, view.ticket, 0, startx, starty,
            startphase, "", "", -1, -1, 0, nil);
        pressed := deskcall(layout, request);
        if (pressed.status != Idedesktop->Ok) {
            retained = 0;
            continue;
        }
        # Release applies the final position and shelf decision.
        request.ticket = pressed.ticket;
        request.x = endx;
        request.y = endy;
        request.phase = startphase + 2;
        next := deskcall(layout, request);
        after := dragroot(next.items, hit);
        # A local placement needs only a receipt if it matches the owner.
        # При совпадении локального положения достаточно подтверждения.
        retained = retained && next.status == Idedesktop->Ok && before != nil && after != nil &&
            before.parent == 1 && after.parent == before.parent && after.x != 65536 &&
            view.scroll == next.scroll && view.zoom == next.zoom && view.pan == next.pan &&
            after.x == before.x + (endx - startx) * 100 / view.zoom &&
            after.y == before.y + (endy - starty) * 100 / view.zoom && next.drawer == view.drawer;
        view = next;
    }
    return (dropack, retained, view);
}


# EN: Follow a document inside an MDI group to its actual movable root.
# RU: Найти настоящий перемещаемый корень документа внутри MDI.
dragroot(items: array of ref Idedesktop->Item, hit: int): ref Idedesktop->Item
{
    for (index := 0; index < len items; index++) {
        item := items[index];
        if (item.id == hit) {
            if (item.parent >= 5 && item.parent <= 12) {
                root := item.parent + 8;
                if (item.parent == 12) {
                    root = 28;
                }
                return dragroot(items, root);
            }
            return item;
        }
    }
    return nil;
}
