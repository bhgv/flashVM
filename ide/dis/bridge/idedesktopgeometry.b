# Copyright (c) 2026 bhgv
# EN: Convert paired window size proposals to authoritative table geometry.
# RU: Преобразовывать предложения размеров окон в геометрию стола.


# EN: Map a visible root key to the shared stack namespace, or -1.
# RU: Сопоставить ключ корня с ячейкой общего порядка либо вернуть -1.
rootindex(key: int): int
{
    if (key >= 1 && key <= MaxWindows) {
        return key - 1;
    }
    if (key >= 13 && key <= 19) {
        return MaxWindows + key - 13;
    }
    if (key == 28) {
        return 2 * MaxWindows - 1;
    }
    return -1;
}


# EN: Convert the visible desktop rectangle to table pixels at the current pan, scroll and zoom.
# Match the AS preview from the top of the desktop to the bottom inset.
# RU: Перевести видимую область в пиксели стола с учётом сдвига, прокрутки и масштаба.
# Повторить границы предварительного разворота AS от верха стола до нижнего отступа.
maximizeintable(window: ref Window, width, height, pan, scroll, zoom, desired: int)
{
    window.maximized = desired;
    window.tablemax = desired;
    if (desired) {
        window.maxleft = 84 - pan * 100 / zoom;
        window.maxtop = scroll * 100 / zoom;
        fitmaximized(window, width, height, zoom);
    }
}


# EN: Refit the existing maximized pane at the current canvas size. If the
# table zoom requires an oversized local plane, place the pane in the viewport.
# RU: Вписать развёрнутое окно в текущий холст. Если масштаб стола требует
# слишком большого локального слоя, разместить окно в области просмотра.
fitmaximized(window: ref Window, width, height, zoom: int)
{
    wide := width - tools->RightWidth - 92;
    high := height - 12;
    if (window.tablemax) {
        if (wide * 100 / zoom <= MaxViewportExtent && high * 100 / zoom <= MaxViewportExtent) {
            window.maxwide = wide * 100 / zoom;
            window.maxhigh = high * 100 / zoom;
            return;
        }
        window.tablemax = 0;
        window.maxtop = 0;
        window.maxleft = 84;
    }
    window.maxwide = wide;
    window.maxhigh = high;
}


# EN: Commit an absolute table-root rectangle after a border drag.
# RU: Применить абсолютный прямоугольник корня после переноса границы.
resizewindow(window: ref Window, index, width, left, top, wide, high: int)
{
    if (window.root != 0) {
        index = window.root - 1;
    }
    (gridx, gridy, unusedwidth, unusedheight) := geometry(index, width);
    if (window.root != 0) {
        gridx = 96;
        gridy = Idetools->ShelfTop + index * 320;
    }
    window.maximized = 0;
    window.tablemax = 0;
    window.zoom = 100;
    window.manualwide = wide;
    window.manualhigh = high;
    move(window, left - gridx, top - gridy);
}

# EN: Place a draft over the exact scene body in the same display plane.
# RU: Поместить черновик поверх области сцены в той же плоскости.
placescopedwindow(windows: array of ref Window, slot, origin, width, height: int): int
{
    if (slot < 1 || slot > len windows || origin < 1 || origin > len windows || slot == origin) {
        return 0;
    }
    child := windows[slot-1];
    root := windows[origin-1];
    if (child == nil || child.container != nil || root == nil || root.hidden ||
        (root.container != nil && root.container.hidden)) {
        return 0;
    }
    (x, y, wide, high) := position(origin-1, width, height, root);
    # EN/RU: Use the draft's retained grid / использовать сохранённую сетку черновика.
    (gridx, gridy, nil, nil) := geometry(slot-1, child.gridwidth);
    child.maximized = child.tablemax = 0;
    child.zoom = 100;
    child.manualwide = wide;
    child.manualhigh = high;
    child.dx = x - gridx;
    child.dy = y - gridy;
    child.hidden = 0;
    basis := root;
    if (root.container != nil) {
        basis = root.container;
    }
    if (basis.maximized) {
        child.maximized = 1;
        child.tablemax = basis.tablemax;
        child.maxleft = x;
        child.maxtop = y;
        child.maxwide = wide;
        child.maxhigh = high;
    }
    return 1;
}


# EN: Add window state bits to ItemView without affecting its color/style flags.
# RU: Добавить признаки окна в ItemView, сохраняя младшие биты оформления.
windowstyle(window: ref Window): int
{
    style := 0;
    if (window.maximized && window.tablemax) {
        style += StyleTableMax;
    }
    if (window.manualwide > 0) {
        style += StyleManualSize;
    }
    return style;
}


