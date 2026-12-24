# Copyright (c) 2026 bhgv
# EN: Encode authored SVG geometry and nonzero fills for the scene linker.
# RU: Кодировать геометрию SVG и ненулевую заливку для линкера сцен.


# EN: Add one shape with its original paint and winding to the plan dictionary.
# RU: Добавить фигуру с исходным оформлением и правилом заливки в словарь плана.
swlplanshape(plan: ref ScenePlan, id: int, shape: ref Shape)
{
    compound := 0;
    if (shape.fill) {
        for (i := 1; i < len shape.nodes; i++) {
            if (shape.nodes[i].verb == Move) {
                compound = 1;
                break;
            }
        }
    }
    plan.definitions = swlshape(id, shape, svggeometry(shape), compound) :: plan.definitions;
}


# EN: Write one SWL shape with the native paint and path representation.
# RU: Записать контур SWL со штатным оформлением и представлением пути.
swlshape(id: int, shape: ref Shape, path: string, compound: int): string
{
    fill := -1;
    stroke := -1;
    filla := 255;
    strokea := 255;
    gradient := -1;
    if (shape.fill) {
        fill = shape.color;
    }
    if (shape.width > 0) {
        stroke = shape.color;
    }
    if (shape.paint != nil) {
        stroke = shape.paint[0];
        filla = (shape.paint[1]*255+50)/100;
        strokea = (shape.paint[2]*255+50)/100;
        gradient = shape.paint[3];
    }
    code := "S ";
    if (shape.fill && compound) {
        code = "W ";
    }
    result := code + string id + " " + string fill + " " + string filla + " " + string gradient + " " +
        string stroke + " " + string strokea + " " + string shape.width + " ";
    return result + path + ";\n";
}


# EN: Add a direct shape from already validated scene fields. Let the native
# linker recognize its own path syntax before borrowing long source geometry.
# Legacy SVG spellings accepted by the editor still use the full node decoder.
# RU: Добавить контур из уже проверенных полей сцены. Перед передачей длинного
# исходника проверить синтаксис штатным линкером. Старые формы записи SVG,
# которые принимает редактор, по-прежнему проходят через полный разбор узлов.
swlplacedshape(sys: Sys, plan: ref ScenePlan, id: int, fields: list of string): int
{
    finish := tl tl tl fields;
    geometry := hd tl finish;
    if (len geometry >= 256 && plan.native != nil) {
        bytes := array of byte (geometry + " ;");
        (bounds, nil) := plan.native->scene(bytes, Fircompiler->SceneBounds);
        if (bounds != nil) {
            (valid, paint) := scrubpaint(sys, hd finish);
            if (!valid) {
                return 0;
            }
            shape := ref Shape(int hd fields, int hd tl fields, int hd tl tl fields, nil, nil, 0, nil, "", paint, nil);
            compound := 0;
            if (shape.fill) {
                start := pathspace(bytes, 0);
                (moves, nil) := sys->tokenize(geometry[start:], "M");
                compound = moves > 1;
            }
            plan.definitions = swlshape(id, shape, geometry + " ", compound) :: plan.definitions;
            return 1;
        }
    }
    art := scrubshape(sys, "", fields, nil);
    if (art == nil) {
        return 0;
    }
    swlplanshape(plan, id, art);
    return 1;
}
