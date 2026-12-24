# Copyright (c) 2026 bhgv
# EN: Validate and adopt a released portable stroke inside its document owner.
# RU: Проверить и принять завершённый штрих внутри владельца документа.

InkMotionWindowMs: con 40; # Minimum elapsed time for an interior brush anchor.


# EN: Admit only selection-tool activation and copied arrow gestures in the authored scene preview.
# RU: Разрешить в просмотре готовой сцены выбор стрелки и её скопированные жесты.
vectorselectionrequest(request: Request): int
{
    event := request.event;
    return event != nil && event.kind == Uibridge->Request &&
        ((request.operation == VectorControl && event.code == 18 && event.text == "" &&
          event.first == 0 && event.second == 0) ||
         (request.operation == DrawStroke && (event.first == StrokeSelect || event.first == StrokeWhole)));
}


# EN: Check whether this owner's brush preview still awaits a valid fill.
# RU: Проверить, остался ли у владельца мазок без готовой заливки.
pendingbrush(doc: ref Idevector->Document): int
{
    for (i := 0; i < len doc.shapes; i++) {
        if (doc.shapes[i].author == Idevector->BrushCurves) {
            return 1;
        }
    }
    return 0;
}


# EN: Decode a fixed field of lowercase ASCII hex; -1 means malformed data.
# RU: Прочитать поле строчных шестнадцатеричных цифр ASCII. Ошибка даёт -1.
inkhex(bytes: array of byte, start, width: int): int
{
    number := 0;
    for (digit := start; digit < start + width; digit++) {
        value := int bytes[digit];
        if (value >= '0' && value <= '9') {
            value -= '0';
        } else if (value >= 'a' && value <= 'f') {
            value = value - 'a' + 10;
        } else {
            return -1;
        }
        number = 16 * number + value;
    }
    return number;
}


# EN: Compact validated points in place and return a prefix of the same array.
# Average each interior time window on both axes independently. The exact
# press and release own their adjacent windows and always survive as anchors.
# RU: Уплотнить проверенные точки на месте и вернуть часть того же массива.
# Усреднить каждое внутреннее окно по обеим осям. В окнах рядом с нажатием
# и отпусканием сохраняются точные координаты этих событий.
smoothtimedink(points, times: array of int): array of int
{
    last := len points - 1;
    kept := 1;
    first := 1;
    while (first < last && times[first] < InkMotionWindowMs) {
        first++;
    }
    while (first < last && times[last] - times[first] >= InkMotionWindowMs) {
        until := times[first] + InkMotionWindowMs;
        count := 0;
        x := 0;
        y := 0;
        while (first < last && times[first] < until && times[last] - times[first] >= InkMotionWindowMs) {
            point := points[first++];
            x += point % 1001;
            y += point / 1001;
            count++;
        }
        points[kept++] = (x + count / 2) / count + 1001 * ((y + count / 2) / count);
    }
    points[kept++] = points[last];
    return points[:kept];
}


