# Copyright (c) 2026 bhgv
# EN: Select a compiler location through the current editor document owner.
# RU: Выбор позиции компилятора через владельца текущего редактора.


# EN: Admit request against the borrowed current snapshot and exclusive input
# state. Check included text and map UTF-8 bytes through the document owner.
# Return its status and one absolute mark, or nil on refusal.
# RU: Проверить request по снимку и состоянию ввода. Проверить текст include,
# преобразовать байты UTF-8 у владельца документа. Вернуть статус и абсолютное
# выделение либо nil при отказе.
markdiagnostic(core: Idecore, policy: Ideinput, document: chan of Idecore->Request,
    current: Idecore->Reply, state: ref Ideinput->State, request: Request): (int, ref Annotation)
{
    event := request.event;
    if (event.kind != Uibridge->Request || event.flags != current.revision ||
        (event.id >= 2 && event.text != current.text)) {
        return (core->Conflict, nil);
    }
    if (request.text == "") {
        return (core->Invalid, nil);
    }
    line := event.code;
    first := 0;
    last := 0;
    if (event.id == 3) {
        if (event.first < 0 || event.first >= core->MaxRevision || event.second >= core->MaxRevision) {
            return (core->Invalid, nil);
        }
        first = policy->locate(current.text, line, event.first + 1);
        if (first < 0) {
            return (core->RangeError, nil);
        }
        last = first;
        if (event.second > event.first) {
            last = policy->locate(current.text, line, event.second + 1);
        }
        if (last == first) {
            while (last < len current.text && current.text[last] != '\n' && current.text[last] != '\r') {
                last++;
            }
        }
    } else if (event.first >= 0) {
        if (event.second < 0 || event.first > core->MaxRevision - event.second) {
            return (core->Invalid, nil);
        }
        replies := chan of Idecore->Reply;
        document <-= Idecore->Request(1, core->Utf8Span, current.revision,
            event.first, event.first + event.second, "", "", replies);
        span := <-replies;
        if (span.status != core->Ok || (event.id == 2 && line > 0 && span.line != line)) {
            return (core->RangeError, nil);
        }
        (first, last, line) = (span.offset, span.selection_end, span.line);
        if (first == last && first < len current.text && current.text[first] != '\n' && current.text[first] != '\r') {
            last++;
        }
    } else if (line > 0) {
        first = policy->locate(current.text, line, 1);
        if (first < 0) {
            return (core->RangeError, nil);
        }
        last = first;
        while (last < len current.text && current.text[last] != '\n' && current.text[last] != '\r') {
            last++;
        }
    } else {
        first = state.caret;
        last = first;
    }
    if (!policy->select(state, current, first, last)) {
        return (core->Conflict, nil);
    }
    note := request.text;
    if (len note > 240) {
        note = note[:239] + "…";
    }
    for (point := 0; point < len note; point++) {
        if (note[point] < 32 || note[point] == 127) {
            note[point] = ' ';
        }
    }
    return (core->Ok, ref Annotation(note, line, first, last, 0));
}


# EN: Clip the absolute mark to the borrowed viewport at start with count
# scalars. The returned copy keeps the note visible if the span scrolls away.
# RU: Ограничить выделение областью из count символов с позиции start.
# Копия сохраняет сообщение, когда выделение уходит за границы.
projectdiagnostic(mark: ref Annotation, start, count: int): ref Annotation
{
    if (mark == nil) {
        return nil;
    }
    first := mark.first - start;
    last := mark.last - start;
    if (last < 0 || first > count) {
        return ref Annotation(mark.note, mark.line, -1, -1, mark.serial);
    }
    if (first < 0) {
        first = 0;
    }
    if (last > count) {
        last = count;
    }
    return ref Annotation(mark.note, mark.line, first, last, mark.serial);
}
