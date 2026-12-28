implement Idedesktop;
include "idedesktop.m";
include "idetabview.m";
include "idedocking.m";
include "idepick.m";
include "idethumbnails.m";
include "iderails.m";
include "ideatlas.m";
include "idetools.m";
include "idetoolpalette.m";

palettes: Idetoolpalette; # Pure owner-anchored popup geometry.
atlas: Ideatlas; # Pure finite-strip/overview geometry.
rails: Iderails; # Pure independent rail geometry.
tools: Idetools; # Labels and command palette rows, never document state.
thumbview: Idethumbnails; # Pure shelf geometry and order mapping.
picking: Idepick; # Pure reversed-scene admission, shared with actual paint order.
tabs: Idetabview; # Pure geometry module; the layout process owns selection.
docking: Idedocking; # Pure contact policy; the layout process owns hidden state.


# Copied presentation state; document authority stays with its separate pane owner.
# [GC:] Parent references form a depth-one forest inside this owner. Replies carry
# copied scalar geometry only; no presentation reference crosses a VM heap.
Window: adt
{
    container: ref Window; # Private presentation parent; nil means SDI.
    root: int; # Container identity1..8, zero for document windows.
    family: int; # Container domain1 Limbo/2 graphics/3 ActionScript.
    rank: int; # Child tab ordinal; on containers, selected child identity.
    count: int; # Number of children for container geometry.
    title: string; # Immutable caption value.
    body: string; # Copied presentation, not source authority.
    caret: int; # Body-local display caret.
    anchor: int; # Clipped body-local selection anchor.
    maximized: int; # Presentation-only max/normal state; normal offsets remain saved.
    maxwide: int; # Max extent in unscaled table pixels.
    maxhigh: int; # Max extent in unscaled table pixels.
    maxtop: int; # Max origin at the current visible table top.
    line: int; # Source-authoritative logical viewport line; zero for system panes.
    hidden: int; # Presentation visibility; its document/help owner remains alive.
    zoom: int; # Bounded percent of responsive grid dimensions, 50..180.
    dx: int; # Persistent horizontal offset from the responsive grid.
    dy: int; # Persistent vertical offset from the responsive grid.
    tablemax: int; # Maximized within the table instead of the legacy viewport layer.
    maxleft: int; # Table-local left edge of the maximized rectangle.
    manualwide: int; # Authored normal width at window zoom 100, or zero for the grid.
    gridwidth: int; # Canvas width at creation, retained for the normal window geometry.
    manualhigh: int; # Authored normal height at window zoom 100, or zero for the grid.
};


# Compute a window's fixed grid geometry in table-local pixels. index is the
# bounded zero-based slot; dimensions are copied and contain no native handles.
geometry(index, width: int): (int, int, int, int)
{
    columns := 1;
    if (width >= 900) {
        columns = 2;
    }
    wide := (width - 216) / columns;
    if (wide < 24) {
        wide = 24;
    }
    return (96 + (index % columns) * (wide + 16), Idetools->ShelfTop + (index / columns) * 288, wide, 252);
}


# Return bounded table-local geometry for a borrowed window and canvas width.
# Offsets survive content updates; resizing clamps presentation without losing
# the stored position. No UI object or document ownership is acquired.
position(index, width, height: int, window: ref Window): (int, int, int, int)
{
    if (window.container != nil) {
        parent := window.container;
        (x, y, wide, high) := position(parent.root - 1, width, height, parent);
        return tabs->body(x, y, wide, high);
    }
    (x, y, wide, high) := geometry(index, window.gridwidth);
    if (window.root != 0) {
        x = 96;
        y = Idetools->ShelfTop + (window.root - 1) * 320;
        wide = window.gridwidth - 216;
        if (wide < 96) {
            wide = 96;
        }
        high = 400;
    }
    if (window.maximized) {
        return (window.maxleft, window.maxtop, window.maxwide, window.maxhigh);
    }
    if (window.manualwide > 0) {
        wide = window.manualwide;
        high = window.manualhigh;
    }
    wide = wide * window.zoom / 100;
    high = high * window.zoom / 100;
    x += window.dx;
    y += window.dy;
    if (x < -2048) {
        x = -2048;
    }
    if (x > width - 128) {
        x = width - 128;
    }
    if (y < 0) {
        y = 0;
    }
    (unusedwidth, tapeheight) := atlas->extent(width, height);
    limit := tapeheight - high;
    if (limit < 0) {
        limit = 0;
    }
    if (y > limit) {
        y = limit;
    }
    return (x, y, wide, high);
}


# Project immutable table geometry into current canvas coordinates. Scroll is
# applied by callers; source identity and normal window geometry are unchanged.
project(index, width, height: int, window: ref Window, zoom, pan, scroll: int): (int, int, int, int)
{
    (x, y, wide, high) := position(index, width, height, window);
    if (viewportfixed(window)) {
        return (x, y + scroll, wide, high);
    }
    return (84 + (x - 84) * zoom / 100 + pan, y * zoom / 100,
            wide * zoom / 100, high * zoom / 100);
}


# Toggle max/normal without overwriting the saved ordinary position or size.
# Inputs are bounded copied canvas values; no document ownership is acquired.
maximize(window: ref Window, width, height, scroll, zoom: int)
{
    if (window.container != nil) {
        maximize(window.container, width, height, scroll, zoom);
        return;
    }
    window.maximized = !window.maximized;
    window.tablemax = 0;
    window.maxwide = width - tools->RightWidth - 92;
    window.maxhigh = height - 12;
    window.maxtop = 0;
    window.maxleft = 84;
}


# Apply a bounded absolute drag proposal in table pixels. A maximized window
# preserves normal offsets; the caller borrows its presentation-only record.
move(window: ref Window, dx, dy: int)
{
    if (window.maximized || window.container != nil) {
        return;
    }
    if (dx < -2048) {
        dx = -2048;
    }
    if (dx > MaxViewportExtent) {
        dx = MaxViewportExtent;
    }
    if (dy < -2600) {
        dy = -2600;
    }
    if (dy > MaxRootTop) {
        dy = MaxRootTop;
    }
    window.dx = dx;
    window.dy = dy;
}


# Reveal a borrowed logical pane by moving only the viewport. Return copied
# scroll/zoom/pan values; normal window offsets and source owners stay unchanged.
# Oversized panes reduce the whole-table zoom only enough to fit both dimensions.
restore(window: ref Window, index, width, height, scroll, zoom, pan: int): (int, int, int)
{
    window.hidden = 0;
    if (viewportfixed(window)) {
        return (scroll, zoom, pan);
    }
    if (window.container != nil) {
        parent := window.container;
        return restore(parent, parent.root - 1, width, height, scroll, zoom, pan);
    }
    (originx, originy, wide, high) := position(index, width, height, window);
    # Keep one spare pixel for fractional transforms and round exposed bounds
    # outward; integer truncation must not hide a sliver beneath a rail.
    fit := (width - tools->RightWidth - 91) * 100 / wide;
    vertical := (height - 54) * 100 / high;
    if (vertical < fit) {
        fit = vertical;
    }
    if (zoom > fit) {
        zoom = fit;
    }
    if (zoom < 10) {
        zoom = 10;
    }
    horizontal := 8400 + (originx - 84) * zoom + pan * 100;
    left := horizontal / 100;
    if (horizontal < 0) {
        left = (horizontal - 99) / 100;
    }
    if (left < 85) {
        delta := 85 - left;
        pan += delta;
        horizontal += delta * 100;
    }
    right := (horizontal + wide * zoom + 99) / 100;
    if (right > width - tools->RightWidth - 5) {
        pan -= right - (width - tools->RightWidth - 5);
    }
    verticalposition := originy * zoom - scroll * 100;
    top := verticalposition / 100;
    if (verticalposition < 0) {
        top = (verticalposition - 99) / 100;
    }
    if (top < 0) {
        targettop := Idetools->ShelfTop;
        if ((high * zoom + 99) / 100 > height - Idetools->ShelfTop - 5) {
            targettop = 0;
        }
        scroll += top - targettop;
    } else {
        bottom := (verticalposition + high * zoom + 99) / 100;
        if (bottom > height - 5) {
            scroll += bottom - (height - 5);
        }
    }
    return (scroll, zoom, pan);
}