# EN: Read all copied packed points before starting any document gesture.
# The caller owns doc and the request; accepted samples go through the same
# Brush/Pen path, figure or selection model with one release.
# RU: Проверить все упакованные точки до начала жеста. Документ и запрос
# принадлежат владельцу панели. Точки проходят через штатную модель кисти
# или пера. Две крайние точки задают фигуру или жест редактирования.
portablestroke(vector: Idevector, doc: ref Idevector->Document, request: Request, deferred: int): int
{
    e := request.event;
    bytes := array of byte request.text;
    if (e != nil && e.kind == Uibridge->Request && e.flags == doc.revision) {
        if (e.first == StrokePath || (e.first == StrokeFigure &&
            (doc.tool == Idevector->Rectangle || doc.tool == Idevector->Ellipse))) {
            width := doc.width;
            if (e.first == StrokeFigure) {
                width = 1;
            }
            return vectorstatus(vector->penpath(doc, request.text, width));
        }
        if (e.first == StrokeLocalOutline && len bytes > 5) {
            origin := inkhex(bytes, 0, 5);
            if (origin < 0 || origin > 601600) {
                return Idecore->Invalid;
            }
            return vectorstatus(vector->brushoutline(doc, string bytes[5:], origin, 0, deferred));
        }
        if (e.first == StrokeSavedOutline && len bytes > 14) {
            origin := inkhex(bytes, 0, 5);
            color := inkhex(bytes, 5, 8);
            mode := inkhex(bytes, 13, 1);
            if (origin < 0 || origin > 601600 || color < 0 || color > 16rffffff || mode < 0 || mode > 4) {
                return Idecore->Invalid;
            }
            prior := doc.color;
            tool := doc.tool;
            priormode := doc.brushMode;
            doc.color = color;
            doc.tool = Idevector->Brush;
            doc.brushMode = mode;
            status := vector->brushoutline(doc, string bytes[14:], origin, 1, deferred);
            doc.color = prior;
            doc.tool = tool;
            doc.brushMode = priormode;
            return vectorstatus(status);
        }
    }
    selection := e != nil && (e.first == StrokeSelect || e.first == StrokeWhole);
    endpoints := selection || doc.tool == Idevector->Rectangle || doc.tool == Idevector->Ellipse ||
        doc.tool == Idevector->Line || doc.tool == Idevector->Select || doc.tool == Idevector->Nodes;
    if (e == nil || e.kind != Uibridge->Request || e.flags != doc.revision || len doc.points != 0 ||
        (!endpoints && doc.tool != Idevector->Brush && doc.tool != Idevector->Pen)) {
        return Idecore->Conflict;
    }
    extend := e.first == StrokeExtend && doc.tool == Idevector->Nodes;
    pivot := e.first == StrokePivot;
    if (pivot && (doc.tool != Idevector->Select || len bytes != 15)) {
        return Idecore->Invalid;
    }
    if (e.first == StrokeBrush && doc.tool != Idevector->Brush) {
        return Idecore->Invalid;
    }
    if (selection && len bytes != 10) {
        return Idecore->Invalid;
    }
    if (!selection && !pivot && e.first != StrokeBrush && (e.first < StrokePoints || e.first > StrokeExtend || (e.first == StrokeExtend && !extend) ||
        (endpoints && (len bytes != 10 || (e.first != StrokePoints && !extend))))) {
        return Idecore->Invalid;
    }
    width := 5;
    if (e.first == StrokeTimed) {
        width = 11;
    }
    if (e.first == StrokeOutline) {
        return vectorstatus(vector->brushoutline(doc, request.text, -1, 0, deferred));
    }
    count := len bytes / width;
    if (count < 2 || count > Idevector->MaxNodes || len bytes != width * count) {
        return Idecore->Invalid;
    }
    points := array[count] of int;
    times: array of int;
    if (width == 11) {
        times = array[count] of int;
    }
    elapsed := 0;
    for (i := 0; i < count; i++) {
        point := inkhex(bytes, width * i, 5);
        if (point < 0 || point > 601600) {
            return Idecore->Invalid;
        }
        points[i] = point;
        if (times != nil) {
            time := inkhex(bytes, width * i + 5, 6);
            if (time < elapsed || (i == 0 && time != 0)) {
                return Idecore->Invalid;
            }
            times[i] = elapsed = time;
        }
    }
    if (selection) {
        first := points[0];
        last := points[1];
        if (e.first == StrokeWhole && first != last) {
            return Idecore->Invalid;
        }
        # EN/RU: The AS arrow also selects over a local brush draft / стрелка AS работает и поверх черновика кисти.
        tool := doc.tool;
        doc.tool = Idevector->Select;
        status := vector->selectgesture(doc, Idevector->Point(first%1001, first/1001),
            Idevector->Point(last%1001, last/1001), e.first == StrokeWhole);
        doc.tool = tool;
        return vectorstatus(status);
    }
    if (e.first == StrokeBrush) {
        return vectorstatus(vector->brushpoints(doc, points, deferred));
    }
    if (times != nil && doc.tool == Idevector->Brush) {
        points = smoothtimedink(points, times);
        count = len points;
    }
    if (pivot) {
        count = 2;
    }
    control := doc.control;
    if (extend) {
        doc.control = 1;
    }
    for (i = 0; i < count; i++) {
        phase := 2;
        if (i == 0) {
            phase = 1;
        } else if (i == count - 1) {
            phase = 3;
        }
        point := points[i];
        status: int;
        if (deferred) {
            status = vector->defer(doc, phase, point % 1001, point / 1001);
        } else {
            status = vector->pointer(doc, phase, point % 1001, point / 1001);
        }
        if (pivot && i == 0 && status == Idevector->Ok) {
            if (doc.edit == nil || doc.edit.mode != 3) {
                vector->cancel(doc);
                return Idecore->Conflict;
            }
            # EN/RU: Reserve zero for the default centre / ноль означает штатный центр.
            doc.edit.handle = points[2]+1;
        }
        if (status != Idevector->Ok) {
            if (i > 0) {
                vector->cancel(doc);
            }
            doc.control = control;
            return vectorstatus(status);
        }
    }
    doc.control = control;
    return Idecore->Ok;
}
