// Copyright (c) 2026 bhgv
// EN: Keep the message inside the source viewport and outside both cursor positions.
// RU: Размещать сообщение внутри области исходника и обходить мышь и каретку.


// EN: Find a rectangle on one side of the mark in pane coordinates. Move it
// out of the mouse hit while keeping the arrow attached to the source.
// RU: Найти прямоугольник с одной стороны отметки в координатах окна.
// Обойти мышь и сохранить положение кончика стрелки в исходнике.
desktopDiagnosticCandidate = function(pane, overlay, below, caret, mouse) {
    var body = pane.body;
    var top = body._y;
    var bottom = Math.min(pane._hitHeight - 4, body._y + body._height - 2);
    var width = overlay.noteSize[0];
    var left = 6;
    var right = pane._hitWidth - width - 6;
    var preferred = right;
    var anchorX = 0;
    var anchorY = 0;
    var anchors = overlay.anchors;
    if (anchors) {
        var anchor = anchors[0];
        if (below) {
            anchor = anchors[1];
        }
        anchorX = anchor[0];
        anchorY = anchor[1];
        left = Math.max(left, anchorX - width + 11);
        right = Math.min(right, anchorX - 11);
        preferred = anchorX - 18;
        if (below) {
            anchorY = anchorY + anchor[2];
            top = anchorY + 8;
            if (caret && caret[1] > anchorY) {
                bottom = Math.min(bottom, caret[0] - 2);
            }
        } else {
            bottom = anchorY - 8;
            if (caret && caret[0] < anchorY) {
                top = Math.max(top, caret[1] + 2);
            }
        }
    }

    var height = Math.min(overlay.noteSize[1], Math.floor(bottom - top));
    var y = top;
    if ((anchors && !below) || (!anchors && below)) {
        y = bottom - height;
    }
    var previous = overlay._desktopDiagnosticTip;
    if (previous && previous[6] == below) {
        preferred = previous[0];
    }
    var placement = false;
    if (left <= right && height >= 24 && (!caret || y >= caret[1] || y + height <= caret[0])) {
        var x = Math.max(left, Math.min(right, preferred));
        if (mouse && mouse.y >= y - 5 && mouse.y <= y + height + 5 &&
            mouse.x >= x - 5 && mouse.x <= x + width + 5) {
            if (mouse.x + 6 <= right) {
                x = Math.max(left, mouse.x + 6);
            } else {
                if (mouse.x - width - 6 >= left) {
                    x = Math.min(right, mouse.x - width - 6);
                } else {
                    if (below) {
                        y = mouse.y + 6;
                    } else {
                        y = mouse.y - height - 6;
                    }
                }
            }
        }
        var arrowHit = mouse && anchors && Math.abs(mouse.x - anchorX) <= 5 &&
            ((below && mouse.y > anchorY && mouse.y < y) ||
            (!below && mouse.y < anchorY && mouse.y > y + height));
        if (y >= top && y + height <= bottom && !arrowHit &&
            (!caret || y >= caret[1] || y + height <= caret[0])) {
            placement = [x, y, width, height, anchorX, anchorY, below];
        }
    }
    return placement;
};


// EN: Prefer the current side while it fits. On first display try below the
// mark, so the preceding source is available when a token is missing.
// RU: Оставлять балун с текущей стороны, пока он помещается. При первом показе
// начать снизу, чтобы строки перед пропущенным токеном оставались видны.
layoutDesktopDiagnosticBalloon = function(pane, overlay, caret, mouse) {
    var previous = overlay._desktopDiagnosticTip;
    var below = !previous || previous[6];
    var placement = _root.desktopDiagnosticCandidate(pane, overlay, below, caret, mouse);
    if (!placement || placement[3] < overlay.noteSize[1]) {
        var other = _root.desktopDiagnosticCandidate(pane, overlay, !below, caret, mouse);
        if (other && (!placement || other[3] > placement[3])) {
            placement = other;
        }
    }
    return _root.placeDesktopDiagnosticBalloon(overlay, placement);
};
