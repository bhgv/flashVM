# Copyright (c) 2026 bhgv
# EN: Reconcile one locally previewed drop with the Dis layout owner.
# RU: Согласовать один локально показанный перенос с владельцем компоновки Dis.


# EN: Decode event with codec. The copied view and width/height bound both
# pointer endpoints. When modal is active or picking finds a different hit,
# acknowledge the new sequence without changing layout. Block on layout only
# for an admitted drop. Keep the last acknowledgment for duplicate messages.
# RU: Разобрать event через codec. Снимок view и размеры width/height ограничивают
# обе позиции указателя. При modal или другом попадании picking подтвердить
# новый номер без изменения компоновки. Ждать layout только для принятого
# переноса. При повторном сообщении сохранить прошлое подтверждение.
windowdrop(codec: Uibridge, picking: Idepick, layout: chan of Idedesktop->Request,
    view: Idedesktop->Reply, event: ref Uibridge->Message, width, height, modal, dropack: int): (int, Idedesktop->Reply)
{
    data := array of byte event.text;
    (phaseok, phase) := codec->parseword(data, 0);
    (codeok, code) := codec->parseword(data, 8);
    (hitok, hit) := codec->parseword(data, 16);
    (seqok, sequence) := codec->parseword(data, 24);
    (xok, startx) := codec->parseword(data, 32);
    (yok, starty) := codec->parseword(data, 40);
    (modeok, dragmode) := codec->parseword(data, 48);
    if (!phaseok || phase != 3 || !codeok || code != Idedesktop->WindowDrop || !seqok || sequence <= dropack) {
        return (dropack, view);
    }
    if (!hitok || hit <= 0 || !xok || !yok || !modeok || (dragmode != 1 && dragmode != 6) ||
        event.flags != view.ticket || modal != 0 ||
        startx < 0 || startx >= width || starty < 0 || starty >= height ||
        event.first < 0 || event.first >= width || event.second < 0 || event.second >= height ||
        picking->topmost(view.items, startx, starty, width, view.zoom, view.pan, view.scroll) != hit) {
        return (sequence, view);
    }
    startphase := 1;
    if (dragmode == 6) {
        startphase = 9;
    }
    request := Idedesktop->Request(1, Idedesktop->Pointer, view.ticket, 0, startx, starty,
        startphase, "", "", -1, -1, 0, nil);
    pressed := deskcall(layout, request);
    if (pressed.status != Idedesktop->Ok) {
        return (sequence, view);
    }
    request.ticket = pressed.ticket;
    request.x = event.first;
    request.y = event.second;
    if (startx != event.first || starty != event.second) {
        request.phase = startphase + 1;
        moved := deskcall(layout, request);
        request.ticket = moved.ticket;
    }
    request.phase = startphase + 2;
    return (sequence, deskcall(layout, request));
}