# EN: Clamp one coordinate. A small viewport pins it to its near edge.
# RU: Ограничить координату. В тесной области закрепить у ближней границы.
placeclamp(value, first, last: int): int
{
    if (value < first || last < first) {
        return first;
    }
    if (value > last) {
        return last;
    }
    return value;
}


# EN: Sum covered pixels for a proposed rectangle against borrowed table roots.
# RU: Сложить площади перекрытия предложенного прямоугольника с окнами стола.
placecover(rectangles: list of (int, int, int, int), x, y, wide, high: int): int
{
    area := 0;
    for (; rectangles != nil; rectangles = tl rectangles) {
        (left, top, w, h) := hd rectangles;
        if (x + wide <= left || left + w <= x || y + high <= top || top + h <= y) {
            continue;
        }
        l := placeclamp(left, x, x + wide);
        r := placeclamp(left + w, x, x + wide);
        t := placeclamp(top, y, y + high);
        b := placeclamp(top + h, y, y + high);
        area += (r - l) * (b - t);
    }
    return area;
}


# EN: Place a new pane once, favoring uncovered space then proximity to the active document.
# Keep its title in the current viewport when the full pane does not fit.
# RU: Разместить новое окно один раз, предпочесть свободное место рядом с документом.
# Оставить заголовок во видимой области, если целое окно не помещается.
placenewwindow(windows, containers: array of ref Window, index, target, width, height, zoom, pan, scroll: int)
{
    (gridx, gridy, wide, high) := geometry(index, width);
    left := placeclamp(84 - pan * 100 / zoom, -2048, width - 128);
    right := placeclamp(left + (width - tools->RightWidth - 84) * 100 / zoom - wide, left, width - 128);
    (nil, tapeheight) := atlas->extent(width, height);
    top := placeclamp(scroll * 100 / zoom, 0, tapeheight - high);
    bottom := placeclamp(top + (height - 32) * 100 / zoom, top, tapeheight - high);
    originx := placeclamp(gridx, left, right);
    originy := placeclamp(gridy, top, bottom);
    if (target >= 1 && target <= len windows && target != index + 1 &&
        windows[target - 1] != nil && !windows[target - 1].hidden) {
        (activex, activey, nil, nil) := position(target - 1, width, height, windows[target - 1]);
        originx = placeclamp(activex, left, right);
        originy = placeclamp(activey, top, bottom);
    }
    rectangles: list of (int, int, int, int);
    for (slot := 0; slot < len windows + len containers; slot++) {
        root := stackwindow(windows, containers, slot);
        if (root == nil || root.hidden || slot == index || viewportfixed(root)) {
            continue;
        }
        (x, y, w, h) := position(slot, width, height, root);
        if (x < right + wide && x + w > left && y < bottom + high && y + h > top) {
            rectangles = (x, y, w, h) :: rectangles;
        }
    }
    bestx := originx;
    besty := originy;
    covered := placecover(rectangles, bestx, besty, wide, high);
    distance := 0;
    if (covered != 0) {
        for (roots := rectangles; roots != nil; roots = tl roots) {
            (x, y, w, h) := hd roots;
            xs := array[] of {x - wide - 12, x + w + 12, x, x, originx, originx};
            ys := array[] of {originy, originy, y - high - 12, y + h + 12, y - high - 12, y + h + 12};
            for (edge := 0; edge < len xs; edge++) {
                px := placeclamp(xs[edge], left, right);
                py := placeclamp(ys[edge], top, bottom);
                area := placecover(rectangles, px, py, wide, high);
                dx := px - originx;
                dy := py - originy;
                travel := dx * dx + dy * dy;
                if (area < covered || (area == covered && travel < distance)) {
                    bestx = px;
                    besty = py;
                    covered = area;
                    distance = travel;
                }
            }
        }
    }
    move(windows[index], bestx - gridx, besty - gridy);
}


# EN: Start a movie's tabbed window at its first editor, with room for the tabs.
# RU: Начать окно вкладок ролика на месте первого редактора, добавив место вкладкам.
seedsourcecontainer(group, editor: ref Window, index, width, height: int)
{
    (left, top, wide, high) := position(index, width, height, editor);
    (x, y, nil, nil) := position(group.root-1, width, height, group);
    group.dx = left - x;
    group.dy = top - y;
    group.manualwide = placeclamp(wide + 16, MinWindowWidth, MaxWindowExtent);
    group.manualhigh = placeclamp(high + 68, MinWindowHeight, MaxWindowExtent);
}
