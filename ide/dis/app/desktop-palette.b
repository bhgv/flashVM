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


# EN: Send borrowed descriptors in bounded ItemView batches. A zero slot marks
# a batch. Long records and text containing the separator use individual records.
# RU: Отправить описания порциями ItemView. Нулевой слот обозначает порцию.
# Длинные записи и подписи с разделителем передаются отдельно.
senditems(codec: Uibridge, output: chan of array of byte, ticket: int, items: array of ref Idedesktop->Item)
{
    separator := string array[] of {byte 31};
    batch := "";
    count := 0;
    for (index := 0; index < len items; index++) {
        item := items[index];
        descriptor := itemviewtext(codec, item);
        record := codec->hexword(item.id) + descriptor;
        recordbytes := len array of byte record;
        single := recordbytes > codec->MaxText;
        label := array of byte item.text;
        for (at := 0; !single && at < len label; at++) {
            single = label[at] == byte 31;
        }
        if (count != 0 && (single || len array of byte batch + 1 + recordbytes > codec->MaxText)) {
            send(codec, output, Idedesktop->ItemView, ticket, 0, count, batch);
            batch = "";
            count = 0;
        }
        if (single) {
            send(codec, output, Idedesktop->ItemView, ticket, item.id, 0, descriptor);
            continue;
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

# EN: A floating control is addressed to its owner, never to the pane underneath it.
# RU: Адресовать команду плавающей панели владельцу, а не окну под ней.
palettecommand(desktop: ref DesktopState, event: ref Uibridge->Message)
{
    codec := desktop.codec;
    panes := desktop.panes;
    desk := desktop.desk;
    data := array of byte event.text;
    op := event.second;
    masking := op == panes->SceneLayerMask;
    frames := masking || (op >= panes->SceneKeyMove && op <= panes->SceneSeek);
    paint := op >= panes->DrawFillColor && op <= panes->DrawBrushTip;
    transform := op == panes->TransformSelection || op == panes->TransformDuplicate;
    if (event.flags != desktop.view.ticket || len data != 16 + frames*16 + paint*8 + transform*24 ||
        desktop.drawing || desktop.modal || desktop.closing) {
        return;
    }
    (slotok, slot) := codec->parseword(data, 0);
    (revisionok, revision) := codec->parseword(data, 8);
    if (!slotok || !revisionok || slot < 1 || slot > len desktop.windows ||
        desktop.windows[slot-1] == nil || desktop.shown[slot-1].kind != panes->Vector ||
        desktop.shown[slot-1].revision != revision) {
        return;
    }
    source := 0;
    target := 0;
    row := 0;
    if (frames) {
        (a, first) := codec->parseword(data, 16);
        (b, last) := codec->parseword(data, 24);
        if (!a || !b) {
            return;
        }
        source = first;
        target = last;
    } else if (transform) {
        (a, packed) := codec->parseword(data, 16);
        (b, first) := codec->parseword(data, 24);
        (c, second) := codec->parseword(data, 32);
        if (!a || !b || !c || packed < 0 || packed >= 54 || first < 0 || second < 0 ||
            first > 2000000 || second > 2000000) {
            return;
        }
        row = packed;
        source = first;
        target = second;
    } else if (paint) {
        (valid, value) := codec->parseword(data, 16);
        if (!valid) {
            return;
        }
        source = value;
    } else if (op >= 110 && op <= 137 && op % 10 < 8) {
        row = 1 + op % 10;
        if (op < 120) {
            op = panes->SceneLayerNext;
        } else if (op < 130) {
            op = panes->SceneLayerVisibility;
        } else {
            op = panes->SceneLayerLock;
        }
    } else if (!((op >= 1 && op <= 19) || (op >= 24 && op <= panes->ReadAppearance) ||
        (op >= panes->SceneOnion && op <= panes->ReadLayerName) || op == panes->SceneLayerDelete ||
        op == panes->ReadSceneDestination || (op >= panes->PreviewScene && op <= panes->ExportSceneAS3) ||
        (op >= panes->ReadBounds && op <= panes->ReadIntersection) ||
        (op >= 140 && op <= 145) || (op >= 150 && op <= 155) || op == panes->CreateTimeline || op == panes->ReadImageImport || op == 20 || op == 23)) {
        return;
    }
    wasactive := desktop.active == slot;
    if (!wasactive) {
        desktop.request.operation = desk->Activate;
        desktop.request.ticket = event.flags;
        desktop.request.window = slot;
        next := deskcall(desktop.layout, desktop.request);
        if (next.status != desk->Ok) {
            return;
        }
        panefocuslost(desktop.windows[desktop.active-1], panes, codec);
        desktop.active = slot;
        desktop.view = next;
    }
    if (op == panes->ReadImageImport) {
        beginimagefield(desktop, slot);
    } else if (op == panes->ReadLayerName || op == panes->ReadAppearance ||
        (op >= panes->ReadBounds && op <= panes->ReadIntersection) || (op >= 140 && !masking && !paint && !transform)) {
        beginvectorfield(desktop, slot, op);
    } else if (op == panes->ReadSceneDestination || op == panes->ExportSceneAS3 ||
        op == panes->PreviewScene || op == panes->PreviewSceneAS3) {
        if (librarydraftstate(desktop, slot) == nil) {
            if (op == panes->PreviewScene || op == panes->PreviewSceneAS3) {
                previewswfscene(desktop, slot, op == panes->PreviewSceneAS3);
                if (desktop.snapshotmode == "paired-as3" && wasactive) {
                    # The frozen test starts without changing the displayed scene.
                    # Снимок запускается без изменений в показанной сцене.
                    desktop.refresh = 0;
                    desktop.pointercredit = 1;
                    return;
                }
            } else {
                beginvectorfield(desktop, slot, op);
            }
        }
    } else {
        reply := panecall(desktop.windows[slot-1], panes->VectorControl, "",
            ref Uibridge->Message(codec->Request, row, op, revision, source, target, ""));
        if (masking && reply.status != Idecore->Ok) {
            objectnote(desktop, frametext(desktop, "Mask blocked. Check the layer lock and use solid fills without outlines in the clipped layer.",
                "Маска не применена. Проверьте блокировку слоя. Используйте сплошные заливки без обводки в маскируемом слое."), 0);
        }
    }
    desktop.refresh = 1;
}
