# Copyright (c) 2026 bhgv
# EN: Check the drawing dock's paint and nib preferences in the shared SVG model.
# RU: Проверить цвета, режимы и форму кисти в общей модели SVG.

implement IdebrushModes;
include "sys.m";
include "idevector.m";

IdebrushModes: module
{
    init: fn(); # Isolated model regression entry.
};

sys: Sys; # Diagnostics / диагностика.
v: Idevector; # Production vector geometry / штатная геометрия.


# EN: Report the first visible geometry failure with a non-successful process.
# RU: Сообщить о первой ошибке геометрии и завершить проверку.
require(valid: int, label: string)
{
    if (!valid) {
        sys->print("FAIL brush modes: %s\n", label);
        raise "fail: brush modes";
    }
}


# EN: Make a page containing only the copied artwork under test.
# RU: Создать страницу с проверяемым рисунком.
page(art: string): ref Idevector->Document
{
    (status, doc) := v->parse("<svg width=\"1000\" height=\"600\">"+art+"</svg>");
    require(status == v->Ok, "open page");
    return doc;
}


# EN: Paint one horizontal brush drag and finish its private worker result.
# RU: Провести горизонтальный мазок и принять результат воркера.
stroke(doc: ref Idevector->Document, x, end, y: int)
{
    require(v->brushpoints(doc, array[] of {x+y*1001, end+y*1001}, 0) == v->Ok, "save geometric stroke");
}


# EN: Pick the visible fill at one logical point, preserving the document.
# RU: Найти видимую заливку в точке без изменения документа.
pixel(doc: ref Idevector->Document, x, y: int): int
{
    doc.tool = v->Select;
    doc.pickradius = 0.0;
    doc.edit = nil;
    doc.selection = nil;
    require(v->pointer(doc, 1, x, y) == v->Ok, "pick fill");
    chosen := doc.edit.selected;
    v->cancel(doc);
    if (chosen < 0) {
        return -1;
    }
    return doc.shapes[chosen].color;
}


# EN: Check paint colors, geometric clipping, and both square and round tips.
# RU: Проверить цвета, геометрическое отсечение и обе формы кисти.
init()
{
    sys = load Sys Sys->PATH;
    v = load Idevector Idevector->PATH;
    require(v != nil, "load model");
    seed := "<rect x=\"100\" y=\"100\" width=\"100\" height=\"100\" fill=\"#ff8800\"/>";
    behind := page(seed);
    behind.brushMode = 2;
    stroke(behind, 50, 250, 150);
    require(pixel(behind, 70, 150) == 16r245ac4 && pixel(behind, 150, 150) == 16rff8800 &&
        pixel(behind, 220, 150) == 16r245ac4, "Behind protects the original fill");
    require(v->history(behind, 0) && len behind.shapes == 1, "Behind is one Undo");

    inside := page(seed);
    inside.brushMode = 4;
    stroke(inside, 150, 250, 150);
    require(pixel(inside, 170, 150) == 16r245ac4 && pixel(inside, 220, 150) == -1, "Inside clips to its starting fill");

    fills := page("<path d=\"M 150 100 L 150 200\" stroke-width=\"12\" stroke=\"#ff8800\" fill=\"none\"/>");
    fills.brushMode = 1;
    stroke(fills, 100, 200, 150);
    require(pixel(fills, 130, 150) == 16r245ac4 && pixel(fills, 155, 150) != 16r245ac4 &&
        pixel(fills, 170, 150) == 16r245ac4, "Fills preserves the crossing line");

    square := v->create();
    square.brushTip = 1;
    square.width = 20;
    stroke(square, 100, 200, 100);
    require(pixel(square, 91, 91) == 16r245ac4 && pixel(square, 89, 91) == -1, "square corners remain square");
    round := v->create();
    round.width = 20;
    stroke(round, 100, 200, 100);
    require(pixel(round, 91, 91) == -1, "round tip removes the outer corner");

    figure := v->create();
    figure.tool = v->Rectangle;
    figure.fill = 1;
    figure.color = 16r0055cc;
    figure.strokeColor = 16raa2277;
    require(v->pointer(figure, 1, 100, 100) == v->Ok &&
        v->pointer(figure, 3, 250, 200) == v->Ok && figure.shapes[0].color == 16r0055cc &&
        figure.shapes[0].paint[0] == 16raa2277, "separate RGB values reach the shape");
    (status, loaded) := v->parse(v->svg(figure));
    require(status == v->Ok && v->svg(loaded) == v->svg(figure), "both RGB values survive SVG");
    sys->print("PASS drawing dock: paint modes, two nibs, independent RGB and Undo\n");
}