# Hide a dragged SDI or MDI card when its contact enters the shelf. Preserve
# pre-drag offsets for reveal; only the layout owner mutates this presentation.
dock(window: ref Window, x, y, dx, dy: int): int
{
    if (!docking->inside(x, y)) {
        return 0;
    }
    if (window.container != nil) {
        window = window.container;
    }
    window.hidden = 1;
    window.dx = dx;
    window.dy = dy;
    return 1;
}


# EN: Resolve a table stack slot to an SDI pane or MDI root. Attached panes
# have no independent depth.
# RU: Сопоставить слоту стола окно SDI или корень MDI. Вкладки не имеют
# собственной глубины на столе.
stackwindow(windows, containers: array of ref Window, slot: int): ref Window
{
    if (slot >= MaxWindows) {
        return containers[slot - MaxWindows];
    }
    window := windows[slot];
    if (window != nil && window.container == nil) {
        return window;
    }
    return nil;
}


# EN: Move the focused root to the front, preserving the order of its siblings.
# RU: Поднять корень активного окна, сохранив взаимную глубину остальных.
raisestack(stack: array of int, slot: int)
{
    order := 0;
    while (stack[order] != slot) {
        order++;
    }
    while (order + 1 < len stack) {
        stack[order] = stack[order + 1];
        order++;
    }
    stack[order] = slot;
}


# EN: Mirror one ordered batch into the private document-side layout. Reuse
# the grid offsets so a later viewport resize still places the same window.
# Returns the updated focus and whether any existing root was changed.
# RU: Отразить пакет в компоновке документов. Сохранить смещения от сетки
# для следующего изменения размеров. Вернуть фокус и признак изменения.
mirrorplaces(windows, containers: array of ref Window, stack: array of int,
    positions: array of Placement, focus: int): (int, int)
{
    changed := 0;
    for (i := 0; i < len positions; i++) {
        place := positions[i];
        slot := place.key - 1;
        if (place.key >= 13) {
            slot = MaxWindows + place.key - 13;
            if (place.key == 28) {
                slot = MaxWindows * 2 - 1;
            }
        }
        if (slot < 0 || slot >= len stack) {
            continue;
        }
        window := stackwindow(windows, containers, slot);
        if (window == nil || window.maximized) {
            continue;
        }
        (left, top, wide, high) := geometry(slot, window.gridwidth);
        if (window.root != 0) {
            left = 96;
            top = Idetools->ShelfTop + (window.root - 1) * 320;
        }
        move(window, place.x - left, place.y - top);
        window.hidden = place.hidden;
        if (place.zoom != 0) {
            window.zoom = place.zoom;
        }
        if (!window.hidden) {
            if (window.root == 0) {
                focus = slot + 1;
            } else if (place.focus >= 1 && place.focus <= len windows &&
                       windows[place.focus - 1] != nil && windows[place.focus - 1].container == window) {
                focus = place.focus;
            } else {
                focus = window.rank;
            }
            raisestack(stack, slot);
        }
        changed = 1;
    }
    return (focus, changed);
}


# EN: Resolve the frontmost visible pane, or test the explicit locally raised pane.
# TextHit admits only its body,
# PaneHit admits the whole pane, and Pointer admits just a movable title band.
# RU: Найти переднее видимое окно или проверить указанное локально поднятое окно.
# TextHit принимает тело окна,
# PaneHit также заголовок, а Pointer проверяет только заголовок.
panetarget(windows, containers: array of ref Window, stack: array of int,
    width, height, scroll, drawer, x, y, zoom, pan, rightscroll, mode, raised: int): int
{
    if (drawer == Quit || drawer == CloseEditor || x < 80 || x >= width - tools->RightWidth || y < 0 || y >= height) {
        return 0;
    }
    if (tools->palette(drawer)) {
        labels := tools->rows(drawer);
        owner_y := tools->ButtonTop + (tools->index(drawer) - 1) * tools->ButtonStep - rightscroll;
        (px, py, pw, ph) := palettes->bounds(owner_y, len labels, drawer == tools->Files, width, height);
        if (palettes->contains(x, y, px, py, pw, ph)) {
            return 0;
        }
    }
    left := width - 424;
    if (left < 84) {
        left = 84;
    }
    if (drawer != 0 && !tools->palette(drawer) && x >= left && x < width - tools->RightWidth - 8 && y >= Idetools->ShelfTop && y < Idetools->ShelfTop + 340) {
        return 0;
    }
    for (plane := 4; plane >= 1; plane -= 3) {
        for (order := len stack - 1; order >= 0; order--) {
            slot := stack[order];
            root := stackwindow(windows, containers, slot);
            if (root == nil || root.hidden || layer(root) != plane) {
                continue;
            }
            if (raised && ((!root.root && slot != raised-1) || (root.root && root.rank != raised))) {
                continue;
            }
            index := slot;
            if (root.root) {
                index = root.root - 1;
            }
            (x0, y0, wide, high) := project(index, width, height, root, zoom, pan, scroll);
            y0 -= scroll;
            if (x < x0 || x >= x0 + wide || y < y0 || y >= y0 + high) {
                continue;
            }
            window := root;
            if (root.root) {
                if (mode == Pointer && y < y0 + 28 * controlzoom(root, zoom) / 100) {
                    return root.rank;
                }
                index = root.rank - 1;
                window = windows[index];
                if (window.hidden) {
                    return 0;
                }
                (x0, y0, wide, high) = project(index, width, height, window, zoom, pan, scroll);
                y0 -= scroll;
                if (x < x0 || x >= x0 + wide || y < y0 || y >= y0 + high) {
                    return 0;
                }
            }
            title := y < y0 + 24 * controlzoom(window, zoom) / 100;
            if (mode == PaneHit || (mode == Pointer && title) || (mode == TextHit && !title)) {
                return index + 1;
            }
            return 0;
        }
    }
    return 0;
}


# EN/RU: Copy one pane descriptor / Скопировать описание окна.
paneitem(window: ref Window, index, width, height, focus, moving, zooming: int): ref Item
{
    (x, y, wide, high) := position(index, width, height, window);
    style := 0;
    if (focus == index + 1) {
        style = 1;
    }
    if (moving == index + 1 || (zooming && !window.hidden)) {
        style = 6;
        if (focus == index + 1) {
            style = 5;
        }
    }
    caption := window.title + "\n" + window.body;
    caret := -1;
    anchor := -1;
    if (focus == index + 1 && window.caret >= 0) {
        caret = len window.title + 1 + window.caret;
        if (window.anchor >= 0) {
            anchor = len window.title + 1 + window.anchor;
        }
    }
    parentid := layer(window);
    parent := window.container;
    if (window.hidden || (parent != nil && (parent.rank != index + 1 || parent.hidden))) {
        x = 65536;
        y = 65536;
    } else if (parent != nil) {
        (gx, gy, unusedw, unusedh) := position(parent.root - 1, width, height, parent);
        x -= gx;
        y -= gy;
        parentid = 4 + parent.root;
    }
    return ref Item(index + 1, parentid, 0, x, y, wide, high, style + window.line * 8 + windowstyle(window), caption, caret, anchor);
}


# EN: Move one thumbnail between valid ranks in the layout owner's array.
# RU: Переместить миниатюру между действительными позициями массива у владельца раскладки.
reorderthumbnail(order: array of int, previous, destination: int)
{
    slot := order[previous];
    while (previous < destination) {
        order[previous] = order[previous + 1];
        previous++;
    }
    while (previous > destination) {
        order[previous] = order[previous - 1];
        previous--;
    }
    order[destination] = slot;
}


