# Copyright (c) 2026 bhgv
# EN: Resolve one authored instance to the projected paths in the selected exposure.
# RU: Сопоставить авторский экземпляр с контурами выбранной экспозиции.


# EN: Carry the checked instance chain and collect its projected leaves.
# RU: Нести цепочку экземпляра и собирать её развёрнутые контуры.
BoundMark: adt {
    chain: array of string; # Root placement followed by descendants / корневой экземпляр и потомки.
    layer: int;            # One-based root layer of the match / номер корневого слоя.
    paths: list of ref Shape; # Leaves borrowed from the new projection / контуры нового снимка.
};


# EN: Capture the layer, key and placement order to distinguish identical siblings.
# Use the authored quad to check identity when there is no instance name.
# RU: Сохранить слой, ключ и порядок размещения, чтобы различать одинаковые экземпляры.
# Для безымянного экземпляра сверять также авторскую рамку.
placementcode(layer: string, key, ordinal: int, fields: list of string): string
{
    name := hd fields;
    code := layer + "|" + string key + "|" + string ordinal + "|" + hd tl fields + "|" + name;
    if (name == "~") {
        code += "|" + hd tl tl tl tl tl tl fields;
    }
    return code;
}


# EN: Project and select a captured instance in one pass on the pane owner.
# Return the exposure and matched layer. Missing instances leave no selection.
# RU: Показать кадр и выделить экземпляр за один проход у владельца окна.
# Вернуть экспозицию и слой. Если экземпляр исчез, оставить кадр без выделения.
showboundplacement(doc: ref Document, frame, mixed: int, location: string): (int, string, int)
{
    sys := load Sys Sys->PATH;
    (count, steps) := sys->tokenize(location, "\n");
    if (count < 1 || count > SceneSlots) {
        return (0, "", 0);
    }
    mark := ref BoundMark(array[count] of string, 0, nil);
    for (i := 0; steps != nil; steps = tl steps) {
        mark.chain[i++] = hd steps;
    }
    (extent, label, paths) := projectexposure(doc, frame, mixed, mark);
    if (!extent) {
        return (0, "", 0);
    }
    doc.shapes = paths;
    doc.presentation = nil;
    chosen := array[len paths] of {* => 0};
    # EN/RU: Collected leaves are in reverse paint order / контуры идут от верхнего к нижнему.
    leaf := mark.paths;
    for (index := len paths - 1; index >= 0 && leaf != nil; index--) {
        if (paths[index] == hd leaf) {
            chosen[index] = 1;
            leaf = tl leaf;
        }
    }
    if (adoptselection(doc, paths, chosen) != Ok || mark.paths == nil) {
        doc.selection = nil;
        return (extent, label, 0);
    }
    doc.tool = Select;
    return (extent, label, mark.layer);
}
