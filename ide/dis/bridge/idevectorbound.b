# Copyright (c) 2026 bhgv
# EN: Resolve one authored instance to the projected paths in the selected exposure.
# RU: Сопоставить авторский экземпляр с контурами выбранной экспозиции.


# EN: Carry the checked instance chain and collect its projected leaves.
# RU: Нести цепочку экземпляра и собирать её развёрнутые контуры.
BoundMark: adt {
    chain: array of string; # Root placement followed by descendants / корневой экземпляр и потомки.
    layer: int;            # One-based root layer of the match / номер корневого слоя.
    paths: list of ref Shape; # Leaves borrowed from the new projection / контуры нового снимка.
    omit: int;                # Omit the matched placement from the painter / пропустить найденный экземпляр при отрисовке.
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
    mark := ref BoundMark(array[count] of string, 0, nil, 0);
    for (i := 0; steps != nil; steps = tl steps) {
        mark.chain[i++] = hd steps;
    }
    (extent, label, paths) := projectexposure(doc, frame, frame-1, mixed, mark);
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


# EN: Pick the clip at x/y in frame, return its local-to-parent affine and child
# exposure with a paint-ordered copy of the surrounding artwork. The supplied
# pane-owned document keeps its scene, displayed shapes, and history.
# RU: Найти клип в x/y кадра frame. Вернуть его матрицу клип → родитель, номер
# дочернего кадра и копию внешнего рисунка в порядке отрисовки. Сцена, фигуры
# и история документа остаются у окна.
scopeprojection(doc: ref Document, frame, age, x, y, exterior: int): (int, int, int, array of real, array of ref Shape)
{
    if (doc == nil || doc.scene == "" || x < 0 || x > 1000 || y < 0 || y > 600 ||
        frame < 1 || frame > SceneFrames || age < frame-1) {
        return (0, 0, 0, nil, nil);
    }
    sys := load Sys Sys->PATH;
    (nil, rows) := sys->tokenize(doc.scene, "\n");
    cache := scenepaths(doc);
    (valid, root, assets) := scrubassets(sys, rows, cache);
    if (!valid) {
        return (0, 0, 0, nil, nil);
    }
    hit := scenescopehit(sys, root, assets, frame, age, x, y, cache);
    if (hit == nil || !hit.slot || !registeredclip(sys, rows, hit.slot)) {
        return (0, 0, 0, nil, nil);
    }
    asset := assets[hit.slot-1];
    childframe := 1 + hit.age % asset.extent;
    affine := scrubmatrix(asset, hit.quad);
    if (!exterior || affine.a*affine.d == affine.b*affine.c) {
        return (hit.slot, childframe, hit.age, nil, nil);
    }
    mark := ref BoundMark(array[] of {placementcode(hit.layername, hit.key, hit.ordinal, hit.fields)}, 0, nil, 1);
    identity := SvgMatrix(1.0, 0.0, 0.0, 1.0, 0.0, 0.0);
    (extent, nil, paths) := scrubtimeline(sys, root, assets, frame, age, identity, 0, nil, 1, cache, mark);
    if (!extent || !mark.layer) {
        return (hit.slot, childframe, hit.age, nil, nil);
    }
    return (hit.slot, childframe, hit.age, array[] of {affine.a, affine.b, affine.c, affine.d, affine.x, affine.y}, paths);
}
