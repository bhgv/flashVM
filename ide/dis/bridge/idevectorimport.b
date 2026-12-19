# Copyright (c) 2026 bhgv
# EN: Normalize ordinary SVG geometry into the editor's fixed logical page.
# RU: Нормализовать обычную геометрию SVG в логический лист редактора.

SvgStyle: adt {
    fill: string;         # Inherited SVG fill.
    stroke: string;       # Inherited SVG stroke.
    width: string;        # Inherited width in SVG coordinates.
    fillalpha: string;    # Inherited fill opacity as a fraction.
    strokealpha: string;  # Inherited stroke opacity as a fraction.
    matrix: SvgMatrix;    # Complete inherited transform to logical page units.
};


# EN: Fit the supplied SVG viewBox into the editor's page without skew.
# RU: Вписать viewBox SVG в лист редактора без искажения пропорций.
svgviewport(attrs: array of string, r: ref Reader): SvgMatrix
{
    x := 0.0;
    y := 0.0;
    w := 1000.0;
    h := 600.0;
    if (attribute(attrs, "viewBox", "") != "") {
        view := ref Reader(attribute(attrs, "viewBox", ""), 0, 0);
        x = svgreal(view);
        y = svgreal(view);
        w = svgreal(view);
        h = svgreal(view);
        space(view);
        if (view.bad || view.at != len view.text) {
            r.bad = 1;
        }
    } else {
        w = svgvalue(attribute(attrs, "width", "1000"), r);
        h = svgvalue(attribute(attrs, "height", "600"), r);
    }
    if (!(w >= 0.001 && h >= 0.001)) {
        r.bad = 1;
        return SvgMatrix(1.0, 0.0, 0.0, 1.0, 0.0, 0.0);
    }
    scale := 1000.0/w;
    if (600.0/h < scale) {
        scale = 600.0/h;
    }
    return SvgMatrix(scale, 0.0, 0.0, scale, (1000.0-w*scale)*0.5-x*scale, (600.0-h*scale)*0.5-y*scale);
}


# EN: Check a bounded whitelist for the element. Do not retain unsupported
# graphics as an apparently successful import.
# RU: Проверить ограниченный список атрибутов элемента. Неподдерживаемая
# графика не должна исчезнуть при успешном импорте.
svgattributes(label: string, attrs: array of string): int
{
    allowed := "|id|fill|stroke|stroke-width|fill-opacity|stroke-opacity|transform|";
    if (label == "svg") {
        allowed += "xmlns|width|height|viewBox|version|";
    } else if (label == "path") {
        allowed += "d|";
    } else if (label == "rect") {
        allowed += "x|y|width|height|";
    } else if (label == "ellipse") {
        allowed += "cx|cy|rx|ry|";
    } else if (label == "circle") {
        allowed += "cx|cy|r|";
    } else if (label == "line") {
        allowed += "x1|y1|x2|y2|";
    } else if (label == "polygon" || label == "polyline") {
        allowed += "points|";
    } else if (label != "g") {
        return 0;
    }
    for (i := 0; i < len attrs; i += 2) {
        key := "|"+attrs[i]+"|";
        found := 0;
        for (j := 0; j+len key <= len allowed && !found; j++) {
            found = allowed[j:j+len key] == key;
        }
        if (!found) {
            return 0;
        }
    }
    return 1;
}


# EN: Inherit the parent's paint and apply this element's own transform.
# RU: Унаследовать оформление и применить преобразование элемента.
svginherit(parent: SvgStyle, attrs: array of string, math: Math, r: ref Reader): SvgStyle
{
    return SvgStyle(attribute(attrs, "fill", parent.fill), attribute(attrs, "stroke", parent.stroke),
        attribute(attrs, "stroke-width", parent.width), attribute(attrs, "fill-opacity", parent.fillalpha),
        attribute(attrs, "stroke-opacity", parent.strokealpha),
        svgtransform(attribute(attrs, "transform", ""), parent.matrix, math, r));
}


