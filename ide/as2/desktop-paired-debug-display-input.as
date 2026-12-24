// Copyright (c) 2026 bhgv
// EN: Select, arrange, expand and drag displays without modifying the guest.
// RU: Выбирать, размещать, раскрывать и перетаскивать карточки без изменения гостя.

desktopDisplayDrag = false;


// EN: Hit only the visible viewport, then choose the uppermost card and its field.
// RU: Проверить видимую область, затем выбрать верхнюю карточку и её поле.
desktopWatchDisplayHit = function(canvas, x, y) {
    var viewport = canvas.displayViewport;
    var hit = false;
    if (viewport) {
        var point = _root.desktopCodeLocal(viewport, x, y);
        if (point.x >= 0 && point.x < viewport._hitWidth && point.y >= 0 && point.y < viewport._hitHeight) {
            var cards = viewport.world.cards;
            var depth = cards.getChildDepthAtPoint(x, y);
            hit = [false, 0, point.x, point.y];
            if (depth) {
                var card = cards.getInstanceAtDepth(depth);
                hit[0] = card.display;
                hit[1] = card.fields.getChildDepthAtPoint(x, y);
                hit.page = card.pager.getChildDepthAtPoint(x, y);
                hit.local = _root.desktopCodeLocal(card, x, y);
            }
        }
    }
    return hit;
};


// EN: Preserve independent positions until Arrange is explicitly pressed.
// RU: Хранить независимые позиции, пока явно не нажата кнопка Arrange.
pressDesktopWatchDisplay = function(watch, pane, x, y) {
    var canvas = pane.watch;
    var handled = false;
    var command = canvas.displayBar.getChildDepthAtPoint(x, y);
    if (command >= 1 && command <= 4) {
        var applied = _root.commandDesktopWatchDisplay(watch, canvas.displayViewport, command);
        handled = true;
    } else {
        var hit = _root.desktopWatchDisplayHit(canvas, x, y);
        if (hit) {
            var card = hit[0];
            var link = false;
            if (!card) {
                link = _root.desktopWatchDisplayEdgeAt(watch, canvas.displayViewport, x, y);
            }
            if (link) {
                var followed = _root.followDesktopWatchDisplay(watch, canvas.displayViewport, link[2]);
            } else {
                var pressed = _root.pressDesktopWatchDisplaySurface(watch, pane, hit);
            }
            handled = true;
        }
    }
    return handled;
};


// EN: Select the hit card or start a drag in an unoccupied part of the canvas.
// RU: Выбрать карточку или начать перетаскивание в свободной области холста.
pressDesktopWatchDisplaySurface = function(watch, pane, hit) {
    var card = hit[0];
    var pin = card[0];
    watch.selectedDisplay = pin;
    if (hit[1]) {
        var selected = _root.selectDesktopWatchDisplayField(watch, card, hit);
    } else {
        var onTitle = pin && hit.local.y < desktopWatchDisplayTitle;
        if (hit.page == 1) {
            pin.fieldPage = Math.max(0, pin.fieldPage - 1);
        }
        if (hit.page == 2) {
            pin.fieldPage = Math.min(Math.floor((card[4] - 1) / desktopWatchDisplayPage), pin.fieldPage + 1);
        }
        if (onTitle && hit.local.x >= card[2] - 23 && card[1][0][3]) {
            pin.folded = !pin.folded;
        } else {
            if (!pin || onTitle) {
                var origin = pin.position;
                if (!pin) {
                    origin = [watch.displayX || 0, watch.displayY || 0];
                }
                desktopDisplayDrag = [watch, pane, pin, hit[2], hit[3], origin];
            }
        }
    }
};


// EN: Expand inline fields or open a separate display on a double click.
// RU: Раскрыть вложенное поле или открыть его карточку двойным нажатием.
selectDesktopWatchDisplayField = function(watch, card, hit) {
    var row = card[1][hit[1] - 1];
    var pin = card[0];
    var path = row[1];
    watch.selected = path;
    if (hit[1] > 1 && row[3] && hit.local.x < 22 + Math.min(row[2], 5) * 8) {
        watch.open[path] = !watch.open[path];
        watch.displayTap = false;
    } else {
        var previous = watch.displayTap;
        var now = hostInput.get("timeMs");
        watch.displayTap = [pin, path, now];
        if (hit[1] > 1 && previous[0] == pin && previous[1] == path && now - previous[2] <= 350) {
            var displayed = _root.showDesktopWatchPin(watch, path);
            watch.displayTap = false;
        }
    }
};


// EN: Continue a card or canvas capture even when the pointer leaves the pane.
// RU: Продолжать захват карточки или холста за границами окна.
continueDesktopWatchDisplay = function(kind, code, phase, x, y) {
    var drag = desktopDisplayDrag;
    var handled = false;
    var mouse = kind == 2 && phase != 2;
    var contact = kind == 8 && code == 2 && phase != 1;
    var cancelled = kind == 8 && code == 6;
    if (drag && cancelled) {
        var restored = _root.refreshDesktopWatch(drag[0]);
        desktopDisplayDrag = false;
        desktopWatchPress = false;
        handled = true;
    }
    if (drag && (mouse || contact)) {
        var watch = drag[0];
        var pin = drag[2];
        var viewport = drag[1].watch.displayViewport;
        if (viewport && watch.mode == 2) {
            var world = viewport.world;
            var point = _root.desktopCodeLocal(viewport, x, y);
            var dx = point.x - drag[3];
            var dy = point.y - drag[4];
            var origin = drag[5];
            if (pin) {
                var scale = watch.displayScale || 1;
                pin.position = [origin[0] + dx / scale, origin[1] + dy / scale];
                var display = world.cards[pin.displayName];
                if (display) {
                    if (!display.cacheAsBitmap) {
                        display.cacheAsBitmap = true;
                        var raised = display.swapDepths(world.cards.getNextHighestDepth());
                    }
                    display._x = pin.position[0];
                    display._y = pin.position[1];
                }
            } else {
                watch.displayX = origin[0] + dx;
                watch.displayY = origin[1] + dy;
                world.cacheAsBitmap = true;
                world._x = watch.displayX;
                world._y = watch.displayY;
            }
            if (phase == 3) {
                var painted = _root.refreshDesktopWatch(watch);
            } else {
                var pane = drag[1];
                if (!watch.localEditor) {
                    pane = _root.desktopRootWindow(watch.slot);
                }
                var shown = _root.presentDesktopEditor(pane);
            }
        }
        if (phase == 3 || !viewport) {
            desktopDisplayDrag = false;
            desktopWatchPress = false;
        }
        handled = true;
    }
    return handled;
};


// EN: Keep the data canvas and ordinary list scrolling independent.
// RU: Прокручивать холст данных отдельно от обычного списка.
scrollDesktopWatchRows = function(watch, wheel) {
    var direction = 1;
    if (wheel > 0) {
        direction = 0 - 1;
    }
    if (watch.mode == 2) {
        watch.displayY = (watch.displayY || 0) - 48 * direction;
    } else {
        watch.top = watch.top + 3 * direction;
    }
};
