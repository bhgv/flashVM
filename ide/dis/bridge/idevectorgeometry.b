# Copyright (c) 2026 bhgv
# EN: Read selection bounds and validate copied AS3 results for one Undo entry.
# RU: Прочитать рамку выделения и принять проверенный результат AS3 за один шаг отмены.


# EN: Return the current hull or a one-based suggested second path for operation.
# RU: Вернуть текущую рамку или предлагаемый номер второго контура от единицы.
geometryfield(doc: ref Document, operation: int): string
{
    source := appearanceowner(doc);
    if (source == nil || source.raster != nil || operation < Bounds || operation > Intersection) {
        return "";
    }
    if (operation == Bounds) {
        (x, y, right, bottom) := pickbounds(doc.edit, source);
        return string x + "," + string y + "," + string (right-x) + "," + string (bottom-y);
    }
    for (i := len doc.shapes-1; i >= 0; i--) {
        other := doc.shapes[i];
        if (i != doc.edit.selected && other.fill && other.raster == nil) {
            return string (i+1);
        }
    }
    return "1";
}


# EN: Admit the copied AS3 result under the selection/revision fence of the pane.
# Zero mask keeps the original verbs and join modes. Boolean masks use bit i
# for path i and keep the bottom operand's ID, paint and stacking position.
# RU: Принять результат AS3 после проверки выделения и ревизии в окне.
# Нулевая маска сохраняет команды и стыки. Бит i выбирает контур i.
# Сохраняются имя, оформление и позиция нижнего операнда.
applygeometry(doc: ref Document, operation: int, text: string): int
{
    source := appearanceowner(doc);
    if (source == nil || source.raster != nil) {
        return Conflict;
    }
    codec := load Uibridge Uibridge->PATH;
    if (codec == nil || len text < 9 || len text > MaxNodes*40+8 ||
        operation < Bounds || operation > Intersection) {
        return Invalid;
    }
    (valid, mask) := codec->parseword(array of byte text[:8], 0);
    if (!valid || (len doc.shapes < 32 && (mask >> len doc.shapes) != 0)) {
        return Invalid;
    }
    first := doc.edit.selected;
    remaining := len doc.shapes;
    if (operation == Bounds) {
        if (mask != 0) {
            return Invalid;
        }
    } else {
        if (!(mask & (1 << first))) {
            return Invalid;
        }
        for (i := 0; i < len doc.shapes; i++) {
            if (mask & (1 << i)) {
                if (!doc.shapes[i].fill || doc.shapes[i].raster != nil) {
                    return Invalid;
                }
                if (i < first) {
                    first = i;
                }
                remaining--;
            }
        }
        if (remaining > len doc.shapes-2) {
            return Invalid;
        }
        source = doc.shapes[first];
    }
    reader := ref Reader("", 0, 0);
    nodes: array of Node;
    if (text[8:] != "-") {
        nodes = pathdata(text[8:], reader);
        if (reader.bad || nodes == nil) {
            return Invalid;
        }
    }
    if (operation == Bounds) {
        if (len nodes != len source.nodes) {
            return Invalid;
        }
        for (i := 0; i < len nodes; i++) {
            if (nodes[i].verb != source.nodes[i].verb) {
                return Invalid;
            }
        }
        if (text[8:] == svggeometry(source)) {
            return Ok;
        }
    } else if (nodes != nil) {
        remaining++;
    }
    updated := array[remaining] of ref Shape;
    at := 0;
    total := 0;
    target := -1;
    for (i := 0; i < len doc.shapes; i++) {
        if (i == first && nodes != nil) {
            shape := *source;
            shape.area = nil;
            shape.author = 0;
            shape.nodes = nodes;
            if (operation != Bounds) {
                shape.joins = nil;
            }
            updated[at] = ref shape;
            target = at;
        } else if (mask & (1 << i)) {
            continue;
        } else {
            updated[at] = doc.shapes[i];
        }
        total += len updated[at].nodes;
        at++;
    }
    if (total > MaxTotal) {
        return Limit;
    }
    return vectorreplace(doc, updated, target);
}