# EN: Convert a supported element and its resolved paint into an immutable shape.
# RU: Преобразовать элемент и вычисленное оформление в неизменяемую фигуру.
svgimportshape(label: string, attrs: array of string, style: SvgStyle, math: Math, r: ref Reader): ref Shape
{
    nodes: array of Node;
    if (label == "path") {
        nodes = svgreadpath(attribute(attrs, "d", ""), style.matrix, math, r);
    } else {
        nodes = svgprimitive(label, attrs, style.matrix, r);
    }
    id := attribute(attrs, "id", "");
    if (r.bad || len nodes < 2 || (id != "" && !validobjectid(id))) {
        return nil;
    }
    fill := style.fill != "none";
    stroke := style.stroke != "none";
    if (!fill && !stroke) {
        return nil;
    }
    ink := 0;
    color := 0;
    wide := 0;
    if (stroke) {
        ink = colour(style.stroke, r);
        m := style.matrix;
        determinant := m.a*m.d-m.b*m.c;
        if (determinant < 0.0) {
            determinant = -determinant;
        }
        width := svgvalue(style.width, r)*math->sqrt(determinant);
        if (!(width > 0.0 && width <= 32.5)) {
            return nil;
        }
        wide = int width;
        if (!wide) {
            wide = 1;
        }
        color = ink;
    }
    if (fill) {
        color = colour(style.fill, r);
    }
    opacity := paintopacity(style.fillalpha, r);
    lineopacity := paintopacity(style.strokealpha, r);
    if (r.bad) {
        return nil;
    }
    paint := array[] of {ink, opacity, lineopacity, -1};
    return ref Shape(color, wide, fill, nodes, nil, 0, nil, id, paint, nil);
}


# EN: Accept an ordinary SVG with nested groups and real geometry. The
# canonical scene parser separately owns SVGs with editable scene metadata.
# RU: Принять обычный SVG с вложенными группами и вещественной геометрией.
# Файлы с метаданными сцены разбирает канонический редактор.
svgimport(text: string): (int, ref Document)
{
    math := load Math Math->PATH;
    if (math == nil) {
        return (Invalid, nil);
    }
    r := ref Reader(text, 0, 0);
    if (len text && text[0] == 16rfeff) {
        r.at++;
    }
    space(r);
    first := r.at;
    (root, attrs, short) := tag(r);
    if (root == "?xml" && short && first+5 <= len text && text[first:first+5] == "<?xml" &&
        attribute(attrs, "version", "") == "1.0" &&
        attribute(attrs, "encoding", "UTF-8") == "UTF-8" && len attrs <= 4) {
        (root, attrs, short) = tag(r);
    }
    if (r.bad || root != "svg" || !svgattributes(root, attrs) ||
        attribute(attrs, "xmlns", "http://www.w3.org/2000/svg") != "http://www.w3.org/2000/svg") {
        return (Invalid, nil);
    }
    doc := create();
    if (short) {
        xmlspace(r);
        if (r.bad || r.at != len text) {
            return (Invalid, nil);
        }
        return (Ok, doc);
    }
    style := SvgStyle("#000000", "none", "1", "1", "1", svgviewport(attrs, r));
    styles := array[16] of SvgStyle;
    styles[0] = svginherit(style, attrs, math, r);
    depth := 0;
    count := 0;
    total := 0;
    shapes := array[MaxShapes] of ref Shape;
    for (;;) {
        (label, values, leaf) := tag(r);
        if (r.bad) {
            return (Invalid, nil);
        }
        if (label == "/svg" && !depth && !len values && !leaf) {
            xmlspace(r);
            if (r.bad || r.at != len text) {
                return (Invalid, nil);
            }
            doc.shapes = shapes[0:count];
            return (Ok, doc);
        }
        if (label == "/g" && depth && !len values && !leaf) {
            depth--;
            continue;
        }
        if (label == "svg" || !svgattributes(label, values)) {
            return (Invalid, nil);
        }
        style = svginherit(styles[depth], values, math, r);
        if (label == "g") {
            if (!leaf) {
                if (depth+1 == len styles) {
                    return (Limit, nil);
                }
                styles[++depth] = style;
            }
            continue;
        }
        if (!leaf) {
            return (Invalid, nil);
        }
        if (count == MaxShapes) {
            return (Limit, nil);
        }
        shape := svgimportshape(label, values, style, math, r);
        if (shape == nil || r.bad) {
            return (Invalid, nil);
        }
        for (i := 0; i < count && shape.objectid != ""; i++) {
            if (shapes[i].objectid == shape.objectid) {
                return (Invalid, nil);
            }
        }
        total += len shape.nodes;
        if (total > MaxTotal) {
            return (Limit, nil);
        }
        shapes[count++] = shape;
    }
}
