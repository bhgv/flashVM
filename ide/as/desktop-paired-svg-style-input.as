// Copyright (c) 2026 bhgv
// EN: Route a style window contact without interpreting slider releases as buttons.
// RU: Направлять контакт окна оформления, разделяя ползунки и кнопки.


// EN: Return a disjoint zone and slider value for a global pointer position.
// RU: Вернуть непересекающуюся зону и значение ползунка для точки сцены.
desktopSVGStyleHit = function(panel, x, y) {
    var point = [];
    point.x = x;
    point.y = y;
    var local = panel.globalToLocal(point);
    var width = panel.styleWidth;
    var zone = 0;
    if (!Math.max(0, 92 - point.x) * !Math.max(0, point.x - width + 12) *
        !Math.max(0, 55 - point.y) * !!Math.max(0, 169 - point.y)) {
        zone = 1 + Math.floor((point.y - 55) / 19);
    } else {
        if (!Math.max(0, 29 - point.y) * Math.max(0, 48 - point.y) *
            !Math.max(0, 6 - point.x) * Math.max(0, width - 6 - point.x)) {
            zone = 70 + Math.floor(4 * (point.x - 6) / (width - 12));
        }
        if (!Math.max(0, 194 - point.y) * Math.max(0, 214 - point.y)) {
            if (!Math.max(0, width - 140 - point.x) * Math.max(0, width - 76 - point.x)) {
                zone = 74;
            }
            if (!Math.max(0, width - 72 - point.x) * Math.max(0, width - 8 - point.x)) {
                zone = 75;
            }
        }
    }
    return [zone, Math.max(0, Math.min(1, (point.x - 92) / (width - 104)))];
};


// EN: Update only the slider captured on the initial press.
// RU: Изменить только ползунок, захваченный при первом нажатии.
slideDesktopSVGStyle = function(editor, zone, fraction) {
    var draft = editor.styleEdit;
    var values = draft.fields;
    if (Math.max(0, 4 - zone)) {
        var divisor = [65536, 256, 1][zone - 1];
        var color = Math.max(0, values[draft.paint]);
        var previous = Math.floor(color / divisor) - 256 * Math.floor(color / (256 * divisor));
        values[draft.paint] = color + (Math.round(fraction * 255) - previous) * divisor;
    } else {
        var fields = [2, 3, 4];
        var width = !(zone - 4);
        values[fields[zone - 4]] = Math.round(fraction * (100 - 69 * width)) + width;
    }
    draft.error = "";
    var shown = _root.paintDesktopSVGStyle(editor);
};


// EN: Forward a click only after matching press and release of the same button.
// RU: Выполнить клик только после нажатия и отпускания той же кнопки.
clickDesktopSVGStyle = function(editor, zone) {
    var draft = editor.styleEdit;
    if (!(zone - 74)) {
        var applied = _root.applyDesktopSVGStyle(editor);
    } else {
        if (!(zone - 75)) {
            var closed = _root.closeDesktopSVGStyle(editor);
        } else {
            if (!(zone - 73)) {
                draft.fields[draft.paint] = 0 - 1;
                if (!draft.paint) {
                    draft.fields[5] = 0 - 1;
                }
            } else {
                draft.paint = [0, 1, 5][zone - 70];
            }
            draft.error = "";
            var drawn = _root.paintDesktopSVGStyle(editor);
        }
    }
};


// EN: Claim modal input before canvas, including release outside its window.
// RU: Принять модальный ввод раньше холста, включая отпускание за пределами окна.
routeDesktopSVGStylePointer = function(kind, code, phase, x, y) {
    var editor = desktopSVGStyleOwner;
    var handled = false;
    if (editor.closed) {
        desktopSVGStyleOwner = false;
        desktopSVGStyleContact = false;
    }
    if (!!editor * !editor.closed) {
        if (!(kind - 2) * !(code - 1) * !editor.styleEdit.pending) {
            var panel = editor.pane.getInstanceAtDepth(18);
            var hit = _root.desktopSVGStyleHit(panel, x, y);
            if (!(phase - 2)) {
                desktopSVGStyleContact = hit[0];
            }
            var held = desktopSVGStyleContact;
            if (!!held * !Math.max(0, held - 6)) {
                var slid = _root.slideDesktopSVGStyle(editor, held, hit[1]);
            }
            if (!(phase - 3)) {
                desktopSVGStyleContact = false;
                if (Math.max(0, held - 69) * !(held - hit[0])) {
                    var clicked = _root.clickDesktopSVGStyle(editor, held);
                }
            }
        }
        handled = hostInput.accept();
    }
    return handled;
};