# Build fresh scene descriptors. Each stack entry owns its whole visible
# subtree, so raising a root also raises its tabs, pane and close control.
scene(windows: array of ref Window, width, height, scroll, focus, drawer, moving, zooming: int,
    thumbnails: array of int, containers: array of ref Window, stack: array of int,
    leftscroll, rightscroll, scenezoom, scenepan: int, recent: array of string): array of ref Item
{
    items := array[94] of ref Item;
    used := 0;
    items[used++] = ref Item(10, 0, 0, 0, 0, width, height, 2, "", -1, -1);
    for (plane := 1; plane <= 4; plane += 3) {
        for (order := 0; order < len stack; order++) {
            slot := stack[order];
            root := stackwindow(windows, containers, slot);
            if (root == nil || root.hidden == Parked || layer(root) != plane) {
                continue;
            }
            if (root.root == 0) {
                pane := paneitem(root, slot, width, height, focus, moving, zooming);
                items[used++] = pane;
                if (slot != 1 && slot != 2 && !root.hidden) {
                    items[used++] = ref Item(30 + slot, CloseParent + slot, 0, pane.width - 29, 5, 17, 17, 4, "x", -1, -1);
                }
                continue;
            }
            (gx, gy, gw, gh) := position(root.root - 1, width, height, root);
            rootid := 12 + root.root;
            if (root.root == 8) {
                rootid = 28;
            }
            if (root.hidden) {
                gx = 65536;
                gy = 65536;
            }
            items[used++] = ref Item(rootid, plane, 0, gx, gy, gw, gh, 4 + windowstyle(root), root.title, -1, -1);
            tabwide := tabs->width(gw, root.count, 100);
            for (child := 0; child < len windows; child++) {
                window := windows[child];
                if (window == nil || window.container != root) {
                    continue;
                }
                items[used++] = paneitem(window, child, width, height, focus, moving, zooming);
                if (!window.hidden && !root.hidden) {
                    tabstyle := 4;
                    if (root.rank == child + 1) {
                        tabstyle = 1;
                    }
                    items[used++] = ref Item(30 + child, 4 + root.root, 0, 8 + window.rank * tabwide,
                        28, tabwide - 2, 26, tabstyle, window.title, -1, -1);
                }
            }
        }
    }
    items[used++] = ref Item(11, 2, 0, 0, 0, 80, height, 2, "", -1, -1);
    items[used++] = ref Item(12, 3, 0, 0, 0, tools->RightWidth, height, 2, "", -1, -1);
    sizes := thumbsizes(windows, width, height);
    cardy := Idetools->ShelfTop - leftscroll;
    for (rank := 0; rank < len thumbnails; rank++) {
        index := thumbnails[rank];
        if (sizes[index] != 0) {
            items[used++] = ref Item(20 + index, 2, index + 1, 6, cardy, 68, sizes[index],
                                    index + 1 == focus, windows[index].title, -1, -1);
            cardy += sizes[index] + 8;
        }
    }
    names := array[] of {"", "Open", "Save", "Build", "New", "Debug", "Help", "Quit", "Close", "Clip", "All", "Max/N", "Draw", "MDI", "SDI"};
    for (index := 1; index <= tools->Count; index++) {
        command := tools->action(index);
        style := 4;
        if (drawer == command || (command == Help && windows[2] != nil && !windows[2].hidden)) {
            style = 3;
        }
        (mapx, maptop, mapwide, maphigh) := atlas->bounds(width, height);
        buttony := tools->ButtonTop + (index - 1) * tools->ButtonStep - rightscroll;
        if (buttony < 0 || buttony + tools->ButtonHeight > maptop) {
            continue;
        }
        items[used++] = ref Item(tools->identity(index), 3, 0, tools->ButtonLeft,
            tools->ButtonTop + (index - 1) * tools->ButtonStep - rightscroll,
            tools->ButtonWidth, tools->ButtonHeight, style, tools->name(index), -1, -1);
    }
    if (tools->palette(drawer)) {
        labels := tools->rows(drawer);
        owner_y := tools->ButtonTop + (tools->index(drawer) - 1) * tools->ButtonStep - rightscroll;
        (x, y, wide, high) := palettes->bounds(owner_y, len labels, drawer == tools->Files, width, height);
        items[used++] = ref Item(55, 4, 0, x, y, wide, high, 2, "", -1, -1);
        items[used++] = ref Item(71, 4, 0, x + wide - 1, owner_y + 5, 12, 16, 2, "", -1, -1);
        for (row := 0; row < len labels; row++) {
            (cx, cy) := palettes->cell(row, x, y, height);
            items[used++] = ref Item(72 + row, 4, 0, cx, cy,
                tools->ButtonWidth, tools->ButtonHeight, 4, labels[row], -1, -1);
        }
        if (drawer == tools->Files && palettes->legend(height) > 0) {
            notes := "";
            for (index := 0; index < len recent; index++) {
                label := recent[index];
                if (len label > 26) {
                    label = label[:3] + "..." + label[len label - 20:];
                }
                notes += label + "\n";
            }
            items[used++] = ref Item(88, 4, 0, x + 8, y + high - palettes->legend(height), wide - 16, palettes->legend(height) - 4, 2, notes, -1, -1);
        }
    } else if (drawer == tools->Find || drawer == tools->Replace) {
        x := width - 424;
        if (x < 84) {
            x = 84;
        }
        text := "Find in file\nLiteral, case-sensitive Unicode search. Enter finds the next match and wraps. Escape cancels.";
        if (drawer == tools->Replace) {
            text = "Replace all in file\nEnter the literal search text, then the replacement. Second Enter applies one undoable replacement. Escape cancels.";
        }
        items[used++] = ref Item(55, 4, 0, x, Idetools->ShelfTop, width - tools->RightWidth - 8 - x, 340, 0, text, -1, -1);
    } else if (drawer == Quit || drawer == CloseEditor) {
        x := width - ConfirmInset;
        if (x < 84) {
            x = 84;
        }
        wide := width - tools->RightWidth - 8 - x;
        button := (wide - 24) / 2;
        text := "Quit\nDiscard unsaved changes and quit?";
        if (drawer == CloseEditor) {
            text = "Close editor\nDiscard unsaved changes?";
        }
        items[used++] = ref Item(ConfirmCard, 4, 0, x, Idetools->ShelfTop, wide, ConfirmHeight, 0, text, -1, -1);
        items[used++] = ref Item(ConfirmDiscard, 4, 0, x + 8, ConfirmButtonY, button, ConfirmButtonHeight, 3, "Discard", -1, -1);
        items[used++] = ref Item(ConfirmCancel, 4, 0, x + 16 + button, ConfirmButtonY, button, ConfirmButtonHeight, 4, "Cancel", -1, -1);
    } else if (drawer != 0) {
        descriptions := array[] of {"", "Open a UTF-8 source file in the active editor. Unsaved edits are protected.",
            "Save the active editor. Choose a path for an untitled document.",
            "Compile the current revision using the library service. F8 selects a source diagnostic.",
            "Create another independent editor. Existing documents remain open.",
            "Open source/stack/data debugger panels on this desktop. No runtime target is attached.",
            "F1 Help. F7 Build. Ctrl+S Save. Keyboard edits the focused editor. Drag EMPTY table space to scroll. Left thumbnails jump to windows. Escape closes a scroll.",
            "Close the desktop. The action button explicitly discards unsaved documents.",
            "Close this editor only. Unsaved changes will be discarded. Escape or Cancel keeps the document open.",
            "Session clipboard between editor owners. Ctrl+C Copy, Ctrl+X Cut, Ctrl+V Paste. This is not the operating-system clipboard.", "Fit all open windows without changing table positions.", "Toggle active window between maximized and normal geometry."};
        x := width - 424;
        if (x < 84) {
            x = 84;
        }
        wide := width - tools->RightWidth - 8 - x;
        if (wide < 24) {
            wide = 24;
        }
        items[used++] = ref Item(55, 4, 0, x, Idetools->ShelfTop, wide, 340, 0, names[drawer] + "\n" + descriptions[drawer], -1, -1);
        labels := array[] of {"", "Choose file", "Save editor", "Build editor", "New editor", "Not attached", "Read Help", "Discard and close", "Discard this editor", "Copy", "Show all", "Max/Norm"};
        label := labels[drawer];
        if (drawer == Debugger) {
            label = "Open panels";
        }
        if (drawer == ClipboardTool) {
            button := (wide - 32) / 3;
            if (button < 1) {
                button = 1;
            }
            items[used++] = ref Item(56, 4, 0, x + 8, 320, button, 36, 3, "Copy", -1, -1);
            items[used++] = ref Item(58, 4, 0, x + 16 + button, 320, button, 36, 3, "Cut", -1, -1);
            items[used++] = ref Item(59, 4, 0, x + 24 + 2 * button, 320, button, 36, 3, "Paste", -1, -1);
        } else {
            items[used++] = ref Item(56, 4, 0, x + 8, 320, wide - 16, 36, 3, label, -1, -1);
        }
    }
    overview := atlasitems(windows, width, height, scroll, focus, scenezoom, scenepan);
    for (mapordinal := 0; mapordinal < len overview; mapordinal++) {
        items[used++] = overview[mapordinal];
    }
    return items[:used];
}


