# Copyright (c) 2026 bhgv
# EN: Encode authored SVG geometry and nonzero fills for the scene linker.
# RU: Кодировать геометрию SVG и ненулевую заливку для линкера сцен.


# EN: Add one shape with its original paint and winding to the plan dictionary.
# RU: Добавить фигуру с исходным оформлением и правилом заливки в словарь плана.
swlplanshape(plan: ref ScenePlan, id: int, shape: ref Shape)
{
    path := svggeometry(shape);
    plan.definitions = swlshape(id, shape, path) :: plan.definitions;
}


# EN: Write one SWL shape with the native paint and path representation.
# RU: Записать контур SWL со штатным оформлением и представлением пути.
swlshape(id: int, shape: ref Shape, path: string): string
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
    if (shape.fill) {
        for (i := 1; i < len shape.nodes; i++) {
            if (shape.nodes[i].verb == Move) {
                code = "W ";
                break;
            }
        }
    }
    result := code + string id + " " + string fill + " " + string filla + " " + string gradient + " " +
        string stroke + " " + string strokea + " " + string shape.width + " ";
    return result + path + ";\n";
}
