# Copyright (c) 2026 bhgv
# EN: Read and write canonical SVG snapshots with editable path metadata.
# RU: Читать и записывать канонические снимки SVG с данными редактируемых путей.


# Produce deterministic SVG using the same generic commands as actual MovieClip
# presentation. The result owns its text and references no external resources.
svg(doc: ref Document): string
{
    if (doc.project != "") {
        return doc.project;
    }
    codec := load Uibridge Uibridge->PATH;
    if (codec == nil) {
        return "";
    }
    result := "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1000\" height=\"600\" viewBox=\"0 0 1000 600\">\n";
    for (i := 0; i < len doc.shapes; i++) {
        shape := doc.shapes[i];
        if (shape.raster != nil) {
            result += rasterimage(shape.raster);
            continue;
        }
        encoded := codec->hexword(shape.color);
        color := "#" + encoded[2:];
        fill := "none";
        if (shape.fill) {
            fill = color;
        }
        stroke := "none";
        thickness := "";
        if (shape.width != 0) {
            stroke = color;
            thickness = " stroke-width=\"" + string shape.width + "\"";
        }
        if (len shape.paint == 4) {
            thickness += " data-flashvm-painted=\"1\"";
            if (shape.width) {
                stroke = "#" + codec->hexword(shape.paint[0])[2:];
            }
            if (shape.paint[1] != 100) {
                thickness += sysopacity("fill", shape.paint[1]);
            }
            if (shape.paint[2] != 100) {
                thickness += sysopacity("stroke", shape.paint[2]);
            }
            if (shape.fill && shape.paint[3] >= 0) {
                id := "flashvm:fill" + string i;
                end := "#" + codec->hexword(shape.paint[3])[2:];
                result += "<defs><linearGradient id=\"" + id + "\"><stop offset=\"0\" stop-color=\"" +
                    color + "\"/><stop offset=\"1\" stop-color=\"" + end + "\"/></linearGradient></defs>\n";
                fill = "url(#" + id + ")";
            }
        }
        if (len shape.joins == len shape.nodes) {
            modes := array[len shape.joins] of byte;
            for (part := 0; part < len modes; part++) {
                modes[part] = byte ('0'+shape.joins[part]);
            }
            thickness += " data-flashvm-joins=\"" + string modes + "\"";
        }
        if (shape.objectid != "") {
            thickness += " id=\"" + shape.objectid + "\"";
        }
        result += "  <path fill=\"" + fill + "\" stroke=\"" + stroke + "\"" + thickness + " d=\"";
        result += svggeometry(shape);
        result += "\"/>\n";
    }
    return result + "</svg>\n";
}


# EN: Share the canonical path spelling with the scene writer.
# RU: Использовать то же каноническое описание контура в записи сцены.
svggeometry(shape: ref Shape): string
{
    result := "";
    for (j := 0; j < len shape.nodes; j++) {
        n := shape.nodes[j];
        if (n.verb == Close) {
            result += "Z ";
        } else {
            if (n.verb == Move) {
                result += "M ";
            } else if (n.verb == Segment) {
                result += "L ";
            } else if (n.verb == Cubic) {
                result += "C " + string n.cx + " " + string n.cy + " " +
                    string n.c2x + " " + string n.c2y + " ";
            } else {
                result += "Q " + string n.cx + " " + string n.cy + " ";
            }
            result += string n.x + " " + string n.y + " ";
        }
    }
    return result;
}


# EN: Read canonical scenes first, then normalize supported standalone SVG.
# RU: Прочитать каноническую сцену либо нормализовать поддерживаемый обычный SVG.
parse(text: string): (int, ref Document)
{
    if (len text > MaxSVG || len array of byte text > MaxSVG) {
        return (Limit, nil);
    }
    (status, doc) := parsecanonical(text);
    if (status == Invalid) {
        return svgimport(text);
    }
    return (status, doc);
}


