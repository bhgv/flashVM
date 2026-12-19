# Copyright (c) 2026 bhgv
# EN: Copy portable SVG stroke colors and opacity alongside immutable vector geometry.
# RU: Передавать цвета штриха и прозрачность SVG вместе с неизменяемой геометрией.


# EN: Copy one sixteen-character paint record per owner path when any path uses separate paint.
# Records carry stroke RGB, two opacity percentages and the optional second gradient RGB.
# RU: При раздельном оформлении передать шестнадцать символов на каждый контур.
# Запись содержит RGB штриха, два процента прозрачности и необязательный RGB конца градиента.
vectorpaint(codec: Uibridge, shapes: array of ref Idevector->Shape): string
{
    present := 0;
    for (index := 0; index < len shapes && !present; index++) {
        present = len shapes[index].paint == 4;
    }
    if (!present) {
        return "";
    }
    result := "";
    for (cursor := 0; cursor < len shapes; cursor++) {
        shape := shapes[cursor];
        if (len shape.paint == 4) {
            end := "------";
            if (shape.paint[3] >= 0) {
                end = codec->hexword(shape.paint[3])[2:];
            }
            result += codec->hexword(shape.paint[0])[2:] +
                codec->hexword(shape.paint[1])[6:] + codec->hexword(shape.paint[2])[6:] + end;
        } else {
            result += "----------------";
        }
    }
    return result;
}


# EN: Report the selected fill and stroke percentages. FF indicates absent paint.
# RU: Передать проценты прозрачности заливки и штриха. FF означает отсутствие краски.
selectedopacity(codec: Uibridge, shape: ref Idevector->Shape): string
{
    fill := 255;
    stroke := 255;
    if (shape.fill) {
        fill = 100;
        if (len shape.paint == 4) {
            fill = shape.paint[1];
        }
    }
    if (shape.width) {
        stroke = 100;
        if (len shape.paint == 4) {
            stroke = shape.paint[2];
        }
    }
    return "s" + codec->hexword(fill)[6:] + codec->hexword(stroke)[6:];
}


# EN: Map a verified stock palette index to its RGB24 color.
# RU: Преобразовать проверенный индекс штатной палитры в цвет RGB24.
vectorcolor(index: int): int
{
    palette := array[] of {16r245ac4, 16re04444, 16r229955, 16rf0b323, 16r222222, 16r9933bb};
    return palette[index];
}


# EN: Fence a paint submission by the selected contour and its document revision.
# RU: Проверить отправку оформления по выделенному контуру и ревизии документа.
vectorappearancecontrol(vector: Idevector, doc: ref Idevector->Document, event: ref Uibridge->Message): (int, string)
{
    if (event.kind != Uibridge->Request || event.flags != doc.revision) {
        return (Idecore->Conflict, "");
    }
    if (event.code == ReadAppearance) {
        text := vector->appearance(doc);
        if (text == "") {
            return (Idecore->Conflict, "");
        }
        return (Idecore->Ok, text);
    }
    if (doc.edit == nil || doc.edit.selected != event.first) {
        return (Idecore->Conflict, "");
    }
    return (vectorstatus(vector->applyappearance(doc, event.text)), "");
}