# Own layout and gesture state. Every request/reply is a typed value. Child
# windows own their documents separately; source edits never occur in this owner.
serve(requests: chan of Request)
{
    deskzoom := 100;
    zoomreference := 0; # Last exact viewport anchor's scale, zero until first table zoom.
    scrollreference := 0; # Physical scroll at that reference scale; avoids cumulative rounding.
    panreference := 0; # Signed physical pan at that reference scale.
    deskpan := 0; # Physical horizontal viewport translation; window coordinates stay persistent.
    reveal := 0; # Changes only for explicit thumbnail/Select viewport reveal proposals.
    zooming := 0; # Transient table-wide opacity, cleared on release/cancel.
    windows := array[MaxWindows] of ref Window;
    containers := array[MaxWindows] of ref Window; # Presentation roots only; no document/GC owner transfer.
    stack := array[MaxWindows * 2] of int;
    for (depth := 0; depth < len stack; depth++) {
        stack[depth] = (depth + MaxWindows) % len stack;
    }
    groupdrag := 0; # Container being moved; document drag state is independent.
    thumbnails := array[MaxWindows] of int;
    for (rank := 0; rank < len thumbnails; rank++) {
        thumbnails[rank] = rank;
    }
    recent := array[] of {"1: (empty)", "2: (empty)", "3: (empty)", "4: (empty)"}; # Display labels only.
    leftscroll := 0; # Independent physical left-shelf offset.
    rightscroll := 0; # Independent physical toolbar offset.
    mapdrag := 0; # Only a one-contact map gesture can navigate; never scroll toolbar buttons.
    raildrag := 0; # Latched2/3 rail for pan gestures, zero for table.
    railorigin := 0; # Offset captured at the beginning of a rail drag.
    thumbdrag := -1; # Rank being reordered; source slots and document owners never move.
    width := 960;
    height := 640;
    scroll := 0;
    focus := 1;
    drawer := 0;
    ticket := 1;
    dragging := 0;
    moving := 0;
    windowx := 0;
    windowy := 0;
    toolpress := 0; # Provisional toolbar tap; only release can activate a command.
    pressed := 0;
    startx := 0;
    starty := 0;
    origin := 0;
    items: array of ref Item; # Latest immutable scene shared with reply consumers.
    for (;;) {
        request := <-requests;
        if (request.reply == nil) {
            continue;
        }
        previousfocus := focus;
        previousdrawer := drawer;
        previousmoving := moving;
        previouszooming := zooming;
        previousscroll := scroll;
        previouspan := deskpan;
        previouszoom := deskzoom;
        previousleft := leftscroll;
        previousright := rightscroll;
        previousreveal := reveal;
        sizes := thumbsizes(windows, width, height);
        status := Invalid;
        action := 0;
        changed := 0;
        stop := 0;
        if (request.id >= 0) {
            if (request.operation == Shutdown) {
                status = Ok;
                stop = 1;
            } else if (request.operation == RecentLabels && len request.body <= 160) {
                first := 0;
                row := 0;
                for (index := 0; index < len request.body && row < 4; index++) {
                    if (request.body[index] == '\n') {
                        recent[row++] = request.body[first:index];
                        first = index + 1;
                    }
                }
                status = Ok;
                changed = 1;
            } else if ((request.operation == SetContainer || request.operation == SetSourceContainer) && request.window >= 1 && request.window <= MaxWindows &&
                       windows[request.window - 1] != nil && request.phase >= 0 && request.phase <= MaxWindows &&
                       (request.x >= 1 && request.x <= 3)) {
                target := request.phase - 1;
                status = Ok;
                if (target >= 0 && containers[target] != nil && containers[target].family != request.x) {
                    status = Invalid;
                }
                if (status == Ok) {
                    if (target >= 0 && containers[target] == nil) {
                        name := "Limbo MDI";
                        if (request.x == 2) {
                            name = "Graphics MDI";
                        } else if (request.x == 3) {
                            name = "ActionScript MDI";
                        }
                        if (request.operation == SetSourceContainer && len request.title <= MaxCaption &&
                            request.title != "") {
                            name = request.title;
                        }
                        containers[target] = ref Window(nil, target + 1, request.x, 0, 0,
                            name, "", -1, -1, 0, 0, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, width, 0);
                        if (request.operation == SetSourceContainer) {
                            seedsourcecontainer(containers[target], windows[request.window-1],
                                request.window-1, width, height);
                        }
                    }
                    windows[request.window - 1].container = nil;
                    if (target >= 0) {
                        windows[request.window - 1].container = containers[target];
                    }
                    dragging = 0;
                    moving = 0;
                    groupdrag = 0;
                    pressed = 0;
                    toolpress = 0;
                    thumbdrag = -1;
                    changed = 1;
                }
            } else if (request.operation == Cancel) {
                zooming = 0;
                mapdrag = 0;
                raildrag = 0;
                dragging = 0;
                moving = 0;
                groupdrag = 0;
                thumbdrag = -1;
                pressed = 0;
                toolpress = 0;
                status = Ok;
            } else if (request.operation == PlaceWindows && len request.placements <= MaxWindows * 2) {
                (focus, changed) = mirrorplaces(windows, containers, stack, request.placements, focus);
                mapdrag = 0;
                dragging = 0;
                moving = 0;
                groupdrag = 0;
                pressed = 0;
                toolpress = 0;
                status = Ok;
            } else if (request.operation == PlaceViewport && request.ticket == ticket) {
                nextpan := request.x;
                nextscroll := request.y;
                changed = deskpan != nextpan || scroll != nextscroll;
                deskpan = nextpan;
                scroll = nextscroll;
                status = Ok;
            } else if (request.operation == WorkspaceView && request.ticket == ticket) {
                if (request.window == DockAll || request.window == RestoreAll) {
                    workspacevisibility(windows, containers, request.window == DockAll);
                    changed = 1;
                    status = Ok;
                } else {
                    (status, deskzoom, deskpan, scroll) =
                        workspacecamera(request, width, height, deskzoom, deskpan, scroll);
                    changed = status == Ok;
                }
            } else if (request.operation == ReorderShelf && request.ticket == ticket &&
                       request.window >= 1 && request.window <= len windows &&
                       request.x >= 1 && request.x <= len windows) {
                sizes := thumbsizes(windows, width, height);
                if (sizes[request.window - 1] > 0 && sizes[request.x - 1] > 0) {
                    source := 0;
                    destination := 0;
                    for (rank := 0; rank < len thumbnails; rank++) {
                        if (thumbnails[rank] == request.window - 1) {
                            source = rank;
                        }
                        if (thumbnails[rank] == request.x - 1) {
                            destination = rank;
                        }
                    }
                    reorderthumbnail(thumbnails, source, destination);
                    changed = source != destination;
                    status = Ok;
                }
            } else if (request.operation == ChromeAction && request.ticket == ticket &&
                       (request.window == Help || request.window == ShowAll || request.window == MaxNorm)) {
                (drawer, focus, action) = toolactivate(windows, drawer, focus, request.window);
                changed = 1;
                status = Ok;
            } else if (request.operation == MaximizeWindow && request.ticket == ticket) {
                slot := rootindex(request.window);
                if (slot >= 0) {
                    root := stackwindow(windows, containers, slot);
                    if (root != nil && !root.hidden && (request.x == 0 || request.x == 1)) {
                        if (root.maximized != request.x) {
                            maximizeintable(root, width, height, deskpan, scroll, deskzoom, request.x);
                            changed = 1;
                        }
                        if (root.root != 0) {
                            focus = root.rank;
                        } else {
                            focus = slot + 1;
                        }
                        changed = changed || previousfocus != focus;
                        status = Ok;
                    }
                }
            } else if (request.operation == PlaceScopedWindow && request.ticket == ticket) {
                if (placescopedwindow(windows, request.window, request.x, width, height)) {
                    focus = request.window;
                    mapdrag = raildrag = dragging = moving = groupdrag = pressed = toolpress = 0;
                    thumbdrag = -1;
                    status = Ok;
                    changed = 1;
                }
            } else if (request.operation == SizeWindow && request.ticket == ticket) {
                slot := rootindex(request.window);
                if (slot >= 0) {
                    root := stackwindow(windows, containers, slot);
                    if (root != nil && !root.hidden) {
                        resizewindow(root, slot, width, request.x, request.y, request.caret, request.anchor);
                        if (root.root != 0) {
                            focus = root.rank;
                        } else {
                            focus = slot + 1;
                        }
                        changed = 1;
                        status = Ok;
                    }
                }
            } else if (request.operation == View) {
                status = Ok;
            } else if (request.operation == Update && request.window >= 1 && request.window <= MaxWindows &&
                       len request.title <= MaxCaption && len request.body <= 200 &&
                       len request.title + len request.body <= MaxPaneText && request.caret >= -1 &&
                       request.caret <= len request.body && request.anchor >= -1 && request.anchor <= len request.body) {
                old := windows[request.window - 1];
                changed = old == nil || old.title != request.title || old.body != request.body ||
                    old.caret != request.caret || old.anchor != request.anchor || old.line != request.line;
                hidden := 0;
                if (request.phase == Parked) {
                    hidden = Parked;
                } else if (request.phase == Docked) {
                    hidden = Docked;
                }
                zoom := 100;
                dx := 0;
                dy := 0;
                if (old != nil) {
                    hidden = old.hidden;
                    zoom = old.zoom;
                    dx = old.dx;
                    dy = old.dy;
                    if (hidden == Docked && request.phase == RevealDocked) {
                        hidden = 0;
                        changed = 1;
                    }
                }
                windows[request.window - 1] = ref Window(nil, 0, 0, 0, 0, request.title, request.body, request.caret, request.anchor, 0, 0, 0, 0, request.line, hidden, zoom, dx, dy, 0, 0, 0, width, 0);
                if (old != nil) {
                    current := windows[request.window - 1];
                    current.container = old.container;
                    current.rank = old.rank;
                    current.maximized = old.maximized;
                    current.maxwide = old.maxwide;
                    current.maxhigh = old.maxhigh;
                    current.maxtop = old.maxtop;
                    current.tablemax = old.tablemax;
                    current.maxleft = old.maxleft;
                    current.manualwide = old.manualwide;
                    current.manualhigh = old.manualhigh;
                    current.gridwidth = old.gridwidth;
                } else if (request.y == 1 && request.phase != Parked) {
                    placenewwindow(windows, containers, request.window - 1, request.x, width, height, deskzoom, deskpan, scroll);
                }
                status = Ok;
            } else if (request.operation == Remove && request.window >= 1 && request.window <= MaxWindows &&
                       request.window != 2 && request.window != 3 && windows[request.window - 1] != nil) {
                windows[request.window - 1] = nil;
                mapdrag = 0;
                raildrag = 0;
                dragging = 0;
                moving = 0;
                groupdrag = 0;
                thumbdrag = -1;
                pressed = 0;
                toolpress = 0;
                drawer = 0;
                if (focus == request.window) {
                    focus = 0;
                    for (slot := 0; slot < len windows; slot++) {
                        if (windows[slot] != nil) {
                            focus = slot + 1;
                            break;
                        }
                    }
                }
                changed = 1;
                status = Ok;
            } else if (request.operation == Resize && request.x >= 240 && request.x <= MaxViewportExtent &&
                       request.y >= 160 && request.y <= MaxViewportExtent) {
                mapdrag = 0;
                raildrag = 0;
                dragging = 0;
                moving = 0;
                groupdrag = 0;
                thumbdrag = -1;
                pressed = 0;
                toolpress = 0;
                width = request.x;
                height = request.y;
                for (slot := 0; slot < len stack; slot++) {
                    root := stackwindow(windows, containers, slot);
                    if (root != nil && root.maximized && root.container == nil) {
                        fitmaximized(root, width, height, deskzoom);
                    }
                }
                changed = 1;
                status = Ok;
            } else if (request.operation == TextHit || request.operation == PaneHit ||
                request.operation == RaisedBodyHit) {
                status = Conflict;
                raised := 0;
                mode := request.operation;
                if (mode == RaisedBodyHit) {
                    raised = request.window;
                    mode = TextHit;
                }
                if (request.ticket == ticket && request.window >= 1 && request.window <= MaxWindows &&
                    panetarget(windows, containers, stack, width, height, scroll, drawer, request.x, request.y, deskzoom,
                               deskpan, rightscroll, mode, raised) == request.window) {
                    status = Ok;
                }
            } else if (request.operation == Activate && request.window >= 1 && request.window <= MaxWindows && windows[request.window - 1] != nil) {
                changed = focus != request.window || moving != 0;
                mapdrag = 0;
                raildrag = 0;
                dragging = 0;
                moving = 0;
                groupdrag = 0;
                thumbdrag = -1;
                pressed = 0;
                toolpress = 0;
                focus = request.window;
                status = Ok;
            } else if (request.operation == Select && request.window >= 1 && request.window <= MaxWindows && windows[request.window - 1] != nil) {
                mapdrag = 0;
                raildrag = 0;
                dragging = 0;
                moving = 0;
                groupdrag = 0;
                thumbdrag = -1;
                pressed = 0;
                toolpress = 0;
                focus = request.window;
                (scroll, deskzoom, deskpan) = restore(windows[focus - 1], focus - 1, width, height, scroll, deskzoom, deskpan);
                if (reveal == 2147483647) {
                    raise "fail: desktop reveal epoch exhausted";
                }
                reveal++;
                changed = 1;
                status = Ok;
            } else if (request.operation == Tool && request.window >= 0 && (request.window <= MaxNorm || (tools->palette(request.window) || request.window == tools->Find || request.window == tools->Replace))) {
                mapdrag = 0;
                raildrag = 0;
                dragging = 0;
                moving = 0;
                groupdrag = 0;
                thumbdrag = -1;
                pressed = 0;
                toolpress = 0;
                drawer = request.window;
                changed = 1;
                status = Ok;
            } else if (request.operation == Pointer || request.operation == Scroll || request.operation == RailScroll) {
                if (request.ticket != ticket) {
                    status = Conflict;
                    mapdrag = 0;
                    dragging = 0;
                    moving = 0;
                    groupdrag = 0;
                    thumbdrag = -1;
                    pressed = 0;
                    toolpress = 0;
                } else if (request.operation == RailScroll && (request.window == 2 || request.window == 3) && request.x >= -2048 && request.x <= 2048) {
                    mapdrag = 0;
                    raildrag = 0;
                    dragging = 0;
                    moving = 0;
                    groupdrag = 0;
                    thumbdrag = -1;
                    pressed = 0;
                    toolpress = 0;
                    if (request.window == 2) {
                        leftscroll += request.x;
                    } else {
                        (mapx, maptop, mapw, maph) := atlas->bounds(width, height);
                        if (request.y < maptop) {
                            rightscroll += request.x;
                        }
                    }
                    changed = 1;
                    status = Ok;
                } else if (request.operation == Scroll && request.x >= -2048 && request.x <= 2048) {
                    dragging = 0;
                    moving = 0;
                    groupdrag = 0;
                    thumbdrag = -1;
                    pressed = 0;
                    toolpress = 0;
                    mapdrag = 0;
                    scroll += request.x;
                    changed = 1;
                    status = Ok;
                } else if (request.operation == Pointer && request.x >= 0 && request.x < width &&
                           request.y >= 0 && request.y < height && request.phase >= 1 && request.phase <= PalettePhase && request.phase != 7 && request.phase != 8 && request.phase != 12) {
                    x := request.x;
                    y := request.y;
                    status = Ok;
                    phase := request.phase;
                    fingers := 1;
                    if (phase == PalettePhase) {
                        relative := y - tools->ButtonTop + rightscroll;
                        if (x >= width - tools->RightWidth + tools->ButtonLeft && x < width - 6 && relative >= 0 &&
                            relative % tools->ButtonStep < tools->ButtonHeight) {
                            ordinal := relative / tools->ButtonStep + 1;
                            command := tools->action(ordinal);
                            (mapx, maptop, mapw, maph) := atlas->bounds(width, height);
                            buttony := tools->ButtonTop + (ordinal - 1) * tools->ButtonStep - rightscroll;
                            if (tools->palette(command) && buttony >= 0 && buttony + tools->ButtonHeight <= maptop) {
                                (drawer, focus, action) = toolactivate(windows, drawer, focus, command);
                                changed = 1;
                            }
                        }
                    } else if (phase >= 9) {
                        fingers = phase / 4;
                        phase %= 4;
                    }
                    drawerleft := width - 424;
                    if (drawerleft < 84) {
                        drawerleft = 84;
                    }
                    popupx := 0;
                    popupy := 0;
                    popupwide := 0;
                    popuphigh := 0;
                    popupcount := 0;
                    if (tools->palette(drawer)) {
                        popupcount = len tools->rows(drawer);
                        owner_y := tools->ButtonTop + (tools->index(drawer) - 1) * tools->ButtonStep - rightscroll;
                        (popupx, popupy, popupwide, popuphigh) = palettes->bounds(owner_y, popupcount,
                            drawer == tools->Files, width, height);
                    }
                    inpopup := tools->palette(drawer) && palettes->contains(x, y, popupx, popupy, popupwide, popuphigh);
                    if (phase == 4 || phase == 5 || phase == 6) {
                        moving = 0;
                        groupdrag = 0;
                        thumbdrag = -1;
                        dragging = 0;
                        pressed = 0;
                        toolpress = 0;
                        obscured := inpopup || (drawer != 0 && !tools->palette(drawer) && x >= drawerleft && x < width - tools->RightWidth - 8 && y >= Idetools->ShelfTop && y < Idetools->ShelfTop + 340);
                        target := panetarget(windows, containers, stack, width, height, scroll, drawer,
                            x, y, deskzoom, deskpan, rightscroll, Pointer, 0);
                        if (phase != 6 && !obscured && target == 0 && x >= 80 && x < width - tools->RightWidth && y >= 0) {
                            if (zoomreference == 0 || scroll != scrollreference * deskzoom / zoomreference ||
                                deskpan != panreference * deskzoom / zoomreference) {
                                zoomreference = deskzoom;
                                scrollreference = scroll;
                                panreference = deskpan;
                            }
                            if (phase == 4 && deskzoom <= 170) {
                                deskzoom += 10;
                            } else if (phase == 5 && deskzoom >= 20) {
                                deskzoom -= 10;
                            }
                            # Keep the logical viewport anchor at the same point.
                            # Scroll/pan are physical translations, so they scale
                            # with the parent; window coordinates remain untouched.
                            scroll = scrollreference * deskzoom / zoomreference;
                            deskpan = panreference * deskzoom / zoomreference;
                            zooming = 1;
                            changed = 1;
                        }
                        if (target != 0 && phase == 6) {
                            maximize(windows[target - 1], width, height, scroll, deskzoom);
                            focus = target;
                            action = Focus;
                            changed = 1;
                        } else if (target != 0 && windows[target - 1].container == nil && !viewportfixed(windows[target - 1])) {
                            zoom := windows[target - 1].zoom;
                            if (phase == 4) {
                                zoom += 10;
                            } else {
                                zoom -= 10;
                            }
                            if (zoom >= 50 && zoom <= 180) {
                                windows[target - 1].zoom = zoom;
                                moving = target;
                                windowx = windows[target - 1].dx;
                                windowy = windows[target - 1].dy;
                                startx = x;
                                starty = y;
                                focus = target;
                                action = Focus;
                                changed = 1;
                            }
                        }
                    } else if (phase == 1) {
                        zooming = 0;
                        dragging = 0;
                        moving = 0;
                        groupdrag = 0;
                        thumbdrag = -1;
                        pressed = 0;
                        toolpress = 0;
                        thumbdrag = -1;
                        picked := picking->topmost(scene(windows, width, height, scroll, focus, drawer,
                            moving, zooming, thumbnails, containers, stack, leftscroll, rightscroll, deskzoom, deskpan, recent), x, y, width, deskzoom, deskpan, scroll);
                        startx = x;
                        starty = y;
                        origin = scroll;
                        raildrag = 0;
                        rail := rails->region(x, y, width);
                        railpan := fingers == 3 ||
                            (rail == 2 && (x < 6 || x >= 74 || y < Idetools->ShelfTop || thumbview->at(thumbnails, sizes, y - Idetools->ShelfTop + leftscroll, 0) < 0)) ||
                            (rail == 3 && (picked == 12 || x < width - tools->RightWidth + tools->ButtonLeft || x >= width - 6 ||
                                y < tools->ButtonTop || (y - tools->ButtonTop + rightscroll) % tools->ButtonStep >= tools->ButtonHeight));
                        mapdrag = 0;
                        if (atlas->contains(width, height, x, y)) {
                            if (fingers == 1) {
                                mapdrag = 1;
                                changed = 1;
                            }
                        } else if (rail != 0 && railpan && !inpopup) {
                            raildrag = rail;
                            railorigin = leftscroll;
                            if (rail == 3) {
                                railorigin = rightscroll;
                            }
                        } else if (fingers == 3 && rail == 0) {
                            drawer = 0;
                            dragging = 1;
                        } else if (inpopup && fingers == 1) {
                            row := palettes->hit(x, y, popupx, popupy, popupcount, height);
                            if (row >= 0) {
                                action = tools->command(drawer, row);
                                drawer = 0;
                            }
                        } else if (drawer == Quit || drawer == CloseEditor) {
                            left := width - ConfirmInset;
                            if (left < 84) {
                                left = 84;
                            }
                            button := (width - tools->RightWidth - 8 - left - 24) / 2;
                            if (y >= ConfirmButtonY && y < ConfirmButtonY + ConfirmButtonHeight) {
                                if (x >= left + 8 && x < left + 8 + button) {
                                    action = drawer;
                                    drawer = 0;
                                } else if (x >= left + 16 + button && x < left + 16 + 2 * button) {
                                    action = CancelClose;
                                    drawer = 0;
                                }
                            }
                        } else if (drawer == ClipboardTool && y >= 320 && y < 356) {
                            wide := width - tools->RightWidth - 8 - drawerleft;
                            button := (wide - 32) / 3;
                            if (button < 1) {
                                button = 1;
                            }
                            for (slot := 0; slot < 3; slot++) {
                                left := drawerleft + 8 + slot * (button + 8);
                                if (x >= left && x < left + button) {
                                    action = CopySelection + slot;
                                }
                            }
                            if (action != 0) {
                                drawer = 0;
                            }
                        } else if (drawer != 0 && !tools->palette(drawer) && x >= drawerleft + 8 && x < width - tools->RightWidth - 16 && y >= 320 && y < 356) {
                            action = drawer;
                            drawer = 0;
                        } else if (drawer != 0 && !tools->palette(drawer) && x >= drawerleft && x < width - tools->RightWidth - 8 && y >= Idetools->ShelfTop && y < Idetools->ShelfTop + 340) {
                            # The scroll owns this area; never focus or drag the covered window.
                        } else if (x >= width - tools->RightWidth && y >= 56 &&
                                   picked == tools->identity((y - tools->ButtonTop + rightscroll) / tools->ButtonStep + 1)) {
                            ordinal := (y - tools->ButtonTop + rightscroll) / tools->ButtonStep + 1;
                            if (fingers == 1) {
                                toolpress = ordinal;
                                railorigin = rightscroll;
                            }
                        } else if (x < 80 && y >= Idetools->ShelfTop) {
                            rank := thumbview->at(thumbnails, sizes, y - Idetools->ShelfTop + leftscroll, 0);
                            slot := -1;
                            if (rank >= 0) {
                                slot = thumbnails[rank];
                            }
                            if (slot >= 0 && windows[slot] != nil) {
                                thumbdrag = rank;
                                pressed = slot + 1;
                            }
                        } else if (x >= 80 && x < width - tools->RightWidth && y >= 0) {
                            tabhit := 0;
                            if (fingers == 1) {
                                for (child := 0; child < len windows; child++) {
                                    window := windows[child];
                                    if (window == nil || window.hidden || window.container == nil || picked != 30 + child) {
                                        continue;
                                    }
                                    parent := window.container;
                                    (gx, gy, gw, gh) := project(parent.root - 1, width, height, parent, deskzoom, deskpan, scroll);
                                    gy -= scroll;
                                    if (tabs->hit(x, y, gx, gy, gw, parent.count, window.rank, controlzoom(parent, deskzoom))) {
                                        focus = child + 1;
                                        parent.rank = focus;
                                        pressed = focus;
                                        tabhit = 1;
                                        action = Focus;
                                    }
                                }
                            }
                            for (index := 0; index < len windows; index++) {
                                if (tabhit || fingers == 3 || (picked != index + 1 && picked != 30 + index) || windows[index] == nil || windows[index].hidden ||
            (windows[index].container != nil && (windows[index].container.rank != index + 1 || windows[index].container.hidden))) {
                                    continue;
                                }
                                (left, top, wide, high) := project(index, width, height, windows[index], deskzoom, deskpan, scroll);
                                top -= scroll;
                                if (x >= left && x < left + wide && y >= top && y < top + high) {
                                    pressed = index + 1;
                                    moving = 0;
                                    groupdrag = 0;
                                    thumbdrag = -1;
                                    if (y < top + 24 * controlzoom(windows[index], deskzoom) / 100 || fingers == 2) {
                                        if (fingers == 1 && x >= left + wide - 30 * controlzoom(windows[index], deskzoom) / 100 && index != 1 && index != 2 && windows[index].container == nil) {
                                            pressed = -(index + 1);
                                        } else {
                                            moving = index + 1;
                                            windowx = windows[index].dx;
                                            windowy = windows[index].dy;
                                            if (windows[index].container != nil) {
                                                windowx = windows[index].container.dx;
                                                windowy = windows[index].container.dy;
                                            }
                                        }
                                    }
                                }
                            }
                            if (pressed == 0 && drawer == 0) {
                                for (group := 0; group < MaxWindows; group++) {
                                    if (containers[group] == nil) {
                                        continue;
                                    }
                                    (gx, gy, gw, gh) := project(group, width, height, containers[group], deskzoom, deskpan, scroll);
                                    gy -= scroll;
                                    rootid := 13 + group;
                                    if (group == 7) {
                                        rootid = 28;
                                    }
                                    if (fingers != 3 && picked == rootid && x >= gx && x < gx + gw && y >= gy && y < gy + 28 * controlzoom(containers[group], deskzoom) / 100) {
                                        groupdrag = group + 1;
                                        windowx = containers[group].dx;
                                        windowy = containers[group].dy;
                                        focus = containers[group].rank;
                                        action = Focus;
                                    }
                                }
                            }
                            dragging = pressed == 0 && drawer == 0 && groupdrag == 0;
                            if (moving != 0) {
                                focus = moving;
                                action = Focus;
                            }
                        }
                    } else if (phase == 2) {
                        if (groupdrag != 0 && containers[groupdrag - 1] != nil) {
                            target := containers[groupdrag - 1];
                            (dx, dy) := (target.dx, target.dy);
                            move(target, windowx + (x - startx) * 100 / deskzoom,
                                 windowy + (y - starty) * 100 / deskzoom);
                            changed = dx != target.dx || dy != target.dy;
                        }
                        if (thumbdrag >= 0) {
                            rank := thumbview->at(thumbnails, sizes, y - Idetools->ShelfTop + leftscroll, 1);
                            if (rank < 0) {
                                rank = thumbdrag;
                            }
                            slot := thumbnails[thumbdrag];
                            if (x - startx > 32) {
                                (scroll, deskzoom, deskpan) = restore(windows[slot], slot, width, height, scroll, deskzoom, deskpan);
                                if (reveal == 2147483647) {
                                    raise "fail: desktop reveal epoch exhausted";
                                }
                                reveal++;
                                focus = slot + 1;
                                action = Focus;
                                changed = 1;
                            }
                            changed = changed || rank != thumbdrag;
                            reorderthumbnail(thumbnails, thumbdrag, rank);
                            thumbdrag = rank;
                        }
                        if (toolpress != 0 && (y - starty > 8 || starty - y > 8)) {
                            toolpress = 0;
                            raildrag = 3;
                        }
                        if (mapdrag) {
                            (deskpan, scroll) = atlas->center(width, height, deskzoom, x, y);
                        }
                        if (raildrag == 2) {
                            leftscroll = railorigin + starty - y;
                        } else if (raildrag == 3) {
                            rightscroll = railorigin + starty - y;
                        }
                        if (dragging) {
                            scroll = origin + starty - y;
                        }
                        if (moving != 0) {
                            target := windows[moving - 1];
                            if (target.container != nil) {
                                target = target.container;
                            }
                            (dx, dy) := (target.dx, target.dy);
                            move(target, windowx + (x - startx) * 100 / deskzoom,
                                 windowy + (y - starty) * 100 / deskzoom);
                            changed = changed || dx != target.dx || dy != target.dy;
                        }
                        if (x - startx > 8 || startx - x > 8 || y - starty > 8 || starty - y > 8) {
                            pressed = 0;
                            toolpress = 0;
                        }
                        docked := 0;
                        if (moving != 0) {
                            docked = dock(windows[moving - 1], x, y, windowx, windowy);
                        } else if (groupdrag != 0 && containers[groupdrag - 1] != nil) {
                            docked = dock(containers[groupdrag - 1], x, y, windowx, windowy);
                        }
                        if (docked) {
                            moving = 0;
                            groupdrag = 0;
                            pressed = 0;
                            toolpress = 0;
                            focus = 0;
                            for (slot := 0; slot < len windows; slot++) {
                                if (windows[slot] != nil && !windows[slot].hidden &&
                                    (windows[slot].container == nil || !windows[slot].container.hidden)) {
                                    focus = slot + 1;
                                    break;
                                }
                            }
                            action = Focus;
                        }
                        changed = changed || docked;
                    } else if (phase == 3) {
                        zooming = 0;
                        if (moving != 0) {
                            target := windows[moving - 1];
                            if (target.container != nil) {
                                target = target.container;
                            }
                            move(target, windowx + (x - startx) * 100 / deskzoom,
                                 windowy + (y - starty) * 100 / deskzoom);
                        }
                        if (moving == 0 && (x - startx > 8 || startx - x > 8 ||
                                            y - starty > 8 || starty - y > 8)) {
                            pressed = 0;
                            toolpress = 0;
                        }
                        if (pressed < 0) {
                            (left, top, wide, high) := project(-pressed - 1, width, height, windows[-pressed - 1], deskzoom, deskpan, scroll);
                            top -= scroll;
                            if (x < left + wide - 30 * controlzoom(windows[-pressed - 1], deskzoom) / 100 || x >= left + wide || y < top || y >= top + 24 * controlzoom(windows[-pressed - 1], deskzoom) / 100) {
                                pressed = 0;
                                toolpress = 0;
                            }
                        }
                        if (thumbdrag >= 0 && pressed > 0) {
                            focus = pressed;
                            (scroll, deskzoom, deskpan) = restore(windows[focus - 1], focus - 1, width, height, scroll, deskzoom, deskpan);
                            if (reveal == 2147483647) {
                                raise "fail: desktop reveal epoch exhausted";
                            }
                            reveal++;
                            action = Focus;
                        }
                        if (mapdrag) {
                            (deskpan, scroll) = atlas->center(width, height, deskzoom, x, y);
                            mapdrag = 0;
                        }
                        raildrag = 0;
                        docked := 0;
                        if (moving != 0) {
                            docked = dock(windows[moving - 1], x, y, windowx, windowy);
                        } else if (groupdrag != 0 && containers[groupdrag - 1] != nil) {
                            docked = dock(containers[groupdrag - 1], x, y, windowx, windowy);
                        }
                        if (docked) {
                            moving = 0;
                            groupdrag = 0;
                            pressed = 0;
                            toolpress = 0;
                            focus = 1;
                            for (slot := 0; slot < len windows; slot++) {
                                if (windows[slot] != nil && !windows[slot].hidden &&
                                    (windows[slot].container == nil || !windows[slot].container.hidden)) {
                                    focus = slot + 1;
                                    break;
                                }
                            }
                            action = Focus;
                        }
                        if (pressed < 0) {
                            focus = -pressed;
                            action = CloseEditor;
                        } else if (moving != 0 || pressed != 0) {
                            focus = pressed;
                            if (moving != 0) {
                                focus = moving;
                            }
                            action = Focus;
                        }
                        if (toolpress > 0) {
                            top := tools->ButtonTop + (toolpress - 1) * tools->ButtonStep - rightscroll;
                            if (x >= width - tools->RightWidth + tools->ButtonLeft && x < width - 6 &&
                                y >= top && y < top + tools->ButtonHeight) {
                                (drawer, focus, action) = toolactivate(windows, drawer, focus, tools->action(toolpress));
                            }
                        }
                        pressed = 0;
                        toolpress = 0;
                        dragging = 0;
                        moving = 0;
                        groupdrag = 0;
                        thumbdrag = -1;
                        changed = docked;
                    }
                }
            }
        }
        if (status != Ok && (request.operation == Pointer || request.operation == Scroll || request.operation == RailScroll)) {
            mapdrag = 0;
            raildrag = 0;
            dragging = 0;
            moving = 0;
            groupdrag = 0;
            thumbdrag = -1;
            pressed = 0;
            toolpress = 0;
        }
        if (action == MaxNorm && focus >= 1 && windows[focus - 1] != nil) {
            maximize(windows[focus - 1], width, height, scroll, deskzoom);
            action = 0;
            changed = 1;
        } else if (action == ShowAll) {
            # Restore every normal rectangle before measuring any child/root.
            for (resetwindow := 0; resetwindow < len windows; resetwindow++) {
                if (windows[resetwindow] != nil) {
                    windows[resetwindow].maximized = 0;
                }
            }
            for (resetgroup := 0; resetgroup < len containers; resetgroup++) {
                if (containers[resetgroup] != nil) {
                    containers[resetgroup].maximized = 0;
                }
            }
            minimumleft := 84;
            right := 85;
            bottom := 49;
            for (slot := 0; slot < len windows; slot++) {
                if (windows[slot] == nil || windows[slot].hidden == Parked) {
                    continue;
                }
                windows[slot].hidden = 0;
                windows[slot].maximized = 0;
                (left, top, wide, high) := position(slot, width, height, windows[slot]);
                if (left < minimumleft) {
                    minimumleft = left;
                }
                if (left + wide > right) {
                    right = left + wide;
                }
                if (top + high > bottom) {
                    bottom = top + high;
                }
            }
            for (group := 0; group < MaxWindows; group++) {
                if (containers[group] == nil) {
                    continue;
                }
                containers[group].hidden = 0;
                containers[group].maximized = 0;
                (left, top, wide, high) := position(group, width, height, containers[group]);
                if (left < minimumleft) {
                    minimumleft = left;
                }
                if (left + wide > right) {
                    right = left + wide;
                }
                if (top + high > bottom) {
                    bottom = top + high;
                }
            }
            deskzoom = (width - tools->RightWidth - 92) * 100 / (right - minimumleft);
            vertical := (height - 12) * 100 / bottom;
            if (vertical < deskzoom) {
                deskzoom = vertical;
            }
            if (deskzoom < 10) {
                deskzoom = 10;
            }
            if (deskzoom > 180) {
                deskzoom = 180;
            }
            scroll = 0;
            deskpan = 85 - (84 + (minimumleft - 84) * deskzoom / 100);
            drawer = 0;
            action = 0;
            changed = 1;
        }
        admittedfocus := livefocus(windows, focus);
        if (admittedfocus != focus) {
            focus = admittedfocus;
            changed = 1;
        }
        for (group := 0; group < MaxWindows; group++) {
            parent := containers[group];
            if (parent == nil) {
                continue;
            }
            parent.count = 0;
            selected := 0;
            for (child := 0; child < MaxWindows; child++) {
                if (windows[child] != nil && windows[child].container == parent) {
                    windows[child].rank = parent.count++;
                    if (parent.rank == child + 1) {
                        selected = child + 1;
                    }
                    if (selected == 0) {
                        selected = child + 1;
                    }
                    if (focus == child + 1) {
                        parent.rank = child + 1;
                        selected = child + 1;
                    }
                }
            }
            parent.rank = selected;
            if (parent.count == 0) {
                containers[group] = nil;
            }
        }
        if (focus > 0) {
            slot := focus - 1;
            if (windows[slot].container != nil) {
                slot = MaxWindows + windows[slot].container.root - 1;
            }
            raisestack(stack, slot);
        }
        maximum := atlas->maximum(height, deskzoom);
        shelflimit := Idetools->ShelfTop + thumbview->extent(thumbsizes(windows, width, height)) - height;
        if (shelflimit < 0) {
            shelflimit = 0;
        }
        if (leftscroll > shelflimit) {
            leftscroll = shelflimit;
        }
        if (leftscroll < 0) {
            leftscroll = 0;
        }
        (mapx, maptop, mapw, maph) := atlas->bounds(width, height);
        rightscroll = rails->clamp(rightscroll, tools->Count, tools->ButtonStep, tools->ButtonTop, maptop);
        if (tools->palette(drawer)) {
            ownertop := tools->ButtonTop + (tools->index(drawer) - 1) * tools->ButtonStep - rightscroll;
            if (ownertop < 0 || ownertop + tools->ButtonHeight > maptop) {
                drawer = 0;
            }
        }
        if (deskpan < -4096) {
            deskpan = -4096;
        }
        if (deskpan > 4096) {
            deskpan = 4096;
        }
        if (scroll < 0) {
            scroll = 0;
        }
        if (scroll > maximum) {
            scroll = maximum;
        }
        if (request.operation == Pointer && status == Ok) {
            # Compare the visible state after clipping the viewport and rails.
            # Сравнить видимое состояние после ограничения стола и полок.
            changed = changed || previousfocus != focus || previousdrawer != drawer ||
                previousmoving != moving || previouszooming != zooming || previousreveal != reveal ||
                previousscroll != scroll || previouspan != deskpan || previouszoom != deskzoom ||
                previousleft != leftscroll || previousright != rightscroll;
        }
        if (changed) {
            if (ticket == 2147483647) {
                raise "fail: desktop view ticket exhausted";
            }
            ticket++;
        }
        # Hit checks and ordinary contacts often leave every descriptor intact.
        # Проверки попадания и обычные жесты часто оставляют описания прежними.
        if (changed || items == nil || status != Ok ||
            (request.operation != Pointer && request.operation != TextHit &&
                request.operation != PaneHit && request.operation != RaisedBodyHit && request.operation != Activate)) {
            items = scene(windows, width, height, scroll, focus, drawer, moving, zooming,
                thumbnails, containers, stack, leftscroll, rightscroll, deskzoom, deskpan, recent);
        }
        request.reply <-= Reply(request.id, status, ticket, scroll, focus, drawer, action,
            deskzoom, deskpan, reveal, items);
        if (stop) {
            return;
        }
    }
}


