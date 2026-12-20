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


# EN: Set authoring paint or apply an RGB24 color to the exact selected path.
# RU: Задать цвет инструмента или применить RGB24 к выбранному контуру.
vectorauthorpaint(vector: Idevector, doc: ref Idevector->Document, event: ref Uibridge->Message): int
{
    if (event.kind != Uibridge->Request || event.flags != doc.revision || len doc.points || event.text != "") {
        return Idecore->Conflict;
    }
    if (event.code == TransformSelection || event.code == TransformDuplicate) {
        if (event.first < 0 || event.second < 0 || event.first > 2000000 || event.second > 2000000) {
            return Idecore->Invalid;
        }
        return vectorstatus(vector->transformselection(doc, event.id, event.first-1000000,
            event.second-1000000, event.code == TransformDuplicate));
    }
    if (event.second) {
        return Idecore->Invalid;
    }
    value := event.first;
    if (event.code == DrawBrushTip) {
        if (value != 0 && value != 1) {
            return Idecore->Invalid;
        }
        doc.brushTip = value;
        return Idecore->Ok;
    }
    if (event.code == DrawBrushMode) {
        if (value < 0 || value > 4) {
            return Idecore->Invalid;
        }
        doc.brushMode = value;
        return Idecore->Ok;
    }
    if (value < 0 || value > 16rffffff) {
        return Idecore->Invalid;
    }
    vector->finish(doc);
    if (event.code == DrawSwapColors) {
        if (doc.strokeColor >= 0) {
            (doc.color, doc.strokeColor) = (doc.strokeColor, doc.color);
        }
    } else if (event.code == DrawDefaultColors) {
        doc.color = 16rffffff;
        doc.strokeColor = 0;
    } else {
        stroke := event.code == DrawStrokeColor;
        if (vector->selectedpaint(doc) != nil) {
            return vectorstatus(vector->paintcolor(doc, stroke, value));
        }
        if (stroke) {
            doc.strokeColor = value;
        } else {
            if (doc.strokeColor < 0) {
                doc.strokeColor = doc.color;
            }
            doc.color = value;
            if (doc.tool == vector->Brush && doc.brushMode == 3) {
                doc.tool = vector->Select;
                if (vector->selectedpaint(doc) != nil) {
                    status := vectorstatus(vector->paintcolor(doc, 0, value));
                    doc.tool = vector->Brush;
                    return status;
                }
                doc.tool = vector->Brush;
            }
        }
    }
    return Idecore->Ok;
}


# EN: Fence a paint submission by the selected contour and its document revision.
# RU: Проверить отправку оформления по выделенному контуру и ревизии документа.
vectorappearancecontrol(vector: Idevector, doc: ref Idevector->Document, event: ref Uibridge->Message): (int, string)
{
    if (event.kind != Uibridge->Request || event.flags != doc.revision) {
        return (Idecore->Conflict, "");
    }
    if (event.code == ReadAppearance || (event.code >= ReadBounds && event.code <= ReadIntersection)) {
        text := "";
        if (event.code == ReadAppearance) {
            text = vector->appearance(doc);
        } else {
            text = vector->geometryfield(doc, event.code - ReadBounds);
        }
        if (text == "") {
            return (Idecore->Conflict, "");
        }
        if (event.code != ReadAppearance) {
            text = string doc.edit.selected + "|" + string doc.revision + "|" + string len doc.shapes + "|" + text;
        }
        return (Idecore->Ok, text);
    }
    if (event.code == ApplyAppearance && doc.selection != nil && doc.selection.source == doc.shapes) {
        return (vectorstatus(vector->applyappearance(doc, event.text)), "");
    }
    if (doc.edit == nil || doc.edit.selected != event.first) {
        return (Idecore->Conflict, "");
    }
    if (event.code >= ApplyBounds && event.code <= ApplyIntersection) {
        return (vectorstatus(vector->applygeometry(doc, event.code - ApplyBounds, event.text)), "");
    }
    return (vectorstatus(vector->applyappearance(doc, event.text)), "");
}

# Apply one copied authoring key to a borrowed pane-owned document. Tool/style
# changes require an idle gesture and do not alter source, history or saved state.
# Used by explicit Key and asynchronous/batched SDL Text input; no UI/I/O occurs.
vectorstyle(vector: Idevector, doc: ref Idevector->Document, key: int)
{
    if (len doc.points != 0) {
        return;
    }
    if (key == 66 || key == 80 || key == 82 || key == 69 || key == 76 || (key >= 49 && key <= 54)) {
        vector->finish(doc);
    }
    if (key == 86 || key == 78) {
        vector->finish(doc);
        doc.tool = vector->Select;
        if (key == 78) {
            doc.tool = vector->Nodes;
        }
    } else if (key == 66) {
        doc.tool = vector->Brush;
    } else if (key == 80) {
        doc.tool = vector->Pen;
    } else if (key == 82) {
        doc.tool = vector->Rectangle;
    } else if (key == 69) {
        doc.tool = vector->Ellipse;
    } else if (key == 76) {
        doc.tool = vector->Line;
    } else if (key == 70) {
        doc.fill = !doc.fill;
    } else if (key >= 49 && key <= 54) {
        doc.color = vectorcolor(key - 49);
    } else if ((key == 187 || key == 107) && doc.width < 32) {
        doc.width++;
    } else if ((key == 189 || key == 109) && doc.width > 1) {
        doc.width--;
    }
}