# EN: Preserve the canonical document and metadata validation route.
# RU: Сохранить каноническое чтение документа и проверку его метаданных.
parsecanonical(text: string): (int, ref Document)
{
    r := ref Reader(text, 0, 0);
    if (len text != 0 && text[0] == 16rfeff) {
        r.at++;
    }
    space(r);
    first := r.at;
    (root, attrs, short) := tag(r);
    if (root == "?xml") {
        if (first + 5 > len text || text[first:first+5] != "<?xml" || !short ||
            len attrs < 2 || attrs[0] != "version" || attrs[1] != "1.0") {
            return (Invalid, nil);
        }
        for (i := 0; i < len attrs; i += 2) {
            key := attrs[i];
            value := attrs[i+1];
            if ((key == "encoding" && (i != 2 || (value != "UTF-8" && value != "utf-8"))) ||
                (key == "standalone" && ((value != "yes" && value != "no") ||
                 (i != 2 && i != 4))) ||
                (key != "version" && key != "encoding" && key != "standalone")) {
                return (Invalid, nil);
            }
        }
        (root, attrs, short) = tag(r);
    }
    if (r.bad || root != "svg") {
        return (Invalid, nil);
    }
    for (i := 0; i < len attrs; i += 2) {
        key := attrs[i];
        if ((key == "xmlns" && attrs[i+1] != "http://www.w3.org/2000/svg") ||
            (key == "width" && integer(attrs[i+1], r) != 1000) ||
            (key == "height" && integer(attrs[i+1], r) != 600) ||
            (key == "viewBox" && !canvasbox(attrs[i+1], r)) ||
            (key != "xmlns" && key != "width" && key != "height" && key != "viewBox")) {
            return (Invalid, nil);
        }
    }
    if (r.bad) {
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
    storage := array[MaxShapes] of ref Shape;
    names := array[2*MaxShapes] of string;
    gradients := array[MaxShapes] of ref Gradient;
    gradientcount := 0;
    known := 0;
    count := 0;
    objects := 0;
    project := 0;
    group := 0;
    groups := 0;
    total := 0;
    for (;;) {
        (label, values, selfclose) := tag(r);
        if (r.bad) {
            return (Invalid, nil);
        }
        if (label == "/svg") {
            xmlspace(r);
            if (r.bad || group || len values != 0 || selfclose || r.at != len text) {
                return (Invalid, nil);
            }
            doc.shapes = storage[0:count];
            if (project) {
                doc.project = text;
            }
            return (Ok, doc);
        }
        if (label == "metadata" && !selfclose && !objects && !project) {
            (accepted, rows) := readscene(r, values, scenepaths(doc));
            if (!accepted) {
                return (Invalid, nil);
            }
            project = 1;
            doc.scene = rows;
            continue;
        }
        if (label == "defs" && !selfclose && !len values) {
            gradient := paintdefinition(r);
            if (gradient == nil || gradientcount == len gradients) {
                return (Invalid, nil);
            }
            for (i = 0; i < gradientcount; i++) {
                if (gradient.id == gradients[i].id) {
                    return (Invalid, nil);
                }
            }
            gradients[gradientcount++] = gradient;
            continue;
        }
        if (project && label == "/g") {
            if (!group || group == objects+1 || len values || selfclose) {
                return (Invalid, nil);
            }
            group = 0;
            continue;
        }
        if (objects == MaxShapes || known == len names) {
            return (Limit, nil);
        }
        object := attribute(values, "id", "");
        for (i = 0; i < len values; i += 2) {
            if (values[i] == "id" && !validobjectid(object)) {
                return (Invalid, nil);
            }
        }
        for (i = 0; i < known && object != ""; i++) {
            if (names[i] == object) {
                return (Invalid, nil);
            }
        }
        names[known++] = object;
        if (project && label == "g") {
            if (group || groups == MaxShapes || selfclose ||
                (len values != 0 && (len values != 2 || values[0] != "id"))) {
                return (Invalid, nil);
            }
            groups++;
            group = objects+1;
            continue;
        }
        objects++;
        if (project && label == "image" && selfclose) {
            if (!sceneimage(values, r) || r.bad) {
                return (Invalid, nil);
            }
            continue;
        }
        if (!selfclose || (label != "path" && label != "rect" && label != "ellipse" && label != "line")) {
            return (Invalid, nil);
        }
        if (count == MaxShapes) {
            return (Limit, nil);
        }
        allowed := "|fill|stroke|stroke-width|fill-opacity|stroke-opacity|data-flashvm-painted|id|";
        if (label == "path") {
            allowed += "d|data-flashvm-joins|";
        } else if (label == "rect") {
            allowed += "x|y|width|height|";
        } else if (label == "ellipse") {
            allowed += "cx|cy|rx|ry|";
        } else {
            allowed += "x1|y1|x2|y2|";
        }
        for (i = 0; i < len values; i += 2) {
            needle := "|" + values[i] + "|";
            found := 0;
            for (j := 0; j + len needle <= len allowed; j++) {
                if (allowed[j:j+len needle] == needle) {
                    found = 1;
                }
            }
            if (!found) {
                return (Invalid, nil);
            }
        }
        fill := attribute(values, "fill", "#000000");
        stroke := attribute(values, "stroke", "none");
        rgb := 0;
        linecolor := 0;
        wide := 0;
        gradient := -1;
        if (fill != "none") {
            (rgb, gradient) = paintfill(fill, gradients[0:gradientcount], r);
        }
        if (stroke != "none") {
            linecolor = colour(stroke, r);
            if (fill == "none") {
                rgb = linecolor;
            }
            wide = integer(attribute(values, "stroke-width", "1"), r);
            if (wide < 1 || wide > 32) {
                r.bad = 1;
            }
        } else if (attribute(values, "stroke-width", "") != "") {
            r.bad = 1;
        }
        if (fill == "none" && stroke == "none") {
            r.bad = 1;
        }
        flag := attribute(values, "data-flashvm-painted", "");
        if (flag != "" && flag != "1") {
            return (Invalid, nil);
        }
        opacity := paintopacity(attribute(values, "fill-opacity", "1"), r);
        lineopacity := paintopacity(attribute(values, "stroke-opacity", "1"), r);
        paint: array of int;
        if (gradient >= 0 || opacity != 100 || lineopacity != 100 || flag != "" ||
            (fill != "none" && wide && linecolor != rgb)) {
            paint = array[] of {linecolor, opacity, lineopacity, gradient};
        }
        nodes: array of Node;
        if (label == "path") {
            nodes = pathdata(attribute(values, "d", ""), r);
        } else {
            a, b: Point;
            tool := Rectangle;
            if (label == "rect") {
                a = Point(integer(attribute(values, "x", "0"), r), integer(attribute(values, "y", "0"), r));
                b = Point(a.x + integer(attribute(values, "width", ""), r), a.y + integer(attribute(values, "height", ""), r));
            } else if (label == "ellipse") {
                tool = Ellipse;
                x := integer(attribute(values, "cx", ""), r);
                y := integer(attribute(values, "cy", ""), r);
                rx := integer(attribute(values, "rx", ""), r);
                ry := integer(attribute(values, "ry", ""), r);
                a = Point(x - rx, y - ry);
                b = Point(x + rx, y + ry);
            } else {
                tool = Line;
                a = Point(integer(attribute(values, "x1", ""), r), integer(attribute(values, "y1", ""), r));
                b = Point(integer(attribute(values, "x2", ""), r), integer(attribute(values, "y2", ""), r));
            }
            if (!pointok(a.x, a.y) || !pointok(b.x, b.y)) {
                r.bad = 1;
            }
            nodes = figure(tool, a, b);
        }
        if (r.bad) {
            return (Invalid, nil);
        }
        total += len nodes;
        if (total > MaxTotal) {
            return (Limit, nil);
        }
        modes := attribute(values,"data-flashvm-joins","");
        joins: array of int;
        if (modes != "") {
            if (len modes != len nodes) {
                return (Invalid,nil);
            }
            joins = array[len nodes] of int;
            for (part := 0; part < len modes; part++) {
                if (modes[part] < '0' || modes[part] > '2' ||
                    (nodes[part].verb == Close && modes[part] != '0')) {
                    return (Invalid,nil);
                }
                joins[part] = modes[part]-'0';
            }
        }
        storage[count++] = ref Shape(rgb, wide, fill != "none", nodes, nil, 0, joins, object, paint, nil);
    }
}