# Resolve focus to an existing owner descriptor. Prefer the current visible pane,
# then another visible pane; if all are hidden, retain an existing hidden owner.
# Return0 only for an empty registry. Borrow descriptors; never restore/move/edit
# a document while correcting focus after Remove, docking or Help toggling.
livefocus(windows: array of ref Window, preferred: int): int
{
    if (preferred >= 1 && preferred <= len windows && windows[preferred - 1] != nil &&
        !windows[preferred - 1].hidden && (windows[preferred - 1].container == nil ||
        !windows[preferred - 1].container.hidden)) {
        return preferred;
    }
    for (index := 0; index < len windows; index++) {
        if (windows[index] != nil && !windows[index].hidden &&
            (windows[index].container == nil || !windows[index].container.hidden)) {
            return index + 1;
        }
    }
    if (preferred >= 1 && preferred <= len windows && windows[preferred - 1] != nil) {
        return preferred;
    }
    for (index = 0; index < len windows; index++) {
        if (windows[index] != nil) {
            return index + 1;
        }
    }
    return 0;
}


# Start one isolated geometry/gesture process. No renderer, file or document is
# acquired; only the caller owns the returned terminal request channel.
start(): chan of Request
{
    atlas = load Ideatlas Ideatlas->PATH;
    palettes = load Idetoolpalette Idetoolpalette->PATH;
    rails = load Iderails Iderails->PATH;
    tools = load Idetools Idetools->PATH;
    thumbview = load Idethumbnails Idethumbnails->PATH;
    picking = load Idepick Idepick->PATH;
    tabs = load Idetabview Idetabview->PATH;
    docking = load Idedocking Idedocking->PATH;
    if (atlas == nil || tabs == nil || docking == nil || picking == nil || thumbview == nil || rails == nil || tools == nil || palettes == nil) {
        raise "fail: desktop control modules";
    }
    requests := chan of Request;
    spawn serve(requests);
    return requests;
}


# A maximized SDI or selected child of a maximized MDI uses physical canvas units.
# Borrow presentation metadata only; no document ownership or channel operation.
viewportfixed(window: ref Window): int
{
    root := window;
    if (window.container != nil) {
        root = window.container;
    }
    return root.maximized && !root.tablemax;
}


# Choose the existing unscaled overlay group for maximized chrome/content. Normal
# panes remain on the transformed desktop. Return a copied scene parent identity.
layer(window: ref Window): int
{
    if (viewportfixed(window)) {
        return 4;
    }
    return 1;
}


# Use native control geometry for fixed panes and the desktop scale otherwise.
# The returned percent is for hit admission only; stored ordinary zoom is untouched.
controlzoom(window: ref Window, zoom: int): int
{
    if (viewportfixed(window)) {
        return 100;
    }
    return zoom;
}

include "idedesktopatlas.b";
include "idedesktopgeometry.b";
include "idedesktopshelf.b";

include "idedesktoptools.b";
